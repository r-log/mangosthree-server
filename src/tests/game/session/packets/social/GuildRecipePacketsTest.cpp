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

/// The bytes of the guild recipe answers, and the order of the recipe mask's bits.

#include "support/TestHarness.h"
#include "Opcodes.h"
#include "Utilities/ObjectGuid.h"
#include "WorldPacket.h"
#include "session/packets/social/GuildRecipePackets.h"

#include <string>
#include <map>
#include <vector>

// Bit n of a recipe mask is bit n % 8, counted from the lowest, of byte n / 8. No recipe has bit 0.
TEST(GuildRecipePackets_MaskBits)
{
    GuildRecipeMask mask{};
    SetGuildRecipeBit(mask, 0);
    SetGuildRecipeBit(mask, 1);
    SetGuildRecipeBit(mask, 10);
    SetGuildRecipeBit(mask, 2399);
    SetGuildRecipeBit(mask, 2400);                          // past the mask

    CHECK_EQ(uint32(mask[0]), uint32(0x02));
    CHECK_EQ(uint32(mask[1]), uint32(0x04));
    CHECK_EQ(uint32(mask[299]), uint32(0x80));
    CHECK(HasGuildRecipeBit(mask, 10));
    CHECK(!HasGuildRecipeBit(mask, 0));
    CHECK(!HasGuildRecipeBit(mask, 9));
    CHECK(!HasGuildRecipeBit(mask, 2400));
}

// The count in 16 bits, then each skill and its 300 bytes: 306 bytes for one profession, as retail sent.
TEST(GuildRecipePackets_KnownRecipes)
{
    std::map<uint32, GuildRecipeMask> recipes;
    SetGuildRecipeBit(recipes[165], 1);

    WorldPacket packet;
    BuildGuildKnownRecipesPacket(packet, recipes);

    CHECK_EQ(uint32(packet.GetOpcode()), uint32(SMSG_GUILD_KNOWN_RECIPES));
    CHECK_EQ(uint32(packet.size()), uint32(306));
    CHECK_STR(testing::BytesToHex(packet.contents(), 8), "0001a50000000200");
}

// The count in 26 bits, each guid's mask bits, then each guid's bytes, the spell and the skill.
TEST(GuildRecipePackets_MembersWithRecipe)
{
    std::vector<ObjectGuid> members;
    members.push_back(ObjectGuid(HIGHGUID_PLAYER, uint32(7)));      // only byte 0 is set, 07

    WorldPacket packet;
    BuildGuildMembersWithRecipePacket(packet, members, 165, 2158);

    // 26 bits of 1, then the mask 2,3,1,6,0,7,4,5 with only the fifth set; the byte as 07 ^ 1.
    CHECK_STR(testing::BytesToHex(packet.contents(), packet.size()), "0000004200" "06" "6e080000" "a5000000");
}

// The mask 0,3,7,4,6,2,1,5, the bytes around the mask of recipes, and the skill, value and step.
TEST(GuildRecipePackets_MemberRecipes)
{
    GuildProfession profession;
    profession.skill = 165;
    profession.value = 70;
    profession.step = 2;

    WorldPacket packet;
    BuildGuildMemberRecipesPacket(packet, ObjectGuid(HIGHGUID_PLAYER, uint32(7)), profession);

    CHECK_EQ(uint32(packet.size()), uint32(1 + 1 + 4 + 300 + 4 + 4));
    CHECK_STR(testing::BytesToHex(packet.contents(), 6), "800646000000");
    CHECK_STR(testing::BytesToHex(packet.contents() + packet.size() - 8, 8), "a500000002000000");
}
