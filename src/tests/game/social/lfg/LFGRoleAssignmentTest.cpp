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

#include "social/lfg/LFGRoleAssignment.h"

/**
 * @file LFGRoleAssignmentTest.cpp
 * @brief Coverage for LFGRoleAssignment::Assign -- the decision LFGMgr uses
 * to work out how many of each role a queue entry still needs.
 *
 * The multi-role cases are the point of the file: the previous code matched
 * the selected mask exactly, so a player who ticked two roles counted as
 * none, their needs never dropped, and they were never merged into a group.
 */

namespace
{
    using namespace LFGRoleAssignment;

    const uint8 TANKS_5MAN = 1;
    const uint8 HEALS_5MAN = 1;
    const uint8 DPS_5MAN = 3;

    Counts Assign5Man(std::vector<uint8> const& masks)
    {
        return Assign(masks, TANKS_5MAN, HEALS_5MAN, DPS_5MAN);
    }
}

TEST(LFGRoleAssignment_empty_queue_seats_nobody)
{
    Counts c = Assign5Man(std::vector<uint8>());
    CHECK(c.tanks == 0);
    CHECK(c.healers == 0);
    CHECK(c.dps == 0);
    CHECK(c.seated == 0);
}

TEST(LFGRoleAssignment_single_role_each_fills_a_5man)
{
    std::vector<uint8> masks;
    masks.push_back(ROLE_TANK);
    masks.push_back(ROLE_HEALER);
    masks.push_back(ROLE_DAMAGE);
    masks.push_back(ROLE_DAMAGE);
    masks.push_back(ROLE_DAMAGE);

    Counts c = Assign5Man(masks);
    CHECK(c.tanks == 1);
    CHECK(c.healers == 1);
    CHECK(c.dps == 3);
    CHECK(c.seated == 5);
}

TEST(LFGRoleAssignment_leader_bit_is_ignored)
{
    std::vector<uint8> masks;
    masks.push_back(uint8(ROLE_TANK | ROLE_LEADER));
    masks.push_back(ROLE_HEALER);

    Counts c = Assign5Man(masks);
    CHECK(c.tanks == 1);
    CHECK(c.healers == 1);
    CHECK(c.seated == 2);
}

TEST(LFGRoleAssignment_multi_role_player_is_seated_not_dropped)
{
    // The regression: tank+damage used to match no case and count as nothing.
    std::vector<uint8> masks;
    masks.push_back(uint8(ROLE_TANK | ROLE_DAMAGE));

    Counts c = Assign5Man(masks);
    CHECK(c.seated == 1);
    CHECK(c.tanks == 1);
    CHECK(c.dps == 0);
}

TEST(LFGRoleAssignment_all_three_roles_seats_scarcest_first)
{
    std::vector<uint8> masks;
    masks.push_back(uint8(ROLE_TANK | ROLE_HEALER | ROLE_DAMAGE));

    Counts c = Assign5Man(masks);
    CHECK(c.tanks == 1);
    CHECK(c.healers == 0);
    CHECK(c.dps == 0);
    CHECK(c.seated == 1);
}

TEST(LFGRoleAssignment_single_role_players_seated_before_flexible)
{
    // The dedicated tank must take the tank slot; the flexible player then
    // falls through to damage rather than stealing it.
    std::vector<uint8> masks;
    masks.push_back(uint8(ROLE_TANK | ROLE_DAMAGE));
    masks.push_back(ROLE_TANK);

    Counts c = Assign5Man(masks);
    CHECK(c.tanks == 1);
    CHECK(c.dps == 1);
    CHECK(c.seated == 2);
}

TEST(LFGRoleAssignment_flexible_player_completes_a_group)
{
    std::vector<uint8> masks;
    masks.push_back(ROLE_TANK);
    masks.push_back(ROLE_DAMAGE);
    masks.push_back(ROLE_DAMAGE);
    masks.push_back(ROLE_DAMAGE);
    masks.push_back(uint8(ROLE_HEALER | ROLE_DAMAGE));

    Counts c = Assign5Man(masks);
    CHECK(c.tanks == 1);
    CHECK(c.healers == 1);
    CHECK(c.dps == 3);
    CHECK(c.seated == 5);
}

TEST(LFGRoleAssignment_no_role_selected_is_not_seated)
{
    std::vector<uint8> masks;
    masks.push_back(ROLE_NONE);
    masks.push_back(ROLE_TANK);

    Counts c = Assign5Man(masks);
    CHECK(c.seated == 1);
    CHECK(c.tanks == 1);
}

TEST(LFGRoleAssignment_surplus_single_role_is_not_seated)
{
    // Two dedicated tanks cannot both play; only one is seated, and the
    // caller sees seated < size and treats the group as not viable.
    std::vector<uint8> masks;
    masks.push_back(ROLE_TANK);
    masks.push_back(ROLE_TANK);

    Counts c = Assign5Man(masks);
    CHECK(c.tanks == 1);
    CHECK(c.seated == 1);
}

TEST(LFGRoleAssignment_dps_capacity_is_respected)
{
    std::vector<uint8> masks;
    for (int i = 0; i < 5; ++i)
    {
        masks.push_back(ROLE_DAMAGE);
    }

    Counts c = Assign5Man(masks);
    CHECK(c.dps == 3);
    CHECK(c.seated == 3);
}

TEST(LFGRoleAssignment_flexible_yields_tank_slot_to_a_dedicated_tank)
{
    // The case that stranded a queue: a player who ticked all three roles
    // must not squat the tank slot when a dedicated tank is also present.
    std::vector<uint8> masks;
    masks.push_back(ROLE_HEALER);
    masks.push_back(uint8(ROLE_TANK | ROLE_HEALER | ROLE_DAMAGE));
    masks.push_back(ROLE_TANK);

    Counts c = Assign5Man(masks);
    CHECK(c.tanks == 1);
    CHECK(c.healers == 1);
    CHECK(c.dps == 1);
    CHECK(c.seated == 3);
}

TEST(LFGRoleAssignment_flexible_paladin_with_full_group_takes_damage)
{
    std::vector<uint8> masks;
    masks.push_back(ROLE_TANK);
    masks.push_back(ROLE_HEALER);
    masks.push_back(ROLE_DAMAGE);
    masks.push_back(ROLE_DAMAGE);
    masks.push_back(uint8(ROLE_TANK | ROLE_HEALER | ROLE_DAMAGE));

    Counts c = Assign5Man(masks);
    CHECK(c.tanks == 1);
    CHECK(c.healers == 1);
    CHECK(c.dps == 3);
    CHECK(c.seated == 5);
}

TEST(LFGRoleAssignment_reports_the_seat_each_player_took)
{
    // The proposal packet sends one icon per role bit, so it needs the seat
    // rather than the selection -- otherwise a tank+healer shows as a second
    // tank next to the real one.
    std::vector<uint8> masks;
    masks.push_back(ROLE_TANK);
    masks.push_back(uint8(ROLE_TANK | ROLE_HEALER | ROLE_DAMAGE));
    masks.push_back(ROLE_DAMAGE);

    std::vector<uint8> seats;
    Counts c = Assign(masks, TANKS_5MAN, HEALS_5MAN, DPS_5MAN, &seats);

    REQUIRE(seats.size() == 3);
    CHECK(seats[0] == ROLE_TANK);
    CHECK(seats[1] == ROLE_HEALER);   // tank was taken, healer was the gap
    CHECK(seats[2] == ROLE_DAMAGE);
    CHECK(c.seated == 3);
}

TEST(LFGRoleAssignment_unseated_player_reports_no_role)
{
    std::vector<uint8> masks;
    masks.push_back(ROLE_TANK);
    masks.push_back(ROLE_TANK);

    std::vector<uint8> seats;
    Counts c = Assign(masks, TANKS_5MAN, HEALS_5MAN, DPS_5MAN, &seats);

    REQUIRE(seats.size() == 2);
    CHECK(seats[0] == ROLE_TANK);
    CHECK(seats[1] == ROLE_NONE);
    CHECK(c.seated == 1);
}

TEST(LFGRoleAssignment_seat_is_always_a_single_bit)
{
    std::vector<uint8> masks;
    for (int i = 0; i < 5; ++i)
    {
        masks.push_back(uint8(ROLE_TANK | ROLE_HEALER | ROLE_DAMAGE));
    }

    std::vector<uint8> seats;
    Assign(masks, TANKS_5MAN, HEALS_5MAN, DPS_5MAN, &seats);

    REQUIRE(seats.size() == 5);
    for (size_t i = 0; i < seats.size(); ++i)
    {
        // exactly one bit set
        CHECK(seats[i] != ROLE_NONE);
        CHECK((seats[i] & (seats[i] - 1)) == 0);
    }
}

TEST(LFGRoleAssignment_all_flexible_fills_every_slot)
{
    std::vector<uint8> masks;
    for (int i = 0; i < 5; ++i)
    {
        masks.push_back(uint8(ROLE_TANK | ROLE_HEALER | ROLE_DAMAGE));
    }

    Counts c = Assign5Man(masks);
    CHECK(c.tanks == 1);
    CHECK(c.healers == 1);
    CHECK(c.dps == 3);
    CHECK(c.seated == 5);
}

namespace
{
    /// Whether some choice of one selected role for each of the players fills a 1/1/3 group.
    bool SeatingExists(std::vector<uint8> const& masks, size_t i, uint8 tanks, uint8 heals, uint8 dps)
    {
        if (i == masks.size())
        {
            return true;
        }
        return ((masks[i] & ROLE_TANK) && tanks < TANKS_5MAN && SeatingExists(masks, i + 1, tanks + 1, heals, dps)) ||
               ((masks[i] & ROLE_HEALER) && heals < HEALS_5MAN && SeatingExists(masks, i + 1, tanks, heals + 1, dps)) ||
               ((masks[i] & ROLE_DAMAGE) && dps < DPS_5MAN && SeatingExists(masks, i + 1, tanks, heals, dps + 1));
    }
}

// Every five players with any non-empty choice of roles: all five are seated whenever they can be.
TEST(LFGRoleAssignment_seats_every_group_of_five_that_can_be_seated)
{
    uint8 const choices[] = { ROLE_TANK, ROLE_HEALER, ROLE_DAMAGE, ROLE_TANK | ROLE_HEALER,
                              ROLE_TANK | ROLE_DAMAGE, ROLE_HEALER | ROLE_DAMAGE,
                              ROLE_TANK | ROLE_HEALER | ROLE_DAMAGE };
    uint32 refused = 0;
    uint32 wrong = 0;
    for (uint32 n = 0; n < 7 * 7 * 7 * 7 * 7; ++n)
    {
        std::vector<uint8> masks;
        for (uint32 rest = n, k = 0; k < 5; ++k, rest /= 7)
        {
            masks.push_back(choices[rest % 7]);
        }

        std::vector<uint8> assigned;
        Counts c = Assign(masks, TANKS_5MAN, HEALS_5MAN, DPS_5MAN, &assigned);
        refused += SeatingExists(masks, 0, 0, 0, 0) && c.seated != 5 ? 1 : 0;

        // and nobody sits in a role he did not choose, nor do the counts disagree with the seats
        uint8 tanks = 0, heals = 0, dps = 0;
        for (size_t i = 0; i < masks.size(); ++i)
        {
            wrong += assigned[i] != ROLE_NONE && !(masks[i] & assigned[i]) ? 1 : 0;
            tanks += assigned[i] == ROLE_TANK ? 1 : 0;
            heals += assigned[i] == ROLE_HEALER ? 1 : 0;
            dps += assigned[i] == ROLE_DAMAGE ? 1 : 0;
        }
        wrong += tanks != c.tanks || heals != c.healers || dps != c.dps || tanks > 1 || heals > 1 || dps > 3 ? 1 : 0;
    }
    CHECK_EQ(refused, 0u);
    CHECK_EQ(wrong, 0u);
}
