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

/// The rules of the profession specializations and of the recipes a trainer teaches for an achievement.

#include "support/TestHarness.h"

#include "entities/player/spells/Specializations.h"
#include "entities/player/spells/TrainerAchievements.h"
#include "spells/pipeline/SpecializationRecipes.h"

#include <set>

namespace
{
    bool Holds(std::set<uint32> const& spells, uint32 spellId)
    {
        return Specializations::HoldsOneLike(spellId, [&spells](uint32 id) { return spells.count(id) != 0; });
    }
}

TEST(AnEngineerHoldsOneSpecialization)
{
    CHECK(Specializations::IsSpecialization(20219));
    CHECK(Specializations::IsSpecialization(20222));
    CHECK(Holds({ 20222 }, 20219));                         // Goblin held: the Gnomish quest is closed
    CHECK(Holds({ 20219 }, 20219));
    CHECK(!Holds({}, 20222));
}

TEST(TheProfessionsSpecializationsAreApart)
{
    CHECK(!Holds({ 28675 }, 20219));                        // a Potion Master may become a Gnomish Engineer
    CHECK(!Holds({ 20219 }, 28677));
    CHECK(Holds({ 28672 }, 28675));
    CHECK(!Holds({ 20219, 28675 }, 1234));
}

TEST(ASpecializationsRecipesAreItsOwn)
{
    CHECK_EQ(SpecializationRecipes::Of(23486), 20222u);     // Dimensional Ripper
    CHECK_EQ(SpecializationRecipes::Of(23489), 20219u);     // Ultrasafe Transporter
    CHECK_EQ(SpecializationRecipes::Of(12760), 20222u);     // Goblin Sapper Charge
    CHECK_EQ(SpecializationRecipes::Of(12899), 20219u);     // Gnomish Shrink Ray
    CHECK_EQ(SpecializationRecipes::Of(84412), 20222u);     // Personal World Destroyer
    CHECK_EQ(SpecializationRecipes::Of(84413), 20219u);     // De-Weaponized Mechanical Companion
    CHECK_EQ(SpecializationRecipes::Of(15633), 0u);         // Lil' Smoky is every engineer's
}

TEST(TheTwoNorthrendCloaksAskTheirAchievements)
{
    CHECK_EQ(TrainerAchievements::Required(56016, false), 1288u);
    CHECK_EQ(TrainerAchievements::Required(56016, true), 1288u);
    CHECK_EQ(TrainerAchievements::Required(56017, false), 41u);
    CHECK_EQ(TrainerAchievements::Required(56017, true), 1360u);
    CHECK_EQ(TrainerAchievements::Required(56015, false), 0u);
}
