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

/// Tests of deathknight/unholy/AntiMagicShell.cpp: its two rows on the shell 48707 (in the game's table and the golden
/// too), what the shell takes of a blow, and that the aura-amount row touches the absorb effect alone. The pool and
/// the runic power need a map and the client's effects: a scenario of the death knight's campaign judges them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/unholy/AntiMagicShell.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AbsorbHook.h"
#include "spells/hooks/AuraAmountHook.h"
#include "entities/creature/Creature.h"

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
}

TEST(DeathKnightAntiMagicShell_TheFileHoldsAnAuraAmountAndAnAbsorbRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterAntiMagicShell(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AbsorbHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AuraAmountHook>(48707) == registry.Find<AuraAmountHook>(48707));
    CHECK(game.Find<AbsorbHook>(48707) == registry.Find<AbsorbHook>(48707));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), uint32(48707))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AbsorbHook::Key), uint32(48707))));
    CHECK_EQ(DeathKnight::ANTI_MAGIC_SHELL_POWER, uint32(49088));
}

TEST(DeathKnightAntiMagicShell_TakesItsPercentOfABlowUpToThePool)
{
    CHECK_EQ(DeathKnight::AntiMagicShellTakes(20000, 50000, 75), int32(15000));
    CHECK_EQ(DeathKnight::AntiMagicShellTakes(80000, 35000, 75), int32(35000));
    CHECK_EQ(DeathKnight::AntiMagicShellTakes(2000, 50000, 100), int32(2000));
    CHECK_EQ(DeathKnight::AntiMagicShellTakes(2000, 50000, 250), int32(2000));
    CHECK_EQ(DeathKnight::AntiMagicShellTakes(1, 50000, 75), int32(0));
    CHECK_EQ(DeathKnight::AntiMagicShellTakes(0, 50000, 75), int32(0));
    CHECK_EQ(DeathKnight::AntiMagicShellTakes(2000, 0, 75), int32(0));
    CHECK_EQ(DeathKnight::AntiMagicShellTakes(2000, 50000, 0), int32(0));
}

TEST(DeathKnightAntiMagicShell_TheAuraAmountRowLeavesTheOtherEffectAlone)
{
    SpellHandlerRegistry registry;
    DeathKnight::RegisterAntiMagicShell(registry);
    BareCreature knight;
    SpellRowStorage storage = {};
    SpellEntry const& spell = *reinterpret_cast<SpellEntry const*>(storage.bytes);
    int32 amount = 50;
    AuraAmountContext ctx(&knight, knight, spell, EFFECT_INDEX_1, amount);
    registry.Dispatch<AuraAmountHook>(48707, ctx);
    CHECK_EQ(amount, int32(50));
}