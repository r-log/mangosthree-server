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

#include "StagedWarlockScenario.h"
#include "scenarios/warlock/WarlockScenarioHelpers.h"

#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockSeedOfCorruption.cpp
 * @brief Seed of Corruption's scenario: a Seed cast with Soulburn up and overwritten by the next Seed before any
 * detonation. Order 1332.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1332 `warlock-seed-overwritten`: a Seed of Corruption cast with Soulburn up and overwritten by his next Seed
         * (a plain one, with no Soulburn) before any detonation leaves the mark on him, and the detonation of the second
         * pays; then a plain Seed, with no mark, detonates and pays nothing. The same warlock and Camels as 1331. Steps,
         * each a wait whose act is named:
         *  1. at 0.3 s: Soulburn (3 shards to 2);                                                      the step lasts 1 s;
         *  2. at 1.3 s: the first Seed at A, Soulburn up;                                              the step lasts 3.2 s;
         *  3. at 4.5 s: the first Seed has landed (read), then the second Seed at A, with Soulburn gone; the step lasts 3.2 s;
         *  4. at 7.7 s: the second Seed has landed and replaced the first (its time left read, the mark still held, the
         *     shards still 2), then Shadow Bolt at A, A's health set to its maximum by call first;    the step lasts 4.5 s;
         *  5. at 12.2 s: the second Seed's detonation read (the mark gone, the shards, the Corruptions, the damage logs);
         *     then, as setup: his Corruption taken off A, B and C by call, his shards set to 2 by call, a third Seed at A,
         *     plain, no mark;                                                                           the step lasts 3.2 s;
         *  6. at 15.4 s: the third Seed has landed (read), then Shadow Bolt at A;                    the step lasts 4.5 s;
         *  7. at 19.9 s: the third Seed's detonation read, 1 s before the end.
         *
         * `seedoverwritten=first=<1 when he holds 93313>/<his shards>` at step 3's act, `second=<1 when he holds 93313>/<the
         * Seed's time left on A, to the nearest second>/<his shards>` at step 4's act, `after=<damage logs of 27285 in step
         * 4's windows>/<1 when he holds 93313>/<his shards>/<his Corruption on A, B, C>` at step 5's act and `plain=<damage
         * logs of 27285 in step 6's windows>/<1 when he holds 93313>/<his shards>/<his Corruption on A, B, C>` at step 7's
         * act. OK at `first=1/2,second=1/20/2,after=3/0/3/111,plain=3/0/2/000`: the replaced Seed paid nothing and left the
         * mark (the second Seed's time left is a fresh holder's: 18 s, plus the first Seed's time to its next tick, about
         * 2.7 s, that the engine carries into the new holder, less the 0.9 s or so since it landed, to the nearest second),
         * the second Seed's detonation gives the shard back and spreads the Corruption, and the third's, with no mark, pays
         * nothing (shards still 2 where they were set, no Corruption on any Camel). The master casts no 93313, so the second
         * detonation pays nothing: `first=0/2,second=0/20/2,after=3/0/2/000,plain=3/0/2/000` (BUG; the plain line is a proof
         * line that reads the same on both).
         */
        class WarlockSeedOverwritten : public WarlockSoulburnSeedScenario
        {
        public:
            WarlockSeedOverwritten() : WarlockSoulburnSeedScenario("warlock-seed-overwritten", 1332, "overwritten") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSoulburnMs), Wait(kFirstMs), Wait(kSecondMs), Wait(kBoltMs), Wait(kThirdMs), Wait(kPlainBoltMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return SeedPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    return;
                }
                reads["ran"] = 1;
                ObjectGuid const own = p->GetObjectGuid();
                if (k == kSoulburnStep)
                {
                    reads["cast"] = Cast(p, kSoulburn, p, k);
                    m_rec.Note("he casts Soulburn: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kFirstStep)
                {
                    KeepState(st, k, "pre.", p);
                    reads["cast"] = Cast(p, kSeed, camel, k);
                    m_rec.Note("he casts the first Seed of Corruption at A: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kSecondStep)
                {
                    KeepState(st, k, "first.", p);
                    reads["cast"] = Cast(p, kSeed, camel, k);
                    m_rec.Note("he casts the second Seed of Corruption at A, with Soulburn " + std::string(Holds(p, kSoulburn) ? "held" : "gone") + ": cast " +
                               U(uint32(reads["cast"])));
                }
                else if (k == kBoltStep || k == kPlainBoltStep)
                {
                    KeepState(st, k, k == kBoltStep ? "second." : "third.", p);
                    reads["left"] = LeftOn(camel, kSeed);
                    reads["threshold"] = ThresholdOn(camel, own);
                    camel->SetHealth(camel->GetMaxHealth());
                    reads["cast"] = Cast(p, kShadowBolt, camel, k);
                    m_rec.Note("the Seed's time left on A is " + std::to_string(reads["left"]) + " ms (-1 for none), its threshold " + std::to_string(reads["threshold"]) +
                               "; A's health set to its maximum by call; he casts Shadow Bolt at A: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kThirdStep)
                {
                    KeepState(st, k, "after.", p);
                    reads["hits"] = int64(HitAmounts(kBoltStep, kDetonation).size());
                    reads["bolt"] = FirstHit(kBoltStep, kShadowBolt);
                    reads["alive"] = camel->IsAlive() ? 1 : 0;
                    m_rec.Note("the detonation's damage logs in step 4's windows: " + std::to_string(reads["hits"]) + "; the Shadow Bolt's hit " + std::to_string(reads["bolt"]) +
                               " (-1 for none); A " + (reads["alive"] ? "alive" : "dead"));
                    for (uint32 camelIndex : { kCamelA, kCamelB, kCamelC })
                    {
                        Unit* const unit = Get(st.targets[camelIndex]);
                        if (unit)
                        {
                            unit->RemoveAurasByCasterSpell(kCorruption, own);
                        }
                    }
                    StageShards(*p, 2);
                    m_rec.Note("his Corruption taken off A, B and C by call; his shards set to " + U(Shards(*p)) + " by call");
                    reads["cast"] = Cast(p, kSeed, camel, k);
                    m_rec.Note("he casts a third Seed of Corruption at A, with no Soulburn and no mark: cast " + U(uint32(reads["cast"])));
                }
                else
                {
                    KeepState(st, k, "plain.", p);
                    reads["hits"] = int64(HitAmounts(kPlainBoltStep, kDetonation).size());
                    reads["bolt"] = FirstHit(kPlainBoltStep, kShadowBolt);
                    reads["alive"] = camel->IsAlive() ? 1 : 0;
                    m_rec.Note("the detonation's damage logs in step 6's windows: " + std::to_string(reads["hits"]) + "; the Shadow Bolt's hit " + std::to_string(reads["bolt"]) +
                               " (-1 for none); A " + (reads["alive"] ? "alive" : "dead"));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                ran = ran && Kept(st, kSoulburnStep, "cast") == int64(kSoulburn) && Kept(st, kFirstStep, "cast") == int64(kSeed) &&
                      Kept(st, kSecondStep, "cast") == int64(kSeed) && Kept(st, kBoltStep, "cast") == int64(kShadowBolt) &&
                      Kept(st, kThirdStep, "cast") == int64(kSeed) && Kept(st, kPlainBoltStep, "cast") == int64(kShadowBolt) &&
                      Kept(st, kThirdStep, "alive") == 1 && Kept(st, kEndStep, "alive") == 1;

                // The setup: Soulburn held for the first Seed and gone for the second, and the first Seed landed before the second.
                bool const setup = Kept(st, kFirstStep, "pre.soulburn") == 1 && Kept(st, kFirstStep, "pre.mark") == 0 &&
                                   Kept(st, kSecondStep, "first.seed") == 1 && Kept(st, kSecondStep, "first.soulburn") == 0 &&
                                   Kept(st, kSecondStep, "first.shards") == 2;

                int64 const firstMark = Kept(st, kSecondStep, "first.mark");
                int64 const firstShards = Kept(st, kSecondStep, "first.shards");
                int64 const secondMark = Kept(st, kBoltStep, "second.mark");
                int64 const secondShards = Kept(st, kBoltStep, "second.shards");
                int64 const secondLeft = Kept(st, kBoltStep, "left");
                int64 const hits = Kept(st, kThirdStep, "hits");
                int64 const afterMark = Kept(st, kThirdStep, "after.mark");
                int64 const afterShards = Kept(st, kThirdStep, "after.shards");
                std::string const afterCorruptions = std::to_string(Kept(st, kThirdStep, "after.cA")) + std::to_string(Kept(st, kThirdStep, "after.cB")) +
                                                      std::to_string(Kept(st, kThirdStep, "after.cC"));
                int64 const plainHits = Kept(st, kEndStep, "hits");
                int64 const plainMark = Kept(st, kEndStep, "plain.mark");
                int64 const plainShards = Kept(st, kEndStep, "plain.shards");
                std::string const plainCorruptions = std::to_string(Kept(st, kEndStep, "plain.cA")) + std::to_string(Kept(st, kEndStep, "plain.cB")) +
                                                      std::to_string(Kept(st, kEndStep, "plain.cC"));

                // The second Seed replaced the first: its holder is a fresh one, 18 s and the first Seed's carried time
                // to its next tick (up to 3 s) less the time since it landed; the first's own would be near 14 s.
                bool const replaced = Kept(st, kBoltStep, "second.seed") == 1 && secondLeft >= 16500 && secondLeft <= 21000;
                bool const detonated = Kept(st, kThirdStep, "after.seed") == 0 && hits == 3 && Kept(st, kEndStep, "plain.seed") == 0 && plainHits == 3;
                bool const over = Kept(st, kBoltStep, "threshold") > 0 && Kept(st, kThirdStep, "bolt") > Kept(st, kBoltStep, "threshold");
                bool const ok = ran && setup && replaced && detonated && over && firstMark == 1 && firstShards == 2 && secondMark == 1 && secondShards == 2 &&
                                afterMark == 0 && afterShards == 3 && afterCorruptions == "111" && plainMark == 0 && plainShards == 2 && plainCorruptions == "000";

                std::string const value = "seedoverwritten=first=" + std::to_string(firstMark) + "/" + std::to_string(firstShards) + ",second=" + std::to_string(secondMark) +
                                          "/" + std::to_string((secondLeft + 500) / 1000) + "/" + std::to_string(secondShards) + ",after=" + std::to_string(hits) + "/" +
                                          std::to_string(afterMark) + "/" + std::to_string(afterShards) + "/" + afterCorruptions + ",plain=" + std::to_string(plainHits) +
                                          "/" + std::to_string(plainMark) + "/" + std::to_string(plainShards) + "/" + plainCorruptions;
                std::string const detail =
                    "a Soulburned Seed of Corruption (" + U(kSeed) + ") that his next Seed replaces before it detonates leaves the hidden self aura " + U(kMark) +
                    " on him, so the detonation of the second Seed gives the Soul Shard back and puts his Corruption (" + U(kCorruption) + ") on the three Camels; a " +
                    "plain Seed, with no mark, detonates and pays nothing; the 3.3.5 code puts no mark on him, so no detonation pays";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSoulburnMs = 1000;         ///< Soulburn at 0.3 s
            static constexpr uint32 kFirstMs = 3200;            ///< the first Seed at 1.3 s, landed by 4.5 s
            static constexpr uint32 kSecondMs = 3200;           ///< the second Seed at 4.5 s, landed by 7.7 s
            static constexpr uint32 kBoltMs = 4500;             ///< the Shadow Bolt at 7.7 s (3 s and the flight), landed by 12.2 s
            static constexpr uint32 kThirdMs = 3200;            ///< the third Seed at 12.2 s, landed by 15.4 s
            static constexpr uint32 kPlainBoltMs = 4500;        ///< the Shadow Bolt at 15.4 s, landed by 19.9 s
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 7;
            static constexpr uint32 kSoulburnStep = 0;
            static constexpr uint32 kFirstStep = 1;
            static constexpr uint32 kSecondStep = 2;
            static constexpr uint32 kBoltStep = 3;
            static constexpr uint32 kThirdStep = 4;
            static constexpr uint32 kPlainBoltStep = 5;
            static constexpr uint32 kEndStep = 6;
        };
    }

    void RegisterWarlockSeedOfCorruptionScenarios(Runner& r)
    {
        r.Register(new WarlockSeedOverwritten());
    }
}
