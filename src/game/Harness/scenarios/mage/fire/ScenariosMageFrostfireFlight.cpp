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

#include "combat/SpellBonus.h"
#include "spells/classes/mage/fire/FrostfireBolt.h"

/**
 * @file ScenariosMageFrostfireFlight.cpp
 * @brief Which multipliers Glyph of Frostfire's share takes its hit back by, when the target changes while the bolt
 * flies (3872).
 */

namespace Harness
{
    using namespace MageScenarios;

    namespace
    {
        /**
         * S3872 `mage-frostfire-flight`: a staged Fire mage with Glyph of Frostfire and Molten Fury 3 (86880) and a
         * Camel. One step, by call: a triggered Frostfire Bolt (44614), its damage reckoned at the cast, and at once,
         * before it lands, Curse of the Elements (1490, +8% damage taken) on the Camel and the Camel's health to 30%
         * (under Molten Fury's 35%). The health the hit takes and the glyph's tick are read.
         *
         * `frostfireflight`: `hit=<health the bolt took>,tick=<the glyph's tick before mastery>,want=<3% of the hit
         * over 4 ticks>`. OK when tick is want; BUG when the hit was divided by a curse or a low health it never met.
         */
        class MageFrostfireFlight : public MageFireProofScenario
        {
        public:
            MageFrostfireFlight() : MageFireProofScenario("mage-frostfire-flight", 3872, "frostfireFlight") {}

        protected:
            std::vector<uint32> Spells() const override { return { kFrostfireBolt }; }
            std::vector<uint32> Glyphs() const override { return { kGlyphSlot }; }

            std::vector<Step> Steps() const override { return { WaitRead(kStepMs, kReadMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return ProofPrints({
                    // 44614: 72 fields, fnv 0aade896
                    { 44614, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 628 }, { "eff1.EffectBonusCoefficient", 1064967340 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 103 }, { "eff1.EffectRealPointsPerLevel", 1081711002 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1005596799 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                    // 61205: 72 fields, fnv a41173db
                    { 61205, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17592186044416 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 17592186044416 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 1490: 72 fields, fnv 4bc3085d
                    { 1490, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", -45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (k != 0)
                {
                    return;
                }
                if (!atRead)
                {
                    p->CastSpell(p, kPrecision, true);
                    p->CastSpell(p, kMoltenFury, true);
                    int32 points = -100;                        // no crit
                    p->CastCustomSpell(p, kCritAura, &points, NULL, NULL, true);
                    p->CastSpell(target, kFrostfireBolt, true);
                    p->CastSpell(target, kCurse, true);
                    target->SetHealth(uint32(target->GetMaxHealth() * 0.3f));
                    m_before = target->GetHealth();
                    m_changed = target->Auras().HasAura(kCurse) && p->Auras().HasAura(kMoltenFury);
                    return;
                }
                m_hit = m_before - target->GetHealth();
                Aura const* const dot = target->Auras().GetAura(kFrostfireBolt, EFFECT_INDEX_2);
                m_tick = dot ? dot->GetTickAmountBeforeDone() : 0;
                m_under = target->Auras().HasAuraState(AURA_STATE_HEALTHLESS_35_PERCENT);
                m_rec.Note("the bolt took " + std::to_string(m_hit) + "; the glyph's tick " + std::to_string(m_tick));
            }

            std::string Own(St const& st) const override
            {
                int32 const want = Mage::FrostfireGlyphTick(m_hit, 3, 4, 1, 1.0f);
                std::string const line = "frostfireflight=hit=" + std::to_string(m_hit) + ",tick=" +
                                         std::to_string(m_tick) + ",want=" + std::to_string(want);
                if (!m_changed || !m_under)
                {
                    return line + "(INVALID: the curse, Molten Fury or the low health was not staged)";
                }
                bool const ok = st.steps.size() == 1 && want > 0 && m_tick == want;
                return line + (ok ? "(OK: " : "(BUG: ") + "the share takes the hit back by the multipliers the hit took)";
            }

        private:
            static constexpr uint32 kFrostfireBolt = 44614;
            static constexpr uint32 kGlyphSlot = 591;
            static constexpr uint32 kMoltenFury = 86880;
            static constexpr uint32 kCurse = 1490;
            static constexpr uint32 kStepMs = 3000;
            static constexpr uint32 kReadMs = 1500;

            uint32 m_before = 0;
            uint32 m_hit = 0;
            int32 m_tick = 0;
            bool m_changed = false;
            bool m_under = false;
        };
    }

    void RegisterMageFrostfireFlightScenarios(Runner& r)
    {
        r.Register(new MageFrostfireFlight());
    }
}
