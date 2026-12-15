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

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorHeavyRepercussions.cpp
 * @brief The scenario of Heavy Repercussions (1979): what Shield Block does to the damage of Shield Slam with each
 * rank of the talent.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Heavy Repercussions' two ranks (86894, 86896) and Shield Block (2565), as prints.py
        /// writes them from the client data; the Protection tree's own spells (Shield Slam 23922 among them) come from
        /// ProtectionPrints.
        std::vector<SpellPrint> const& HeavyRepercussionsPrints()
        {
            static std::vector<SpellPrint> const prints = ProtectionPrints(
            {
// 86894: 26 fields, fnv 9b703cf8
{ 86894, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86896: 26 fields, fnv a1791bda
{ 86896, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2565: 72 fields, fnv 646b01bf
{ 2565, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 51 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 2199023255552 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 253 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /**
         * S1979 `warrior-heavy-repercussions`: a level 85 human warrior in Defensive Stance, staged as a Protection
         * warrior (ProtectionPath(): Heavy Repercussions rank 2, 86896, a talent of its fifth tier), his one-hander
         * and shield in his hands and a Camel of level 85 three yards ahead, its armor taken to 0. Every cast is made
         * by call in the act of a wait, him and the Camel held in combat, the cooldown and the global cooldown off,
         * his rage full and a plain hit forced for the cast, his attack power read in the act:
         *  1. Shield Slam (23922) alone;
         *  2. Shield Block (2565);
         *  3. Shield Slam with Shield Block up (rank 2: +100% on the operation 12 of its mask, 0x1000);
         *  4. the rank-2 aura taken off by call and rank 1 (86894: +50%) put on him by call, he the caster, and Shield
         *     Block cast again (made ready first);
         *  5. Shield Slam with Shield Block up (rank 1).
         * Each Shield Slam is placed by `amount / factor - 0.6 x attack power` inside 1872 to 1968 (Shield Slam's
         * scaling: 1.706 at level 85 with variance 0.05, 1920 plus or minus 48; the share is the spell's
         * BonusCoefficient 0.6): the factor, among 1.00, 1.50 and 2.00, whose range holds it.
         *
         * `heavyRepercussions`: `alone=<the factor>,rank2=<the factor>,rank1=<the factor>`. OK at
         * `alone=1.00,rank2=2.00,rank1=1.50` on both trees (the talent's data alone: Shield Block's effect 1 holds the
         * damage operation on Shield Slam and the talent's operation raises it by its percent).
         */
        class WarriorHeavyRepercussions : public WarriorStrikeScenario
        {
        public:
            WarriorHeavyRepercussions()
                : WarriorStrikeScenario("warrior-heavy-repercussions", 1979, "heavyRepercussions") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ProtectionTalents(ProtectionPath());
            }

            // Block (107; taught at creation, listed so that a stage change cannot lose it) and Shield Block
            std::vector<uint32> KitSpells() const override { return { kBlockSpell, kShieldBlock }; }

            bool TakesDamage() const override { return true; }

            void AfterStage(Player& p) override
            {
                m_shield = GiveOneHandAndShield(p);
                m_stance = EnterStance(p, kDefensiveStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his one-hander and shield ") + (m_shield ? "held" : "not both held") +
                           ", Defensive Stance " + (m_stance ? "entered" : "not entered"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kPrepMs));
                for (uint32 k = kAloneStep; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kGapMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return HeavyRepercussionsPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || k == kPrepStep)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                p->RemoveAurasDueToSpell(kVengeanceBuff);
                if (k == kRankOneBlockStep)
                {
                    p->RemoveAurasDueToSpell(kRankTwo);
                    p->RemoveAurasDueToSpell(kShieldBlock);
                    PutAura(p, kRankOne, p);
                    m_rec.Note("Heavy Repercussions rank 2 taken off by call and rank 1 put on him, he the caster: " +
                               HolderOf(p, kRankOne));
                }
                HoldInCombat(*p, *camel);
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                reads["armorOff"] = NoArmor(*camel) ? 1 : 0;
                bool const block = k == kBlockStep || k == kRankOneBlockStep;
                uint32 const spell = block ? kShieldBlock : kShieldSlam;
                ReadyAgain(*p, spell);
                SetRage(*p, kRage);
                ForceCleanHit(*p);
                reads["ap"] = int64(std::llround(p->GetTotalAttackPowerValue(BASE_ATTACK)));
                reads["cast"] = int64(CastAsHandler(p, spell, camel, uint8(k + 1)));
                p->AttackStop();
                DropForced();
                reads["block"] = Holds(p, kShieldBlock);
                m_rec.Note("his " + U(spell) + " in step " + U(k + 1) + ": attack power " + std::to_string(reads["ap"]) +
                           ", cast " + std::to_string(reads["cast"]) + ", Shield Block " + std::to_string(reads["block"]) +
                           " on him");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                std::string const alone = FactorOf(kAloneStep, st);
                std::string const rankTwo = FactorOf(kRankTwoStep, st);
                std::string const rankOne = FactorOf(kRankOneStep, st);
                std::string const value = "alone=" + alone + ",rank2=" + rankTwo + ",rank1=" + rankOne;
                bool const staged = m_shield && m_stance && Kept(st, kAloneStep, "cast") == int64(kShieldSlam) &&
                                    Kept(st, kBlockStep, "cast") == int64(kShieldBlock) &&
                                    Kept(st, kRankTwoStep, "cast") == int64(kShieldSlam) &&
                                    Kept(st, kRankOneBlockStep, "cast") == int64(kShieldBlock) &&
                                    Kept(st, kRankOneStep, "cast") == int64(kShieldSlam) &&
                                    Kept(st, kRankTwoStep, "block") == 1 && Kept(st, kRankOneStep, "block") == 1 &&
                                    Kept(st, kAloneStep, "armorOff") == 1 && CastFailedResult(kAloneStep, kShieldSlam) < 0 &&
                                    CastFailedResult(kBlockStep, kShieldBlock) < 0 &&
                                    CastFailedResult(kRankTwoStep, kShieldSlam) < 0 &&
                                    CastFailedResult(kRankOneBlockStep, kShieldBlock) < 0 &&
                                    CastFailedResult(kRankOneStep, kShieldSlam) < 0;
                if (!staged)
                {
                    return value + "(INVALID: his staging or a cast did not hold as the scenario needs it; the notes name each "
                           "read)";
                }
                bool const ok = alone == "1.00" && rankTwo == "2.00" && rankOne == "1.50";
                std::string const detail =
                    "with Shield Block up Shield Slam's damage is raised by Heavy Repercussions' percent (rank 2 +100%, rank 1 "
                    "+50%, the data's operation 12 on Shield Block's mask), none without it; attack power read at " +
                    std::to_string(Kept(st, kAloneStep, "ap")) + ", " + std::to_string(Kept(st, kRankTwoStep, "ap")) + " and " +
                    std::to_string(Kept(st, kRankOneStep, "ap"));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kPrepStep, kAloneStep, kBlockStep, kRankTwoStep, kRankOneBlockStep, kRankOneStep,
                kSteps
            };

            /// The factor, `1.00`, `1.50` or `2.00`, by which the first damage log of Shield Slam in step k lies inside
            /// the data's range (`amount / factor - 0.6 x attack power` between 1872 and 1968, less two for the
            /// truncations and plus one for the share's float product); `off` when none does.
            std::string FactorOf(uint32 k, St const& st) const
            {
                std::vector<int64> const amounts = AmountsIn(k, kShieldSlam);
                if (amounts.empty() || amounts[0] <= 0)
                {
                    return "off";
                }
                double const share = kAttackPowerShare * double(Kept(st, k, "ap"));
                static char const* const names[] = { "1.00", "1.50", "2.00" };
                static double const factors[] = { 1.0, 1.5, 2.0 };
                for (size_t i = 0; i < sizeof(factors) / sizeof(factors[0]); ++i)
                {
                    double const excess = double(amounts[0]) / factors[i] - share;
                    if (excess >= kRangeLow - kTruncation && excess <= kRangeHigh + kFloatSlack)
                    {
                        return names[i];
                    }
                }
                return "off";
            }

            static constexpr uint32 kBlockSpell = 107;
            static constexpr uint32 kShieldSlam = 23922;
            static constexpr uint32 kShieldBlock = 2565;
            static constexpr uint32 kRankOne = 86894;               ///< +50% on Shield Block's mask
            static constexpr uint32 kRankTwo = 86896;               ///< +100%
            static constexpr uint32 kVengeanceBuff = 76691;
            static constexpr double kAttackPowerShare = 0.6;        ///< Shield Slam's Spell.BonusCoefficient
            static constexpr double kRangeLow = 1872.0;             ///< 1920 less 48: 1.706 times the level 85 scaling
            static constexpr double kRangeHigh = 1968.0;            ///< 1920 plus 48 (variance 0.05, half each way)
            static constexpr double kTruncation = 2.0;
            static constexpr double kFloatSlack = 1.0;
            static constexpr uint32 kCamelHealth = 3000000;
            static constexpr uint32 kRage = 1000;
            static constexpr uint32 kPrepMs = 500;
            static constexpr uint32 kGapMs = 1500;

            bool m_shield = false;
            bool m_stance = false;
        };
    }

    void RegisterWarriorHeavyRepercussionsScenarios(Runner& r)
    {
        r.Register(new WarriorHeavyRepercussions());
    }
}
