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

/// Tests of the mage's Frostbolt, the script of spells/classes/mage/frost/Frostbolt.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/frost/Frostbolt.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/CastStartHook.h"
#include "spells/hooks/LaunchHook.h"

#include <cstddef>

using namespace MageTests;

namespace
{
    uint32 const FROSTBOLT_AND_CONE_OF_COLD_IDS[] = { 116, 120 };
}

TEST(MageScripts_FrostboltChillsNothingWithoutACritOrTheTalentsAura)
{
    // Frostbolt and Cone of Cold hold one body each at the after-hit hook, on this table and the game's.
    AddPiercingChillRanks();
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    CheckRowsInTheGame<AfterHitHook>(registry, FROSTBOLT_AND_CONE_OF_COLD_IDS);
    CHECK(registry.Find<AfterHitHook>(116) != registry.Find<AfterHitHook>(120));
    SpellRowStorage row;
    BareCreature mage;
    BareCreature target;

    // A hit that is no crit and a heal: nothing is tried. A crit with no rank of the talent: nothing is tried.
    AfterHitContext plain(mage, target, SpellRow(row, 116), 1000, false, 0, 0, false);
    CHECK(registry.Dispatch<AfterHitHook>(116, plain).IsContinue());
    AfterHitContext heal(mage, target, SpellRow(row, 116), 1000, true, 0, 0, true);
    CHECK(registry.Dispatch<AfterHitHook>(116, heal).IsContinue());
    AfterHitContext untalented(mage, target, SpellRow(row, 116), 1000, true, 0, 0, false);
    CHECK(registry.Dispatch<AfterHitHook>(116, untalented).IsContinue());

    // A crit of a mage holding rank 2 without its aura of effect 0: the chill is cast through that aura, which he
    // does not hold, so nothing is cast and the target holds nothing.
    HolderStorage talentStorage;
    mage.HoldAura(83157, EmptyHolder(talentStorage));
    CHECK(mage.Auras().HasAura(83157));
    CHECK(mage.Auras().GetAura(83157, EFFECT_INDEX_0) == NULL);
    AfterHitContext crit(mage, target, SpellRow(row, 116), 1000, true, 0, 0, false);
    CHECK(registry.Dispatch<AfterHitHook>(116, crit).IsContinue());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}

TEST(MageScripts_AFrostboltCastStartsTheLockoutOfTheRankTheMageKnowsUnlessOneIsUp)
{
    // The two ranks' texts: "This effect becomes inactive for $83162d after use" (83049) and "$83239d" (83050).
    CHECK_EQ(Mage::EarlyFrostLockout(false, true, false), uint32(83239));
    CHECK_EQ(Mage::EarlyFrostLockout(true, false, false), uint32(83162));
    CHECK_EQ(Mage::EarlyFrostLockout(true, true, false), uint32(83239));
    CHECK_EQ(Mage::EarlyFrostLockout(false, false, false), uint32(0));
    CHECK_EQ(Mage::EarlyFrostLockout(false, true, true), uint32(0));
    CHECK_EQ(Mage::EarlyFrostLockout(true, false, true), uint32(0));

    // The script runs at the cast-start hook for Frostbolt alone, and nowhere else for it.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CastStartHook>(116) != NULL);
    CHECK(game.Find<CastStartHook>(116) == registry.Find<CastStartHook>(116));
    CHECK(game.Find<LaunchHook>(116) == NULL);
    CHECK(game.Find<AfterCastHook>(116) == NULL);
    CHECK_EQ(registry.CountAt(CastStartHook::Key), std::size_t(1));
    CHECK_EQ(game.CountAt(CastStartHook::Key), SpellHandlerGolden::RowsWithClassScripts(registry, CastStartHook::Key));
}
