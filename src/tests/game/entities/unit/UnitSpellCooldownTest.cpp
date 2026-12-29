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

/// A unit's casting part holds the spell cooldown manager, default-constructed; a Creature's own cooldown maps
/// (CreatureSpellCooldown.cpp) stand beside it and neither reads nor writes the other.
///
/// The probe is a bare Creature (no map, no AI).
/// Spells 94701 and 94702 have no spell store row in this binary, so the Creature's category
/// check finds no category and answers from its spell map alone.

#include "support/TestHarness.h"
#include "entities/creature/Creature.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCasting.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <type_traits>
#include <utility>

namespace
{
    class CooldownProbe : public Creature
    {
        public:
            CooldownProbe() : Creature(CREATURE_SUBTYPE_GENERIC) { }
    };

    static_assert(std::is_same<decltype(std::declval<UnitCasting&>().GetSpellCooldownMgr()), SpellCooldownMgr&>::value,
                  "the spell cooldown manager is a member of the casting part");

    const uint32 kUnitSpell = 94701;
    const uint32 kCreatureSpell = 94702;
}

TEST(UnitSpellCooldown_AUnitHoldsADefaultConstructedManager)
{
    CooldownProbe probe;
    int64 const now = WorldClock::NowUnixMs();

    CHECK(probe.Casting().GetSpellCooldownMgr().GetSpellCooldownMap().empty());
    CHECK(!probe.Casting().GetSpellCooldownMgr().HasSpellCooldown(kUnitSpell, now));
    CHECK_EQ(probe.Casting().GetSpellCooldownMgr().GetSpellCooldownDelayMs(kUnitSpell, now), int64(0));
}

TEST(UnitSpellCooldown_ACreaturesOwnCooldownsAreUntouched)
{
    CooldownProbe probe;
    int64 const now = WorldClock::NowUnixMs();
    int64 const end = now + 3600 * 1000;

    probe.Casting().GetSpellCooldownMgr().AddSpellCooldown(kUnitSpell, 0, end);
    CHECK(!probe.HasSpellCooldown(kUnitSpell));
    CHECK_EQ(probe.GetCreatureSpellCooldownDelay(kUnitSpell), uint32(0));

    probe._AddCreatureSpellCooldown(kCreatureSpell, end);
    CHECK(probe.HasSpellCooldown(kCreatureSpell));
    CHECK(probe.GetCreatureSpellCooldownDelay(kCreatureSpell) > uint32(3500));

    CHECK_EQ(probe.Casting().GetSpellCooldownMgr().GetSpellCooldownMap().size(), size_t(1));
    CHECK(probe.Casting().GetSpellCooldownMgr().HasSpellCooldown(kUnitSpell, now));
    CHECK(!probe.Casting().GetSpellCooldownMgr().HasSpellCooldown(kCreatureSpell, now));
}
