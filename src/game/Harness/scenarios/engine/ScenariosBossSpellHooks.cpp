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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosBossSpellHooks.cpp
 * @brief The scenario of the script-effect hooks of the legacy boss spell scripts: Ulduar's water on a molten Iron
 * Construct (3320).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S3320 `engine-water-chills-construct`: a level 85 human warrior and an Iron Construct (33121) eight yards ahead
         * of him, spawned by the scenario's one step, its auras taken off, the flags that keep an idle construct from
         * being attacked cleared and Molten (62373) put on it. He casts Water (64503), triggered: its script effect
         * reaches the construct, whose spell script (spell_ulduar_water_effect) casts Chill (62381), and Chill turns
         * Molten into Brittle (62382).
         *
         * `water`: `brittle=<yes|no>,molten=<held|gone>`. OK at `brittle=yes,molten=gone`; BUG `brittle=no,molten=held`,
         * when the script's hook does not override the script effect of its base.
         */
        class EngineWaterChillsConstruct : public WarriorProofScenario
        {
        public:
            EngineWaterChillsConstruct() : WarriorProofScenario("engine-water-chills-construct", 3320, "water") {}

        protected:
            bool TakesDamage() const override { return true; }      // Molten's flames reach him while it is held

            std::vector<Step> Steps() const override
            {
                return { Wait(kReadMs) };
            }

            std::vector<SpellPrint> Prints() const override { return WarriorPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || !p)
                {
                    return;
                }
                if (atRead)
                {
                    Creature* construct = p->GetMap()->GetCreature(m_construct);
                    if (construct)
                    {
                        m_brittle = construct->Auras().HasAura(kBrittle);
                        m_molten = construct->Auras().HasAura(kMolten);
                        m_readIt = true;
                    }
                    return;
                }
                float const x = p->Where().X() + kYards;
                float const y = p->Where().Y();
                Creature* construct = SpawnTarget(kIronConstruct, kConstructLevel, x, y, p->Where().Z(), 3.14159f);
                if (!construct)
                {
                    return;
                }
                m_construct = construct->GetObjectGuid();
                construct->Auras().RemoveAllAuras();
                construct->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NOT_SELECTABLE | UNIT_FLAG_OOC_NOT_ATTACKABLE | UNIT_FLAG_PASSIVE);
                PutAura(construct, kMolten);
                m_rec.Note("the construct before the water: molten=" + std::string(construct->Auras().HasAura(kMolten) ? "yes" : "no"));
                p->CastSpell(p, kWater, true);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 1) || !m_readIt)
                {
                    return "BUG(the step did not run or the construct was not read)";
                }
                std::string const value = std::string("brittle=") + (m_brittle ? "yes" : "no") + ",molten=" + (m_molten ? "held" : "gone");
                bool const ok = m_brittle && !m_molten;
                return value + (ok ? "(OK: " : "(BUG: ") + "the water's script effect chills a molten construct, and Chill makes it Brittle)";
            }

        private:
            static constexpr uint32 kIronConstruct = 33121;
            static constexpr uint32 kConstructLevel = 80;
            static constexpr uint32 kWater = 64503;
            static constexpr uint32 kMolten = 62373;
            static constexpr uint32 kBrittle = 62382;
            static constexpr float kYards = 8.0f;
            static constexpr uint32 kReadMs = 500;

            ObjectGuid m_construct;
            bool m_readIt = false;
            bool m_brittle = false;
            bool m_molten = false;
        };
    }

    void RegisterBossSpellHooksScenarios(Runner& r)
    {
        r.Register(new EngineWaterChillsConstruct());
    }
}
