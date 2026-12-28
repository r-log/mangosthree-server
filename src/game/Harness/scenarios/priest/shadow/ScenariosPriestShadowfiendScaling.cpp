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
#include "entities/creature/Pet.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"
#include "spells/auras/SpellAuras.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestShadowfiendScaling.cpp
 * @brief The priest's Shadowfiend crit scenario, order 3674.
 */

namespace Harness
{
    namespace
    {
        /**
         * S3674 `priest-shadowfiend-crit`: the Shadowfiend takes its priest's crit, by Priest Pet Scaling 05 (89962).
         * Staged: a level 85 human priest and a Camel. He casts Shadowfiend (34433) at the Camel; 1 s later the fiend's
         * 89962 is read against the priest's shadow spell crit.
         *
         * `fiendCrit`: `aura=<89962's effect 0 amount on the fiend; -1 for none>,his=<his shadow spell crit, whole>`.
         * OK when the two are equal and above 0.
         */
        class PriestShadowfiendCrit : public StagedCasterScenario
        {
        public:
            PriestShadowfiendCrit()
                : StagedCasterScenario("priest-shadowfiend-crit", 3674, "fiendCrit", CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            std::vector<uint32> Spells() const override { return { kShadowfiend }; }

            std::vector<Step> Steps() const override { return { Wait(kStepMs), Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override { return std::vector<SpellPrint>(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (atRead || k >= 2 || !target)
                {
                    return;
                }
                if (k == 0)
                {
                    CastAsHandler(p, kShadowfiend, target, 1);
                    return;
                }
                Pet* fiend = p->GetPet() && p->GetPet()->GetEntry() == kFiend ? p->GetPet() : NULL;
                SpellAuraHolder* holder = fiend ? fiend->Auras().GetSpellAuraHolder(kScaling) : NULL;
                Aura* crit = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["aura"] = crit ? crit->GetModifier()->m_amount : -1;
                reads["his"] = int32(p->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_SHADOW));
                m_rec.Note("the fiend's " + U(kScaling) + " effect 0 " + std::to_string(reads["aura"]) +
                           ", his shadow spell crit " + std::to_string(reads["his"]));
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.size() != 2 || !st.seen[1].reads.count("aura"))
                {
                    return "BUG(steps missing)";
                }
                int64 const aura = st.seen[1].reads.at("aura");
                int64 const his = st.seen[1].reads.at("his");
                bool const ok = aura == his && his > 0;
                return "aura=" + std::to_string(aura) + ",his=" + std::to_string(his) + (ok ? "(OK: " : "(BUG: ") +
                       "the fiend takes his crit)";
            }

        private:
            static constexpr uint32 kShadowfiend = 34433;
            static constexpr uint32 kFiend = 19668;
            static constexpr uint32 kScaling = 89962;
            static constexpr uint32 kStepMs = 1000;
        };
    }

    void RegisterPriestShadowfiendScalingScenarios(Runner& r)
    {
        r.Register(new PriestShadowfiendCrit());
    }
}
