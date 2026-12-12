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

#ifndef MANGOS_HARNESS_SCENARIOS_WARRIOR_WARRIORSCENARIOHELPERS_H
#define MANGOS_HARNESS_SCENARIOS_WARRIOR_WARRIORSCENARIOHELPERS_H

#include "StagedWarriorScenario.h"

#include <cstdint>
#include <map>
#include <string>
#include <vector>

/**
 * @file WarriorScenarioHelpers.h
 * @brief What the warrior scenario files share, kept once here (in namespace WarriorScenarios): the base of the proof
 * scenarios, whose steps are waits and casts and whose acts are in ReadOwn, the reads of what an act kept, and the
 * names of a cast's refusal.
 *
 * It names no spells/classes/warrior/ header and calls no Warrior:: leaf (the fixture builds on master as on the head); a
 * value a leaf reckons is typed in the scenario as a local helper quoting its source. Later PRs append below.
 */

namespace Harness
{
    namespace WarriorScenarios
    {
        /**
         * The prints every warrior scenario reaches: the three stances (2457, 71, 2458) and their passives (21156, 7376,
         * 7381), Defensive State (5301; its trigger 5302 is absent), Victorious State (32215) and Victorious (32216), as
         * prints.py writes them from the client data. `extras` are the scenario's own spells, put after them; the absent
         * 5302 closes the list.
         */
        inline std::vector<SpellPrint> WarriorPrints(std::vector<SpellPrint> const& extras = std::vector<SpellPrint>())
        {
            std::vector<SpellPrint> prints =
            {
// 2457: 26 fields, fnv 3a66c6fa
{ 2457, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 71: 26 fields, fnv 2f549369
{ 71, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2458: 26 fields, fnv aeb2da00
{ 2458, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 19 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 21156: 49 fields, fnv 545afa07
{ 21156, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", -5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 7376: 49 fields, fnv c382d6bf
{ 7376, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 10 }, { "eff2.EffectBasePoints", 400 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 7381: 26 fields, fnv 806468e6
{ 7381, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5301: 49 fields, fnv de636d32
{ 5301, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 5302 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 32215: 26 fields, fnv 661fa801
{ 32215, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 32216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32216: 26 fields, fnv ba87eed9
{ 32216, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
{ 5302, { { "absent", 1 } } },
            };
            prints.insert(prints.end() - 1, extras.begin(), extras.end());
            return prints;
        }

        /**
         * What the warrior proof scenarios share: a level 85 human warrior with no talents (StagedWarriorScenario) and
         * the reads of what each step's act kept. Every ReadOwn marks its step `ran` (at the act) and `read` (at the read);
         * Kept reads a mark or a value, AllStepsRan checks the marks of every step.
         */
        class WarriorProofScenario : public StagedWarriorScenario
        {
        public:
            WarriorProofScenario(char const* name, int order, char const* ownCategory)
                : StagedWarriorScenario(name, order, ownCategory) {}

        protected:
            /// Marks step k `ran` at its act and `read` at its read; false for a step the scenario does not have.
            static bool Mark(St& st, uint32 k, bool atRead)
            {
                if (k >= st.seen.size())
                {
                    return false;
                }
                st.seen[k].reads[atRead ? "read" : "ran"] = 1;
                return true;
            }

            /// What ReadOwn kept of step k under `name`; -2 when the step was not read.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                if (k >= st.seen.size())
                {
                    return -2;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -2 : i->second;
            }

            /// Whether there are `steps` steps and every one of them ran and was read.
            static bool AllStepsRan(St const& st, size_t steps)
            {
                if (st.steps.size() != steps)
                {
                    return false;
                }
                bool ran = true;
                for (uint32 k = 0; k < steps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                return ran;
            }

            /// 1 when `unit` holds the aura `spell`, else 0.
            static int64 Holds(Unit const* unit, uint32 spell)
            {
                return unit && unit->HasAura(spell) ? 1 : 0;
            }

            /// A cast refusal's name, as the scenarios of the warrior read it; its number for any other.
            static std::string RefusalName(int32 result)
            {
                switch (result)
                {
                    case -1:                                return "none";
                    case SPELL_FAILED_ONLY_SHAPESHIFT:      return "only-shapeshift";
                    case SPELL_FAILED_NOT_SHAPESHIFT:       return "not-shapeshift";
                    case SPELL_FAILED_CASTER_AURASTATE:     return "caster-aurastate";
                    case SPELL_FAILED_TARGET_AURASTATE:     return "target-aurastate";
                    case SPELL_FAILED_NOT_READY:            return "not-ready";
                    case SPELL_FAILED_NO_POWER:             return "no-power";
                    case SPELL_FAILED_OUT_OF_RANGE:         return "out-of-range";
                    default:                                return "result" + std::to_string(result);
                }
            }

            /// Whether `result` is one of the two errors a cast in a wrong stance answers.
            static bool IsShapeshiftError(int32 result)
            {
                return result == SPELL_FAILED_ONLY_SHAPESHIFT || result == SPELL_FAILED_NOT_SHAPESHIFT;
            }

            /// How step k's cast of `spell` ended, as a trace prints it: `refused:<name>` when the client was told it
            /// failed, `hit` when its damage log came, `none` when neither did.
            std::string CastWord(St const& st, uint32 k, uint32 spell) const
            {
                int32 const refused = CastFailedResult(k, spell);
                if (refused >= 0)
                {
                    return "refused:" + RefusalName(refused);
                }
                return k < st.seen.size() && st.seen[k].logRead ? "hit" : "none";
            }
        };
    }
}

#endif
