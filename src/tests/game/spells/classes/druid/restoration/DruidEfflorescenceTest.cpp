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

#include "support/TestHarness.h"
#include "spells/classes/druid/restoration/Efflorescence.h"
#include "entities/creature/Creature.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "support/SpellHandlerGolden.h"

#include <list>
#include <utility>

/**
 * @file DruidEfflorescenceTest.cpp
 * @brief Efflorescence (spells/classes/druid/restoration/Efflorescence.cpp): the rows and the two leaves.
 */

namespace
{
    /// A creature with its update fields allocated, in no world.
    class EfflorescenceTestCreature : public Creature
    {
        public:
            explicit EfflorescenceTestCreature(uint32 percent) : Creature(CREATURE_SUBTYPE_GENERIC)
            {
                _InitValues();
                SetMaxHealth(1000);
                SetHealth(percent * 10);
            }

            ~EfflorescenceTestCreature()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };
}

TEST(DruidEfflorescence_RegistersItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Druid::RegisterEfflorescence(registry), uint32(5));
    CHECK_EQ(registry.Count(), std::size_t(5));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { 34151u, 81274u, 81275u })
    {
        CHECK(game.Find<CheckProcHook>(rank) != NULL);
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
    }
    CHECK(game.Find<PeriodicTickHook>(81262) != NULL);
    CHECK(game.Find<SelectTargetsHook>(81269) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), uint32(81262))));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(SelectTargetsHook::Key), uint32(81269))));
}

TEST(DruidEfflorescence_APulseIsAPercentOfTheWholeSwiftmend)
{
    CHECK_EQ(Druid::EfflorescencePulse(14295, 12), 1715);
    CHECK_EQ(Druid::EfflorescencePulse(28590, 12), 3430);
    CHECK_EQ(Druid::EfflorescencePulse(0, 12), 0);
}

TEST(DruidEfflorescence_TheThreeMostHurtAreKept)
{
    EfflorescenceTestCreature ninety(90);
    EfflorescenceTestCreature seventy(70);
    EfflorescenceTestCreature fifty(50);
    EfflorescenceTestCreature forty(40);
    EfflorescenceTestCreature thirty(30);
    std::list<Unit*> units = { &ninety, &seventy, &fifty, &forty, &thirty };
    Druid::KeepMostHurt(units, 3);
    CHECK(units == std::list<Unit*>({ &thirty, &forty, &fifty }));

    std::list<Unit*> few = { &seventy, NULL };
    Druid::KeepMostHurt(few, 3);
    CHECK(few == std::list<Unit*>({ &seventy }));
}
