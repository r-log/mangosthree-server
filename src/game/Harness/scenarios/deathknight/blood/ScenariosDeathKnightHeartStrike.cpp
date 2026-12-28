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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightHeartStrike.cpp
 * @brief The scenario of Heart Strike's share on its second and third target (2322).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2322 `deathknight-heart-strike-targets`: a two-hander and three Camels without armor in reach, one behind
         * the other across his front, so that Heart Strike's chain takes them in that order. It is cast triggered three
         * times, no critical strike, each Camel's loss in percent of the first one's: `clean`; `sick`, one disease of
         * his own on the second Camel; `dodge`, the second Camel dodging it; `first`, the first Camel dodging it, the
         * percents then of the clean cast's first loss.
         *
         * OK at `clean=100/75/56,sick=100/86/56,dodge=100/0/56,first=0/75/56`: each target takes the share of its place
         * in line, three quarters of the place before it, hit or not, and its own diseases count for it alone.
         */
        class DeathKnightHeartStrike : public DeathKnightProofScenario
        {
        public:
            DeathKnightHeartStrike()
                : DeathKnightProofScenario("deathknight-heart-strike-targets", 2322, "heartStrike") {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, 1.0f), std::make_pair(0.0f, 2.2f) };
            }

            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 55050: 72 fields, fnv 700d6d62
{ 55050, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 250 }, { "eff0.EffectChainAmplitude", 1061158912 }, { "eff0.EffectChainTargets", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 175 }, { "eff1.EffectChainAmplitude", 1061158912 }, { "eff1.EffectChainTargets", 3 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 25 }, { "eff2.EffectIndex", 2 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || st.targets.size() != kCamels)
                {
                    return;
                }
                Creature* camels[kCamels] = { Get(st.targets[0]), Get(st.targets[1]), Get(st.targets[2]) };
                if (!camels[0] || !camels[1] || !camels[2])
                {
                    return;
                }
                m_clean = Line(*p, camels, false, kNone);
                int64 const whole = m_first;                // the clean cast's loss of the first Camel
                m_sick = Line(*p, camels, true, kNone);
                m_dodge = Line(*p, camels, false, 1);
                m_missedFirst = Line(*p, camels, false, 0, whole);
                m_done = true;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_done)
                {
                    return "BUG(the step did not run)";
                }
                if (!m_hands)
                {
                    return "INVALID(his two-hander did not hold)";
                }
                std::string const value = "clean=" + m_clean + ",sick=" + m_sick + ",dodge=" + m_dodge +
                                          ",first=" + m_missedFirst;
                bool const ok = value == "clean=100/75/56,sick=100/86/56,dodge=100/0/56,first=0/75/56";
                std::string const detail = "Heart Strike's second target takes 75% and the third 56.25%, a disease "
                                           "raises its own target's share alone, and a dodged target keeps its place "
                                           "in line";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHeartStrike = 55050;
            static constexpr uint32 kBloodPlague = 55078;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kCamels = 3;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kNone = kCamels;        ///< no Camel dodges

            /// One Heart Strike at the first Camel, `dodger` of them dodging it: each Camel's loss in percent of
            /// `whole`, or of the first one's when `whole` is 0, joined by `/`.
            std::string Line(Player& p, Creature* const (&camels)[kCamels], bool sick, uint32 dodger, int64 whole = 0)
            {
                for (Creature* camel : camels)
                {
                    camel->Auras().RemoveAurasDueToSpell(kBloodPlague);
                    camel->SetMaxHealth(kCamelHealth);
                    camel->SetHealth(kCamelHealth);
                    NoArmor(*camel);
                }
                if (sick)
                {
                    DropForced();
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    p.CastSpell(camels[1], kBloodPlague, true);
                    NoArmor(*camels[1]);
                }
                HoldWeaponDamage(p);
                ReadyCast(p, kHeartStrike);
                DropForced();
                for (uint32 i = 0; i < kCamels; ++i)
                {
                    // the rolls are asked in the order of the targets
                    Force(p, Combat::ForcedRoll::SpecialHit,
                          i == dodger ? Combat::ForcedOutcome::Dodge : Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                p.CastSpell(camels[0], kHeartStrike, true);
                DropForced();
                p.Combat().AttackStop();
                std::vector<int64> lost;
                for (Creature* camel : camels)
                {
                    lost.push_back(int64(kCamelHealth) - int64(camel->GetHealth()));
                }
                m_rec.Note("Heart Strike's damage on the three Camels: " + Slashed(lost));
                m_first = lost[0];
                int64 const of = whole > 0 ? whole : lost[0];
                std::vector<int64> percent;
                for (int64 damage : lost)
                {
                    percent.push_back(of > 0 ? (damage * 100 + of / 2) / of : -1);
                }
                return Slashed(percent);
            }

            std::string m_clean, m_sick, m_dodge, m_missedFirst;
            int64 m_first = 0;                              ///< the last Line's loss of the first Camel
            bool m_hands = false;
            bool m_done = false;
        };
    }

    void RegisterDeathKnightHeartStrikeScenarios(Runner& r)
    {
        r.Register(new DeathKnightHeartStrike());
    }
}
