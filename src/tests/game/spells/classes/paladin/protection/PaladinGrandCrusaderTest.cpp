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

/// Tests of Grand Crusader (75806, 85043) as GrandCrusader.cpp holds it: the one aura-apply row on the buff (85416), in
/// the game's table and the golden too, the row run on a bare unit (a pin only: it continues and adds nothing) and the
/// ids. The end of Avenger's Shield's cooldown itself (the category of the shield, 1158 in the client data, ended at
/// the real apply of a player's holder) needs a live world: scenario 2175 records it.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/protection/GrandCrusader.h"
#include "spells/classes/paladin/protection/GuardianOfAncientKings.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <utility>

using namespace PaladinTests;

TEST(PaladinGrandCrusader_TheFileHoldsOneAuraApplyRowOnTheBuffInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterGrandCrusader(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AuraApplyHook>(Paladin::GRAND_CRUSADER_BUFF) != NULL);
    CHECK(game.Find<AuraApplyHook>(Paladin::GRAND_CRUSADER_BUFF) ==
          registry.Find<AuraApplyHook>(Paladin::GRAND_CRUSADER_BUFF));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), Paladin::GRAND_CRUSADER_BUFF)));

    // the talent's two ranks, the Holy Power spell the buff casts and Avenger's Shield hold no aura-apply row
    for (uint32 spellId : { 75806u, 85043u, 98057u, Paladin::AVENGERS_SHIELD })
    {
        CHECK(game.Find<AuraApplyHook>(spellId) == NULL);
    }

    CHECK_EQ(Paladin::GRAND_CRUSADER_BUFF, uint32(85416));
    CHECK_EQ(Paladin::AVENGERS_SHIELD, uint32(31935));
}

TEST(PaladinGrandCrusader_PinTheRowContinuesAndAddsNothingOnAUnitThatIsNoPlayer)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterGrandCrusader(registry);
    BareCreature target;
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);

    // A pin only: the call before the stacking checks (not real) and the real apply on a unit that is no player both
    // continue (the holder's boosts go on), with nothing cast and nothing added; scenario 2175 proves the reset.
    for (bool real : { false, true })
    {
        AuraApplyContext ctx(target, &target, SpellRow(row, Paladin::GRAND_CRUSADER_BUFF), AuraHandle(holder), real);
        SpellHandlerOutcome<void> outcome = registry.Dispatch<AuraApplyHook>(Paladin::GRAND_CRUSADER_BUFF, ctx);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
        CHECK(target.Auras().GetSpellAuraHolderMap().empty());
    }
}
