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
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightPestilence.cpp
 * @brief The scenario of Pestilence (2262): what spreads from the target, and at what share of the damage.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2262 `deathknight-pestilence`: the Camel ahead is the source and a second one stands 4 yards aside. In one
         * step, his attack power staged to 10000, Pestilence is cast five times: with diseases of his own on the source
         * (`own`, the second Camel's count of his diseases; `share`, its Blood Plague tick over the source's in
         * percent), again on the same two (`again`), with full-strength diseases of his own on both (`kept`, the second
         * Camel's tick over the source's), with diseases of another knight on the source (`other`, the second Camel's
         * count of any), and with his own diseases and Contagion 91319 (`contagion`, the share).
         *
         * OK at `own=2,share=50,again=50,kept=100,other=0,contagion=100`.
         */
        class DeathKnightPestilence : public DeathKnightProofScenario
        {
        public:
            DeathKnightPestilence()
                : DeathKnightProofScenario("deathknight-pestilence", 2262, "deathknightPestilence") {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, 4.0f) };
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 50842: 72 fields, fnv 0675e98b
{ 50842, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 52 }, { "eff1.ImplicitTarget_0", 47 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 13 }, { "eff2.EffectRadiusIndex_1", 13 }, { "eff2.ImplicitTarget_0", 87 }, { "eff2.ImplicitTarget_1", 16 }, { "eff2.EffectIndex", 2 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 91316: 49 fields, fnv c6a00bae
{ 91316, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 281474976710656 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags", 72057594037927936 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 91319: 49 fields, fnv 549b2f0a
{ 91319, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 281474976710656 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags", 72057594037927936 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 65142: 49 fields, fnv f1ec3a27
{ 65142, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 271 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags2", 2 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 40515 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 40515: 3 fields, fnv ca03f015
{ 40515, { { "eff0.present", 0 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                Creature* second = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                if (atRead || !p || !camel || !second)
                {
                    return;
                }
                Player* other = FriendCaster(CLASS_DEATH_KNIGHT);
                if (!other)
                {
                    return;
                }

                p->HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE,
                                      float(kAttackPower) - p->GetTotalAttackPowerValue(BASE_ATTACK), true);

                Clear(*camel);
                Clear(*second);
                m_held = PutDiseases(*p, *camel);
                m_whole = AmountOf(*camel, kBloodPlague, EFFECT_INDEX_0, p->GetObjectGuid());
                Spread(*p, *camel);
                m_own = OwnCount(*p, *second);
                m_share = Share(*p, *camel, *second);
                Spread(*p, *camel);
                m_again = Share(*p, *camel, *second);

                Clear(*camel);
                Clear(*second);
                m_held += PutDiseases(*p, *camel);
                m_held += PutDiseases(*p, *second);
                Spread(*p, *camel);
                m_kept = Share(*p, *camel, *second);

                Clear(*camel);
                Clear(*second);
                m_held += PutDiseases(*other, *camel);
                Spread(*p, *camel);
                m_other = (second->Auras().HasAura(kBloodPlague) ? 1 : 0) +
                          (second->Auras().HasAura(kFrostFever) ? 1 : 0);

                Clear(*camel);
                Clear(*second);
                PutAura(p, kContagion, p);
                m_held += PutDiseases(*p, *camel);
                Spread(*p, *camel);
                m_contagion = Share(*p, *camel, *second);
                p->Auras().RemoveAurasDueToSpell(kContagion);
                Clear(*camel);
                Clear(*second);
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
                if (m_held != 10)
                {
                    return "INVALID(a disease did not stand before a spread)";
                }
                if (m_whole < 100)
                {
                    return "INVALID(his Blood Plague tick is too small to read the share)";
                }
                std::string const value = "own=" + std::to_string(m_own) + ",share=" + std::to_string(m_share) +
                                          ",again=" + std::to_string(m_again) + ",kept=" + std::to_string(m_kept) +
                                          ",other=" + std::to_string(m_other) +
                                          ",contagion=" + std::to_string(m_contagion);
                bool const ok = m_own == 2 && m_share == 50 && m_again == 50 && m_kept == 100 && m_other == 0 &&
                                m_contagion == 100;
                std::string const detail = "Pestilence spreads his own diseases at half the damage, Contagion at all "
                                           "of it, another knight's not at all, a stronger one of his stays";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kPestilence = 50842;
            static constexpr uint32 kBloodPlague = 55078;
            static constexpr uint32 kFrostFever = 55095;
            static constexpr uint32 kContagion = 91319;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kAttackPower = 10000;
            static constexpr uint32 kArmedHits = 8;
            static constexpr size_t kSteps = 1;

            static void Clear(Unit& camel)
            {
                camel.Auras().RemoveAurasDueToSpell(kBloodPlague);
                camel.Auras().RemoveAurasDueToSpell(kFrostFever);
            }

            static void ArmHits(Unit const& caster)
            {
                for (uint32 n = 0; n < kArmedHits; ++n)
                {
                    Force(caster, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(caster, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                }
            }

            /// Pestilence cast at the source, triggered, every hit armed to land.
            static void Spread(Player& p, Creature& source)
            {
                ReadyCast(p, kPestilence);
                DropForced();
                ArmHits(p);
                p.CastSpell(&source, kPestilence, true);
                DropForced();
                p.Combat().AttackStop();
            }

            static int64 OwnCount(Player const& p, Unit const& unit)
            {
                int64 count = 0;
                for (uint32 disease : { kBloodPlague, kFrostFever })
                {
                    count += unit.Auras().GetSpellAuraHolder(disease, p.GetObjectGuid()) ? 1 : 0;
                }
                return count;
            }

            /// The Blood Plague tick on `copy` over the one on `source` in percent; -1 when either is missing.
            static int64 Share(Player const& p, Unit const& source, Unit const& copy)
            {
                int64 const whole = AmountOf(source, kBloodPlague, EFFECT_INDEX_0, p.GetObjectGuid());
                int64 const part = AmountOf(copy, kBloodPlague, EFFECT_INDEX_0, p.GetObjectGuid());
                return whole > 0 && part >= 0 ? (part * 100 + whole / 2) / whole : -1;
            }

            uint32 m_held = 0;
            int64 m_own = -1;
            int64 m_share = -1;
            int64 m_again = -1;
            int64 m_kept = -1;
            int64 m_whole = -1;
            int64 m_other = -1;
            int64 m_contagion = -1;
            bool m_done = false;
        };
    }

    void RegisterDeathKnightPestilenceScenarios(Runner& r)
    {
        r.Register(new DeathKnightPestilence());
    }
}
