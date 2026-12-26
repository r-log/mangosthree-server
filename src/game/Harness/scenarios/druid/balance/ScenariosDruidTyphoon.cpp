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
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidTyphoon.cpp
 * @brief Glyph of Typhoon (2449): the wind hurts and dazes and throws nobody back.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2449 `druid-glyph-of-typhoon`: a level 85 druid casts Typhoon (50516, triggered) at a Camel 8 yards off,
         * without and then with Glyph of Typhoon (62135). For each, `thrown` when the Camel moved more than 3 yards and
         * `stands` when not, `dazed` when it holds the wind (61391) and `unharmed` or `hit` for the wind's damage line.
         *
         * OK at `bare=thrown:dazed:hit,glyph=stands:dazed:hit`. BUG with the glyph throwing as before:
         * `bare=thrown:dazed:hit,glyph=thrown:dazed:hit`.
         */
        class DruidGlyphOfTyphoon : public DruidProofScenario
        {
        public:
            DruidGlyphOfTyphoon() : DruidProofScenario("druid-glyph-of-typhoon", 2449, "druidGlyphOfTyphoon") {}

        protected:
            float TargetDistance() const override { return 8.0f; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(3000, 2000));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 50516: 49 fields, fnv 36aba3d1
{ 50516, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.EffectRadiusIndex_1", 10 }, { "eff0.ImplicitTarget_0", 89 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBasePoints", 400 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 61391 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 61391: 72 fields, fnv 74ef31d4
{ 61391, { { "eff0.present", 1 }, { "eff0.Effect", 98 }, { "eff0.EffectBasePoints", 70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 150 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.ImplicitTarget_0", 104 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 400 }, { "eff1.EffectBonusCoefficient", 1040254501 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 10 }, { "eff1.ImplicitTarget_0", 104 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 33 }, { "eff2.EffectBasePoints", -50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMechanic", 11 }, { "eff2.EffectRadiusIndex_0", 10 }, { "eff2.ImplicitTarget_0", 104 }, { "eff2.EffectIndex", 2 } } },
// 62135: 49 fields, fnv d7832d15
{ 62135, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 72057594037927936 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 6 }, { "eff1.EffectSpellClassMask.Flags", 72057594037927936 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || k >= kSteps || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["thrown"] = camel->Where().WithinDist(Geometry::Vector3(m_x, m_y, m_z), 3.0f) ? 0 : 1;
                    reads["dazed"] = Holds(camel, kWind);
                    reads["hit"] = HitsSince(m_rec, m_from, kWind) ? 1 : 0;
                    return;
                }
                if (k == 0)
                {
                    p->Combat().m_modSpellHitChance += 100.0f;      // no wind misses a level 85 Camel
                    m_x = camel->Where().X();
                    m_y = camel->Where().Y();
                    m_z = camel->Where().Z();
                }
                else
                {
                    camel->Auras().RemoveAurasDueToSpell(kWind);
                    camel->NearTeleportTo(m_x, m_y, m_z, camel->Where().Facing());
                    p->CastSpell(p, kGlyph, true);
                    reads["glyph"] = Holds(p, kGlyph);
                }
                ReadyAgain(*p, kTyphoon);
                m_from = m_rec.Packets().size();
                p->CastSpell(p, kTyphoon, true);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || Kept(st, 1, "glyph") != 1)
                {
                    return "INVALID(the steps did not all run, or the glyph did not hold)";
                }
                std::string const value = "bare=" + Wind(st, 0) + ",glyph=" + Wind(st, 1);
                return value + (value == "bare=thrown:dazed:hit,glyph=stands:dazed:hit" ? "(OK: " : "(BUG: ") +
                       "the glyph takes the knock back away and leaves the damage and the daze)";
            }

        private:
            static constexpr uint32 kTyphoon = 50516;
            static constexpr uint32 kWind = 61391;
            static constexpr uint32 kGlyph = 62135;
            static constexpr size_t kSteps = 2;

            static std::string Wind(St const& st, uint32 k)
            {
                return std::string(Kept(st, k, "thrown") == 1 ? "thrown" : "stands") + ":" +
                       (Kept(st, k, "dazed") == 1 ? "dazed" : "clear") + ":" +
                       (Kept(st, k, "hit") == 1 ? "hit" : "unharmed");
            }

            float m_x = 0.0f;
            float m_y = 0.0f;
            float m_z = 0.0f;
            size_t m_from = 0;
        };
    }

    void RegisterDruidTyphoonScenarios(Runner& r)
    {
        r.Register(new DruidGlyphOfTyphoon());
    }
}
