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

#include "Harness/StagedCasterScenario.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosShamanLavaFlowsSteal.cpp
 * @brief Spellsteal on Lava Flows' haste (3580).
 */

namespace Harness
{
    namespace
    {
        /**
         * S3580 `shaman-lava-flows-steal`: a level 85 mage and a Camel that holds Lava Flows' haste (65264) by call.
         * One step: the mage's Spellsteal (30449) at the Camel, triggered.
         *
         * `lavasteal=camel=<65264 before>/<after>,mage=<65264 on him after>`. OK at `camel=1/0,mage=0`; BUG at
         * `camel=1/1`.
         */
        class ShamanLavaFlowsSteal : public StagedCasterScenario
        {
        public:
            ShamanLavaFlowsSteal() : StagedCasterScenario("shaman-lava-flows-steal", 3580, "lavaSteal", CLASS_MAGE) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            std::vector<Step> Steps() const override { return { Wait(1500) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 65264: 26 fields, fnv b69eade3
                    { 65264, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 268435456 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 30449: 26 fields, fnv e66aa9d1
                    { 30449, { { "eff0.present", 1 }, { "eff0.Effect", 126 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // what every staged mage carries that can proc, and what it casts
                    // 79684: 26 fields, fnv 8068d7f8
                    { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79683: 26 fields, fnv 0d0f7f9c
                    { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71761: 26 fields, fnv 6b2bec1a
                    { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71757: 26 fields, fnv 73f2d232
                    { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (atRead || k != 0)
                {
                    return;
                }
                PutAura(target, 65264, target);
                m_before = target->Auras().HasAura(65264) ? 1 : 0;
                p->CastSpell(target, 30449, true);
                m_after = target->Auras().HasAura(65264) ? 1 : 0;
                m_mage = p->Auras().HasAura(65264) ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                std::string const value = "lavasteal=camel=" + std::to_string(m_before) + "/" + std::to_string(m_after) +
                                          ",mage=" + std::to_string(m_mage);
                bool const ok = st.steps.size() == 1 && m_before == 1 && m_after == 0 && m_mage == 0;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Spellsteal takes Lava Flows off and gives the mage nothing)";
            }

        private:
            int m_before = 0;
            int m_after = 0;
            int m_mage = 0;
        };
    }

    void RegisterShamanLavaFlowsStealScenarios(Runner& r)
    {
        r.Register(new ShamanLavaFlowsSteal());
    }
}
