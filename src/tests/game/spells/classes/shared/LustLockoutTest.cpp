/**
 * SPDX-License-Identifier: GPL-3.0-or-later
 *
 * MaNGOS is a full featured server for World of Warcraft, supporting
 * the following clients: 1.12.x, 2.4.3, 3.3.5a, 4.3.4a and 5.4.8
 *
 * Copyright (C) 2005-2026 MaNGOS <https://www.getmangos.eu>
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program. If not, see <https://www.gnu.org/licenses/>.
 *
 * World of Warcraft, and all World of Warcraft or Warcraft art, images,
 * and lore are copyrighted by Blizzard Entertainment, Inc.
 */

/// Tests of the lockout the four haste spells share: the rows Shared::RegisterLustLockout registers, in the game's
/// table too; Shared::HoldsLustLockout on a unit that holds each lockout, a haste or nothing; the target script, which
/// drops the units that hold a lockout and keeps the others in their order; the aura-apply script, which casts nothing
/// at the call before the holder is added and leaves a unit that holds a lockout as it is, whose calls each continue so
/// the holder's boosts run; and the no-stack check, which lets each lockout stand with its haste spell and with another
/// aura of its icon. The cast the apply makes needs a live unit and the lockout in the spell store, so the test's
/// unit, a bare Creature (update fields allocated; no map, template or AI), sees the store refuse it; scenario 1123
/// records the cast. A holder put in the creature's holder map stands for an aura it holds.

#include "support/TestHarness.h"
#include "spells/classes/shared/LustLockout.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/auras/SpellAuras.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <list>

namespace
{
    // The haste spells, as their client rows name them: Bloodlust, Heroism, Time Warp and Ancient Hysteria; and their
    // lockouts in the same order: Sated, Exhaustion, Temporal Displacement and Insanity.
    uint32 const LUST_IDS[] = { 2825, 32182, 80353, 90355 };
    uint32 const LOCKOUT_IDS[] = { 57724, 57723, 80354, 95809 };

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            // Unit::CleanupsBeforeDelete tears down an in-world unit only while the update fields exist. The holders
            // HoldAura put in the map are the test's own storage and leave the map first.
            ~BareCreature()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // Puts `holder` in the holder map under `spellId`, so UnitAuras::HasAura(spellId) finds it.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];
    };

    // A Spell.dbc row with only its id, which the contexts name; it is not in the spell store.
    SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        return *row;
    }

    // A holder's storage without its constructor, every byte 0: it only stands in the holder map.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }
}

TEST(LustLockout_TheFourHasteSpellsHoldTheTargetAndAuraApplyScriptsInTheGame)
{
    // Each haste spell of the table at the target and the aura-apply hooks: 8 rows, 8 keys, no default, none twice.
    SpellHandlerRegistry registry;
    CHECK_EQ(Shared::RegisterLustLockout(registry), uint32(8));
    CHECK_EQ(registry.Count(), std::size_t(8));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(4));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(4));

    // One body at each hook for the four, the same in the game's table.
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    SpellHandler<SelectTargetsHook>::Function const targets = registry.Find<SelectTargetsHook>(LUST_IDS[0]);
    SpellHandler<AuraApplyHook>::Function const apply = registry.Find<AuraApplyHook>(LUST_IDS[0]);
    CHECK(targets != NULL);
    CHECK(apply != NULL);
    for (uint32 spellId : LUST_IDS)
    {
        CHECK(registry.Find<SelectTargetsHook>(spellId) == targets);
        CHECK(registry.Find<AuraApplyHook>(spellId) == apply);
        CHECK(game.Find<SelectTargetsHook>(spellId) == targets);
        CHECK(game.Find<AuraApplyHook>(spellId) == apply);
    }

    // The lockouts and any other spell hold neither.
    for (uint32 spellId : { 57724u, 57723u, 80354u, 95809u, 116u })
    {
        CHECK(registry.Find<SelectTargetsHook>(spellId) == NULL);
        CHECK(registry.Find<AuraApplyHook>(spellId) == NULL);
        CHECK(game.Find<SelectTargetsHook>(spellId) == NULL);
        CHECK(game.Find<AuraApplyHook>(spellId) == NULL);
    }

    // Registering again on the same table changes nothing: every key is taken.
    CHECK_EQ(Shared::RegisterLustLockout(registry), uint32(8));
    CHECK_EQ(registry.Count(), std::size_t(8));
}

TEST(LustLockout_AUnitHoldsALockoutWhileItHoldsAnyOfTheFour)
{
    // A unit that holds nothing, a haste alone or another aura holds no lockout.
    BareCreature bare;
    CHECK(!Shared::HoldsLustLockout(bare));
    HolderStorage hasteStorage;
    HolderStorage otherStorage;
    bare.HoldAura(80353, EmptyHolder(hasteStorage));
    bare.HoldAura(116, EmptyHolder(otherStorage));
    CHECK(!Shared::HoldsLustLockout(bare));

    // A unit that holds any one of the four lockouts holds one, whichever haste spell's it is.
    for (uint32 lockout : LOCKOUT_IDS)
    {
        BareCreature unit;
        HolderStorage storage;
        unit.HoldAura(lockout, EmptyHolder(storage));
        CHECK(Shared::HoldsLustLockout(unit));
    }
}

TEST(LustLockout_TheTargetScriptDropsTheUnitsThatHoldALockoutAndKeepsTheRest)
{
    SpellHandlerRegistry registry;
    Shared::RegisterLustLockout(registry);
    BareCreature caster;
    BareCreature first;
    BareCreature sated;
    BareCreature third;
    HolderStorage satedStorage;
    sated.HoldAura(57724, EmptyHolder(satedStorage));
    SpellRowStorage row;

    // Of three units of which one holds Sated, each haste spell keeps the two others, in their order, and continues,
    // so the engine's own filters run after it; the cut's count is untouched.
    for (uint32 spellId : LUST_IDS)
    {
        std::list<Unit*> targets;
        targets.push_back(&first);
        targets.push_back(&sated);
        targets.push_back(&third);
        uint32 maxTargets = 0;
        SelectTargetsContext ctx(caster, SpellRow(row, spellId), EFFECT_INDEX_0, TARGET_ALL_RAID_AROUND_CASTER, targets,
                                 maxTargets);
        CHECK(registry.Dispatch<SelectTargetsHook>(spellId, ctx).IsContinue());
        CHECK_EQ(targets.size(), std::size_t(2));
        CHECK(targets.front() == &first);
        CHECK(targets.back() == &third);
        CHECK_EQ(maxTargets, uint32(0));
    }

    // A unit that holds Temporal Displacement leaves Bloodlust's list too: any lockout refuses every haste spell; a
    // list with no such unit is kept whole.
    BareCreature displaced;
    HolderStorage displacedStorage;
    displaced.HoldAura(80354, EmptyHolder(displacedStorage));
    std::list<Unit*> targets;
    targets.push_back(&caster);
    targets.push_back(&displaced);
    uint32 maxTargets = 0;
    SelectTargetsContext bloodlust(caster, SpellRow(row, 2825), EFFECT_INDEX_0, TARGET_ALL_RAID_AROUND_CASTER, targets,
                                   maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(2825, bloodlust).IsContinue());
    CHECK_EQ(targets.size(), std::size_t(1));
    CHECK(targets.front() == &caster);
    CHECK(registry.Dispatch<SelectTargetsHook>(2825, bloodlust).IsContinue());
    CHECK_EQ(targets.size(), std::size_t(1));
}

TEST(LustLockout_TheAuraApplyScriptCastsNothingBeforeTheAddAndLetsTheBoostsRun)
{
    SpellHandlerRegistry registry;
    Shared::RegisterLustLockout(registry);
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);

    // The call before the holder is added casts nothing; the call after it asks the unit to cast the spell's lockout
    // on itself, which the spell store, holding none of the four here, refuses. Each continues, so the holder's boosts
    // run.
    for (std::size_t i = 0; i < sizeof(LUST_IDS) / sizeof(LUST_IDS[0]); ++i)
    {
        CHECK(sSpellStore.LookupEntry(LOCKOUT_IDS[i]) == NULL);
        BareCreature unit;
        for (bool real : { false, true })
        {
            AuraApplyContext ctx(unit, &unit, SpellRow(row, LUST_IDS[i]), AuraHandle(holder), real);
            CHECK(registry.Dispatch<AuraApplyHook>(LUST_IDS[i], ctx).IsContinue());
        }
        CHECK(unit.Auras().GetSpellAuraHolderMap().empty());
        CHECK(!Shared::HoldsLustLockout(unit));
    }

    // A unit that holds a lockout already, as one whose saved auras load its haste after its lockout does, is left as
    // it is at both calls.
    BareCreature locked;
    HolderStorage lockoutStorage;
    locked.HoldAura(80354, EmptyHolder(lockoutStorage));
    for (bool real : { false, true })
    {
        AuraApplyContext ctx(locked, &locked, SpellRow(row, 80353), AuraHandle(holder), real);
        CHECK(registry.Dispatch<AuraApplyHook>(80353, ctx).IsContinue());
    }
    CHECK_EQ(locked.Auras().GetSpellAuraHolderMap().size(), std::size_t(1));
    CHECK(locked.Auras().HasAura(80354));
}

namespace
{
    // The stacking test's records, kept alive for the rest of the run: the class options of the haste spells'
    // families, and Spell.dbc rows with no effects, of the ids, icons and class options of the client's data, beside
    // three generic rows that are no lockout, each of a lockout's icon. The test takes the spell rows out of the spell
    // store again.
    const uint32 kOptionsMage = 94440;
    const uint32 kOptionsShaman = 94441;
    const uint32 kOptionsHunter = 94442;
    const uint32 kOtherIcon44 = 94443;
    const uint32 kOtherIcon4895 = 94444;
    const uint32 kOtherIcon2014 = 94445;

    struct IconRow
    {
        uint32 spellId;
        uint32 icon;
        uint32 options;                             // 0 for a generic spell
    };

    // Bloodlust (icon 38) and Heroism (2288) under the shaman's options, Time Warp (4895) under the mage's, Ancient
    // Hysteria (95) under the hunter's; Sated and Exhaustion (44), Temporal Displacement (4895) and Insanity (2014),
    // generic; the three other rows.
    IconRow const ICON_ROWS[] =
    {
        { 2825, 38, kOptionsShaman }, { 32182, 2288, kOptionsShaman }, { 80353, 4895, kOptionsMage },
        { 90355, 95, kOptionsHunter }, { 57724, 44, 0 }, { 57723, 44, 0 }, { 80354, 4895, 0 }, { 95809, 2014, 0 },
        { kOtherIcon44, 44, 0 }, { kOtherIcon4895, 4895, 0 }, { kOtherIcon2014, 2014, 0 },
    };

    SpellClassOptionsEntry s_optionsMage;
    SpellClassOptionsEntry s_optionsShaman;
    SpellClassOptionsEntry s_optionsHunter;
    ServerSpell s_iconRows[sizeof(ICON_ROWS) / sizeof(ICON_ROWS[0])];
}

TEST(LustLockout_EachLockoutStacksWithItsHasteAndWithAnotherAuraOfItsIcon)
{
    // Time Warp and Temporal Displacement share icon 4895, and two auras of one icon with no spell modifier effect do
    // not stack (the generic same-icon rule), so a new holder of either would remove the other's from its unit. A
    // lockout is exempt from the rule, both ways: against its own haste spell and against another aura of its icon
    // that is no lockout.
    s_optionsMage.SpellClassSet = SPELLFAMILY_MAGE;
    s_optionsShaman.SpellClassSet = SPELLFAMILY_SHAMAN;
    s_optionsShaman.SpellClassMask = ClassFamilyMask(UI64LIT(0x40) << 32);
    s_optionsHunter.SpellClassSet = SPELLFAMILY_HUNTER;
    s_optionsHunter.SpellClassMask = ClassFamilyMask(UI64LIT(0x10000000) << 32);
    sSpellClassOptionsStore.SetEntry(kOptionsMage, &s_optionsMage);
    sSpellClassOptionsStore.SetEntry(kOptionsShaman, &s_optionsShaman);
    sSpellClassOptionsStore.SetEntry(kOptionsHunter, &s_optionsHunter);
    for (std::size_t i = 0; i < sizeof(ICON_ROWS) / sizeof(ICON_ROWS[0]); ++i)
    {
        SpellEntry& row = s_iconRows[i].Entry();
        row.ID = ICON_ROWS[i].spellId;
        row.SpellIconID = ICON_ROWS[i].icon;
        row.ClassOptionsID = ICON_ROWS[i].options;
        sSpellStore.SetEntry(ICON_ROWS[i].spellId, &row);
    }

    // Each haste spell, its lockout, and the other row of the lockout's icon.
    uint32 const pairs[][3] =
    {
        { 2825, 57724, kOtherIcon44 }, { 32182, 57723, kOtherIcon44 }, { 80353, 80354, kOtherIcon4895 },
        { 90355, 95809, kOtherIcon2014 },
    };
    for (auto const& pair : pairs)
    {
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(pair[1], pair[0]));
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(pair[0], pair[1]));
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(pair[1], pair[2]));
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(pair[2], pair[1]));
    }

    // The rule itself stands for Time Warp and another aura of its icon, and between two lockouts of one icon, Sated
    // and Exhaustion, of which a unit keeps one: either refuses every haste spell.
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(80353, kOtherIcon4895));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherIcon4895, 80353));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(57724, 57723));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(57723, 57724));

    for (IconRow const& row : ICON_ROWS)
    {
        sSpellStore.SetEntry(row.spellId, NULL);
    }
    CHECK(sSpellStore.LookupEntry(80354) == NULL);
}
