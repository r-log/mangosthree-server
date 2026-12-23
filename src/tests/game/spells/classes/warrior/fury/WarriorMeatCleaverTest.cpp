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

/// Tests of warrior/fury/MeatCleaver.cpp: the two on-proc rows (one a rank, in the game's table and the golden too),
/// the count of a cast by MeatCleaverFirstOfPass (each hit of a pass in one server update after the first is not a
/// pass, whatever order the two hands' hits come in; Whirlwind's two hands are two passes), and the row's body on a
/// bare unit: the first hit of
/// a cast goes on, a later hit of it in the same update and an event with no spell fail, an effect other than the
/// first is left alone. Scenario 1941 records the stacks of casts at several targets.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/fury/MeatCleaver.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <utility>

namespace
{
    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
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

    // A holder's storage without its constructor, every byte 0: no aura, a caster guid of 0 and script words of 0.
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
}

TEST(WarriorMeatCleaver_TheFileHoldsOneOnProcRowForEachRankInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterMeatCleaver(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { 12329u, 12950u })
    {
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
        CHECK(registry.Find<CheckProcHook>(rank) == NULL);
    }
    CHECK(registry.Find<OnProcHook>(12329) == registry.Find<OnProcHook>(12950));
    CHECK_EQ(Warrior::MEAT_CLEAVER_RANK_1, uint32(12329));
    CHECK_EQ(Warrior::MEAT_CLEAVER_RANK_2, uint32(12950));

    // the buffs the ranks cast hold no row of this file
    for (uint32 buff : { 85738u, 85739u })
    {
        CHECK(registry.Find<OnProcHook>(buff) == NULL);
    }
    CHECK_EQ(Warrior::MEAT_CLEAVER_BUFF_RANK_1, uint32(85738));
    CHECK_EQ(Warrior::MEAT_CLEAVER_BUFF_RANK_2, uint32(85739));
}

TEST(WarriorMeatCleaver_ACastIsOnePassWhateverTheTargetsAndWhirlwindsTwoHandsAreTwoPasses)
{
    // Whirlwind's main-hand hit (1680), then its off-hand hit (44949, which 1680's third effect casts at the caster)
    // in one server update, three targets each: the first of each spell is a pass, the other two hits are not.
    int32 seen = 0;
    int32 update = 0;
    CHECK(Warrior::MeatCleaverFirstOfPass(seen, update, 1680, 5000));
    CHECK(!Warrior::MeatCleaverFirstOfPass(seen, update, 1680, 5000));
    CHECK(!Warrior::MeatCleaverFirstOfPass(seen, update, 1680, 5000));
    CHECK(Warrior::MeatCleaverFirstOfPass(seen, update, 44949, 5000));
    CHECK(!Warrior::MeatCleaverFirstOfPass(seen, update, 44949, 5000));
    CHECK(!Warrior::MeatCleaverFirstOfPass(seen, update, 44949, 5000));
    // one more event of the main hand after the off hand's hits (the W6 box's order) is no third pass
    CHECK(!Warrior::MeatCleaverFirstOfPass(seen, update, 1680, 5000));

    // Cleave (845) on two targets in one update: one pass; the next update is a pass again
    CHECK(Warrior::MeatCleaverFirstOfPass(seen, update, 845, 6000));
    CHECK(!Warrior::MeatCleaverFirstOfPass(seen, update, 845, 6000));
    CHECK(Warrior::MeatCleaverFirstOfPass(seen, update, 845, 7000));

    // a new update counts Whirlwind's two passes again
    CHECK(Warrior::MeatCleaverFirstOfPass(seen, update, 1680, 8000));
    CHECK(Warrior::MeatCleaverFirstOfPass(seen, update, 44949, 8000));
}

TEST(WarriorMeatCleaver_TheRowLetsTheFirstHitOfACastGoOnAndFailsAnEventWithNoSpell)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterMeatCleaver(registry);
    BareCreature warrior;
    BareCreature victim;
    SpellCooldownMgr cooldowns;
    SpellRowStorage auraRow;
    SpellRowStorage eventRow;

    for (uint32 rank : { 12329u, 12950u })
    {
        HolderStorage storage;
        SpellAuraHolder& holder = storage.Holder();
        SpellEntry const& cleave = SpellRow(eventRow, 845);

        // the first hit of Cleave: it goes on, and the holder's first word keeps Cleave's pass (0x1)
        OnProcContext first(warrior, &victim, SpellRow(auraRow, rank), EFFECT_INDEX_0, AuraHandle(holder), &cleave,
                            PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL,
                            cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> const went = registry.Dispatch<OnProcHook>(rank, first);
        CHECK(went.IsContinue());
        CHECK(!went.IsReturn());
        CHECK_EQ(holder.ScriptWord(EFFECT_INDEX_0), int32(0x1));
    }

    // an event with no spell is no Cleave or Whirlwind hit: it fails, and the words stay 0
    {
        HolderStorage storage;
        SpellAuraHolder& holder = storage.Holder();
        OnProcContext swing(warrior, &victim, SpellRow(auraRow, 12950), EFFECT_INDEX_0, AuraHandle(holder), NULL,
                            PROC_FLAG_SUCCESSFUL_MELEE_HIT, PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> const refused = registry.Dispatch<OnProcHook>(12950, swing);
        CHECK(refused.IsReturn());
        CHECK_EQ(int(refused.GetValue()), int(SPELL_AURA_PROC_FAILED));
        CHECK_EQ(holder.ScriptWord(EFFECT_INDEX_0), int32(0));
    }

    // a later hit of the same spell in the same server update fails (the game's time is set once an update, so it holds
    // still through the test), and a hit of the next update goes on: the update the row stored is put one back
    {
        HolderStorage storage;
        SpellAuraHolder& holder = storage.Holder();
        SpellEntry const& cleave = SpellRow(eventRow, 845);
        OnProcContext one(warrior, &victim, SpellRow(auraRow, 12950), EFFECT_INDEX_0, AuraHandle(holder), &cleave,
                          PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL, cooldowns);
        CHECK(registry.Dispatch<OnProcHook>(12950, one).IsContinue());
        int32 const update = holder.ScriptWord(EFFECT_INDEX_1);

        OnProcContext again(warrior, &victim, SpellRow(auraRow, 12950), EFFECT_INDEX_0, AuraHandle(holder), &cleave,
                            PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL,
                            cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> const later = registry.Dispatch<OnProcHook>(12950, again);
        CHECK(later.IsReturn());
        CHECK_EQ(int(later.GetValue()), int(SPELL_AURA_PROC_FAILED));

        holder.ScriptWord(EFFECT_INDEX_1) = update - 1;
        OnProcContext next(warrior, &victim, SpellRow(auraRow, 12950), EFFECT_INDEX_0, AuraHandle(holder), &cleave,
                           PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL,
                           cooldowns);
        CHECK(registry.Dispatch<OnProcHook>(12950, next).IsContinue());
    }

    // an effect other than the first is left to the engine
    {
        HolderStorage storage;
        SpellAuraHolder& holder = storage.Holder();
        SpellEntry const& cleave = SpellRow(eventRow, 845);
        OnProcContext second(warrior, &victim, SpellRow(auraRow, 12950), EFFECT_INDEX_1, AuraHandle(holder), &cleave,
                             PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL,
                             cooldowns);
        CHECK(registry.Dispatch<OnProcHook>(12950, second).IsContinue());
        CHECK_EQ(holder.ScriptWord(EFFECT_INDEX_0), int32(0));
    }
}
