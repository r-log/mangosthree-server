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


/// Tests of spells/pipeline/ProjectileRules.cpp: which report of a missile's hit moves a flying cast.

#include "support/TestHarness.h"
#include "spells/pipeline/ProjectileRules.h"

#include <limits>

namespace
{
    ObjectGuid const kPlayer(uint64(0x00F00000));
    ObjectGuid const kVehicle(uint64(0xF1300BB80000002AULL));
    ObjectGuid const kStranger(uint64(0x00F00001));
    Spells::ProjectileShooter const kShooter{ kPlayer, kVehicle, ObjectGuid() };

    // Hurl Boulder (62306), cast count 3, from (10, 20) at a point 60 yards east of it.
    Spells::ProjectileFlight Flight(ObjectGuid caster = kVehicle)
    {
        Spells::ProjectileFlight flight;
        flight.caster = caster;
        flight.spellId = 62306;
        flight.castCount = 3;
        flight.launchX = 10.0f;
        flight.launchY = 20.0f;
        flight.aimX = 70.0f;
        flight.aimY = 20.0f;
        flight.aimedAtPoint = true;
        return flight;
    }

    // A report of that cast 30 yards out.
    Spells::ProjectileReport Report(ObjectGuid caster = kVehicle)
    {
        Spells::ProjectileReport report;
        report.caster = caster;
        report.spellId = 62306;
        report.castCount = 3;
        report.x = 40.0f;
        report.y = 20.0f;
        report.z = 5.0f;
        return report;
    }
}

TEST(ProjectileRules_TakesTheShootersOwnCast)
{
    CHECK(Spells::AcceptsProjectileImpact(kShooter, Report(), Flight()));
    CHECK(Spells::AcceptsProjectileImpact(kShooter, Report(kPlayer), Flight(kPlayer)));
}

TEST(ProjectileRules_RefusesAForeignCaster)
{
    CHECK(!Spells::AcceptsProjectileImpact(kShooter, Report(kStranger), Flight(kStranger)));
    CHECK(!Spells::AcceptsProjectileImpact(kShooter, Report(kPlayer), Flight(kVehicle)));
    CHECK(!Spells::AcceptsProjectileImpact(kShooter, Report(ObjectGuid()), Flight(ObjectGuid())));
}

TEST(ProjectileRules_RefusesAnotherCast)
{
    Spells::ProjectileReport report = Report();
    report.castCount = 4;
    CHECK(!Spells::AcceptsProjectileImpact(kShooter, report, Flight()));
    report = Report();
    report.spellId = 62490;
    CHECK(!Spells::AcceptsProjectileImpact(kShooter, report, Flight()));
    Spells::ProjectileFlight flight = Flight();
    flight.aimedAtPoint = false;
    CHECK(!Spells::AcceptsProjectileImpact(kShooter, Report(), flight));
}

TEST(ProjectileRules_RefusesAPointTheShotCouldNotReach)
{
    Spells::ProjectileReport report = Report();
    report.x = 71.5f;                                       // within the tolerance past the aim
    CHECK(Spells::AcceptsProjectileImpact(kShooter, report, Flight()));
    report.x = 72.5f;
    CHECK(!Spells::AcceptsProjectileImpact(kShooter, report, Flight()));
    report.x = -20.0f;                                      // behind the shooter, within the aim's distance of him
    CHECK(!Spells::AcceptsProjectileImpact(kShooter, report, Flight()));
}

TEST(ProjectileRules_RefusesWhatIsNotAPoint)
{
    Spells::ProjectileReport report = Report();
    report.x = std::numeric_limits<float>::quiet_NaN();
    CHECK(!Spells::AcceptsProjectileImpact(kShooter, report, Flight()));
    report = Report();
    report.z = std::numeric_limits<float>::infinity();
    CHECK(!Spells::AcceptsProjectileImpact(kShooter, report, Flight()));
}

TEST(ProjectileRules_RefusesASecondReport)
{
    Spells::ProjectileFlight flight = Flight();
    flight.reported = true;
    CHECK(!Spells::AcceptsProjectileImpact(kShooter, Report(), flight));
}
