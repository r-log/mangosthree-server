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

/**
 * @file ScenariosGuildProfessions.cpp
 * @brief The members' professions in a guild's roster and the guild recipe queries (4480 and 4481).
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "Opcodes.h"
#include "WorldPacket.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "persistence/characters/CharacterTransaction.h"
#include "session/OpcodeTable.h"
#include "session/WorldSession.h"
#include "session/packets/social/GuildPackets.h"
#include "social/guilds/Guild.h"
#include "social/guilds/GuildMgr.h"

#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

namespace Harness
{
    namespace
    {
        const Pt GP = { -3122.6f, -261.3f, 46.0f };

        uint32 const kAlchemy = 2259;                       ///< Apprentice Alchemy
        uint32 const kMining = 2575;                        ///< Apprentice Mining
        uint32 const kElixir = 2329;                        ///< Elixir of Lion's Strength, learned with Alchemy
        uint32 const kTaught = 3170;                        ///< Weak Troll's Blood Potion, from a trainer
        uint32 const kUnknown = 3171;                       ///< Elixir of Wisdom, which nobody here learns

        std::string Num(uint64 v)
        {
            char buf[24];
            snprintf(buf, sizeof(buf), "%llu", static_cast<unsigned long long>(v));
            return buf;
        }

        std::string Judge(char const* name, bool ok, std::string const& seen)
        {
            return std::string(name) + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        /// A guild of the players, the first its master. Its writes are dropped, and it is disbanded at the end.
        class GuildScenario : public Scenario
        {
        public:
            GuildScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                std::vector<Player*> people;
                for (int i = 0; i < 3; ++i)
                {
                    float const y = GP.y + float(i);
                    Player* p = SpawnPlayer(GP.x, y, Ground(GP.x, y, GP.z), 0.0f);
                    if (!p)
                    {
                        Verdict("guild=INVALID(spawn failed)");
                        return;
                    }
                    people.push_back(p);
                }

                Guild* guild = new Guild;
                bool made = false;
                Dropped([&]
                {
                    made = guild->Create(people[0], Name());
                    if (made)
                    {
                        sGuildMgr.AddGuild(guild);
                        made = guild->AddMember(people[1]->GetObjectGuid(), guild->GetLowestRank()) &&
                               guild->AddMember(people[2]->GetObjectGuid(), guild->GetLowestRank());
                    }
                });
                std::string const body = made ? Run(*guild, *people[0], *people[1], *people[2]) : "guild=INVALID(no guild)";
                if (sGuildMgr.GetGuildById(guild->GetId()) == guild)
                {
                    Dropped([&] { guild->Disband(); });
                }
                delete guild;
                Verdict(body);
            }

        protected:
            virtual std::string Run(Guild& guild, Player& master, Player& crafter, Player& idle) = 0;

            template <class Step>
            static void Dropped(Step const& step)
            {
                CharacterTransaction::Discarding const discard;
                CharacterTransaction::Begin();
                step();
                CharacterTransaction::Commit();
            }

            /// Runs `step` with the member logged out as the guild sees it: what the logout keeps, and no player.
            template <class Step>
            static void Offline(Guild& guild, Player& member, Step const& step)
            {
                guild.GetMemberSlot(member.GetObjectGuid())->SetMemberStats(&member);
                sPlayerRegistry.Remove(&member);
                step();
                sPlayerRegistry.Add(&member);
            }
        };

        struct RosterProfession
        {
            uint32 step = 0;
            uint32 value = 0;
        };

        /// The two professions the roster gives the member `wanted`, by skill, read as the client reads the roster.
        std::map<uint32, RosterProfession> ReadRoster(WorldPacket data, ObjectGuid wanted)
        {
            uint32 const motd = data.ReadBits(11);
            uint32 const count = data.ReadBits(18);

            struct Member
            {
                ObjectGuid guid;
                uint32 publicNote, officerNote, name;
            };
            std::vector<Member> members(count);
            for (Member& m : members)
            {
                data.ReadGuidMask<3, 4>(m.guid);
                data.ReadBit();
                data.ReadBit();
                m.publicNote = data.ReadBits(8);
                m.officerNote = data.ReadBits(8);
                data.ReadGuidMask<0>(m.guid);
                m.name = data.ReadBits(7);
                data.ReadGuidMask<1, 2, 6, 5, 7>(m.guid);
            }
            data.ReadBits(12);
            (void)motd;

            std::map<uint32, RosterProfession> found;
            for (Member& m : members)
            {
                uint8 byte;
                uint32 word;
                uint64 wide;
                float days;
                RosterProfession professions[2];
                uint32 skills[2];
                data >> byte >> word;
                data.ReadGuidBytes<0>(m.guid);
                data >> wide >> word >> word;
                for (int i = 0; i < 2; ++i)
                {
                    data >> professions[i].step >> professions[i].value >> skills[i];
                }
                data.ReadGuidBytes<2>(m.guid);
                data >> byte >> word >> wide;
                data.ReadGuidBytes<7>(m.guid);
                data >> word;
                data.ReadString(m.publicNote);
                data.ReadGuidBytes<3>(m.guid);
                data >> byte >> word;
                data.ReadGuidBytes<5, 4>(m.guid);
                data >> byte;
                data.ReadGuidBytes<1>(m.guid);
                data >> days;
                data.ReadString(m.officerNote);
                data.ReadGuidBytes<6>(m.guid);
                data.ReadString(m.name);
                if (m.guid == wanted)
                {
                    for (int i = 0; i < 2; ++i)
                    {
                        if (skills[i])
                        {
                            found[skills[i]] = professions[i];
                        }
                    }
                }
            }
            return found;
        }

        std::string Show(std::map<uint32, RosterProfession> const& professions)
        {
            std::string text;
            for (auto const& [skill, p] : professions)
            {
                text += (text.empty() ? "" : " ") + Num(skill) + ":" + Num(p.value) + "/" + Num(p.step);
            }
            return text.empty() ? "none" : text;
        }

        /// 4480: the roster gives each member's two professions, skill, value and rank, online and offline, and
        /// an unlearned one is gone.
        class RosterProfessions : public GuildScenario
        {
        public:
            RosterProfessions() : GuildScenario("guild-roster-professions", 4480) {}

        protected:
            std::string Run(Guild& guild, Player& /*master*/, Player& crafter, Player& /*idle*/) override
            {
                crafter.learnSpell(kAlchemy, false);
                crafter.learnSpell(kMining, false);
                crafter.SetSkill(SKILL_ALCHEMY, 130, 150);

                std::string const both = "171:130/2 186:1/1";
                std::string const online = Roster(guild, crafter);
                std::string offline;
                Offline(guild, crafter, [&] { offline = Roster(guild, crafter); });
                crafter.SetSkill(SKILL_ALCHEMY, 0, 0);
                std::string const unlearned = Roster(guild, crafter);
                std::string gone;
                Offline(guild, crafter, [&] { gone = Roster(guild, crafter); });

                return Judge("online", online == both, online) + " | " + Judge("offline", offline == both, offline) +
                       " | " + Judge("unlearned", unlearned == "186:1/1", unlearned) + " | " +
                       Judge("unlearned-offline", gone == "186:1/1", gone);
            }

        private:
            static std::string Roster(Guild const& guild, Player const& member)
            {
                WorldPacket data;
                BuildGuildRosterPacket(data, guild);
                return Show(ReadRoster(data, member.GetObjectGuid()));
            }
        };

        /// 4481: the guild's known recipes, the members who know one and one member's recipes, asked as the 4.3.4
        /// client asks, with the crafter online and then offline.
        class GuildRecipes : public GuildScenario
        {
        public:
            GuildRecipes() : GuildScenario("guild-recipes", 4481) {}

        protected:
            std::string Run(Guild& guild, Player& master, Player& crafter, Player& idle) override
            {
                master.learnSpell(kMining, false);
                crafter.learnSpell(kAlchemy, false);
                crafter.learnSpell(kTaught, false);
                m_guild = guild.GetObjectGuid();
                m_crafter = crafter.GetObjectGuid();
                SessionOf(master)->SetSocketlessSink(&GuildRecipes::Heard, this);

                std::string body = Ask("online", master, idle);
                Offline(guild, crafter, [&] { body += " | " + Ask("offline", master, idle); });

                SessionOf(master)->SetSocketlessSink(NULL, NULL);
                return body;
            }

        private:
            std::string Ask(std::string const& when, Player& asker, Player& idle)
            {
                m_answers.clear();
                QueryRecipes(asker);
                std::string const known = Known();
                m_answers.clear();
                QueryMembers(asker, kTaught);
                std::string const taught = Members();
                m_answers.clear();
                QueryMembers(asker, kUnknown);
                std::string const unknown = Members();
                m_answers.clear();
                QueryMember(asker, m_crafter, SKILL_ALCHEMY);
                std::string const own = Member();
                m_answers.clear();
                QueryMember(asker, idle.GetObjectGuid(), SKILL_ALCHEMY);
                size_t const nothing = m_answers.size();

                std::string const wantKnown = "171:elixir,taught 186:";
                std::string const wantMembers = Num(m_crafter.GetCounter()) + " ";
                return Judge((when + "-known").c_str(), known == wantKnown, known) + " | " +
                       Judge((when + "-taught").c_str(), taught == wantMembers, taught) + " | " +
                       Judge((when + "-unknown").c_str(), unknown == "", unknown) + " | " +
                       Judge((when + "-member").c_str(), own == "171:1/1:elixir,taught", own) + " | " +
                       Judge((when + "-idle").c_str(), nothing == 0, Num(nothing) + " answers");
            }

            void Send(Player& p, WorldPacket& packet)
            {
                opcodeTable[packet.GetOpcode()].handler(*SessionOf(p), packet);
            }

            void QueryRecipes(Player& p)
            {
                WorldPacket packet(OpcodesList(0x3033), 9);
                packet.WriteGuidMask<5, 6, 1, 4, 2, 7, 0, 3>(m_guild);
                packet.FlushBits();
                packet.WriteGuidBytes<3, 1, 0, 5, 4, 2, 6, 7>(m_guild);
                Send(p, packet);
            }

            void QueryMembers(Player& p, uint32 spell)
            {
                WorldPacket packet(OpcodesList(0x1036), 21);
                packet << uint32(spell) << uint32(SKILL_ALCHEMY) << uint32(0);
                packet.WriteGuidMask<4, 1, 0, 3, 6, 7, 5, 2>(m_guild);
                packet.FlushBits();
                packet.WriteGuidBytes<1, 6, 5, 0, 3, 7, 2, 4>(m_guild);
                Send(p, packet);
            }

            void QueryMember(Player& p, ObjectGuid member, uint32 skill)
            {
                WorldPacket packet(OpcodesList(0x1037), 22);
                packet << uint32(skill);
                packet.WriteGuidMask<2>(member);
                packet.WriteGuidMask<1>(m_guild);
                packet.WriteGuidMask<1>(member);
                packet.WriteGuidMask<0, 6>(m_guild);
                packet.WriteGuidMask<7>(member);
                packet.WriteGuidMask<4, 3, 7>(m_guild);
                packet.WriteGuidMask<5, 0>(member);
                packet.WriteGuidMask<5>(m_guild);
                packet.WriteGuidMask<3, 6>(member);
                packet.WriteGuidMask<2>(m_guild);
                packet.WriteGuidMask<4>(member);
                packet.FlushBits();
                packet.WriteGuidBytes<2, 6>(member);
                packet.WriteGuidBytes<4, 2>(m_guild);
                packet.WriteGuidBytes<1>(member);
                packet.WriteGuidBytes<7, 3, 1>(m_guild);
                packet.WriteGuidBytes<3, 0>(member);
                packet.WriteGuidBytes<0>(m_guild);
                packet.WriteGuidBytes<7, 4>(member);
                packet.WriteGuidBytes<5, 6>(m_guild);
                packet.WriteGuidBytes<5>(member);
                Send(p, packet);
            }

            /// Which of the two alchemy recipes the mask holds. The bits are SkillLineAbility.dbc's for 2329 and 3170.
            static std::string Recipes(std::vector<uint8> const& mask)
            {
                std::string text;
                for (auto const& [spell, name] : { std::pair<uint32, char const*>(kElixir, "elixir"), std::pair<uint32, char const*>(kTaught, "taught") })
                {
                    uint32 const bit = GuildRecipeBit(SKILL_ALCHEMY, spell);
                    if (bit && (mask[bit / 8] & (1 << (bit % 8))))
                    {
                        text += (text.empty() ? "" : ",") + std::string(name);
                    }
                }
                return text;
            }

            static std::vector<uint8> Mask(WorldPacket& data)
            {
                std::vector<uint8> mask(300);
                for (uint8& byte : mask)
                {
                    data >> byte;
                }
                return mask;
            }

            /// The one answer of `opcode`, NULL when there is not exactly one.
            WorldPacket* Answer(uint16 opcode)
            {
                return m_answers.size() == 1 && m_answers[0].GetOpcode() == opcode ? &m_answers[0] : NULL;
            }

            /// "skill:recipes" for each profession the guild was told it knows.
            std::string Known()
            {
                WorldPacket* data = Answer(0x10B3);
                if (!data)
                {
                    return "no answer";
                }
                uint32 const count = data->ReadBits(16);
                std::map<uint32, std::string> found;
                for (uint32 i = 0; i < count; ++i)
                {
                    uint32 skill;
                    *data >> skill;
                    std::vector<uint8> const mask = Mask(*data);
                    found[skill] = skill == SKILL_ALCHEMY ? Recipes(mask) : "";
                }
                std::string text;
                for (auto const& [skill, recipes] : found)
                {
                    text += (text.empty() ? "" : " ") + Num(skill) + ":" + recipes;
                }
                return text;
            }

            /// The low guids of the members named, each followed by a space.
            std::string Members()
            {
                WorldPacket* data = Answer(0x1CB7);
                if (!data)
                {
                    return "no answer";
                }
                std::vector<ObjectGuid> members(data->ReadBits(26));
                for (ObjectGuid& member : members)
                {
                    data->ReadGuidMask<2, 3, 1, 6, 0, 7, 4, 5>(member);
                }
                std::string text;
                for (ObjectGuid& member : members)
                {
                    data->ReadGuidBytes<1, 5, 6, 7, 2, 3, 0, 4>(member);
                    text += Num(member.GetCounter()) + " ";
                }
                return text;
            }

            /// "skill:value/step:recipes" of the member asked about.
            std::string Member()
            {
                WorldPacket* data = Answer(0x1CB0);
                if (!data)
                {
                    return "no answer";
                }
                ObjectGuid member;
                data->ReadGuidMask<0, 3, 7, 4, 6, 2, 1, 5>(member);
                data->ReadGuidBytes<0, 1, 7, 4, 5>(member);
                uint32 value, skill, step;
                *data >> value;
                std::vector<uint8> const mask = Mask(*data);
                data->ReadGuidBytes<3, 6, 2>(member);
                *data >> skill >> step;
                if (member != m_crafter)
                {
                    return "another member";
                }
                return Num(skill) + ":" + Num(value) + "/" + Num(step) + ":" + Recipes(mask);
            }

            static void Heard(void* context, WorldPacket const& packet)
            {
                uint16 const opcode = packet.GetOpcode();
                if (opcode == 0x10B3 || opcode == 0x1CB7 || opcode == 0x1CB0)
                {
                    WorldPacket copy(packet);
                    copy.FlushBits();
                    static_cast<GuildRecipes*>(context)->m_answers.push_back(copy);
                }
            }

            ObjectGuid m_guild;
            ObjectGuid m_crafter;
            std::vector<WorldPacket> m_answers;
        };
    }

    void RegisterGuildProfessionsScenarios(Runner& r)
    {
        r.Register(new RosterProfessions());
        r.Register(new GuildRecipes());
    }
}
