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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockSoulHarvest.cpp
 * @brief Soul Harvest's scenario: Soul Harvest (79268) out of combat, its channel of 9 s with its health tick. Order
 * 1300.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1300 `warlock-soul-harvest`: Soul Harvest (79268) by a level 85 human warlock with no talents, his Soul
         * Shards at 0 and his health at half by call, out of combat. The spell is a channel of 9 s with a dummy tick
         * and a health tick (5% of his maximum) every second; it is cast at the next update, so the step is read at
         * 10 s, after the channel's end. Its text: "regenerating $o2% health and ${$101977m1*3} soul shards over $d".
         * Steps: 1. Soul Harvest, read kReadMs after it, past its ninth tick.
         *
         * `shards`: `shards=<his Soul Shards before the cast>><at the read>,energize=<the amounts of the 101977
         * SMSG_SPELLENERGIZELOG packets in the step's windows, joined by +>,heal=<health ticks of 79268 in the
         * windows> ticks +<the sum of their amounts as a whole percent of his maximum health>%`. OK at 0>3, three logs of
         * the energize's own value (1+1+1) and nine health ticks of 5% each, +45%; the master's tick heals as well
         * and gives no shard (BUG at 0>0 and none).
         */
        class WarlockSoulHarvest : public WarlockShardsScenario
        {
        public:
            WarlockSoulHarvest() : WarlockShardsScenario("warlock-soul-harvest", 1300) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            std::vector<uint32> Spells() const override { return { kSoulHarvest }; }
            bool Heals() const override { return true; }
            uint32 CastReadMs() const override { return kReadMs; }

            void AfterStage(Player& p) override
            {
                StageShards(p, 0);
                p.SetHealth(p.GetMaxHealth() / 2);
                m_rec.Note("his shards " + U(Shards(p)) + " of " + U(p.GetMaxPower(POWER_SOUL_SHARDS)) + " and his health " +
                           U(p.GetHealth()) + " of " + U(p.GetMaxHealth()) + " set by call");
            }

            std::vector<Step> Steps() const override
            {
                return { AuraCast(kSoulHarvest, kStepMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    reads["ran"] = 1;
                    reads["shardsBefore"] = Shards(*p);
                    reads["healthBefore"] = p->GetHealth();
                    reads["maxHealth"] = p->GetMaxHealth();
                    m_rec.Note("his shards " + U(Shards(*p)) + ", his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) +
                               "; in combat: " + (p->IsInCombat() ? "yes" : "no"));
                    return;
                }
                reads["read"] = 1;
                reads["shardsAfter"] = Shards(*p);
                reads["healthAfter"] = p->GetHealth();
                m_rec.Note("his shards " + U(Shards(*p)) + ", his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) +
                           "; his channel spell field " + U(p->GetUInt32Value(UNIT_CHANNEL_SPELL)));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const bool read = Kept(st, kCast, "ran") == 1 && Kept(st, kCast, "read") == 1;
                const int64 before = Kept(st, kCast, "shardsBefore");
                const int64 after = Kept(st, kCast, "shardsAfter");
                const int64 maxHealth = Kept(st, kCast, "maxHealth");

                // The energize logs of the shard in the step's windows: each of its own value, one for each third tick.
                const std::string energize = EnergizeAmounts(kCast, kShard);
                const int32 shardValue = DataValue(kShard, EFFECT_INDEX_0);
                const std::string wantEnergize = Repeated(shardValue, kShards);

                // The health ticks: the percent of his maximum health the data holds, nine of them, 45% in all.
                const std::vector<uint32> ticks = TickAmounts(kCast, kSoulHarvest);
                const uint32 percent = uint32(DataValue(kSoulHarvest, EFFECT_INDEX_1));
                uint64 sum = 0;
                bool exact = maxHealth > 0;
                for (uint32 tick : ticks)
                {
                    sum += tick;
                    exact = exact && tick == uint32(maxHealth) * percent / 100;
                }
                // their sum as a whole percent of his maximum health (each tick is cut to a whole number)
                const uint64 healed = maxHealth > 0 ? (sum * 100 + uint64(maxHealth) / 2) / uint64(maxHealth) : 0;

                const bool ok = read && before == 0 && after == int64(kShards) && energize == wantEnergize &&
                                ticks.size() == kTicks && exact && healed == uint64(kTicks) * percent;
                const std::string value = "shards=" + (read ? U(uint64(before)) + ">" + U(uint64(after)) : std::string("unread")) +
                                          ",energize=" + OrNone(energize) + ",heal=" + U(uint32(ticks.size())) + " ticks +" +
                                          U(healed) + "%";
                const std::string detail = U(kShard) + " once on the third, sixth and ninth tick of the dummy effect (" +
                                           OrNone(wantEnergize) + "), his shards 0 to " + U(uint32(kShards)) + " at the read, and " +
                                           U(uint32(kTicks)) + " health ticks of " + U(percent) + "% of his maximum health";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSoulHarvest = 79268;
            static constexpr uint32 kShard = 101977;
            static constexpr uint32 kShards = 3;            ///< the shards a channel gives: "3 soul shards over 9 sec"
            static constexpr uint32 kTicks = 9;             ///< its ticks: 9 s at one a second
            static constexpr uint32 kReadMs = 10000;
            static constexpr uint32 kStepMs = 11000;
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kCast = 0;
        };
    }

    void RegisterWarlockSoulHarvestScenarios(Runner& r)
    {
        r.Register(new WarlockSoulHarvest());
    }
}
