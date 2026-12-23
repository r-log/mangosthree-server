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

/// Tests of the warlock's Jinx file: affliction/Jinx.cpp. The six rows it registers, in the game's table and the golden;
/// the secondary curse each rank of the talent casts (86105, 85547) and none without it; the power aura of each power a
/// Curse of Weakness raises the costs of (rage, energy, runic power, focus) and none for mana and the rest; the number of
/// targets read from the talent's third effect; the cut of a target list (every unit that holds the warlock's own Curse of
/// the Elements leaves, the list's cut is 15, and only the area mode is touched); the proc's guard (the first effect, Curse
/// of Weakness, a living unit) and the paths of the proc row that cast nothing, on bare Creatures (update fields allocated;
/// no world, map, template or AI); the tick row's paths that cast nothing; and the removal row of Curse of Weakness, which
/// takes the warlock's own four power auras off for every mode of removal and keeps another caster's and his other auras.
/// What a bare creature cannot show (the tick that casts the secondary at the cursed unit's place, the area it takes, the
/// proc that casts the power aura at a player, what the cost reads) is in scenarios 1338 and 1339.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/warlock/affliction/Jinx.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/auras/SpellAuras.h"
#include "spells/SpellCooldownMgr.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <cstdint>
#include <list>
#include <set>
#include <vector>

namespace
{
    uint32 const CURSE_OF_THE_ELEMENTS = 1490;
    uint32 const CURSE_OF_WEAKNESS = 702;
    uint32 const CURSE_OF_TONGUES = 1714;
    uint32 const JINX_1 = 18179;
    uint32 const JINX_2 = 85479;
    uint32 const SECONDARY_1 = 85547;
    uint32 const SECONDARY_2 = 86105;
    uint32 const RAGE_AURA = 85539;
    uint32 const ENERGY_AURA = 85540;
    uint32 const RUNIC_POWER_AURA = 85541;
    uint32 const FOCUS_AURA = 85542;
    uint32 const SHADOW_BOLT = 686;

    // The guid parts of the units the tests stand a warlock, a second caster and the victims up as.
    uint32 const WARLOCK_ENTRY = 600031;
    uint32 const WARLOCK_COUNTER = 600031;
    uint32 const OTHER_ENTRY = 600032;
    uint32 const OTHER_COUNTER = 600032;
    uint32 const CAMEL_ENTRY = 50249;

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            // The holders HoldAura put in the map and the engine did not remove are the test's own, and leave the map first.
            ~BareCreature()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // His guid, as a unit of the entry and counter carries it.
            void Be(uint32 entry, uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, entry, counter));
            }

            // His power type, as a unit's class-and-power byte holds it.
            void UsePower(Powers power)
            {
                SetByteValue(UNIT_FIELD_BYTES_0, 3, uint8(power));
            }

            // Puts `holder` in the holder map under `spellId`, as UnitAuras::AddSpellAuraHolder files it.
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

    // A holder's storage without its constructor, every byte 0: it has no aura and is only named by the contexts.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    // The talent's rows in the spell and effect stores, kept alive for the rest of the run.
    struct StoredTalent
    {
        ServerSpell spell;
        SpellEffectEntry more[2];
    };

    StoredTalent s_jinx;

    // Puts the first rank of Jinx into the stores as the client's data holds it: two dummy auras (20 yards, 5 percent) and
    // a third effect with no effect of its own, whose points are the number of targets (15).
    void StoreJinx()
    {
        int32 const points[3] = { 20, 5, 15 };
        s_jinx.spell.Entry().ID = JINX_1;
        for (uint32 eff = 0; eff < 3; ++eff)
        {
            SpellEffectEntry& row = eff == 0 ? s_jinx.spell.effect : s_jinx.more[eff - 1];
            row = SpellEffectEntry();
            row.SpellID = JINX_1;
            row.EffectIndex = eff;
            row.Effect = eff < 2 ? SPELL_EFFECT_APPLY_AURA : 0;
            row.EffectAura = eff < 2 ? SPELL_AURA_DUMMY : 0;
            row.EffectBasePoints = points[eff];
            AddSpellEffectEntry(&row);
        }
        sSpellStore.SetEntry(JINX_1, &s_jinx.spell.Entry());
    }

    // The spells the tests hold, with only their ids in the spell store.
    uint32 const HELD[] =
    {
        CURSE_OF_THE_ELEMENTS, CURSE_OF_WEAKNESS, CURSE_OF_TONGUES, SECONDARY_1, SECONDARY_2, RAGE_AURA, ENERGY_AURA,
        RUNIC_POWER_AURA, FOCUS_AURA
    };
    ServerSpell s_held[sizeof(HELD) / sizeof(HELD[0])];

    // Puts the held spells into the spell store.
    void StoreHeld()
    {
        for (std::size_t i = 0; i < sizeof(HELD) / sizeof(HELD[0]); ++i)
        {
            s_held[i].Entry().ID = HELD[i];
            sSpellStore.SetEntry(HELD[i], &s_held[i].Entry());
        }
    }

    // Takes the held spells and the talent out of the spell store again (the talent's effect rows stay in the effect
    // map, unreachable without its spell row).
    void ForgetStored()
    {
        for (uint32 spellId : HELD)
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
        sSpellStore.SetEntry(JINX_1, NULL);
    }

    // The holders a test made, deleted with it unless the engine removed them (Hold's are the test's, Engine's the engine's
    // to delete as it removes them); declared after the creatures that hold them, so they go first.
    class Holders
    {
        public:
            ~Holders()
            {
                for (SpellAuraHolder* holder : m_held)
                {
                    delete holder;
                }
            }

            // A holder of `spellId` on `target`, cast by `caster`, put in the target's holder map; the test deletes it.
            SpellAuraHolder* Hold(uint32 spellId, BareCreature& target, BareCreature& caster)
            {
                SpellAuraHolder* holder = Make(spellId, target, caster);
                target.HoldAura(spellId, *holder);
                m_held.push_back(holder);
                return holder;
            }

            // A holder of `spellId` on `target`, cast by `caster`, put in the target's holder map for the engine to remove
            // and delete.
            SpellAuraHolder* Engine(uint32 spellId, BareCreature& target, BareCreature& caster)
            {
                SpellAuraHolder* holder = Make(spellId, target, caster);
                target.HoldAura(spellId, *holder);
                return holder;
            }

            // A holder of `spellId` on `target`, cast by `caster`, in no map: a holder the test owns and deletes.
            SpellAuraHolder& Own(uint32 spellId, BareCreature& target, BareCreature& caster)
            {
                SpellAuraHolder* holder = Make(spellId, target, caster);
                m_held.push_back(holder);
                return *holder;
            }

        private:
            static SpellAuraHolder* Make(uint32 spellId, BareCreature& target, BareCreature& caster)
            {
                return new SpellAuraHolder(sSpellStore.LookupEntry(spellId), &target, &caster, NULL, NULL);
            }

            std::vector<SpellAuraHolder*> m_held;
    };

    // The on-proc row of the talent `talent` for an event of `procSpell` at effect `index` of the aura `owner` holds, on
    // `victim`; the outcome the game's table answers.
    SpellAuraProcResult OnProc(uint32 talent, BareCreature& owner, BareCreature* victim, SpellEffectIndex index,
                               SpellEntry const* procSpell)
    {
        SpellRowStorage auraRow;
        HolderStorage storage;
        SpellAuraHolder& holder = EmptyHolder(storage);
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, victim, SpellRow(auraRow, talent), index, AuraHandle(holder), procSpell,
                          PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_EX_NORMAL_HIT, 0, 5, ObjectGuid(), 0, NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = SpellHandlerRegistry::Game().Dispatch<OnProcHook>(talent, ctx);
        CHECK(outcome.IsReturn());
        return outcome.GetValue();
    }
}

TEST(WarlockJinx_TheFileHoldsItsSixRowsInTheGameAndTheGoldenHoldsTheirKeys)
{
    // The tick row of the Elements, the target rows of the two secondaries, the proc rows of the two ranks and the
    // removal row of Weakness. No default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterJinx(registry), uint32(6));
    CHECK_EQ(registry.Count(), std::size_t(6));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<PeriodicTickHook>(CURSE_OF_THE_ELEMENTS) != NULL);
    CHECK(game.Find<PeriodicTickHook>(CURSE_OF_THE_ELEMENTS) == registry.Find<PeriodicTickHook>(CURSE_OF_THE_ELEMENTS));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), CURSE_OF_THE_ELEMENTS)));
    for (uint32 spellId : { SECONDARY_1, SECONDARY_2 })
    {
        CHECK(registry.Find<SelectTargetsHook>(spellId) != NULL);
        CHECK(game.Find<SelectTargetsHook>(spellId) == registry.Find<SelectTargetsHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), spellId)));
    }
    for (uint32 spellId : { JINX_1, JINX_2 })
    {
        CHECK(registry.Find<OnProcHook>(spellId) != NULL);
        CHECK(game.Find<OnProcHook>(spellId) == registry.Find<OnProcHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), spellId)));
    }
    CHECK(registry.Find<AuraRemoveHook>(CURSE_OF_WEAKNESS) != NULL);
    CHECK(game.Find<AuraRemoveHook>(CURSE_OF_WEAKNESS) == registry.Find<AuraRemoveHook>(CURSE_OF_WEAKNESS));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), CURSE_OF_WEAKNESS)));

    // The Elements' aura-apply row (the player's 120 s) is the Elements file's and stays its alone; nothing of the file's
    // sits at the power auras, the talent's other hooks or the other curses.
    CHECK(game.Find<AuraApplyHook>(CURSE_OF_THE_ELEMENTS) != NULL);
    CHECK(registry.Find<AuraApplyHook>(CURSE_OF_THE_ELEMENTS) == NULL);
    for (uint32 spellId : { RAGE_AURA, ENERGY_AURA, RUNIC_POWER_AURA, FOCUS_AURA, CURSE_OF_TONGUES })
    {
        CHECK(registry.Find<AuraRemoveHook>(spellId) == NULL);
        CHECK(registry.Find<PeriodicTickHook>(spellId) == NULL);
        CHECK(registry.Find<OnProcHook>(spellId) == NULL);
    }
    for (uint32 spellId : { JINX_1, JINX_2 })
    {
        CHECK(registry.Find<CheckProcHook>(spellId) == NULL);
        CHECK(registry.Find<AuraApplyHook>(spellId) == NULL);
    }
}

TEST(WarlockJinx_TheSecondaryCurseIsRank2sThenRank1sAndNoneWithoutTheTalent)
{
    // Rank 2 (40 yards) when the warlock holds it, whether or not rank 1 stands beside it; rank 1 (20 yards) alone; none
    // for a warlock with neither.
    CHECK_EQ(Warlock::JinxSecondary(true, false), SECONDARY_2);
    CHECK_EQ(Warlock::JinxSecondary(true, true), SECONDARY_2);
    CHECK_EQ(Warlock::JinxSecondary(false, true), SECONDARY_1);
    CHECK_EQ(Warlock::JinxSecondary(false, false), uint32(0));
}

TEST(WarlockJinx_EachPowerAuraRaisesTheCostsOfOnePowerAndManaAndTheRestHaveNone)
{
    // Rage, energy, runic power and focus, as the client's four auras hold their power masks (2, 8, 64, 4).
    CHECK_EQ(Warlock::JinxPowerAura(POWER_RAGE), RAGE_AURA);
    CHECK_EQ(Warlock::JinxPowerAura(POWER_ENERGY), ENERGY_AURA);
    CHECK_EQ(Warlock::JinxPowerAura(POWER_RUNIC_POWER), RUNIC_POWER_AURA);
    CHECK_EQ(Warlock::JinxPowerAura(POWER_FOCUS), FOCUS_AURA);

    // Mana and every other power: none.
    for (Powers power : { POWER_MANA, POWER_RUNE, POWER_SOUL_SHARDS, POWER_ECLIPSE, POWER_HOLY_POWER, POWER_ALTERNATIVE,
                          POWER_HEALTH })
    {
        CHECK_EQ(Warlock::JinxPowerAura(power), uint32(0));
    }

    // The removal's list is those four, in that order, and nothing beyond.
    CHECK_EQ(Warlock::JinxPowerAuraCount(), std::size_t(4));
    CHECK_EQ(Warlock::JinxPowerAuraAt(0), RAGE_AURA);
    CHECK_EQ(Warlock::JinxPowerAuraAt(1), ENERGY_AURA);
    CHECK_EQ(Warlock::JinxPowerAuraAt(2), RUNIC_POWER_AURA);
    CHECK_EQ(Warlock::JinxPowerAuraAt(3), FOCUS_AURA);
    CHECK_EQ(Warlock::JinxPowerAuraAt(4), uint32(0));
    std::set<uint32> distinct;
    for (std::size_t i = 0; i < Warlock::JinxPowerAuraCount(); ++i)
    {
        CHECK(distinct.insert(Warlock::JinxPowerAuraAt(i)).second);
    }
}

TEST(WarlockJinx_TheNumberOfTargetsIsTheTalentsThirdEffect)
{
    StoreJinx();
    CHECK_EQ(Warlock::JinxTargetCount(), uint32(15));
    ForgetStored();
}

TEST(WarlockJinx_LeaveOutTakesEveryUnitThatHoldsTheWarlocksOwnElements)
{
    StoreHeld();
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY, WARLOCK_COUNTER);
    BareCreature other;
    other.Be(OTHER_ENTRY, OTHER_COUNTER);
    BareCreature cursed;
    cursed.Be(CAMEL_ENTRY, 600033);
    BareCreature alsoCursed;
    alsoCursed.Be(CAMEL_ENTRY, 600034);
    BareCreature foreign;
    foreign.Be(CAMEL_ENTRY, 600035);
    BareCreature plain;
    plain.Be(CAMEL_ENTRY, 600036);
    BareCreature otherCurse;
    otherCurse.Be(CAMEL_ENTRY, 600037);
    Holders holders;

    // Two units that hold the warlock's own Elements, one that holds another warlock's, one that holds another curse of
    // his and one that holds nothing.
    holders.Hold(CURSE_OF_THE_ELEMENTS, cursed, warlock);
    holders.Hold(CURSE_OF_THE_ELEMENTS, alsoCursed, warlock);
    holders.Hold(CURSE_OF_THE_ELEMENTS, foreign, other);
    holders.Hold(CURSE_OF_TONGUES, otherCurse, warlock);

    std::list<Unit*> targets = { &cursed, &plain, &foreign, &alsoCursed, &otherCurse };
    CHECK_EQ(Warlock::JinxLeaveOut(targets, warlock.GetObjectGuid()), uint32(2));
    CHECK_EQ(targets.size(), std::size_t(3));
    std::list<Unit*>::const_iterator at = targets.begin();
    CHECK(*at++ == &plain);
    CHECK(*at++ == &foreign);
    CHECK(*at++ == &otherCurse);

    // A list with none of them stays whole; an empty list stays empty.
    CHECK_EQ(Warlock::JinxLeaveOut(targets, warlock.GetObjectGuid()), uint32(0));
    CHECK_EQ(targets.size(), std::size_t(3));
    std::list<Unit*> none;
    CHECK_EQ(Warlock::JinxLeaveOut(none, warlock.GetObjectGuid()), uint32(0));
    CHECK(none.empty());

    // The other warlock's own Elements is the one his guid names.
    std::list<Unit*> theirs = { &cursed, &foreign, &plain };
    CHECK_EQ(Warlock::JinxLeaveOut(theirs, other.GetObjectGuid()), uint32(1));
    CHECK_EQ(theirs.size(), std::size_t(2));
    CHECK(theirs.front() == &cursed);
    ForgetStored();
}

TEST(WarlockJinx_TheSecondariesCutTheCursedUnitOutAndSetTheCutToFifteen)
{
    StoreJinx();
    StoreHeld();
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY, WARLOCK_COUNTER);
    BareCreature cursed;
    cursed.Be(CAMEL_ENTRY, 600033);
    BareCreature near1;
    near1.Be(CAMEL_ENTRY, 600034);
    BareCreature near2;
    near2.Be(CAMEL_ENTRY, 600035);
    Holders holders;
    holders.Hold(CURSE_OF_THE_ELEMENTS, cursed, warlock);

    SpellRowStorage castRow;
    for (uint32 secondary : { SECONDARY_1, SECONDARY_2 })
    {
        // The area mode, whichever of the two effects asks: the cursed unit leaves the list before the cut, so that it
        // never takes one of the 15 slots, and the cut is the talent's 15. Continue(): the engine makes the cut.
        for (SpellEffectIndex effect : { EFFECT_INDEX_0, EFFECT_INDEX_1 })
        {
            std::list<Unit*> targets = { &cursed, &near1, &near2 };
            uint32 maxTargets = 0;
            SelectTargetsContext ctx(warlock, SpellRow(castRow, secondary), effect, TARGET_ALL_ENEMY_IN_AREA_INSTANT, targets,
                                     maxTargets);
            CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(secondary, ctx).IsContinue());
            CHECK_EQ(targets.size(), std::size_t(2));
            CHECK(targets.front() == &near1);
            CHECK(targets.back() == &near2);
            CHECK_EQ(maxTargets, uint32(15));
        }

        // Any other target mode (the point the secondary is aimed at, the caster) is left as it is.
        for (uint32 mode : { uint32(TARGET_SELF2), uint32(TARGET_CHAIN_DAMAGE) })
        {
            std::list<Unit*> targets = { &cursed, &near1 };
            uint32 maxTargets = 7;
            SelectTargetsContext ctx(warlock, SpellRow(castRow, secondary), EFFECT_INDEX_0, mode, targets, maxTargets);
            CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(secondary, ctx).IsContinue());
            CHECK_EQ(targets.size(), std::size_t(2));
            CHECK_EQ(maxTargets, uint32(7));
        }
    }

    // Another warlock's cast leaves the cursed unit in: he holds no Elements of that caster's.
    BareCreature other;
    other.Be(OTHER_ENTRY, OTHER_COUNTER);
    std::list<Unit*> targets = { &cursed, &near1 };
    uint32 maxTargets = 0;
    SelectTargetsContext ctx(other, SpellRow(castRow, SECONDARY_2), EFFECT_INDEX_0, TARGET_ALL_ENEMY_IN_AREA_INSTANT, targets,
                             maxTargets);
    CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(SECONDARY_2, ctx).IsContinue());
    CHECK_EQ(targets.size(), std::size_t(2));
    ForgetStored();
}

TEST(WarlockJinx_OnlyTheFirstEffectsProcOfCurseOfWeaknessOnALivingUnitActs)
{
    // The aura's first effect, the spell that started the event Curse of Weakness, the unit it hit alive.
    CHECK(Warlock::JinxWeaknessProcs(EFFECT_INDEX_0, CURSE_OF_WEAKNESS, true));

    // The second dummy effect (no class mask: only a damaging hit reaches it) and the third never act.
    CHECK(!Warlock::JinxWeaknessProcs(EFFECT_INDEX_1, CURSE_OF_WEAKNESS, true));
    CHECK(!Warlock::JinxWeaknessProcs(EFFECT_INDEX_2, CURSE_OF_WEAKNESS, true));

    // Any other spell of his, the Elements and a melee event (no spell) included, and a unit that is dead.
    CHECK(!Warlock::JinxWeaknessProcs(EFFECT_INDEX_0, CURSE_OF_THE_ELEMENTS, true));
    CHECK(!Warlock::JinxWeaknessProcs(EFFECT_INDEX_0, CURSE_OF_TONGUES, true));
    CHECK(!Warlock::JinxWeaknessProcs(EFFECT_INDEX_0, SHADOW_BOLT, true));
    CHECK(!Warlock::JinxWeaknessProcs(EFFECT_INDEX_0, 0, true));
    CHECK(!Warlock::JinxWeaknessProcs(EFFECT_INDEX_0, CURSE_OF_WEAKNESS, false));
}

TEST(WarlockJinx_TheProcRowCastsNothingForTheSecondEffectAnotherSpellNoVictimManaOrNoPercent)
{
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY, WARLOCK_COUNTER);
    BareCreature rageUser;
    rageUser.Be(CAMEL_ENTRY, 600033);
    rageUser.UsePower(POWER_RAGE);
    BareCreature manaUser;
    manaUser.Be(CAMEL_ENTRY, 600034);
    manaUser.UsePower(POWER_MANA);
    SpellRowStorage weaknessRow;
    SpellEntry const& weakness = SpellRow(weaknessRow, CURSE_OF_WEAKNESS);
    SpellRowStorage elementsRow;
    SpellEntry const& elements = SpellRow(elementsRow, CURSE_OF_THE_ELEMENTS);

    // Each rank's row refuses (FAILED, nothing cast: a cast needs a world) the second effect's proc, another spell of his,
    // a melee event, an event with no unit and a Weakness on a mana unit; the first effect's proc of a Weakness on a rage
    // unit finds no percent in the talent's second effect (the holder here has no aura) and casts nothing either.
    for (uint32 talent : { JINX_1, JINX_2 })
    {
        CHECK(OnProc(talent, warlock, &rageUser, EFFECT_INDEX_1, &weakness) == SPELL_AURA_PROC_FAILED);
        CHECK(OnProc(talent, warlock, &rageUser, EFFECT_INDEX_0, &elements) == SPELL_AURA_PROC_FAILED);
        CHECK(OnProc(talent, warlock, &rageUser, EFFECT_INDEX_0, NULL) == SPELL_AURA_PROC_FAILED);
        CHECK(OnProc(talent, warlock, NULL, EFFECT_INDEX_0, &weakness) == SPELL_AURA_PROC_FAILED);
        CHECK(OnProc(talent, warlock, &manaUser, EFFECT_INDEX_0, &weakness) == SPELL_AURA_PROC_FAILED);
        CHECK(OnProc(talent, warlock, &rageUser, EFFECT_INDEX_0, &weakness) == SPELL_AURA_PROC_FAILED);
    }
}

TEST(WarlockJinx_TheTickRowCastsNothingForAnotherEffectATickThatDealsNothingNoCasterOrNoTalent)
{
    StoreHeld();
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY, WARLOCK_COUNTER);
    BareCreature cursed;
    cursed.Be(CAMEL_ENTRY, 600033);
    Holders holders;
    SpellAuraHolder& holder = holders.Own(CURSE_OF_THE_ELEMENTS, cursed, warlock);
    SpellRowStorage elementsRow;
    SpellEntry const& elements = SpellRow(elementsRow, CURSE_OF_THE_ELEMENTS);
    uint32 amount = 0;

    // Another effect than the third, a tick that deals something (not a dummy), and a curse whose caster is not found: the
    // row leaves the tick to the engine (Continue), whatever the warlock holds.
    PeriodicTickContext first(cursed, &warlock, elements, EFFECT_INDEX_0, AuraHandle(holder), amount, true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(CURSE_OF_THE_ELEMENTS, first).IsContinue());
    PeriodicTickContext damaging(cursed, &warlock, elements, EFFECT_INDEX_2, AuraHandle(holder), amount, false);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(CURSE_OF_THE_ELEMENTS, damaging).IsContinue());
    PeriodicTickContext orphan(cursed, NULL, elements, EFFECT_INDEX_2, AuraHandle(holder), amount, true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(CURSE_OF_THE_ELEMENTS, orphan).IsContinue());

    // The dummy tick of the third effect of a warlock with neither rank of the talent: the tick is the script's (Return)
    // and it casts nothing.
    PeriodicTickContext tick(cursed, &warlock, elements, EFFECT_INDEX_2, AuraHandle(holder), amount, true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<PeriodicTickHook>(CURSE_OF_THE_ELEMENTS, tick).IsReturn());
    CHECK(cursed.Auras().GetSpellAuraHolderMap().empty());
    ForgetStored();
}

TEST(WarlockJinx_WeaknessGoingTakesTheWarlocksOwnFourPowerAurasOffForEveryModeOfRemoval)
{
    StoreHeld();
    // Every mode the engine passes to the removal hook: it passes all but the delete mode of a unit that is being deleted.
    AuraRemoveMode const modes[] = { AURA_REMOVE_BY_DEFAULT, AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_CANCEL,
                                     AURA_REMOVE_BY_DISPEL, AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_SHIELD_BREAK,
                                     AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_TRACKING, AURA_REMOVE_BY_TARGET_LIMIT,
                                     AURA_REMOVE_BY_DAMAGE };
    for (AuraRemoveMode mode : modes)
    {
        BareCreature warlock;
        warlock.Be(WARLOCK_ENTRY, WARLOCK_COUNTER);
        BareCreature other;
        other.Be(OTHER_ENTRY, OTHER_COUNTER);
        BareCreature victim;
        victim.Be(CAMEL_ENTRY, 600033);
        Holders holders;

        // The four power auras of the warlock's, one of the same spell of another warlock's, his Curse of Tongues (another
        // curse of his) and a second power aura of the other warlock's.
        for (uint32 spellId : { RAGE_AURA, ENERGY_AURA, RUNIC_POWER_AURA, FOCUS_AURA })
        {
            holders.Engine(spellId, victim, warlock);
        }
        SpellAuraHolder* theirs = holders.Hold(ENERGY_AURA, victim, other);
        SpellAuraHolder* tongues = holders.Hold(CURSE_OF_TONGUES, victim, warlock);
        SpellAuraHolder& weakness = holders.Own(CURSE_OF_WEAKNESS, victim, warlock);

        SpellRowStorage weaknessRow;
        AuraRemoveContext ctx(victim, &warlock, SpellRow(weaknessRow, CURSE_OF_WEAKNESS), AuraHandle(weakness), mode);
        CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(CURSE_OF_WEAKNESS, ctx).IsContinue());
        for (uint32 spellId : { RAGE_AURA, RUNIC_POWER_AURA, FOCUS_AURA })
        {
            CHECK(victim.Auras().GetSpellAuraHolder(spellId, warlock.GetObjectGuid()) == NULL);
        }
        CHECK(victim.Auras().GetSpellAuraHolder(ENERGY_AURA, warlock.GetObjectGuid()) == NULL);
        CHECK(victim.Auras().GetSpellAuraHolder(ENERGY_AURA, other.GetObjectGuid()) == theirs);
        CHECK(victim.Auras().GetSpellAuraHolder(CURSE_OF_TONGUES, warlock.GetObjectGuid()) == tongues);
        CHECK_EQ(victim.Auras().GetSpellAuraHolderMap().size(), std::size_t(2));
    }
    ForgetStored();
}

TEST(WarlockJinx_WeaknessGoingWithItsWarlockNotFoundStillTakesHisPowerAurasOffByHisGuid)
{
    StoreHeld();
    BareCreature warlock;
    warlock.Be(WARLOCK_ENTRY, WARLOCK_COUNTER);
    BareCreature victim;
    victim.Be(CAMEL_ENTRY, 600033);
    Holders holders;
    holders.Engine(RAGE_AURA, victim, warlock);
    holders.Engine(FOCUS_AURA, victim, warlock);
    SpellAuraHolder& weakness = holders.Own(CURSE_OF_WEAKNESS, victim, warlock);

    // The context has no caster (the warlock is not found); the holder still names his guid.
    SpellRowStorage weaknessRow;
    AuraRemoveContext ctx(victim, NULL, SpellRow(weaknessRow, CURSE_OF_WEAKNESS), AuraHandle(weakness),
                          AURA_REMOVE_BY_EXPIRE);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(CURSE_OF_WEAKNESS, ctx).IsContinue());
    CHECK(victim.Auras().GetSpellAuraHolderMap().empty());

    // A unit that holds none of them loses nothing and the row still answers Continue.
    AuraRemoveContext again(victim, &warlock, SpellRow(weaknessRow, CURSE_OF_WEAKNESS), AuraHandle(weakness),
                            AURA_REMOVE_BY_DEFAULT);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(CURSE_OF_WEAKNESS, again).IsContinue());
    CHECK(victim.Auras().GetSpellAuraHolderMap().empty());
    ForgetStored();
}
