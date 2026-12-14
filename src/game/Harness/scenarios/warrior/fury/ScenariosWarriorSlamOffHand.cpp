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

#include "scenarios/warrior/WarriorScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorSlamOffHand.cpp @brief The scenario of Slam's off-hand blow (1937): Single-Minded Fury's second
 * hit, its own roll, its Bloodsurge twin, and the hands that do not get it.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S1937 `warrior-slam-off-hand`: a level 85 human warrior in Battle Stance staged as a Fury warrior with
         * Single-Minded Fury (FuryPath() and 81099: 31 points), a one-hander in each hand (the sword 70229 and the mace
         * 63799, both in the talent's weapon requirement), 15000 more attack power, Slam in his kit, and a Camel three
         * yards ahead with its armor taken to 0. Each Slam is cast in the act of a wait by the cast handler, him and
         * the Camel held in combat, a plain hit armed for the dummy cast's own roll, then for each hit's (ArmSlam), and
         * read a step later (the cast takes 1.5 s):
         *  1. the main hand and the off hand both hit: 50782, then 81101, each amount inside its own band (the off
         *     hand's band is made of its own damage fields, which hold the off hand's total percent of 0.625);
         *  2. the off hand's roll armed to miss: 50782 logged and no log of 81101; the seam asked three times (the
         *     dummy cast's, the main hit's, the off hit's) and answered the last with a miss;
         *  3. Bloodsurge's buff put on him by call (he its caster) first: 50783, then 97992, each amount inside its
         *     band, the hits' weapon percents 1.200 of the plain pair's (174 over 145);
         *  4. a two-hander in each hand (Titan's Grip, turned on by call, the engine's penalty 49152 on him): the
         *     main hand's hit 50782 alone;
         *  5. a one-hander and a shield (73446): the main hand's hit 50782 alone.
         *
         * The client's text of Single-Minded Fury reads "When you dual-wield one-handed weapons, you deal 20%
         * additional damage and Slam hits with both weapons": 81099 holds aura 79 +20 under its weapon requirement
         * (class 2, the one-handed axes, maces, swords, fist weapons and daggers), and Slam Off-Hand 81101 (97992 under
         * Bloodsurge) is the off-hand twin of 50782 (50783). On the master Slam casts the main-hand hit alone: 81101
         * and 97992 are never cast.
         *
         * `slamOffHand`: `pair=<hits logged>/<amounts in band>,miss=<hits logged>/<seam asks>/<last outcome armed>,
         * surge=<hits logged>/<in band>,percent=<the surge main hit's weapon percent over the plain main hit's in
         * thousandths>/<the off hit's>,titan=<hits logged>/<in band>/<49152 held>,shield=<hits logged>/<in band>,
         * share=<the off hand's damage multiplier over the main hand's in thousandths>`. Master (world 22.16.042):
         * `pair=50782/yes,miss=50782/2/hit,surge=50782/yes,percent=1000/-1,titan=50782/yes/1,
         * shield=50782/yes,share=625` (BUG: 81101 and 97992 are never cast, and the buff is spent at Slam's cast end,
         * before its dummy effect looks for it). Head: `pair=50782+81101/yes,miss=50782/3/miss,
         * surge=50783+97992/yes,percent=1200/1200,titan=50782/yes/1,shield=50782/yes,share=625` (OK).
         */
        class WarriorSlamOffHand : public WarriorSlamScenario
        {
        public:
            WarriorSlamOffHand() : WarriorSlamScenario("warrior-slam-off-hand", 1937, "slamOffHand") {}

        protected:
            bool StagesSingleMindedFury() const override { return true; }

            std::vector<uint32> KitSpells() const override { return { kSlam }; }

            void AfterStage(Player& p) override
            {
                m_weapons = GiveDualWield(p);
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kStage] = Wait(kShortMs);
                for (uint32 k = kPair; k < kSteps; ++k)
                {
                    steps[k] = Wait(kStepMs);
                }
                steps[kEnd] = Wait(kShortMs);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return SlamPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                SettleSlam(st, k, *p);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                switch (k)
                {
                    case kStage:
                        camel->SetArmor(0);
                        reads["talent"] = Holds(p, kSingleMindedFury);
                        reads["fitMain"] = HandFits(*p, BASE_ATTACK) ? 1 : 0;
                        reads["fitOff"] = HandFits(*p, OFF_ATTACK) ? 1 : 0;
                        reads["share"] = OffOverMainShare(*p);
                        m_rec.Note("his attack power raised by " + U(uint32(kMoreAttackPower)) + " to " +
                                   U(uint32(AddAttackPower(*p, kMoreAttackPower))) + "; the Camel's armor taken to " + U(camel->GetArmor()) +
                                   "; Single-Minded Fury held " + std::to_string(reads["talent"]) + ", the hands fit it " +
                                   std::to_string(reads["fitMain"]) + "/" + std::to_string(reads["fitOff"]) + ", the off hand's share " +
                                   std::to_string(reads["share"]) + " thousandths");
                        break;
                    case kPair:
                        CastSlam(*p, *camel, k, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Hit, reads);
                        break;
                    case kMiss:
                        CastSlam(*p, *camel, k, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Miss, reads);
                        break;
                    case kSurge:
                        PutAura(p, kBloodsurgeBuff, p);
                        reads["put"] = Holds(p, kBloodsurgeBuff);
                        CastSlam(*p, *camel, k, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Hit, reads);
                        break;
                    case kTitan:
                        reads["gear"] = GiveTitanGrip(*p) ? 1 : 0;
                        reads["penalty"] = Holds(p, kTitansGripPenalty);
                        CastSlam(*p, *camel, k, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Hit, reads);
                        break;
                    case kShield:
                        reads["gear"] = GiveOneHandAndShield(*p) ? 1 : 0;
                        CastSlam(*p, *camel, k, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Hit, reads);
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                auto read = [&st](uint32 k, char const* name) { return Kept(st, k, name); };
                SlamLogs const pair = LogsOf(st, kPair);
                SlamLogs const miss = LogsOf(st, kMiss);
                SlamLogs const surge = LogsOf(st, kSurge);
                SlamLogs const titan = LogsOf(st, kTitan);
                SlamLogs const shield = LogsOf(st, kShield);
                int64 const mainPercent = !pair.hits.empty() && !surge.hits.empty()
                                              ? PercentRatio(st, kSurge, surge.hits[0], kPair, pair.hits[0])
                                              : -1;
                int64 const offPercent = pair.hits.size() == 2 && surge.hits.size() == 2
                                             ? PercentRatio(st, kSurge, surge.hits[1], kPair, pair.hits[1])
                                             : -1;
                std::string const value =
                    "pair=" + pair.spells + "/" + Word(pair.inBand) + ",miss=" + miss.spells + "/" + std::to_string(read(kMiss, "asked")) + "/" +
                    OutcomeOf(read(kMiss, "lastOutcome")) + ",surge=" + surge.spells + "/" + Word(surge.inBand) + ",percent=" +
                    std::to_string(mainPercent) + "/" + std::to_string(offPercent) + ",titan=" + titan.spells + "/" + Word(titan.inBand) + "/" +
                    std::to_string(read(kTitan, "penalty")) + ",shield=" + shield.spells + "/" + Word(shield.inBand) + ",share=" +
                    std::to_string(read(kStage, "share"));
                bool const staged = m_weapons && read(kStage, "talent") == 1 && read(kStage, "fitMain") == 1 && read(kStage, "fitOff") == 1 &&
                                    read(kPair, "cast") == int64(kSlam) && read(kMiss, "cast") == int64(kSlam) &&
                                    read(kSurge, "cast") == int64(kSlam) && read(kSurge, "put") == 1 && read(kSurge, "bloodsurgeBefore") == 1 &&
                                    read(kTitan, "gear") == 1 && read(kTitan, "cast") == int64(kSlam) && read(kShield, "gear") == 1 &&
                                    read(kShield, "cast") == int64(kSlam);
                if (!staged)
                {
                    return "INVALID(a gear set did not hold, Single-Minded Fury or a weapon that fits it was not his, Bloodsurge's buff was not "
                           "on him for its step, or a cast was not taken by the spellbook; the notes name which: " + value + ")";
                }
                bool const ok = pair.spells == "50782+81101" && pair.inBand && miss.spells == "50782" && miss.inBand &&
                                read(kMiss, "asked") == 3 && read(kMiss, "lastOutcome") == int64(Combat::ForcedOutcome::Miss) &&
                                surge.spells == "50783+97992" && surge.inBand && mainPercent == 1200 && offPercent == 1200 &&
                                titan.spells == "50782" && titan.inBand && read(kTitan, "penalty") == 1 && shield.spells == "50782" &&
                                shield.inBand && read(kStage, "share") == 625;
                std::string const detail =
                    "with Single-Minded Fury and a fitting one-hander in each hand Slam strikes with the off hand too (81101, which rolls its "
                    "own miss; 97992 under Bloodsurge, 1.200 of it as 50783 is of 50782); two-handers under Titan's Grip, or a shield, leave "
                    "the main hand's hit alone";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kPair, kMiss, kSurge, kTitan, kShield, kEnd,
                kSteps
            };

            /// An armed outcome as a number the seam log kept it, as a line prints it; `none` for -1.
            static std::string OutcomeOf(int64 outcome)
            {
                return outcome < 0 ? std::string("none") : std::string(ForcedName(Combat::ForcedOutcome(outcome)));
            }

            bool m_weapons = false;             ///< the one-hander held in each hand
        };
    }

    void RegisterWarriorSlamOffHandScenarios(Runner& r)
    {
        r.Register(new WarriorSlamOffHand());
    }
}
