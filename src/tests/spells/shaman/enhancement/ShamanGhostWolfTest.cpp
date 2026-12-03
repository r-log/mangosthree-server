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

/// Tests of spells/classes/shaman/enhancement/GhostWolf.cpp: the two rows it registers, in the game's table too, and what
/// they leave alone: the apply row casts nothing before the form's holder is added or when the unit already holds the
/// speed floor, and the remove row removes nothing from a unit that holds none. The cast and the removal themselves run
/// on a unit in a world: scenario 1652 records the floor with the form, under a snare, and gone with it.

#include "TestHarness.h"
#include "spells/classes/shaman/enhancement/GhostWolf.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const GHOST_WOLF = 2645;
    uint32 const GHOST_WOLF_SPEED_FLOOR = 67116;

    /// A creature that files a holder it is handed under the spell id it is handed.
    class FloorUnit : public BareCreature
    {
        public:
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                m_auras.AddHolder(spellId, &holder);
            }
    };
}

TEST(ShamanGhostWolf_TheFileHoldsItsTwoRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterGhostWolf(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(1));
    CHECK(registry.Find<AuraApplyHook>(GHOST_WOLF) != NULL);
    CHECK(registry.Find<AuraRemoveHook>(GHOST_WOLF) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AuraApplyHook>(GHOST_WOLF) == registry.Find<AuraApplyHook>(GHOST_WOLF));
    CHECK(game.Find<AuraRemoveHook>(GHOST_WOLF) == registry.Find<AuraRemoveHook>(GHOST_WOLF));
    // The speed floor holds no row of its own.
    CHECK(registry.Find<AuraApplyHook>(GHOST_WOLF_SPEED_FLOOR) == NULL);
    CHECK(registry.Find<AuraRemoveHook>(GHOST_WOLF_SPEED_FLOOR) == NULL);
}

TEST(ShamanGhostWolf_TheApplyRowCastsNothingBeforeTheHolderIsAddedOrWhileTheFloorStands)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterGhostWolf(registry);
    FloorUnit shaman;
    shaman.Be(50249, 2);
    SpellRowStorage rowStorage;
    SpellEntry const& form = SpellRow(rowStorage, GHOST_WOLF);
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);

    // The call before the stacking checks (the holder is not added yet): nothing.
    AuraApplyContext before(shaman, &shaman, form, AuraHandle(holder), false);
    CHECK(registry.Dispatch<AuraApplyHook>(GHOST_WOLF, before).IsContinue());
    CHECK_EQ(shaman.GetSpellAuraHolderMap().size(), std::size_t(0));

    // The call after it, with the floor already held (the form's boosts cast it): nothing more is put on him.
    HolderStorage floorStorage;
    shaman.HoldAura(GHOST_WOLF_SPEED_FLOOR, EmptyHolder(floorStorage));
    AuraApplyContext after(shaman, &shaman, form, AuraHandle(holder), true);
    CHECK(registry.Dispatch<AuraApplyHook>(GHOST_WOLF, after).IsContinue());
    CHECK_EQ(shaman.GetSpellAuraHolderMap().size(), std::size_t(1));
}

TEST(ShamanGhostWolf_TheRemoveRowRemovesNothingFromAUnitThatHoldsNoFloor)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterGhostWolf(registry);
    FloorUnit shaman;
    shaman.Be(50249, 2);
    SpellRowStorage rowStorage;
    SpellEntry const& form = SpellRow(rowStorage, GHOST_WOLF);
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);

    AuraRemoveContext ctx(shaman, &shaman, form, AuraHandle(holder), AURA_REMOVE_BY_CANCEL);
    CHECK(registry.Dispatch<AuraRemoveHook>(GHOST_WOLF, ctx).IsContinue());
    CHECK_EQ(shaman.GetSpellAuraHolderMap().size(), std::size_t(0));
}
