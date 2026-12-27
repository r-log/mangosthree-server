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

/// Tests of hunter/beast_mastery/FocusFire.cpp and ImprovedMendPet.cpp: their rows and their leaves. The casts and the
/// ticks need a map: the scenarios hunter-focus-fire and hunter-improved-mend-pet judge them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/hunter/beast_mastery/FocusFire.h"
#include "spells/classes/hunter/beast_mastery/ImprovedMendPet.h"
#include "spells/data/tables/AuraRuleTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/PeriodicTickHook.h"

#include <cstddef>
#include <utility>

TEST(HunterFocusFire_ItNeedsALivingPetAndThenItsFrenzy)
{
    CHECK_EQ(Hunter::FocusFireRefusal(false, 0), SPELL_FAILED_NO_PET);
    CHECK_EQ(Hunter::FocusFireRefusal(false, 5), SPELL_FAILED_NO_PET);
    CHECK_EQ(Hunter::FocusFireRefusal(true, 0), SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW);
    CHECK_EQ(Hunter::FocusFireRefusal(true, 1), SPELL_CAST_OK);
}

TEST(HunterFocusFire_TheLightAndTheSmallPetsAuraAreNeverSaved)
{
    CHECK(Spells::HolderIsNeverSaved(88843));
    CHECK(Spells::HolderIsNeverSaved(57894));
    CHECK(!Spells::HolderIsNeverSaved(82692));
    CHECK(!Spells::HolderIsNeverSaved(19615));
}

TEST(HunterImprovedMendPet_OnlyTheTalentAsksForARoll)
{
    uint32 asked = 0;
    CHECK(!Hunter::MendPetCleanses(0, [&asked](int32) { ++asked; return true; }));
    CHECK_EQ(asked, uint32(0));
    CHECK(Hunter::MendPetCleanses(50, [](int32 chance) { return chance == 50; }));
    CHECK(!Hunter::MendPetCleanses(50, [](int32) { return false; }));
}

TEST(HunterFocusFire_TheFileHoldsTheCastTheHasteAndTheLight)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterFocusFire(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<CheckCastHook>(82692) == registry.Find<CheckCastHook>(82692));
    CHECK(game.Find<AuraAmountHook>(82692) == registry.Find<AuraAmountHook>(82692));
    CHECK(game.Find<AfterCastHook>(82692) == registry.Find<AfterCastHook>(82692));
    CHECK(game.Find<AuraRemoveHook>(19615) == registry.Find<AuraRemoveHook>(19615));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckCastHook::Key), 82692u)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraAmountHook::Key), 82692u)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), 82692u)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), 19615u)));
}

TEST(HunterImprovedMendPet_TheFileHoldsTheTick)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterImprovedMendPet(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK(SpellHandlerRegistry::Game().Find<PeriodicTickHook>(136) == registry.Find<PeriodicTickHook>(136));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), 136u)));
}
