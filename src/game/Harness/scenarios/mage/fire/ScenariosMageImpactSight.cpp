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

#include <cmath>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosMageImpactSight.cpp
 * @brief Whose line of sight Impact's spread (12355) takes, the stunned target's or the mage's (3574).
 */

namespace Harness
{
    using namespace MageScenarios;

    namespace
    {
        /**
         * S3574 `mage-impact-sight`: a staged Fire mage on the plain, a pole beside him (the one of the Ring of Frost
         * scenario). Camel T stands kSide yards to the side of the pole and a Camel E behind it, seen from T and not from
         * the mage. One step: the mage's Ignite (12654) put on T by call, then Impact's spread (12355) cast at T.
         *
         * `impactsight=sight=<mage sees T>/<mage sees E>/<T sees E>,spread=<1 when E holds the mage's Ignite>`. OK
         * `sight=1/0/1,spread=1`; BUG `sight=1/0/1,spread=0` (E was looked at from the mage).
         */
        class MageImpactSight : public MageFireProofScenario
        {
        public:
            MageImpactSight() : MageFireProofScenario("mage-impact-sight", 3574, "impactSight") {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                float const x = P0.x + TargetDistance();
                Pt const t = Spot(0.0f, kSide);
                Pt const e = Spot(-kBehindYards, 0.0f);
                return { { t.x - x, t.y - P0.y }, { e.x - x, e.y - P0.y } };
            }

            std::vector<Step> Steps() const override { return { Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return ProofPrints({
                    // 12355: 49 fields, fnv 58da00a3
                    { 12355, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 32 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 12654: 49 fields, fnv ac3e5e56
                    { 12654, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (k != 0 || st.targets.size() < 3)
                {
                    return;
                }
                Creature* const t = p->GetMap()->GetAnyTypeCreature(st.targets[1]);
                Creature* const e = p->GetMap()->GetAnyTypeCreature(st.targets[2]);
                if (!t || !e)
                {
                    m_rec.Note("a Camel did not spawn");
                    return;
                }
                if (!atRead)
                {
                    m_sight = std::string(Sees(*p, *t) ? "1" : "0") + "/" + (Sees(*p, *e) ? "1" : "0") + "/" +
                              (Sees(*t, *e) ? "1" : "0");
                    int32 points = kIgniteTick;
                    p->CastCustomSpell(t, kIgnite, &points, NULL, NULL, true);
                    m_held = t->Auras().HasAura(kIgnite);
                    p->CastSpell(t, kSpread, true);
                    m_spread = e->Auras().GetSpellAuraHolder(kIgnite, p->GetObjectGuid()) ? 1 : 0;
                    m_rec.Note("sight " + m_sight + "; Ignite on T: " + (m_held ? "held" : "absent") + "; on E after the spread: " +
                               std::to_string(m_spread));
                }
            }

            std::string Own(St const& st) const override
            {
                std::string const line = "impactsight=sight=" + m_sight + ",spread=" + std::to_string(m_spread);
                bool const ok = st.steps.size() == 1 && m_held && m_sight == "1/0/1" && m_spread == 1;
                return line + (ok ? "(OK: " : "(BUG: ") +
                       "Impact's spread sees from the stunned target, so a unit behind the pole from the mage takes the Ignite)";
            }

        private:
            struct Pt
            {
                float x;
                float y;
            };

            static constexpr uint32 kIgnite = 12654;
            static constexpr uint32 kSpread = 12355;
            static constexpr int32 kIgniteTick = 500;
            static constexpr float kPoleX = -3112.07f;
            static constexpr float kPoleY = -234.49f;
            static constexpr float kPoleGap = 3.0f;
            static constexpr float kSide = 4.0f;                ///< T's yards off the pole's line
            static constexpr float kBehindYards = 6.0f;         ///< E's yards behind the pole's near side
            static constexpr uint32 kStepMs = 1500;

            /// `along` yards from the point kPoleGap yards off the pole's axis toward him, and `across` to the side.
            static Pt Spot(float along, float across)
            {
                float const dx = P0.x - kPoleX;
                float const dy = P0.y - kPoleY;
                float const length = std::sqrt(dx * dx + dy * dy);
                float const ux = dx / length;
                float const uy = dy / length;
                return { kPoleX + (kPoleGap + along) * ux - across * uy, kPoleY + (kPoleGap + along) * uy + across * ux };
            }

            static bool Sees(Unit const& from, Unit const& to)
            {
                return from.GetMap()->IsInLineOfSight(from.Where().X(), from.Where().Y(), from.Where().Z() + 2.0f,
                                                      to.Where().X(), to.Where().Y(), to.Where().Z() + 2.0f,
                                                      from.GetPhaseMask());
            }

            std::string m_sight = "none";
            bool m_held = false;
            int m_spread = 0;
        };
    }

    void RegisterMageImpactSightScenarios(Runner& r)
    {
        r.Register(new MageImpactSight());
    }
}
