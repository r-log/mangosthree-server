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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"

#include <cmath>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidFeralAggression.cpp
 * @brief Feral Aggression (2486): Faerie Fire (Feral) puts on 2 or 3 stacks of Faerie Fire in one cast.
 */

namespace Harness
{
    namespace
    {
        std::vector<SpellPrint> const& FeralAggressionPrints()
        {
            static std::vector<SpellPrint> const prints = DruidPrints(
            {
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16857: 26 fields, fnv c80073e3
{ 16857, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 91565 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 60089: 26 fields, fnv 99be4f0b
{ 60089, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1108082688 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91565: 49 fields, fnv f0db3011
{ 91565, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 25 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 16858: 49 fields, fnv baf9669d
{ 16858, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags2", 536870912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 8388608 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 16859: 49 fields, fnv b837f092
{ 16859, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags2", 536870912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 8388608 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 17002: 49 fields, fnv 3b176d67
{ 17002, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84840: 26 fields, fnv 2a1aaa36
{ 84840, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76691: 72 fields, fnv 86c7b8fe
{ 76691, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 31 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 124 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /**
         * S2486 `druid-feral-aggression`: a level 85 night elf druid of the Feral tree in Cat Form casts Faerie Fire
         * (Feral) (16857) at the Camel, its magic hit forced to land, and reads the stacks of Faerie Fire (91565):
         *  - once without Feral Aggression (`none`);
         *  - twice with its first rank (16858), from no stack (`rank1`, the stacks after each cast);
         *  - once with its second rank (16859), from no stack (`rank2`), and the change of the Camel's armor in percent
         *    (`armor`).
         *
         * OK at `none=1,rank1=2/3,rank2=3,armor=-12`: the client's text of the talent ("causes Faerie Fire (Feral) to
         * apply 2 / 3 stacks of the Faerie Fire effect when cast"), 4% armor a stack, 3 stacks at most. A tree without
         * the rule reads `none=1,rank1=1/2,rank2=1,armor=-4`.
         */
        class DruidFeralAggression : public DruidProofScenario
        {
        public:
            DruidFeralAggression()
                : DruidProofScenario("druid-feral-aggression", 2486, "druidFeralAggression") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kFaerieFireFeral }; }
            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kFeral); }
            bool TakesDamage() const override { return true; }
            std::vector<SpellPrint> Prints() const override { return FeralAggressionPrints(); }
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0 || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                m_staged = EnterForm(*p, kCat);
                uint32 const bare = camel->GetArmor();
                m_none = Cast(*p, *camel);

                camel->Auras().RemoveAurasDueToSpell(kFaerieFire);
                p->learnSpell(kRankOne, false);
                m_staged = p->Auras().HasAura(kRankOne) && m_staged;
                m_first = Cast(*p, *camel);
                m_second = Cast(*p, *camel);

                camel->Auras().RemoveAurasDueToSpell(kFaerieFire);
                p->removeSpell(kRankOne, false, false);
                p->learnSpell(kRankTwo, false);
                m_staged = p->Auras().HasAura(kRankTwo) && !p->Auras().HasAura(kRankOne) && m_staged;
                m_staged = camel->GetArmor() == bare && bare && m_staged;
                m_third = Cast(*p, *camel);
                m_armor = bare ? int64(std::llround((double(camel->GetArmor()) - double(bare)) * 100.0 / bare)) : 0;
                m_rec.Note("the Camel's armor " + U(bare) + " bare, " + U(camel->GetArmor()) + " at the end");
                m_done = true;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1) || !m_done)
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged || !m_none)
                {
                    return "INVALID(Cat Form, a rank, the Camel's armor or the first Faerie Fire did not hold)";
                }
                std::string const value = "none=" + std::to_string(m_none) + ",rank1=" +
                                          Slashed({ m_first, m_second }) + ",rank2=" + std::to_string(m_third) +
                                          ",armor=" + std::to_string(m_armor);
                bool const ok = value == "none=1,rank1=2/3,rank2=3,armor=-12";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Feral Aggression's Faerie Fire (Feral) puts on 2 or 3 stacks in one cast)";
            }

        private:
            static constexpr uint32 kFaerieFireFeral = 16857;
            static constexpr uint32 kFaerieFire = 91565;
            static constexpr uint32 kRankOne = 16858;
            static constexpr uint32 kRankTwo = 16859;
            static constexpr uint32 kActMs = 1500;

            /// One Faerie Fire (Feral) at the Camel, its magic hit forced to land; the stacks of Faerie Fire it holds
            /// afterwards, 0 without it.
            static int64 Cast(Player& p, Creature& camel)
            {
                ReadyAgain(p, kFaerieFireFeral);
                DropForced();
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, kFaerieFireFeral, true);
                DropForced();
                p.Combat().AttackStop();
                SpellAuraHolder const* holder = camel.Auras().GetSpellAuraHolder(kFaerieFire);
                return holder ? int64(holder->GetStackAmount()) : 0;
            }

            int64 m_none = -1;
            int64 m_first = -1;
            int64 m_second = -1;
            int64 m_third = -1;
            int64 m_armor = 0;
            bool m_staged = false;
            bool m_done = false;
        };
    }

    void RegisterDruidFeralAggressionScenarios(Runner& r)
    {
        r.Register(new DruidFeralAggression());
    }
}
