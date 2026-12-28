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

/// Tests of the healing trinkets' proc check: a heal over time tick and a direct heal are heard, a damage over time
/// tick is not. The procs themselves need a live player; the harness's item scenarios record them.

#include "support/TestHarness.h"
#include "spells/classes/shared/HealingTrinkets.h"
#include "spells/data/SpellMgr.h"

TEST(HealingTrinkets_AHealTickAndADirectHealAreHeardAndADamageTickIsNot)
{
    CHECK(Shared::HealingTrinketHears(PROC_FLAG_ON_DO_PERIODIC, PROC_EX_PERIODIC_POSITIVE | PROC_EX_NORMAL_HIT));
    CHECK(Shared::HealingTrinketHears(PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL, PROC_EX_NORMAL_HIT));
    CHECK(!Shared::HealingTrinketHears(PROC_FLAG_ON_DO_PERIODIC, PROC_EX_NORMAL_HIT));
    CHECK(!Shared::HealingTrinketHears(PROC_FLAG_ON_DO_PERIODIC, PROC_EX_CRITICAL_HIT));
}
