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

#ifndef MANGOS_HARNESS_ANNOUNCEDCASTS_H
#define MANGOS_HARNESS_ANNOUNCEDCASTS_H

#include "Harness/Recorder.h"
#include "Harness/Trace.h"
#include "Opcodes.h"

#include <cstdio>
#include <string>
#include <vector>

namespace Harness
{
    /// What the client was sent of one spell's casts since a packet of a record: how many SMSG_SPELL_START and
    /// SMSG_SPELL_GO named it, and of the first of each the cast flags, the start's cast time and the cast count.
    class AnnouncedCasts
    {
        public:
            AnnouncedCasts() = default;

            /// Reads the packets `log` recorded from `from` on for the casts of `spell`.
            AnnouncedCasts(Recorder const& log, size_t from, uint32 spell)
            {
                std::vector<Recorder::Seen> const& packets = log.Packets();
                std::string const head = "spell=" + std::to_string(spell) + " ";
                for (size_t i = from; i < packets.size(); ++i)
                {
                    bool const go = packets[i].opcode == SMSG_SPELL_GO;
                    std::vector<uint8> const& bytes = packets[i].payload;
                    std::string text;
                    if ((!go && packets[i].opcode != SMSG_SPELL_START) || bytes.empty() ||
                        !Trace::DecodeSpellCast(go, &bytes[0], bytes.size(), log.Roles(), text) || text.find(head) != 0)
                    {
                        continue;
                    }
                    First& first = go ? m_go : m_start;
                    if (!first.count++)
                    {
                        first.flags = Field(text, " flags=0x", 16);
                        first.castTime = Field(text, " casttime=", 10);
                        first.castCount = CountByte(bytes);
                    }
                }
            }

            uint32 Starts() const { return m_start.count; }
            uint32 Goes() const { return m_go.count; }

            /// `casts=<starts>/<goes>,flags=<start's>/<go's>,time=<the start's cast time>,count=<start's>/<go's>`, `-`
            /// for what no packet gave.
            std::string Value() const
            {
                return "casts=" + std::to_string(m_start.count) + "/" + std::to_string(m_go.count) + ",flags=" +
                       Hex(m_start) + "/" + Hex(m_go) + ",time=" + Number(m_start, m_start.castTime) + ",count=" +
                       Number(m_start, m_start.castCount) + "/" + Number(m_go, m_go.castCount);
            }

            /// Whether `casts` starts and as many goes came, the first of each with the flags of a hidden cast (0xb and
            /// 0x109), no cast time and no cast count.
            bool Hidden(uint32 casts) const
            {
                return m_start.count == casts && m_go.count == casts && m_start.flags == 0xb && m_go.flags == 0x109 &&
                       m_start.castTime == 0 && m_start.castCount == 0 && m_go.castCount == 0;
            }

        private:
            struct First
            {
                uint32 count = 0;
                uint32 flags = 0;
                uint32 castTime = 0;
                uint32 castCount = 0;
            };

            /// The number after `name` in a decoded record, 0 when the record has no such field.
            static uint32 Field(std::string const& text, char const* name, int base)
            {
                size_t const at = text.find(name);
                return at == std::string::npos ? 0 : uint32(std::stoul(text.substr(at + std::string(name).size()), nullptr, base));
            }

            /// The cast count of a start or a go: the byte after its two packed guids.
            static uint32 CountByte(std::vector<uint8> const& bytes)
            {
                size_t pos = 0;
                for (int guid = 0; guid < 2 && pos < bytes.size(); ++guid)
                {
                    uint8 const mask = bytes[pos++];
                    for (int bit = 0; bit < 8; ++bit)
                    {
                        pos += size_t((mask >> bit) & 1u);
                    }
                }
                return pos < bytes.size() ? bytes[pos] : 0;
            }

            static std::string Number(First const& first, uint32 value)
            {
                return first.count ? std::to_string(value) : std::string("-");
            }

            static std::string Hex(First const& first)
            {
                char text[16];
                std::snprintf(text, sizeof(text), "0x%x", first.flags);
                return first.count ? std::string(text) : std::string("-");
            }

            First m_start;
            First m_go;
    };
}

#endif
