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

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestChastiseSwap.cpp
 * @brief The Holy Words of Chakra's states without Revelations, order 3008.
 */

namespace Harness
{
    namespace
    {
        /**
         * S3008 `priest-chakra-holy-word-swap`: Serenity (81208) and Sanctuary (81206) swap Chastise for their Holy
         * Word by their effect 2, which a priest without Revelations (88627) is not to have. Staged: a level 85 human
         * priest, no talents. One wait, at which the state is put on him as the GM aura command puts it and its effect
         * 2 read, the state taken off, and both repeated once Revelations is put on him the same way.
         *
         * `holyWordSwap`: `serenity=<without>/<with>,sanctuary=<without>/<with>`, each 1 when the state holds its
         * effect 2, else 0. OK when serenity=0/1,sanctuary=0/1; before the change the effect stood without the talent
         * too
         * (1/1).
         */
        class PriestHolyWordSwap : public StagedCasterScenario
        {
        public:
            PriestHolyWordSwap() : StagedCasterScenario("priest-chakra-holy-word-swap", 3008, "holyWordSwap",
                CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            std::vector<Step> Steps() const override { return { Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    { 81208, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17188264960 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 2176 }, { "eff1.EffectTriggerSpell", 81585 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 332 }, { "eff2.EffectBasePoints", 88684 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags2", 32 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    { 81206, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 137841607232 }, { "eff0.EffectSpellClassMask.Flags2", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -2000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 268435456 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 332 }, { "eff2.EffectBasePoints", 88685 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags2", 32 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    { 81207, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    { 88627, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 342274138616897152 }, { "eff0.EffectSpellClassMask.Flags2", 144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    { 81585, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (atRead || k != 0)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[0].reads;
                for (uint32 pass = 0; pass < 2; ++pass)
                {
                    if (pass)
                    {
                        PutAura(p, kRevelations);
                    }
                    for (uint32 state : { kSerenity, kSanctuary })
                    {
                        PutAura(p, state);
                        std::string const name = std::to_string(state) + "/" + std::to_string(pass);
                        reads[name] = p->Auras().GetAura(state, EFFECT_INDEX_2) ? 1 : 0;
                        p->Auras().RemoveAurasDueToSpell(state);
                        m_rec.Note("his " + U(state) + (pass ? " with" : " without") + " Revelations: effect 2 " +
                                   (reads[name] ? "held" : "not held"));
                    }
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.empty() || st.seen[0].reads.size() < 4)
                {
                    return "BUG(step not run)";
                }
                std::map<std::string, int64> const& reads = st.seen[0].reads;
                auto pair = [&reads](uint32 state)
                {
                    return std::to_string(reads.at(std::to_string(state) + "/0")) + "/" +
                           std::to_string(reads.at(std::to_string(state) + "/1"));
                };
                std::string const line = "serenity=" + pair(kSerenity) + ",sanctuary=" + pair(kSanctuary);
                return line + (line == "serenity=0/1,sanctuary=0/1" ? "(OK: " : "(BUG: ") +
                       "wanted serenity=0/1,sanctuary=0/1: the Holy Word swap is Revelations')";
            }

        private:
            static constexpr uint32 kSerenity = 81208;
            static constexpr uint32 kSanctuary = 81206;
            static constexpr uint32 kRevelations = 88627;
            static constexpr uint32 kStepMs = 2000;
        };
    }

    void RegisterPriestChastiseSwapScenarios(Runner& r)
    {
        r.Register(new PriestHolyWordSwap());
    }
}
