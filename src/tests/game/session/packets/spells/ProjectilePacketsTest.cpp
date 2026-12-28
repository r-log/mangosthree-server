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


/// The bytes of the missile hit report and of its answer, session/packets/spells/ProjectilePackets.cpp.

#include "support/TestHarness.h"
#include "Opcodes.h"
#include "session/packets/spells/ProjectilePackets.h"
#include "WorldPacket.h"

// SMSG_SET_PROJECTILE_POSITION (0x2616): the caster's guid as eight plain bytes, the cast count, x, y, z. The report
// it answers (0x0E24) has the spell between the guid and the cast count.
TEST(ProjectilePackets_ReadTheReportAndWriteTheAnswer)
{
    WorldPacket sent(CMSG_UPDATE_PROJECTILE_POSITION, 8 + 4 + 1 + 3 * 4);
    sent << uint64(0xF1300BB80000002AULL) << uint32(62306) << uint8(3) << float(1.0f) << float(2.0f) << float(-3.0f);

    Spells::ProjectileReport report;
    ReadProjectileReport(sent, report);
    CHECK_EQ(report.caster.GetRawValue(), uint64(0xF1300BB80000002AULL));
    CHECK_EQ(report.spellId, uint32(62306));
    CHECK_EQ(uint32(report.castCount), uint32(3));

    WorldPacket answer;
    BuildSetProjectilePositionPacket(answer, report);
    CHECK_EQ(uint32(answer.GetOpcode()), uint32(0x2616));
    CHECK_HEX(answer.contents(), answer.size(), "2a000000b80b30f1030000803f00000040000040c0");
}
