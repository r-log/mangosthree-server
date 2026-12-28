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
#include "combat/ThreatManager.h"
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitCombat.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestBindingHeal.cpp
 * @brief The priest's Binding Heal scenarios: order 3671, the threat its heal of the priest gives, and order 3673, the
 * refusal of a cast at himself.
 */

namespace Harness
{
    namespace
    {
        /**
         * S3671 `priest-binding-heal`: Binding Heal (32546) is a low-threat heal: a healed point gives a quarter of a
         * point of threat (half of the half a normal heal gives), by the world's `spell_threat` row. Staged: a level 85
         * human priest, the Camel with him on its threat list (by call), a second Camel of his faction. His health set
         * to a quarter, he casts Binding Heal at the second Camel; 2 s later the threat the first Camel holds for him
         * and his health are read against what they were at the cast.
         *
         * `bindingHeal`: `threat=<the threat added, in percent of the health he gained>`. OK from 20 to 27 (half of the
         * healing is 50).
         */
        class PriestBindingHealThreat : public StagedCasterScenario
        {
        public:
            PriestBindingHealThreat()
                : StagedCasterScenario("priest-binding-heal", 3671, "bindingHeal", CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            std::vector<uint32> Spells() const override { return { kBindingHeal }; }
            bool Heals() const override { return true; }

            std::vector<std::pair<float, float> > ExtraTargets() const override { return { { -4.0f, 3.0f } }; }

            std::vector<Step> Steps() const override { return { Wait(kCastMs), Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override { return std::vector<SpellPrint>(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (atRead || k >= kSteps || !target)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == 0)
                {
                    Creature* friendly = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                    if (!friendly)
                    {
                        m_rec.Note("no second Camel");
                        return;
                    }
                    friendly->setFaction(p->getFaction());
                    target->Combat().AddThreat(p, 1000.0f);
                    p->Combat().SetInCombatState(false);
                    p->SetHealth(p->GetMaxHealth() / 4);
                    m_health = p->GetHealth();
                    m_threat = target->Combat().GetThreatManager().getThreat(p);
                    CastAsHandler(p, kBindingHeal, friendly, 1);
                    return;
                }
                int64 const gained = int64(p->GetHealth()) - int64(m_health);
                float const added = target->Combat().GetThreatManager().getThreat(p) - m_threat;
                reads["percent"] = gained > 0 ? int64(added * 100.0f / float(gained) + 0.5f) : -1;
                m_rec.Note("his health gained " + std::to_string(gained) + ", the Camel's threat on him rose " +
                           std::to_string(int64(added)));
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.size() != kSteps)
                {
                    return "BUG(steps missing)";
                }
                std::map<std::string, int64> const& reads = st.seen[1].reads;
                int64 const percent = reads.count("percent") ? reads.at("percent") : -1;
                bool const ok = percent >= 20 && percent <= 27;
                return "threat=" + std::to_string(percent) + (ok ? "(OK: " : "(BUG: ") +
                       "wanted a quarter of the health gained, 25 percent)";
            }

        private:
            static constexpr uint32 kBindingHeal = 32546;
            static constexpr uint32 kCastMs = 3000;
            static constexpr uint32 kStepMs = 1000;
            static constexpr size_t kSteps = 2;

            uint32 m_health = 0;                ///< his health at the cast
            float m_threat = 0.0f;              ///< the Camel's threat on him at the cast
        };

        /**
         * S3673 `priest-binding-heal-self`: Binding Heal (32546) may not be aimed at the caster. Staged: a level 85
         * human priest, his health set to a quarter. He casts Binding Heal at himself; 3 s later his health is read
         * against what it was at the cast.
         *
         * `selfHeal`: `healed=<yes when he gained 1000 health or more, no else>`. OK at healed=no.
         */
        class PriestBindingHealSelf : public StagedCasterScenario
        {
        public:
            PriestBindingHealSelf()
                : StagedCasterScenario("priest-binding-heal-self", 3673, "selfHeal", CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            std::vector<uint32> Spells() const override { return { 32546 }; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override { return { Wait(3000), Wait(1000) }; }

            std::vector<SpellPrint> Prints() const override { return std::vector<SpellPrint>(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (atRead || k >= 2)
                {
                    return;
                }
                if (k == 0)
                {
                    p->Combat().SetInCombatState(false);
                    p->SetHealth(p->GetMaxHealth() / 4);
                    m_health = p->GetHealth();
                    CastAsHandler(p, 32546, p, 1);
                    return;
                }
                int64 const gained = int64(p->GetHealth()) - int64(m_health);
                st.seen[k].reads["gained"] = gained;
                m_rec.Note("his health gained " + std::to_string(gained));
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.size() != 2 || !st.seen[1].reads.count("gained"))
                {
                    return "BUG(steps missing)";
                }
                bool const healed = st.seen[1].reads.at("gained") >= 1000;
                return std::string("healed=") + (healed ? "yes" : "no") + (healed ? "(BUG: " : "(OK: ") +
                       "a Binding Heal at himself is refused)";
            }

        private:
            uint32 m_health = 0;                ///< his health at the cast
        };
    }

    void RegisterPriestBindingHealScenarios(Runner& r)
    {
        r.Register(new PriestBindingHealThreat());
        r.Register(new PriestBindingHealSelf());
    }
}
