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

/// Tests of the warlock's proc talents of the Destruction tree: destruction/Aftermath.cpp, destruction/ImprovedSoulFire.cpp
/// and destruction/SoulLeech.cpp: the rows they register, in the game's table too (one on-proc row for each rank of each
/// talent); which spell's hit is an Aftermath event (Conflagrate's, a tick of Rain of Fire's; no other), the stun's percent
/// and the roll's boundaries; the heal's base points for Soul Leech; and the rows run on bare Creatures (update fields
/// allocated; no world, map, template or AI) wherever they cast nothing: an effect but the first, an event with no spell or
/// no unit it hit, a spell that is no Aftermath event, and an aura with no value. A row that would cast needs a world and a
/// player, which no unit test has: scenarios 1361 to 1363 record the debuff, the daze, the stun, the buff, the heal and
/// Replenishment in play.

#include "TestHarness.h"
#include "spells/classes/warlock/destruction/Aftermath.h"
#include "spells/classes/warlock/destruction/ImprovedSoulFire.h"
#include "spells/classes/warlock/destruction/SoulLeech.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/auras/SpellAuras.h"
#include "spells/SpellCooldownMgr.h"
#include "Creature.h"
#include "DBCStructure.h"
#include "ObjectGuid.h"

#include <cstddef>

namespace
{
    uint32 const AFTERMATH_RANK_1 = 85113;
    uint32 const AFTERMATH_RANK_2 = 85114;
    uint32 const IMPROVED_SOUL_FIRE_RANK_1 = 18119;
    uint32 const IMPROVED_SOUL_FIRE_RANK_2 = 18120;
    uint32 const SOUL_LEECH_RANK_1 = 30293;
    uint32 const SOUL_LEECH_RANK_2 = 30295;

    uint32 const CONFLAGRATE = 17962;
    uint32 const RAIN_OF_FIRE = 5740;
    uint32 const RAIN_OF_FIRE_TICK = 42223;
    uint32 const SHADOW_BOLT = 686;
    uint32 const IMMOLATE = 348;
    uint32 const HELLFIRE_TICK = 5857;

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

    // The on-proc row of `spellId` for an event of `procSpellId` (0 for no spell) at effect `index` of the aura held by
    // `owner`, whose amount is `amount`, with `victim` the other unit of the event (NULL for none).
    SpellAuraProcResult OnProc(uint32 spellId, BareCreature& owner, BareCreature* victim, SpellEffectIndex index,
                               uint32 procSpellId, int32 amount)
    {
        SpellRowStorage auraRow;
        SpellRowStorage procRow;
        HolderStorage storage;
        SpellAuraHolder& holder = EmptyHolder(storage);
        SpellCooldownMgr cooldowns;
        SpellEntry const* procSpell = procSpellId ? &SpellRow(procRow, procSpellId) : NULL;
        OnProcContext ctx(owner, victim, SpellRow(auraRow, spellId), index, AuraHandle(holder), procSpell,
                          PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_EX_NORMAL_HIT, 1000, amount, ObjectGuid(), 0,
                          NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = SpellHandlerRegistry::Game().Dispatch<OnProcHook>(spellId, ctx);
        CHECK(outcome.IsReturn());
        return outcome.GetValue();
    }
}

TEST(WarlockDestructionProcs_TheThreeFilesHoldTheirSixRowsInTheGame)
{
    // Aftermath, Improved Soul Fire and Soul Leech: an on-proc row for each rank, two a file. No default.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterAftermath(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterImprovedSoulFire(registry), uint32(2));
    CHECK_EQ(Warlock::RegisterSoulLeech(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(6));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(6));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { AFTERMATH_RANK_1, AFTERMATH_RANK_2, IMPROVED_SOUL_FIRE_RANK_1, IMPROVED_SOUL_FIRE_RANK_2,
                            SOUL_LEECH_RANK_1, SOUL_LEECH_RANK_2 })
    {
        CHECK(registry.Find<OnProcHook>(spellId) != NULL);
        CHECK(game.Find<OnProcHook>(spellId) == registry.Find<OnProcHook>(spellId));
    }

    // A talent's two ranks share their body; the three talents have a body each.
    CHECK(registry.Find<OnProcHook>(AFTERMATH_RANK_1) == registry.Find<OnProcHook>(AFTERMATH_RANK_2));
    CHECK(registry.Find<OnProcHook>(IMPROVED_SOUL_FIRE_RANK_1) == registry.Find<OnProcHook>(IMPROVED_SOUL_FIRE_RANK_2));
    CHECK(registry.Find<OnProcHook>(SOUL_LEECH_RANK_1) == registry.Find<OnProcHook>(SOUL_LEECH_RANK_2));

    // What the rows cast, the other spell of the pairs the data holds and the spells a row's mask names hold none: the
    // daze (18118), the stun (85387), the buff (85383), the test realm's twin (85385), the heal (30294) and the grant
    // (57669), the third rank of Soul Leech that the data lacks (30296), Rain of Fire's channel and Shadow and Flame.
    for (uint32 spellId : { uint32(18118), uint32(85387), uint32(85383), uint32(85385), uint32(30294), uint32(57669),
                            uint32(30296), RAIN_OF_FIRE, uint32(17793), uint32(17801) })
    {
        CHECK(registry.Find<OnProcHook>(spellId) == NULL);
    }
}

TEST(WarlockDestructionProcs_AnAftermathEventIsAHitOfConflagrateOrATickOfRainOfFire)
{
    CHECK(Warlock::AftermathEvent(CONFLAGRATE) == Warlock::AFTERMATH_DAZE);
    CHECK(Warlock::AftermathEvent(RAIN_OF_FIRE_TICK) == Warlock::AFTERMATH_STUN);

    // The channel of Rain of Fire (its mask is the tick's), Hellfire's tick, Immolate, Shadow Bolt, no spell and Aftermath's
    // own two ranks are no event.
    for (uint32 spellId : { RAIN_OF_FIRE, HELLFIRE_TICK, IMMOLATE, SHADOW_BOLT, uint32(0), AFTERMATH_RANK_1,
                            AFTERMATH_RANK_2, uint32(18118), uint32(85387) })
    {
        CHECK(Warlock::AftermathEvent(spellId) == Warlock::AFTERMATH_NONE);
    }
}

TEST(WarlockDestructionProcs_TheStunIsRolledAtTheSecondEffectsValueAndNeverAboveACertainty)
{
    // 85113's second effect holds 6, 85114's 12.
    CHECK_EQ(Warlock::AftermathStunChance(6), int32(6));
    CHECK_EQ(Warlock::AftermathStunChance(12), int32(12));

    // A value of 0 or less is no chance; one above a hundred is a certainty.
    CHECK_EQ(Warlock::AftermathStunChance(0), int32(0));
    CHECK_EQ(Warlock::AftermathStunChance(-5), int32(0));
    CHECK_EQ(Warlock::AftermathStunChance(100), int32(100));
    CHECK_EQ(Warlock::AftermathStunChance(250), int32(100));
}

TEST(WarlockDestructionProcs_ARollIsAWonDrawBelowTheChance)
{
    // The daze at 50 percent (rank 1): a draw of 0 to 49 wins, 50 to 99 does not.
    CHECK(Warlock::AftermathRolls(50, 0));
    CHECK(Warlock::AftermathRolls(50, 49));
    CHECK(!Warlock::AftermathRolls(50, 50));
    CHECK(!Warlock::AftermathRolls(50, 99));

    // At 100 percent (rank 2) every draw wins, whatever the draw.
    CHECK(Warlock::AftermathRolls(100, 0));
    CHECK(Warlock::AftermathRolls(100, 99));
    CHECK(Warlock::AftermathRolls(120, 99));

    // The stun at 6 and 12 percent.
    CHECK(Warlock::AftermathRolls(6, 5));
    CHECK(!Warlock::AftermathRolls(6, 6));
    CHECK(Warlock::AftermathRolls(12, 11));
    CHECK(!Warlock::AftermathRolls(12, 12));

    // A chance of 0 or less never wins.
    CHECK(!Warlock::AftermathRolls(0, 0));
    CHECK(!Warlock::AftermathRolls(-1, 0));
}

TEST(WarlockDestructionProcs_SoulLeechsHealRestoresThePercentOfBothTheHealthAndTheMana)
{
    // Rank 1 (2 percent) and rank 2 (4): the value for the heal's first effect (health) and its second (mana); the third
    // effect it has not keeps no value.
    Warlock::SoulLeechBasePoints const first = Warlock::SoulLeechPoints(2);
    CHECK_EQ(first.points[EFFECT_INDEX_0], int32(2));
    CHECK_EQ(first.points[EFFECT_INDEX_1], int32(2));
    CHECK_EQ(first.points[EFFECT_INDEX_2], int32(0));

    Warlock::SoulLeechBasePoints const second = Warlock::SoulLeechPoints(4);
    CHECK_EQ(second.points[EFFECT_INDEX_0], int32(4));
    CHECK_EQ(second.points[EFFECT_INDEX_1], int32(4));
    CHECK_EQ(second.points[EFFECT_INDEX_2], int32(0));
}

TEST(WarlockDestructionProcs_AnEffectButTheFirstReachesNoRow)
{
    // A proc-trigger aura or a dummy aura reaches a row once for each of its effects: only the first answers. Aftermath's
    // second effect (the stun's value) has no aura, so the engine never reaches it; Improved Soul Fire's two and
    // Soul Leech's other effects are the same.
    BareCreature owner;
    for (SpellEffectIndex index : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        for (uint32 spellId : { AFTERMATH_RANK_1, AFTERMATH_RANK_2 })
        {
            CHECK(OnProc(spellId, owner, &owner, index, CONFLAGRATE, 6) == SPELL_AURA_PROC_CANT_TRIGGER);
            CHECK(OnProc(spellId, owner, &owner, index, RAIN_OF_FIRE_TICK, 6) == SPELL_AURA_PROC_CANT_TRIGGER);
        }
        for (uint32 spellId : { IMPROVED_SOUL_FIRE_RANK_1, IMPROVED_SOUL_FIRE_RANK_2 })
        {
            CHECK(OnProc(spellId, owner, &owner, index, 6353, 8) == SPELL_AURA_PROC_CANT_TRIGGER);
        }
        for (uint32 spellId : { SOUL_LEECH_RANK_1, SOUL_LEECH_RANK_2 })
        {
            CHECK(OnProc(spellId, owner, &owner, index, 17877, 4) == SPELL_AURA_PROC_CANT_TRIGGER);
        }
    }
}

TEST(WarlockDestructionProcs_AftermathCastsNothingForAnEventThatIsNoneOfItsOwn)
{
    BareCreature owner;
    BareCreature victim;

    // A spell that is no event (Shadow Bolt, Immolate, the channel, Hellfire's tick) and an event with no spell (a swing):
    // refused at the first effect, whatever the unit the hit struck.
    for (uint32 spellId : { AFTERMATH_RANK_1, AFTERMATH_RANK_2 })
    {
        for (uint32 procSpellId : { SHADOW_BOLT, IMMOLATE, RAIN_OF_FIRE, HELLFIRE_TICK, uint32(0) })
        {
            CHECK(OnProc(spellId, owner, &victim, EFFECT_INDEX_0, procSpellId, 6) == SPELL_AURA_PROC_CANT_TRIGGER);
        }

        // Conflagrate's hit and Rain of Fire's tick with no unit they hit: nothing to daze or stun.
        CHECK(OnProc(spellId, owner, NULL, EFFECT_INDEX_0, CONFLAGRATE, 6) == SPELL_AURA_PROC_CANT_TRIGGER);
        CHECK(OnProc(spellId, owner, NULL, EFFECT_INDEX_0, RAIN_OF_FIRE_TICK, 6) == SPELL_AURA_PROC_CANT_TRIGGER);
    }
}

TEST(WarlockDestructionProcs_ImprovedSoulFireAndSoulLeechFailForAnAuraThatHoldsNoValue)
{
    // An aura whose value is 0 or less casts nothing and fails; the row answers before it asks the world for anything.
    BareCreature owner;
    for (uint32 spellId : { IMPROVED_SOUL_FIRE_RANK_1, IMPROVED_SOUL_FIRE_RANK_2, SOUL_LEECH_RANK_1, SOUL_LEECH_RANK_2 })
    {
        CHECK(OnProc(spellId, owner, &owner, EFFECT_INDEX_0, 6353, 0) == SPELL_AURA_PROC_FAILED);
        CHECK(OnProc(spellId, owner, &owner, EFFECT_INDEX_0, 6353, -4) == SPELL_AURA_PROC_FAILED);
    }
}
