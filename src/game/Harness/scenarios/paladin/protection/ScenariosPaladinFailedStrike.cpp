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

#include "Harness/scenarios/paladin/protection/ShieldStrikePrints.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinFailedStrike.cpp
 * @brief The scenarios of the Holy Power of a strike its target avoided: the spenders keep what they would spend
 * (2171) and the builders give nothing (2172).
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /**
         * What the two scenarios share: a level 85 human paladin on the Protection path (ProtPath: Shield of the
         * Righteous and Hammer of the Righteous are talents of it) taught Crusader Strike and Templar's Verdict, a
         * one-hander and a shield in his hands, a Camel three yards ahead whose armor is taken off in each act. Every
         * cast is made as the cast handler makes it with the rolls of the strike armed for it (ArmStrike).
         */
        class FailedStrikeBase : public PaladinSealScenario
        {
        public:
            FailedStrikeBase(char const* name, int order, char const* ownCategory)
                : PaladinSealScenario(name, order, ownCategory) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(ProtPath()); }

            /// Crusader Strike and Templar's Verdict: his stage teaches them.
            std::vector<uint32> KitSpells() const override { return { kCrusaderStrike, kTemplarsVerdict }; }

            void AfterStage(Player& p) override
            {
                m_hands = GiveOneHandAndShield(p);
                m_rec.Note(std::string("his one-hander and shield: ") + (m_hands ? "equipped" : "not equipped"));
            }

            std::vector<SpellPrint> Prints() const override { return ShieldStrikePrints(); }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < Count(); ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            /// The number of steps of the scenario, the read of the last included.
            virtual uint32 Count() const = 0;

            /// What the cast of step k does: `spell` at `camel` with his Holy Power at `holyPower`, the rolls armed
            /// for `outcome` (a blocked hit is a hit whose block roll is a block); the reads kept: the power after,
            /// whether the spellbook took the cast, whether the armed outcome was taken by the cast's roll and how
            /// many casts of `watched` (a spell the cast triggers; 0 for none) went off.
            void Strike(St& st, uint32 k, Player& p, Creature& camel, uint32 spell, uint32 holyPower,
                        Combat::ForcedOutcome outcome, bool blocked, uint32 watched)
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                camel.SetHealth(camel.GetMaxHealth());
                NoArmor(camel);
                HoldInCombat(p, camel);
                ReadyCast(p, spell);
                reads["before"] = int64(SetHolyPower(p, holyPower));
                ArmStrike(p, outcome, blocked);
                // the rolls of a spell the cast triggers (the wave of Hammer of the Righteous is magic class: its hit,
                // resist and partial-resist rolls; the crit roll is the melee one) land as plain hits
                for (uint32 set = 0; set < kTriggeredSets; ++set)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                }
                size_t const asked = ForcedOutcomes::LogSize();
                size_t const from = m_rec.Packets().size();
                reads["cast"] = CastAsHandler(&p, spell, &camel, uint8(k + 1)) != 0 ? 1 : 0;
                reads["taken"] = Took(p, asked, Combat::ForcedRoll::SpecialHit, outcome) &&
                                 (!blocked || Took(p, asked, Combat::ForcedRoll::SpecialBlock,
                                                   Combat::ForcedOutcome::Block)) ? 1 : 0;
                reads["wave"] = watched != 0 && CastsSince(m_rec, from, p, watched) > 0 ? 1 : 0;
                DropForced();
                p.Combat().AttackStop();
                reads["after"] = int64(HolyPower(p));
                m_rec.Note("step " + U(k + 1) + ": " + U(spell) + " with Holy Power " + U(uint32(reads["before"])) +
                           " before and " + U(uint32(reads["after"])) + " after, " + ForcedName(outcome) +
                           (blocked ? " (blocked)" : "") + ", the cast " +
                           (reads["cast"] ? "was taken" : "was refused by the spellbook"));
            }

            /// Whether an ask of his `roll` since the log held `from` was answered with `outcome`.
            static bool Took(Player const& p, size_t from, Combat::ForcedRoll roll, Combat::ForcedOutcome outcome)
            {
                uint64 const mine = p.GetObjectGuid().GetRawValue();
                for (ForcedOutcomes::Asked const& ask : ForcedOutcomes::LogFrom(from))
                {
                    if (ask.attacker == mine && ask.roll == roll && ask.answered && ask.outcome == outcome)
                    {
                        return true;
                    }
                }
                return false;
            }

            /// The three ways a strike is avoided, in the order the scenarios cast them.
            static Combat::ForcedOutcome Avoid(uint32 n)
            {
                return n == 0 ? Combat::ForcedOutcome::Miss
                              : n == 1 ? Combat::ForcedOutcome::Dodge : Combat::ForcedOutcome::Parry;
            }

            /// `values` of the steps from `first` on, `count` of them, as `a/b/c`.
            static std::string Row(St const& st, uint32 first, uint32 count, char const* name)
            {
                std::vector<int64> values;
                for (uint32 k = first; k < first + count; ++k)
                {
                    values.push_back(Kept(st, k, name));
                }
                return Slashed(values);
            }

            /// Whether every cast of the steps from `first` on, `count` of them, was taken by the spellbook and met
            /// the roll armed for it.
            static bool AllTaken(St const& st, uint32 first, uint32 count)
            {
                for (uint32 k = first; k < first + count; ++k)
                {
                    if (Kept(st, k, "cast") != 1 || Kept(st, k, "taken") != 1)
                    {
                        return false;
                    }
                }
                return true;
            }

            static constexpr uint32 kCrusaderStrike = 35395;
            static constexpr uint32 kShieldOfTheRighteous = 53600;
            static constexpr uint32 kHammerOfTheRighteous = 53595;
            static constexpr uint32 kHammerWave = 88263;
            static constexpr uint32 kTemplarsVerdict = 85256;
            static constexpr uint32 kStepMs = 2500;
            /// How many sets of plain-hit rolls follow the armed ones, for what the cast triggers.
            static constexpr uint32 kTriggeredSets = 3;

            bool m_hands = false;
        };

        /**
         * S2171 `paladin-failed-spender-keeps-power`: the base's paladin with his Holy Power at 3. Steps 0 to 2:
         * Shield of the Righteous (53600) with a miss, a dodge and a parry forced for its hit roll; steps 3 to 5:
         * Templar's Verdict (85256) the same; step 6 is the read. Each step prints the Holy Power left. A strike its
         * target avoided spends none, whatever the avoidance.
         *
         * `failedSpenderKeepsPower`: `shield=<left after the miss>/<dodge>/<parry>,verdict=<the same>`. OK at
         * `shield=3/3/3,verdict=3/3/3`; at the old master a miss takes all of it and a dodge or a parry takes 1
         * (BUG: `shield=0/2/2,verdict=0/2/2`). INVALID when the spellbook refuses a cast or the armed outcome was not
         * taken by the cast's roll.
         */
        class PaladinFailedSpenderKeepsPower : public FailedStrikeBase
        {
        public:
            PaladinFailedSpenderKeepsPower()
                : FailedStrikeBase("paladin-failed-spender-keeps-power", 2171, "failedSpenderKeepsPower") {}

        protected:
            uint32 Count() const override { return kSteps; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel || k == kLastStep)
                {
                    return;
                }
                uint32 const spell = k < kThree ? kShieldOfTheRighteous : kTemplarsVerdict;
                Strike(st, k, *p, *camel, spell, kMaxHolyPower, Avoid(k % kThree), false, 0);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands)
                {
                    return "INVALID(his one-hander and shield did not hold; the gear notes name what he holds)";
                }
                if (!AllTaken(st, 0, kLastStep))
                {
                    return "INVALID(the spellbook refused a cast, or an armed outcome was not taken by the cast's "
                           "roll; the notes name the step)";
                }
                std::string const value = "shield=" + Row(st, 0, kThree, "after") + ",verdict=" +
                                          Row(st, kThree, kThree, "after");
                bool const ok = value == "shield=3/3/3,verdict=3/3/3";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a Shield of the Righteous or Templar's Verdict that misses, is dodged or is parried "
                       "costs no Holy Power (3 staged)";
            }

        private:
            static constexpr uint32 kThree = 3;
            static constexpr uint32 kSteps = 7;
            static constexpr uint32 kLastStep = 6;
        };

        /**
         * S2172 `paladin-failed-builder-pays-nothing`: the base's paladin with no Holy Power before each cast.
         * Steps 0 to 4: Crusader Strike (35395); steps 5 to 9: Hammer of the Righteous (53595); each as a hit, a
         * miss, a dodge, a parry and a hit with a partial block (the block roll a block); step 10 is the read. Each
         * step prints the Holy Power after it and, for the hammer, whether its wave (88263) went off. A builder that
         * its target avoided gives no Holy Power; a blocked hit that landed gives it.
         *
         * `failedBuilderPaysNothing`: `strike=<after each of the five>,hammer=<the same>,wave=<1 or 0 for each of the
         * hammer's five>`. OK at `strike=1/0/0/0/1,hammer=1/0/0/0/1,wave=1/0/0/0/1`; at the old master every cast
         * gives its Holy Power (BUG: `strike=1/1/1/1/1,hammer=1/1/1/1/1,wave=1/0/0/0/1`). INVALID when the spellbook
         * refuses a cast or an armed outcome was not taken by the cast's roll.
         */
        class PaladinFailedBuilderPaysNothing : public FailedStrikeBase
        {
        public:
            PaladinFailedBuilderPaysNothing()
                : FailedStrikeBase("paladin-failed-builder-pays-nothing", 2172, "failedBuilderPaysNothing") {}

        protected:
            uint32 Count() const override { return kSteps; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel || k == kLastStep)
                {
                    return;
                }
                uint32 const which = k % kFive;
                bool const hammer = k >= kFive;
                Combat::ForcedOutcome const outcome = which == 0 || which == 4
                                                          ? Combat::ForcedOutcome::Hit : Avoid(which - 1);
                Strike(st, k, *p, *camel, hammer ? kHammerOfTheRighteous : kCrusaderStrike, 0, outcome, which == 4,
                       hammer ? kHammerWave : 0);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands)
                {
                    return "INVALID(his one-hander and shield did not hold; the gear notes name what he holds)";
                }
                if (!AllTaken(st, 0, kLastStep))
                {
                    return "INVALID(the spellbook refused a cast, or an armed outcome was not taken by the cast's "
                           "roll; the notes name the step)";
                }
                std::string const value = "strike=" + Row(st, 0, kFive, "after") + ",hammer=" +
                                          Row(st, kFive, kFive, "after") + ",wave=" + Row(st, kFive, kFive, "wave");
                bool const ok = value == "strike=1/0/0/0/1,hammer=1/0/0/0/1,wave=1/0/0/0/1";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Crusader Strike and Hammer of the Righteous give their Holy Power only when the strike "
                       "lands, a partly blocked one included, and the hammer's wave follows a landed strike only";
            }

        private:
            static constexpr uint32 kFive = 5;
            static constexpr uint32 kSteps = 11;
            static constexpr uint32 kLastStep = 10;
        };
    }

    void RegisterPaladinFailedStrikeScenarios(Runner& r)
    {
        r.Register(new PaladinFailedSpenderKeepsPower());
        r.Register(new PaladinFailedBuilderPaysNothing());
    }
}
