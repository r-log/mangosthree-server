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

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightDiseases.cpp
 * @brief The scenarios of the strikes that hit harder for each of the knight's own diseases (2260, 2261).
 */

namespace Harness
{
    namespace
    {
        /// What the two scenarios share: one strike at the Camel, cast triggered, its damage read as the health lost.
        class DeathKnightStrikeProof : public DeathKnightProofScenario
        {
        public:
            DeathKnightStrikeProof(char const* name, int order, char const* ownCategory)
                : DeathKnightProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kBloodPlague = 55078;
            static constexpr uint32 kFrostFever = 55095;
            static constexpr uint32 kCamelHealth = 50000000;

            /// The diseases off the Camel, then `count` of them put on by `owner` (0, 1 Blood Plague, 2 both), each
            /// cast armed to hit.
            static void Diseased(Unit& camel, Unit& owner, uint32 count)
            {
                camel.Auras().RemoveAurasDueToSpell(kBloodPlague);
                camel.Auras().RemoveAurasDueToSpell(kFrostFever);
                if (count == 1)
                {
                    DropForced();
                    Force(owner, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    owner.CastSpell(&camel, kBloodPlague, true);
                    DropForced();
                }
                else if (count == 2)
                {
                    PutDiseases(owner, camel);
                }
            }

            /// The damage of the strike `spell` of `p` on the Camel: its armor off, a plain hit armed, the weapon
            /// damage held, the runes ready, then what the Camel lost.
            static int64 Strike(Player& p, Creature& camel, uint32 spell, WeaponAttackType hand = BASE_ATTACK)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                NoArmor(camel);
                HoldWeaponDamage(p, hand);
                ReadyCast(p, spell);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, spell, true);
                DropForced();
                p.Combat().AttackStop();
                return int64(kCamelHealth) - int64(camel.GetHealth());
            }

            /// `value` over `base` in percent, to the nearest whole number; -1 when the base strike dealt nothing.
            static int64 Percent(int64 value, int64 base)
            {
                return base > 0 ? (value * 100 + base / 2) / base : -1;
            }
        };

        /**
         * S2260 `deathknight-disease-strikes`: Blood Strike, Obliterate and Heart Strike with 0, 1 and 2 diseases of
         * the knight's own, then Blood Strike with two diseases of another knight, each over the strike with no
         * disease. The diseases are put again before every strike (Obliterate takes them off on the old code).
         *
         * OK at `blood=100/113/125,oblit=100/113/125,heart=100/115/130,other=100` (112 passes for 113).
         */
        class DeathKnightDiseaseStrikes : public DeathKnightStrikeProof
        {
        public:
            DeathKnightDiseaseStrikes()
                : DeathKnightStrikeProof("deathknight-disease-strikes", 2260, "deathknightDiseaseStrikes") {}

        protected:
            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 45902: 72 fields, fnv e4565b32
{ 45902, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 260 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 125 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 25 }, { "eff2.EffectIndex", 2 } } },
// 49020: 72 fields, fnv 50e56a9c
{ 49020, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 55050: 72 fields, fnv 700d6d62
{ 55050, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 250 }, { "eff0.EffectChainAmplitude", 1061158912 }, { "eff0.EffectChainTargets", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 175 }, { "eff1.EffectChainAmplitude", 1061158912 }, { "eff1.EffectChainTargets", 3 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 25 }, { "eff2.EffectIndex", 2 } } },
// 50463: 49 fields, fnv 5edfbcc1
{ 50463, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 58 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                Player* other = FriendCaster(CLASS_DEATH_KNIGHT);
                if (!other)
                {
                    return;
                }
                uint32 const strikes[] = { kBloodStrike, kObliterate, kHeartStrike };
                for (uint32 s = 0; s < 3; ++s)
                {
                    int64 base = 0;
                    for (uint32 count = 0; count < 3; ++count)
                    {
                        Diseased(*camel, *p, count);
                        int64 const damage = Strike(*p, *camel, strikes[s]);
                        base = count == 0 ? damage : base;
                        m_percent[s][count] = Percent(damage, base);
                        m_rec.Note("strike " + U(strikes[s]) + " with " + U(count) + " of his diseases: " +
                                   std::to_string(damage));
                    }
                }
                Diseased(*camel, *p, 0);
                int64 const clean = Strike(*p, *camel, kBloodStrike);
                Diseased(*camel, *other, 2);
                m_other = Percent(Strike(*p, *camel, kBloodStrike), clean);
                Diseased(*camel, *p, 0);
                GroupBreak(*p);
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
                std::string const value = "blood=" + Slashed(Row(0)) + ",oblit=" + Slashed(Row(1)) + ",heart=" +
                                          Slashed(Row(2)) + ",other=" + std::to_string(m_other);
                bool const ok = Near(m_percent[0][1], 113) && m_percent[0][2] == 125 && Near(m_percent[1][1], 113) &&
                                m_percent[1][2] == 125 && m_percent[2][1] == 115 && m_percent[2][2] == 130 &&
                                m_other == 100;
                std::string const detail = "Blood Strike and Obliterate gain 12.5% for each of his diseases, Heart "
                                           "Strike 15%, another knight's none";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBloodStrike = 45902;
            static constexpr uint32 kObliterate = 49020;
            static constexpr uint32 kHeartStrike = 55050;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            std::vector<int64> Row(uint32 s) const
            {
                return { m_percent[s][0], m_percent[s][1], m_percent[s][2] };
            }

            /// 112.5 may print as 112 or 113.
            static bool Near(int64 value, int64 wanted) { return value == wanted || value == wanted - 1; }

            int64 m_percent[3][3] = {};
            int64 m_other = -1;
            bool m_hands = false;
            bool m_done = false;
        };

        /**
         * S2261 `deathknight-disease-off-hand`: the off-hand strikes of Blood Strike and Obliterate, cast triggered
         * with a one-hander in each hand, with two diseases of his own over none.
         *
         * OK at `blood=125,oblit=125`.
         */
        class DeathKnightDiseaseOffHand : public DeathKnightStrikeProof
        {
        public:
            DeathKnightDiseaseOffHand()
                : DeathKnightStrikeProof("deathknight-disease-off-hand", 2261, "deathknightDiseaseOffHand") {}

        protected:
            void AfterStage(Player& p) override
            {
                m_hands = GiveDualWield(p);
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 66215: 72 fields, fnv 1a888652
{ 66215, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 130 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 125 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 66198: 72 fields, fnv 051c2b31
{ 66198, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 124 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                uint32 const strikes[] = { kBloodStrikeOff, kObliterateOff };
                for (uint32 s = 0; s < 2; ++s)
                {
                    Diseased(*camel, *p, 0);
                    int64 const clean = Strike(*p, *camel, strikes[s], OFF_ATTACK);
                    Diseased(*camel, *p, 2);
                    int64 const two = Strike(*p, *camel, strikes[s], OFF_ATTACK);
                    m_percent[s] = Percent(two, clean);
                    m_rec.Note("off-hand strike " + U(strikes[s]) + ": " + std::to_string(clean) + " clean, " +
                               std::to_string(two) + " with two diseases");
                }
                Diseased(*camel, *p, 0);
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
                    return "INVALID(his two one-handers did not hold)";
                }
                std::string const value = "blood=" + std::to_string(m_percent[0]) + ",oblit=" +
                                          std::to_string(m_percent[1]);
                bool const ok = m_percent[0] == 125 && m_percent[1] == 125;
                std::string const detail = "the off-hand strikes gain 12.5% for each of his diseases";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBloodStrikeOff = 66215;
            static constexpr uint32 kObliterateOff = 66198;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            int64 m_percent[2] = { -1, -1 };
            bool m_hands = false;
            bool m_done = false;
        };
    }

    void RegisterDeathKnightDiseasesScenarios(Runner& r)
    {
        r.Register(new DeathKnightDiseaseStrikes());
        r.Register(new DeathKnightDiseaseOffHand());
    }
}
