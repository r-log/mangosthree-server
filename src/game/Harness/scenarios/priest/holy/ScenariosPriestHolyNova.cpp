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

#include "Harness/StagedCasterScenario.h"
#include "Opcodes.h"
#include "entities/player/PlayerRegistry.h"

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestHolyNova.cpp
 * @brief The priest's Holy Nova scenario, order 1522: the heal that follows his Holy Nova's damage, at the cast's own
 * targets.
 */

namespace Harness
{
    namespace
    {
        /**
         * S1522 `priest-holy-holy-nova`: Holy Nova (15237) damages the enemies around him and, once the cast is over,
         * heals the friendly units around him through the heal it triggers (23455), for the caster, at the cast's own
         * targets. Staged: a level 85 human priest (StagedCasterScenario with CLASS_PRIEST) with no talents, Holy Nova
         * learned and kSpellPower spell power; the Camel kCamelAhead yards in front of him, within Holy Nova's radius.
         * Once he is staged, a second harness player, a human priest taken to level 85 with that level's stats, is
         * spawned kFriendSide yards to his side; his health and the friend's are set to kLowPercent percent of their
         * maxima. Precision is put on him before the cast and his spell crit is held at -kCritAuraPoints, so that
         * nothing he casts misses or crits. One step: Holy Nova, cast at the Camel through the cast handler's calls.
         *
         * `holyNova`: `damage=<the damage log of 15237 on the Camel; none>,heal=<the heal of 23455 logs on him>/<on the
         * friend>`, each amount or `none`. OK when the friend was spawned, the Camel took one damage log of 15237 of
         * more than 0, and each of him and the friend took one heal log of 23455 from him, the friend's of more than 0.
         */
        class PriestHolyNova : public StagedCasterScenario
        {
        public:
            PriestHolyNova() : StagedCasterScenario("priest-holy-holy-nova", 1522, "holyNova", CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            std::vector<uint32> Spells() const override { return { kHolyNova }; }
            int32 SpellPower() const override { return kSpellPower; }
            bool Heals() const override { return true; }
            uint32 CasterAura() const override { return kPrecision; }
            int32 NonCritAuraPoints() const override { return -kCritAuraPoints; }
            float TargetDistance() const override { return kCamelAhead; }

            void AfterStage(Player& p) override
            {
                m_friend = ObjectGuid();
                const float y = P0.y + kFriendSide;
                if (Player* friendPlayer = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_PRIEST))
                {
                    m_friend = friendPlayer->GetObjectGuid();
                    friendPlayer->SetLevel(kFriendLevel);
                    friendPlayer->InitStatsForLevel(true);
                    friendPlayer->SetHealth(std::max<uint32>(1, friendPlayer->GetMaxHealth() * kLowPercent / 100));
                }
                p.SetHealth(std::max<uint32>(1, p.GetMaxHealth() * kLowPercent / 100));
            }

            std::vector<Step> Steps() const override
            {
                return { Cast(kHolyNova, false) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 15237: 26 fields, fnv 0f89d8d4
                    { 15237, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1041395352 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 23455: 26 fields, fnv c9f1960f
                    { 23455, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1044972254 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 30 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 23434: 26 fields, fnv 6bb46cc2
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (k >= kSteps || atRead)
                {
                    return;
                }
                Player* friendPlayer = sPlayerRegistry.Find(m_friend);
                st.seen[k].reads["friend"] = friendPlayer ? 1 : 0;
                m_rec.Note("his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + ", the friend's " +
                           (friendPlayer ? U(friendPlayer->GetHealth()) + " of " + U(friendPlayer->GetMaxHealth())
                                         : std::string("(not spawned)")) + "; the Camel " +
                           U(uint32(p->Where().DistanceTo(target->Where()))) + " whole yards from him, the friend " +
                           (friendPlayer ? U(uint32(p->Where().DistanceTo(friendPlayer->Where()))) : std::string("-")) +
                           "; he casts " + U(kHolyNova) + " at the Camel");
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const uint64 self = st.player.GetRawValue();
                const uint64 camel = st.target.GetRawValue();
                const uint64 other = m_friend.GetRawValue();
                std::vector<Event> damage, heal;
                EventsOf(0, self, damage, heal);
                size_t onCamel = 0, onHim = 0, onFriend = 0, elsewhere = 0;
                int64 camelDamage = -1, himHeal = -1, friendHeal = -1;
                for (size_t i = 0; i < damage.size(); ++i)
                {
                    if (damage[i].target == camel)
                    {
                        ++onCamel;
                        camelDamage = int64(damage[i].amount);
                    }
                    else
                    {
                        ++elsewhere;
                    }
                }
                for (size_t i = 0; i < heal.size(); ++i)
                {
                    if (heal[i].target == self)
                    {
                        ++onHim;
                        himHeal = int64(heal[i].amount);
                    }
                    else if (other && heal[i].target == other)
                    {
                        ++onFriend;
                        friendHeal = int64(heal[i].amount);
                    }
                    else
                    {
                        ++elsewhere;
                    }
                }
                const bool ok = other != 0 && Kept(st, 0, "friend") == 1 && onCamel == 1 && camelDamage > 0 &&
                                onHim == 1 && onFriend == 1 && friendHeal > 0 && elsewhere == 0;

                const std::string value = "damage=" + Shown(camelDamage) + ",heal=" + Shown(himHeal) + "/" +
                                          Shown(friendHeal);
                const std::string detail =
                    "wanted one damage log of " + U(kHolyNova) + " on the Camel of more than 0 and one heal log of " +
                    U(kHolyNovaHeal) + " from him on himself and on the friend, the friend's of more than 0; saw " +
                    U(uint64(onCamel)) + " damage log(s) on the Camel, " + U(uint64(onHim)) + " heal log(s) on him, " +
                    U(uint64(onFriend)) + " on the friend and " + U(uint64(elsewhere)) + " on any other unit";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHolyNova = 15237;
            static constexpr uint32 kHolyNovaHeal = 23455;
            static constexpr uint32 kPrecision = 13843;
            static constexpr int32 kSpellPower = 2000;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr float kFriendSide = 4.0f;
            static constexpr float kCamelAhead = 6.0f;
            static constexpr uint32 kLowPercent = 50;
            static constexpr size_t kSteps = 1;

            ObjectGuid m_friend;                ///< the friend, spawned after the stage

            /// A damage log he dealt with Holy Nova or a heal log he sent of its heal.
            struct Event
            {
                uint64 target = 0;
                uint32 amount = 0;
            };

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            static std::string Shown(int64 value)
            {
                return value >= 0 ? std::to_string(value) : std::string("none");
            }

            /// The packets recorded in step k's windows, in the order they were sent.
            std::vector<Recorder::Seen const*> StepPackets(uint32 k) const
            {
                const std::vector<std::string> windows = StepWindows(k);
                std::vector<Recorder::Seen const*> out;
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    if (std::find(windows.begin(), windows.end(), packets[i].window) != windows.end())
                    {
                        out.push_back(&packets[i]);
                    }
                }
                return out;
            }

            /// Step k's damage logs of Holy Nova that `self` dealt and heal logs of its heal that `self` sent, each in
            /// the order they were sent.
            void EventsOf(uint32 k, uint64 self, std::vector<Event>& damage, std::vector<Event>& heal) const
            {
                std::vector<Recorder::Seen const*> packets = StepPackets(k);
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Recorder::Seen const& packet = *packets[i];
                    if (packet.payload.empty())
                    {
                        continue;
                    }
                    if (packet.opcode == SMSG_SPELLNONMELEEDAMAGELOG)
                    {
                        Trace::SpellDamageLog log;
                        if (Trace::ReadSpellDamageLog(&packet.payload[0], packet.payload.size(), log) &&
                            log.attacker == self && log.spell == kHolyNova)
                        {
                            Event event;
                            event.target = log.target;
                            event.amount = log.damage;
                            damage.push_back(event);
                        }
                    }
                    else if (packet.opcode == SMSG_SPELLHEALLOG)
                    {
                        Trace::SpellHealLog log;
                        if (Trace::ReadSpellHealLog(&packet.payload[0], packet.payload.size(), log) &&
                            log.caster == self && log.spell == kHolyNovaHeal)
                        {
                            Event event;
                            event.target = log.target;
                            event.amount = log.heal;
                            heal.push_back(event);
                        }
                    }
                }
            }
        };
    }

    void RegisterPriestHolyNovaScenarios(Runner& r)
    {
        r.Register(new PriestHolyNova());
    }
}
