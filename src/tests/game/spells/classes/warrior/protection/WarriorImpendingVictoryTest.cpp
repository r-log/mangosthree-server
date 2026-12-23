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

/// Tests of warrior/protection/ImpendingVictory.cpp and of the heal row it adds to warrior/fury/VictoryRush.cpp: the
/// check-proc rows on the two ranks (80128, 80129), in the game's table and the golden too, sharing one body; the
/// health at which Devastate opens Victory Rush (20 percent of the target's maximum, at the edge and a point either
/// side); the rows run on a bare unit, which let Devastate at 20 percent or less through with Continue and refuse
/// Devastate above it, every other spell and an event with no spell or no victim; the heal's percent (Impending
/// Victory's 5 while its Victorious is held and the one a kill gives is not, else the spell's own 20); and Victory
/// Rush's third effect run on a bare unit with those auras held. Scenario 1972 judges the proc and the heal through
/// the real casts.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/protection/ImpendingVictory.h"
#include "spells/classes/warrior/protection/Devastate.h"
#include "spells/classes/warrior/fury/VictoryRush.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "data/stores/ServerSpellStore.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <utility>

namespace
{
    // A creature with its update fields allocated and no world, map, template or AI. The holders HoldAura put in the
    // holder map are the test's own storage and leave the map first.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // Puts `holder` in the holder map under `spellId`.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    // A holder's storage without its constructor, every byte 0: it has no aura and only stands for the aura held.
    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];

        HolderStorage()
        {
            for (unsigned char& byte : bytes)
            {
                byte = 0;
            }
        }

        SpellAuraHolder& Holder()
        {
            return *reinterpret_cast<SpellAuraHolder*>(bytes);
        }
    };

    // A Spell.dbc row with only its id, which the context names; it is not in the spell store.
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

    uint32 const RANKS[] = { Warrior::IMPENDING_VICTORY_RANK_1, Warrior::IMPENDING_VICTORY_RANK_2 };
    uint32 const MAXIMUM_HEALTH = 150000;

    // What the check-proc row of `rank` answers for an event of `spellId` (0 for none) on a victim at `health` of
    // 150000, with `procEx`: 1 for Continue, 0 for Return(false), -1 for anything else.
    int CheckAnswer(SpellHandlerRegistry& registry, uint32 rank, uint32 spellId, uint32 health, uint32 procEx, bool victim)
    {
        BareCreature owner;
        BareCreature target;
        target.SetInt32Value(UNIT_FIELD_MAXHEALTH, int32(MAXIMUM_HEALTH));
        target.SetInt32Value(UNIT_FIELD_HEALTH, int32(health));
        SpellRowStorage talentRow;
        SpellRowStorage eventRow;
        HolderStorage storage;
        SpellEntry const& event = SpellRow(eventRow, spellId);
        CheckProcContext ctx(owner, victim ? &target : NULL, SpellRow(talentRow, rank), AuraHandle(storage.Holder()),
                             spellId ? &event : NULL, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, procEx, 3000);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(rank, ctx);
        if (outcome.IsContinue() && !outcome.IsReturn())
        {
            return 1;
        }
        return outcome.IsReturn() && !outcome.GetValue() ? 0 : -1;
    }
}

TEST(WarriorImpendingVictory_TheFileHoldsOneCheckProcRowOnEachRankInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterImpendingVictory(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : RANKS)
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(game.Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
    }
    // the two ranks share one body, and the Victorious the talent casts holds no row
    CHECK(registry.Find<CheckProcHook>(RANKS[0]) == registry.Find<CheckProcHook>(RANKS[1]));
    CHECK(registry.Find<CheckProcHook>(Warrior::IMPENDING_VICTORIOUS) == NULL);
    CHECK_EQ(Warrior::IMPENDING_VICTORY_RANK_1, uint32(80128));
    CHECK_EQ(Warrior::IMPENDING_VICTORY_RANK_2, uint32(80129));
    CHECK_EQ(Warrior::IMPENDING_VICTORIOUS, uint32(82368));
    CHECK_EQ(Warrior::VICTORIOUS, uint32(32216));
}

TEST(WarriorImpendingVictory_DevastateOpensVictoryRushAtTwentyPercentOrLess)
{
    // 20 percent of 150000 is 30000: the edge is in, a point over it is out
    CHECK(Warrior::ImpendingVictoryOpens(30000, MAXIMUM_HEALTH));
    CHECK(!Warrior::ImpendingVictoryOpens(30001, MAXIMUM_HEALTH));
    CHECK(Warrior::ImpendingVictoryOpens(28500, MAXIMUM_HEALTH));                   // 19 percent
    CHECK(!Warrior::ImpendingVictoryOpens(31500, MAXIMUM_HEALTH));                  // 21 percent
    CHECK(!Warrior::ImpendingVictoryOpens(MAXIMUM_HEALTH, MAXIMUM_HEALTH));
    CHECK(Warrior::ImpendingVictoryOpens(1, MAXIMUM_HEALTH));
    // a victim with no health left counts, and a maximum of 0 never does
    CHECK(Warrior::ImpendingVictoryOpens(0, MAXIMUM_HEALTH));
    CHECK(!Warrior::ImpendingVictoryOpens(0, 0));
    // the products are taken in 64 bits
    CHECK(!Warrior::ImpendingVictoryOpens(4000000000u, 4294967295u));
    CHECK(Warrior::ImpendingVictoryOpens(800000000u, 4000000000u));
    CHECK_EQ(Warrior::IMPENDING_VICTORY_HEALTH_PERCENT, uint32(20));
}

TEST(WarriorImpendingVictory_TheRowsLetOnlyDevastateAtTwentyPercentOrLessThrough)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterImpendingVictory(registry);
    for (uint32 rank : RANKS)
    {
        // Devastate: through at 19 and 20 percent, whether the event is the hit's or the cast end's, refused above
        CHECK_EQ(CheckAnswer(registry, rank, Warrior::DEVASTATE, 28500, PROC_EX_NORMAL_HIT, true), 1);
        CHECK_EQ(CheckAnswer(registry, rank, Warrior::DEVASTATE, 30000, PROC_EX_NORMAL_HIT, true), 1);
        CHECK_EQ(CheckAnswer(registry, rank, Warrior::DEVASTATE, 30000, PROC_EX_CRITICAL_HIT, true), 1);
        CHECK_EQ(CheckAnswer(registry, rank, Warrior::DEVASTATE, 28500, PROC_EX_CAST_END, true), 1);
        CHECK_EQ(CheckAnswer(registry, rank, Warrior::DEVASTATE, 31500, PROC_EX_NORMAL_HIT, true), 0);
        CHECK_EQ(CheckAnswer(registry, rank, Warrior::DEVASTATE, MAXIMUM_HEALTH, PROC_EX_NORMAL_HIT, true), 0);
        CHECK_EQ(CheckAnswer(registry, rank, Warrior::DEVASTATE, 31500, PROC_EX_CAST_END, true), 0);

        // every other melee ability is refused at any health: Heroic Strike (78), Shield Slam (23922), Revenge (6572)
        for (uint32 spellId : { 78u, 23922u, 6572u })
        {
            CHECK_EQ(CheckAnswer(registry, rank, spellId, 28500, PROC_EX_NORMAL_HIT, true), 0);
            CHECK_EQ(CheckAnswer(registry, rank, spellId, MAXIMUM_HEALTH, PROC_EX_NORMAL_HIT, true), 0);
        }

        // an event with no spell (a white swing) and an event with no victim are refused
        CHECK_EQ(CheckAnswer(registry, rank, 0, 28500, PROC_EX_NORMAL_HIT, true), 0);
        CHECK_EQ(CheckAnswer(registry, rank, Warrior::DEVASTATE, 28500, PROC_EX_NORMAL_HIT, false), 0);
    }
}

TEST(WarriorImpendingVictory_VictoryRushHealsTheTalentsPercentWhileOnlyItsVictoriousIsHeld)
{
    // 5 with Impending Victory's Victorious alone (the spell's own is 20); the 30 of Glyph of Victory Rush, which the
    // engine has applied before the row, scales to 7 (7.5 cut off); the spell's own value with the kill's Victorious
    // (whichever is also held) or with neither, and with the talent's percent or the spell's own missing
    CHECK_EQ(Warrior::VictoryRushHealPercent(20, 20, true, false, 5), int32(5));
    CHECK_EQ(Warrior::VictoryRushHealPercent(30, 20, true, false, 5), int32(7));
    CHECK_EQ(Warrior::VictoryRushHealPercent(20, 20, true, true, 5), int32(20));
    CHECK_EQ(Warrior::VictoryRushHealPercent(30, 20, true, true, 5), int32(30));
    CHECK_EQ(Warrior::VictoryRushHealPercent(20, 20, false, true, 5), int32(20));
    CHECK_EQ(Warrior::VictoryRushHealPercent(20, 20, false, false, 5), int32(20));
    CHECK_EQ(Warrior::VictoryRushHealPercent(30, 20, false, true, 5), int32(30));
    CHECK_EQ(Warrior::VictoryRushHealPercent(20, 20, true, false, 0), int32(20));
    CHECK_EQ(Warrior::VictoryRushHealPercent(20, 20, true, false, -5), int32(20));
    CHECK_EQ(Warrior::VictoryRushHealPercent(20, 0, true, false, 5), int32(20));
}

TEST(WarriorImpendingVictory_TheThirdEffectOfVictoryRushTakesTheRanksPercentFromTheClientsData)
{
    // the first rank of the talent as the client's data holds it (80128: the first effect's points 5), stored for
    // this test only
    static ServerSpell rank;
    static SpellEffectEntry effect;
    rank.Entry().ID = Warrior::IMPENDING_VICTORY_RANK_1;
    effect = SpellEffectEntry();
    effect.SpellID = Warrior::IMPENDING_VICTORY_RANK_1;
    effect.EffectIndex = EFFECT_INDEX_0;
    effect.Effect = SPELL_EFFECT_APPLY_AURA;
    effect.EffectAura = SPELL_AURA_PROC_TRIGGER_SPELL;
    effect.EffectBasePoints = 5;
    AddSpellEffectEntry(&effect);
    sSpellStore.SetEntry(Warrior::IMPENDING_VICTORY_RANK_1, &rank.Entry());

    // Victory Rush's third effect as the client's data holds it (HEAL_PCT, 20), which the row scales from
    static SpellEffectEntry heal;
    heal = SpellEffectEntry();
    heal.SpellID = Warrior::VICTORY_RUSH;
    heal.EffectIndex = EFFECT_INDEX_2;
    heal.Effect = SPELL_EFFECT_HEAL_PCT;
    heal.EffectBasePoints = 20;
    AddSpellEffectEntry(&heal);

    SpellHandlerRegistry registry;
    Warrior::RegisterVictoryRush(registry);
    SpellRowStorage row;
    BareCreature target;

    // the third effect's 20 of the spell, as the effect-value hook reads it for each case
    struct Case
    {
        bool rank;                                  // the first rank held
        bool impending;                             // Impending Victory's Victorious held
        bool kill;                                  // the kill's Victorious held
        int32 value;                                // the value the engine hands the row
        int32 want;
    };
    Case const cases[] =
    {
        { true,  true,  false, 20, 5 },
        { true,  true,  false, 30, 7 },             // with Glyph of Victory Rush: the engine's 30 scales to 7
        { true,  true,  true,  20, 20 },
        { true,  true,  true,  30, 30 },
        { true,  false, true,  20, 20 },
        { true,  false, false, 20, 20 },
        { false, true,  false, 20, 20 },            // the Victorious without the talent: the spell's own
    };
    for (Case const& one : cases)
    {
        BareCreature caster;
        HolderStorage rankStorage;
        HolderStorage impendingStorage;
        HolderStorage killStorage;
        if (one.rank)
        {
            caster.HoldAura(Warrior::IMPENDING_VICTORY_RANK_1, rankStorage.Holder());
        }
        if (one.impending)
        {
            caster.HoldAura(Warrior::IMPENDING_VICTORIOUS, impendingStorage.Holder());
        }
        if (one.kill)
        {
            caster.HoldAura(Warrior::VICTORIOUS, killStorage.Holder());
        }
        int32 value = one.value;
        EffectValueContext context(caster, &target, SpellRow(row, Warrior::VICTORY_RUSH), EFFECT_INDEX_2, value);
        CHECK(registry.Dispatch<EffectValueHook>(Warrior::VICTORY_RUSH, context).IsContinue());
        CHECK_EQ(value, one.want);
    }

    // the damage effect's value (the first) and the second effect stay the spell's own whatever he holds
    {
        BareCreature caster;
        HolderStorage rankStorage;
        HolderStorage impendingStorage;
        caster.HoldAura(Warrior::IMPENDING_VICTORY_RANK_1, rankStorage.Holder());
        caster.HoldAura(Warrior::IMPENDING_VICTORIOUS, impendingStorage.Holder());
        int32 value = 20;
        EffectValueContext second(caster, &target, SpellRow(row, Warrior::VICTORY_RUSH), EFFECT_INDEX_1, value);
        registry.Dispatch<EffectValueHook>(Warrior::VICTORY_RUSH, second);
        CHECK_EQ(value, int32(20));
    }

    sSpellStore.SetEntry(Warrior::IMPENDING_VICTORY_RANK_1, NULL);
}
