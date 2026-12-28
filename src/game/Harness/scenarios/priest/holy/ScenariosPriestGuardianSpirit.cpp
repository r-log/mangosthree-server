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
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestGuardianSpirit.cpp
 * @brief The heal of Guardian Spirit's save, order 3006.
 */

namespace Harness
{
    namespace
    {
        /**
         * S3006 `priest-guardian-spirit-cap`: the save of a friend whose half health is more than twice the priest's.
         * Retail 4.3.4: Guardian Spirit heals "50% of their maximum health" and at most 200% of the priest's own
         * maximum health. Staged: a level 85 human priest, no talents; the Camel is his friend (his faction by call)
         * with kHealthMultiple times his maximum health and 1 health. Steps: a wait, at which Guardian Spirit (47788)
         * is put on the Camel as the GM aura command puts it with him as its caster and a blow of its health reaches
         * the save
         * (UnitCombat::CalculateDamageAbsorbAndResist), which casts 48153.
         *
         * `guardianCap`: `healPct=<the health the Camel gained, in percent of the priest's maximum health, rounded>,
         * spirit=<47788 held after, 1 or 0>`. OK when healPct=200,spirit=0; before the change the heal was
         * half of the Camel's maximum health (healPct=300).
         */
        class PriestGuardianSpiritCap : public StagedCasterScenario
        {
        public:
            PriestGuardianSpiritCap() : StagedCasterScenario("priest-guardian-spirit-cap", 3006, "guardianCap",
                CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            bool Heals() const override { return true; }
            std::vector<Step> Steps() const override { return { Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    { 47788, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 69 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (atRead || k != 0)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                target->setFaction(p->getFaction());
                target->SetMaxHealth(p->GetMaxHealth() * kHealthMultiple);
                target->SetHealth(1);
                PutAura(target, kGuardianSpirit, p);
                uint32 absorb = 0;
                uint32 resist = 0;
                target->Combat().CalculateDamageAbsorbAndResist(p, SPELL_SCHOOL_MASK_NORMAL, SPELL_DIRECT_DAMAGE, 1,
                                                              &absorb, &resist, false, false);
                int64 const gained = int64(target->GetHealth()) - 1;
                reads["pct"] = (gained * 100 + p->GetMaxHealth() / 2) / p->GetMaxHealth();
                reads["spirit"] = target->Auras().HasAura(kGuardianSpirit) ? 1 : 0;
                m_rec.Note("a blow of the Camel's 1 health under his " + U(kGuardianSpirit) + ": it gained " +
                           std::to_string(gained) + ", his maximum health " + U(p->GetMaxHealth()));
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.empty() || !st.seen[0].reads.count("pct"))
                {
                    return "BUG(step not run)";
                }
                std::map<std::string, int64> const& reads = st.seen[0].reads;
                std::string const line = "healPct=" + std::to_string(reads.at("pct")) +
                                         ",spirit=" + std::to_string(reads.at("spirit"));
                return line + (line == "healPct=200,spirit=0" ? "(OK: " : "(BUG: ") +
                       "wanted healPct=200,spirit=0: the save heals at most twice the priest's maximum health)";
            }

        private:
            static constexpr uint32 kGuardianSpirit = 47788;
            static constexpr uint32 kHealthMultiple = 6;
            static constexpr uint32 kStepMs = 2000;
        };
    }

    void RegisterPriestGuardianSpiritScenarios(Runner& r)
    {
        r.Register(new PriestGuardianSpiritCap());
    }
}
