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

/// Tests of the warlock's Demonic Rebirth and Soulstone files: demonology/DemonicRebirth.cpp and
/// demonology/Soulstone.cpp: the rows they register, in the game's table and in the golden; the cut each rank gives and
/// when a demon's death gives the buff; which cast ends may take the buff's charge; that a summon's cast start
/// (demonology/SummonDemon.cpp) leaves the buff for its cast end; that a Soulstone cast on a live unit or on none casts
/// nothing; the resurrection's target, which is the cast's own; and the PetDeath rows run on bare Creatures (update
/// fields allocated; no world, map, template or AI) wherever they cast nothing: a pet with no owner and an owner who is
/// no player. A row that would cast needs a world and a player, which no unit test has: scenarios 1353 and 1354 record
/// the dead ally's resurrection and the buff in play.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/classes/warlock/demonology/DemonicRebirth.h"
#include "spells/classes/warlock/demonology/SummonDemon.h"
#include "spells/classes/warlock/demonology/Soulstone.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/auras/SpellAuras.h"
#include "data/ServerSpellStore.h"
#include "Creature.h"
#include "DBCStores.h"
#include "DBCStructure.h"

#include <cstddef>
#include <cstdint>
#include <list>

namespace
{
    uint32 const SUMMONS[] = { 688, 691, 697, 712, 30146 };
    uint32 const REBIRTH_RANK_1 = 88446;
    uint32 const REBIRTH_RANK_2 = 88447;
    uint32 const REBIRTH_BUFF = 88448;
    uint32 const REBIRTH_MARKER = 89140;
    uint32 const SOULSTONE_RESURRECTION = 20707;
    uint32 const SOULSTONE = 6203;
    uint32 const RESURRECTION = 95750;
    uint32 const GLYPH_OF_SOULSTONE = 56231;

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            // The holders HoldAura put in the map and the engine did not remove are the test's own, and leave the
            // map first.
            ~BareCreature()
            {
                m_auras.Holders().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // Puts `holder` in the holder map under `spellId`, as Unit::AddSpellAuraHolder files it.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                m_auras.AddHolder(spellId, &holder);
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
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

    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];
    };

    // A holder of no aura, which a check-proc context names and the buff's row does not read.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    // The buff's check-proc row in the game's table for a cast end of `procSpell` (none for NULL) on `owner`.
    SpellHandlerOutcome<bool> BuffCheckProc(BareCreature& owner, SpellEntry const* procSpell)
    {
        SpellRowStorage auraRow;
        HolderStorage storage;
        CheckProcContext ctx(owner, NULL, SpellRow(auraRow, REBIRTH_BUFF), AuraHandle(EmptyHolder(storage)), procSpell,
                             PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL, PROC_EX_CAST_END, 0);
        return SpellHandlerRegistry::Game().Dispatch<CheckProcHook>(REBIRTH_BUFF, ctx);
    }

    // The auras the tests hold, with only their ids in the spell store.
    uint32 const STORED[] = { REBIRTH_RANK_1, REBIRTH_RANK_2, REBIRTH_BUFF, REBIRTH_MARKER };
    ServerSpell s_rows[4];

    // Puts the four spells into the spell store.
    void StoreRows()
    {
        for (uint32 i = 0; i < 4; ++i)
        {
            s_rows[i].Entry().ID = STORED[i];
            sSpellStore.SetEntry(STORED[i], &s_rows[i].Entry());
        }
    }

    // Takes them out of the spell store again.
    void ForgetRows()
    {
        for (uint32 spellId : STORED)
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }

    // A holder of `spellId`, from the store, cast by `target` on itself, put in its map.
    void Hold(uint32 spellId, BareCreature& target)
    {
        SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(spellId), &target, &target, NULL, NULL);
        target.HoldAura(spellId, *holder);
    }

    // The effect the select-targets row reads, as the client's data holds it: Soulstone Resurrection's resurrect effect
    // at target mode 121.
    void StoreEffects()
    {
        static SpellEffectEntry resurrect;
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;

        resurrect = SpellEffectEntry();
        resurrect.SpellID = RESURRECTION;
        resurrect.EffectIndex = EFFECT_INDEX_0;
        resurrect.Effect = SPELL_EFFECT_RESURRECT;
        resurrect.EffectBasePoints = 30;
        resurrect.ImplicitTarget_0 = TARGET_121;
        AddSpellEffectEntry(&resurrect);
    }

    // The cast-start row of `spellId` for a cast of `caster`.
    void CastBegins(BareCreature& caster, uint32 spellId)
    {
        SpellRowStorage row;
        CastStartContext ctx(caster, SpellRow(row, spellId), NULL, 0);
        CHECK(SpellHandlerRegistry::Game().Dispatch<CastStartHook>(spellId, ctx).IsContinue());
    }

    // The PetDeath row of `spellId` for a pet of `owner` (none for NULL) that died.
    void PetDies(BareCreature& pet, BareCreature* owner, uint32 spellId)
    {
        SpellRowStorage row;
        PetDeathContext ctx(pet, owner, SpellRow(row, spellId));
        CHECK(SpellHandlerRegistry::Game().Dispatch<PetDeathHook>(spellId, ctx).IsContinue());
    }
}

TEST(WarlockSoulstoneRebirth_TheCutIsTheRanksShareAndTheBuffFiresOnlyWithARankAndNoMarker)
{
    // The first rank of the talent (88446) gives 50 percent, the second (88447) 100: the cut is the negative of it; no
    // rank gives none, and neither does a rank the talent does not have.
    CHECK_EQ(Warlock::DemonicRebirthCut(1), int32(-50));
    CHECK_EQ(Warlock::DemonicRebirthCut(2), int32(-100));
    CHECK_EQ(Warlock::DemonicRebirthCut(0), int32(0));
    CHECK_EQ(Warlock::DemonicRebirthCut(3), int32(0));

    // A demon's death gives the buff to a warlock who holds a rank and not the marker.
    CHECK(Warlock::DemonicRebirthFires(1, false));
    CHECK(Warlock::DemonicRebirthFires(2, false));
    CHECK(!Warlock::DemonicRebirthFires(1, true));
    CHECK(!Warlock::DemonicRebirthFires(2, true));
    CHECK(!Warlock::DemonicRebirthFires(0, false));
    CHECK(!Warlock::DemonicRebirthFires(0, true));
    CHECK(!Warlock::DemonicRebirthFires(3, false));
}

TEST(WarlockSoulstoneRebirth_OnlyASummonsCastEndTakesTheBuffsCharge)
{
    // The buff's charge is taken by the cast end of a summon alone: the five summons, and no other spell (Soulstone,
    // the marker, the buff itself, a Shadow Bolt, none).
    for (uint32 spellId : SUMMONS)
    {
        CHECK(Warlock::DemonicRebirthTakes(spellId));
    }
    for (uint32 spellId : { SOULSTONE_RESURRECTION, SOULSTONE, REBIRTH_MARKER, REBIRTH_BUFF, uint32(686), uint32(0) })
    {
        CHECK(!Warlock::DemonicRebirthTakes(spellId));
    }
}

TEST(WarlockSoulstoneRebirth_TheBuffsCheckProcRowLeavesASummonToTheEngineAndRefusesTheRest)
{
    BareCreature warlock;

    // A summon's cast end: the engine's own check decides (Continue). Never Return(true), which would bar the cast end.
    for (uint32 spellId : SUMMONS)
    {
        SpellRowStorage procRow;
        CHECK(BuffCheckProc(warlock, &SpellRow(procRow, spellId)).IsContinue());
    }

    // Soulstone's spell, an item proc (Power Torrent 74241), the marker and an event with no spell: Return(false), the
    // buff dropped from the event.
    for (uint32 spellId : { SOULSTONE_RESURRECTION, uint32(74241), REBIRTH_MARKER })
    {
        SpellRowStorage procRow;
        SpellHandlerOutcome<bool> outcome = BuffCheckProc(warlock, &SpellRow(procRow, spellId));
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());
    }
    SpellHandlerOutcome<bool> none = BuffCheckProc(warlock, NULL);
    CHECK(none.IsReturn());
    CHECK(!none.GetValue());
}

TEST(WarlockSoulstoneRebirth_ASoulstoneResurrectsATargetThatIsDeadAndNoOtherOne)
{
    CHECK(Warlock::SoulstoneResurrects(false));
    CHECK(!Warlock::SoulstoneResurrects(true));
}

TEST(WarlockSoulstoneRebirth_TheFilesHoldTheirRowsInTheGameAndTheGoldenHoldsTheirKeys)
{
    // Demonic Rebirth: the PetDeath rows of the five summons and the check-proc row of the buff (88448); Soulstone:
    // the after-cast row of 20707 and the select-targets row of 95750. No default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterDemonicRebirth(registry), uint32(6));
    CHECK_EQ(Warlock::RegisterSoulstone(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(8));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PetDeathHook::Key), std::size_t(5));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(1));

    // The new hook sits above the others, at 117.
    CHECK_EQ(uint32(PetDeathHook::Key), uint32(117));
    CHECK(PetDeathHook::Key > CastStartHook::Key);

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : SUMMONS)
    {
        CHECK(registry.Find<PetDeathHook>(spellId) != NULL);
        CHECK(game.Find<PetDeathHook>(spellId) == registry.Find<PetDeathHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PetDeathHook::Key), spellId)));
        // The five share one body.
        CHECK(registry.Find<PetDeathHook>(spellId) == registry.Find<PetDeathHook>(SUMMONS[0]));
    }
    CHECK(registry.Find<AfterCastHook>(SOULSTONE_RESURRECTION) != NULL);
    CHECK(game.Find<AfterCastHook>(SOULSTONE_RESURRECTION) == registry.Find<AfterCastHook>(SOULSTONE_RESURRECTION));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), SOULSTONE_RESURRECTION)));
    CHECK(registry.Find<CheckProcHook>(REBIRTH_BUFF) != NULL);
    CHECK(game.Find<CheckProcHook>(REBIRTH_BUFF) == registry.Find<CheckProcHook>(REBIRTH_BUFF));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), REBIRTH_BUFF)));
    CHECK(registry.Find<SelectTargetsHook>(RESURRECTION) != NULL);
    CHECK(game.Find<SelectTargetsHook>(RESURRECTION) == registry.Find<SelectTargetsHook>(RESURRECTION));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), RESURRECTION)));

    // The summons keep their five cast-start rows (SummonDemon.cpp, Soulburn's): the PetDeath rows are the keys of
    // their own hook.
    SpellHandlerRegistry summons;
    CHECK_EQ(Warlock::RegisterSummonDemon(summons), uint32(5));
    CHECK_EQ(summons.CountAt(CastStartHook::Key), std::size_t(5));
    for (uint32 spellId : SUMMONS)
    {
        CHECK(summons.Find<CastStartHook>(spellId) != NULL);
        CHECK(game.Find<CastStartHook>(spellId) == summons.Find<CastStartHook>(spellId));
    }

    // No other hook of these spells holds a row of these files, and the auras the talent casts, the glyph and the
    // stone's trigger hold none but the buff's check-proc row: the marker and the talent's ranks are only cast and
    // read, the buff only cast, read and filtered, and the stone's aura path (6203) is the engine's.
    CHECK(registry.Find<PetDeathHook>(SOULSTONE_RESURRECTION) == NULL);
    CHECK(registry.Find<AfterCastHook>(RESURRECTION) == NULL);
    CHECK(registry.Find<SelectTargetsHook>(SOULSTONE_RESURRECTION) == NULL);
    for (uint32 spellId : { REBIRTH_RANK_1, REBIRTH_RANK_2, REBIRTH_BUFF, REBIRTH_MARKER, SOULSTONE, GLYPH_OF_SOULSTONE })
    {
        CHECK(registry.Find<PetDeathHook>(spellId) == NULL);
        CHECK(registry.Find<AfterCastHook>(spellId) == NULL);
        CHECK(registry.Find<SelectTargetsHook>(spellId) == NULL);
        CHECK(registry.Find<CastStartHook>(spellId) == NULL);
        if (spellId != REBIRTH_BUFF)
        {
            CHECK(registry.Find<CheckProcHook>(spellId) == NULL);
        }
    }
}

TEST(WarlockSoulstoneRebirth_ASummonsCastStartLeavesTheBuffForItsCastEnd)
{
    StoreRows();
    {
        // The summons' cast-start rows use Soulburn up and nothing else: the buff's one charge falls at the summon's
        // cast end (the engine's charge of a modifier aura), so a summon begun and interrupted leaves it.
        BareCreature warlock;
        Hold(REBIRTH_MARKER, warlock);
        Hold(REBIRTH_BUFF, warlock);
        for (uint32 spellId : SUMMONS)
        {
            CastBegins(warlock, spellId);
            CHECK(warlock.HasAura(REBIRTH_BUFF));
            CHECK(warlock.HasAura(REBIRTH_MARKER));
        }
        warlock.RemoveAurasDueToSpell(REBIRTH_BUFF);
        warlock.RemoveAurasDueToSpell(REBIRTH_MARKER);
    }
    ForgetRows();
}

TEST(WarlockSoulstoneRebirth_ADeathCastsNothingForAPetWithNoOwnerOrAnOwnerWhoIsNoPlayer)
{
    StoreRows();
    {
        BareCreature pet;
        BareCreature owner;

        // A pet with no owner found: the row runs and casts nothing, whatever its summon.
        for (uint32 spellId : SUMMONS)
        {
            PetDies(pet, NULL, spellId);
        }
        CHECK(owner.GetSpellAuraHolderMap().empty());

        // An owner who holds both ranks and no marker but is a creature, not a player: nothing is cast at him.
        Hold(REBIRTH_RANK_1, owner);
        Hold(REBIRTH_RANK_2, owner);
        for (uint32 spellId : SUMMONS)
        {
            PetDies(pet, &owner, spellId);
        }
        CHECK(!owner.HasAura(REBIRTH_BUFF));
        CHECK(!owner.HasAura(REBIRTH_MARKER));
        CHECK(owner.HasAura(REBIRTH_RANK_1));
        CHECK(owner.HasAura(REBIRTH_RANK_2));
        owner.RemoveAurasDueToSpell(REBIRTH_RANK_1);
        owner.RemoveAurasDueToSpell(REBIRTH_RANK_2);
    }
    ForgetRows();
}

TEST(WarlockSoulstoneRebirth_ASoulstoneCastOnALiveUnitOrOnNoneCastsNothing)
{
    BareCreature warlock;
    BareCreature live;
    SpellRowStorage row;

    // A live target: the stone the cast put on him is the engine's, and the row casts nothing at him.
    AfterCastContext aimedAtLive(warlock, SpellRow(row, SOULSTONE_RESURRECTION), 0, &live, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterCastHook>(SOULSTONE_RESURRECTION, aimedAtLive).IsContinue());
    CHECK(live.GetSpellAuraHolderMap().empty());

    // A cast whose target the engine can no longer find: nothing is cast.
    AfterCastContext aimedAtNone(warlock, SpellRow(row, SOULSTONE_RESURRECTION), 0, NULL, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterCastHook>(SOULSTONE_RESURRECTION, aimedAtNone).IsContinue());
    CHECK(warlock.GetSpellAuraHolderMap().empty());
}

TEST(WarlockSoulstoneRebirth_TheResurrectionsTargetListIsTheCastsOwnTarget)
{
    StoreEffects();
    BareCreature warlock;
    BareCreature friendUnit;
    BareCreature stranger;
    SpellRowStorage row;
    SpellEntry const& spell = SpellRow(row, RESURRECTION);

    // The resurrect effect's list, which the engine's mode 121 filled with nobody (or with whatever a unit left in it),
    // is the cast's unit target alone, and the list is final: Return().
    std::list<Unit*> targets;
    targets.push_back(&stranger);
    uint32 maxTargets = 0;
    SelectTargetsContext aimed(warlock, spell, EFFECT_INDEX_0, TARGET_121, targets, maxTargets, &friendUnit);
    CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(RESURRECTION, aimed).IsReturn());
    CHECK_EQ(targets.size(), std::size_t(1));
    CHECK(targets.front() == &friendUnit);

    // A cast with no unit target has none to resurrect: the list is empty, and still final.
    targets.clear();
    SelectTargetsContext unaimed(warlock, spell, EFFECT_INDEX_0, TARGET_121, targets, maxTargets, NULL);
    CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(RESURRECTION, unaimed).IsReturn());
    CHECK(targets.empty());

    // An effect the spell does not have keeps its list, and the row lets the engine go on.
    targets.push_back(&stranger);
    SelectTargetsContext absent(warlock, spell, EFFECT_INDEX_1, TARGET_121, targets, maxTargets, &friendUnit);
    CHECK(SpellHandlerRegistry::Game().Dispatch<SelectTargetsHook>(RESURRECTION, absent).IsContinue());
    CHECK_EQ(targets.size(), std::size_t(1));
    CHECK(targets.front() == &stranger);
}
