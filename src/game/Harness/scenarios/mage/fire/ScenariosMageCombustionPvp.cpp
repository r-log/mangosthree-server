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

#include "Harness/scenarios/mage/MageScenarioHelpers.h"

#include <string>
#include <utility>
#include <vector>

#include "entities/unit/UnitCombat.h"

/**
 * @file ScenariosMageCombustionPvp.cpp
 * @brief Ignite's part of Combustion against a player with resilience (3573).
 */

namespace Harness
{
    using namespace MageScenarios;

    namespace
    {
        /**
         * S3573 `mage-combustion-resilience`: a staged Fire mage and a second level 85 player, both in free-for-all PvP.
         * One step, all by call: Precision on the mage, his Ignite (12654) on the other at kIgniteTick, Combustion
         * (11129) at him and its DoT's tick read; then the other gets kResilienceRating resilience, the DoT is removed
         * and Combustion cast again over the same Ignite.
         *
         * `combustionpvp=plain=<83853's tick without resilience>,resilient=<with it>,cut=<the resilience's cut of
         * 10000>`. OK when resilient is plain * 10000 / (10000 - cut), so that the ticks, which lose the cut, deal
         * Ignite's own damage; BUG when resilient equals plain.
         */
        class MageCombustionResilience : public MageFireProofScenario
        {
        public:
            MageCombustionResilience() : MageFireProofScenario("mage-combustion-resilience", 3573, "combustionPvp") {}

        protected:
            void AfterStage(Player& p) override
            {
                m_other = ObjectGuid();
                float const x = P0.x + TargetDistance();
                float const y = P0.y + kAcross;
                Player* other = SpawnPlayer(x, y, Ground(x, y, P0.z), 3.14159f);
                if (!other)
                {
                    m_rec.Note("the second player did not spawn");
                    return;
                }
                StagePlan plan;
                plan.level = 85;
                bool const staged = StagePlayer(*other, plan);
                m_other = other->GetObjectGuid();
                p.SetFFAPvP(true);
                other->SetFFAPvP(true);
                m_rec.Note(std::string("the second player ") + (staged ? "staged" : "not staged") +
                           "; his enemy: " + (p.IsHostileTo(other) ? "yes" : "no"));
            }

            std::vector<Step> Steps() const override { return { Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return ProofPrints({
                { 11129, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17867076534295 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 23 }, { "eff1.EffectBonusCoefficient", 1054582243 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 9 }, { "eff1.EffectRealPointsPerLevel", 1058642330 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                { 83853, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 12654: 49 fields, fnv ac3e5e56
                    { 12654, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                Player* const other = sPlayerRegistry.Find(m_other);
                if (k != 0 || atRead || !other)
                {
                    return;
                }
                p->CastSpell(p, kPrecision, true);
                int32 points = kIgniteTick;
                p->CastCustomSpell(other, kIgnite, &points, NULL, NULL, true);
                m_plain = Combust(*p, *other);
                other->ApplyRatingMod(CR_RESILIENCE_DAMAGE_TAKEN, kResilienceRating, true);
                other->Auras().RemoveAurasDueToSpell(kCombustionDot);
                p->Casting().RemoveSpellCooldown(kCombustion, true);   // the first cast left it on cooldown
                m_cut = int32(other->Combat().GetDamageReduction(10000));
                m_resilient = Combust(*p, *other);
                m_rec.Note("83853's tick " + std::to_string(m_plain) + " without resilience, " + std::to_string(m_resilient) +
                           " with a cut of " + std::to_string(m_cut) + " in 10000");
            }

            std::string Own(St const& st) const override
            {
                std::string const line = "combustionpvp=plain=" + std::to_string(m_plain) + ",resilient=" +
                                         std::to_string(m_resilient) + ",cut=" + std::to_string(m_cut);
                int32 const want = m_cut < 10000 ? int32(int64(m_plain) * 10000 / (10000 - m_cut)) : 0;
                bool const ok = st.steps.size() == 1 && m_plain > 0 && m_cut > 0 && m_resilient > m_plain &&
                                m_resilient >= want - 1 && m_resilient <= want + 1;
                return line + (ok ? "(OK: " : "(BUG: ") +
                       "Ignite's part of Combustion loses resilience once, as its hit did)";
            }

        private:
            static constexpr uint32 kIgnite = 12654;
            static constexpr uint32 kCombustion = 11129;
            static constexpr uint32 kCombustionDot = 83853;
            static constexpr int32 kIgniteTick = 2000;
            static constexpr int32 kResilienceRating = 1500;
            static constexpr float kAcross = 6.0f;
            static constexpr uint32 kStepMs = 1500;

            /// Casts Combustion at `other` and reads its DoT's tick; 0 when it did not land.
            static int32 Combust(Player& p, Player& other)
            {
                p.CastSpell(&other, kCombustion, true);
                Aura const* const dot = other.Auras().GetAura(kCombustionDot, EFFECT_INDEX_0);
                return dot ? dot->GetModifier()->m_amount : 0;
            }

            ObjectGuid m_other;
            int32 m_plain = 0;
            int32 m_resilient = 0;
            int32 m_cut = 0;
        };
    }

    void RegisterMageCombustionPvpScenarios(Runner& r)
    {
        r.Register(new MageCombustionResilience());
    }
}
