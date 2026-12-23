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

/// Tests of the mage's Offensive State, the script of spells/classes/mage/arcane/OffensiveState.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/arcane/OffensiveState.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/mage/MageTestHelpers.h"

using namespace MageTests;

TEST(MageScripts_OffensiveStateNeverRollsForArcaneMissiles)
{
    // The decision: Arcane Missiles (5143) and its missiles (7268) are refused by id; Arcane Blast, Fireball, Arcane
    // Missiles! itself and an event with no spell id are not.
    CHECK(Mage::OffensiveStateRefuses(5143));
    CHECK(Mage::OffensiveStateRefuses(7268));
    for (uint32 spellId : { 30451u, 133u, 79683u, 0u })
    {
        CHECK(!Mage::OffensiveStateRefuses(spellId));
    }

    // The chills and freezes the mage's auras and his ring cast for him, whose cast ends are his and harmful, are
    // refused by id: Frost Armor's Chilled, Ice Shards' Chilled at both ranks, Piercing Chill's chill and Ring of
    // Frost's freeze. Frostbolt and Cone of Cold, whose hits chill too, Counterspell, Shattered Barrier's freeze, the
    // Frostfire Orb's second-rank hit and Living Bomb's explosion are not.
    for (uint32 spellId : { 7321u, 12484u, 12485u, 83154u, 82691u })
    {
        CHECK(Mage::OffensiveStateRefuses(spellId));
    }
    for (uint32 spellId : { 116u, 120u, 2139u, 83073u, 84721u, 44461u })
    {
        CHECK(!Mage::OffensiveStateRefuses(spellId));
    }

    // The debuffs the mage's spells put on himself, whose cast ends are his and harmful, are refused by id: the aura
    // each Arcane Blast stacks on him (36032) and Ice Block's Hypothermia (41425). Arcane Blast and Ice Block are not.
    CHECK(Mage::OffensiveStateRefuses(36032));
    CHECK(Mage::OffensiveStateRefuses(41425));
    CHECK(!Mage::OffensiveStateRefuses(45438));

    // The proc script: at an amount of 100 the channel's cast and its missiles, the three chills, the ring's freeze
    // and the two debuffs cannot trigger it, at the end of their cast as at a hit, so no charge or cooldown follows;
    // Arcane Blast at the same amount passes the roll and goes on to the cast of the trigger spell, which the test's
    // effect row does not name, so the proc fails there.
    AddProcEffectRows();
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    BareCreature owner;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    for (uint32 spellId : { 5143u, 7268u, 7321u, 12484u, 12485u, 83154u, 82691u, 36032u, 41425u })
    {
        for (uint32 procEx : { uint32(PROC_EX_CAST_END), uint32(PROC_EX_NORMAL_HIT) })
        {
            SpellRowStorage eventRow;
            SpellHandlerOutcome<SpellAuraProcResult> refused =
                Proc(registry, owner, 79684, EFFECT_INDEX_0, holder, &SpellRow(eventRow, spellId), procEx, 100);
            CHECK(refused.IsReturn());
            CHECK_EQ(int(refused.GetValue()), int(SPELL_AURA_PROC_CANT_TRIGGER));
        }
    }
    SpellRowStorage arcaneBlastRow;
    SpellHandlerOutcome<SpellAuraProcResult> rolled =
        Proc(registry, owner, 79684, EFFECT_INDEX_0, holder, &SpellRow(arcaneBlastRow, 30451), PROC_EX_NORMAL_HIT, 100);
    CHECK(rolled.IsReturn());
    CHECK_EQ(int(rolled.GetValue()), int(SPELL_AURA_PROC_FAILED));

    // The end of a cast reaches the proc with no damage and with the cast's unit target or none, and the script reads
    // neither the event's hit kind nor its victim: the cast end of Arcane Blast, of Counterspell and of Shattered
    // Barrier's freeze with no victim gets as far as the cast of the trigger spell, as Arcane Blast's hit does.
    for (uint32 spellId : { 30451u, 2139u, 83073u })
    {
        SpellRowStorage eventRow;
        SpellHandlerOutcome<SpellAuraProcResult> castEnd =
            Proc(registry, owner, 79684, EFFECT_INDEX_0, holder, &SpellRow(eventRow, spellId), PROC_EX_CAST_END, 100,
                 NULL, 0);
        CHECK(castEnd.IsReturn());
        CHECK_EQ(int(castEnd.GetValue()), int(SPELL_AURA_PROC_FAILED));
    }
}

TEST(MageScripts_AHotStreakOrBrainFreezeMageGetsNoArcaneMissiles)
{
    // Hot Streak and each rank of Brain Freeze stop Arcane Missiles!; Fingers of Frost and no talent do not.
    struct Holding
    {
        uint32 spellId;
        bool suppresses;
    };
    Holding const holdings[] =
    {
        { 44445, true }, { 44546, true }, { 44548, true }, { 44549, true }, { 44543, false }, { 0, false },
    };
    for (Holding const& h : holdings)
    {
        BareCreature mage;
        HolderStorage storage;
        if (h.spellId)
        {
            mage.HoldAura(h.spellId, EmptyHolder(storage));
        }
        CHECK_EQ(Mage::SuppressesArcaneMissiles(mage), h.suppresses);
    }

    // Offensive State's proc for a mage with Brain Freeze's second rank: it cannot trigger, whatever the amount, so no
    // charge or cooldown follows; Arcane Missiles is refused as before. Without a talent the roll at 0 refuses it.
    AddProcEffectRows();
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    BareCreature brainFreeze;
    HolderStorage brainFreezeStorage;
    brainFreeze.HoldAura(44548, EmptyHolder(brainFreezeStorage));
    SpellRowStorage eventRow;
    for (uint32 spellId : { 116u, 44614u, 5143u })
    {
        for (int32 amount : { 0, 40, 100 })
        {
            SpellHandlerOutcome<SpellAuraProcResult> silent =
                Proc(registry, brainFreeze, 79684, EFFECT_INDEX_0, holder, &SpellRow(eventRow, spellId),
                     PROC_EX_NORMAL_HIT, amount);
            CHECK(silent.IsReturn());
            CHECK_EQ(int(silent.GetValue()), int(SPELL_AURA_PROC_CANT_TRIGGER));
        }
    }
    BareCreature plain;
    SpellHandlerOutcome<SpellAuraProcResult> rolled =
        Proc(registry, plain, 79684, EFFECT_INDEX_0, holder, &SpellRow(eventRow, 116), PROC_EX_NORMAL_HIT, 0);
    CHECK(rolled.IsReturn());
    CHECK_EQ(int(rolled.GetValue()), int(SPELL_AURA_PROC_FAILED));
}
