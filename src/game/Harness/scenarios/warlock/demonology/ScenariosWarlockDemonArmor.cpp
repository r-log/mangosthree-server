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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockDemonArmor.cpp
 * @brief Demon Armor (687) and Fel Armor (28176): one armor at a time. Order 1401.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1401 `warlock-armor-exclusive`: Demon Armor (687) and Fel Armor (28176), each "Only one type of Armor spell can
         * be active on the Warlock at any time" (the two spells' text), cast in turn by a level 85 Destruction warlock
         * taught both: Demon Armor, Fel Armor, Demon Armor again, each with his mana set to its maximum, 1.8 s apart. Steps,
         * each a wait whose act is named:
         *  1. at 0.3 s: Demon Armor at himself; what he holds of the two is read at once (both are instant);
         *  2. at 2.1 s: Fel Armor at himself, read;
         *  3. at 3.9 s: Demon Armor at himself, read;
         *  4. at 5.7 s: the step marks the end.
         *
         * `armor`: `armor=<demon>:<fel>/<demon>:<fel>/<demon>:<fel>`, each a 1 for a held aura, one pair for each cast. OK at
         * `armor=1:0/0:1/1:0`: each cast takes the other armor off him, so that never both stand. Source: #913's To prove 1
         * ("one armor at a time"). The master reads the same rows: the line is the same on both trees.
         */
        class WarlockArmorExclusive : public WarlockProofScenario
        {
        public:
            WarlockArmorExclusive() : WarlockProofScenario("warlock-armor-exclusive", 1401, "armor") {}

        protected:
            std::vector<uint32> Spells() const override { return { kDemonArmor, kFelArmor }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(PrintsWith({}), Extra());
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                if (k == kEndStep)
                {
                    return;
                }
                uint32 const spell = k == 1 ? kFelArmor : kDemonArmor;
                reads["cast"] = Cast(p, spell, p, k);
                reads["demon"] = Holds(p, kDemonArmor);
                reads["fel"] = Holds(p, kFelArmor);
                m_rec.Note("he casts " + U(spell) + " at himself: cast " + U(uint32(reads["cast"])) + "; Demon Armor " + (reads["demon"] ? "held" : "not held") +
                           ", Fel Armor " + (reads["fel"] ? "held" : "not held"));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                ran = ran && Kept(st, 0, "cast") == int64(kDemonArmor) && Kept(st, 1, "cast") == int64(kFelArmor) && Kept(st, 2, "cast") == int64(kDemonArmor);
                std::string value = "armor=";
                for (uint32 k = 0; k < kEndStep; ++k)
                {
                    value += (k ? "/" : "") + std::to_string(Kept(st, k, "demon")) + ":" + std::to_string(Kept(st, k, "fel"));
                }
                bool const ok = ran && value == "armor=1:0/0:1/1:0";
                std::string const detail =
                    "each cast of Demon Armor (" + U(kDemonArmor) + ") and Fel Armor (" + U(kFelArmor) + ") takes the other armor off him, so that only one of the two is held";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDemonArmor = 687;
            static constexpr uint32 kFelArmor = 28176;
            static constexpr uint32 kStepMs = 1800;
            static constexpr uint32 kEndMs = 300;
            static constexpr uint32 kEndStep = 3;
            static constexpr size_t kSteps = 4;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 687: 72 fields, fnv bbe928b8
                    { 687, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", 90 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 118 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 332 }, { "eff2.EffectBasePoints", 6112 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags2", 2147483648 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 28176: 72 fields, fnv 19479195
                    { 28176, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 13 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 4295491592 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 332 }, { "eff2.EffectBasePoints", 6112 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags2", 2147483648 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                };
            }
        };
    }

    void RegisterWarlockDemonArmorScenarios(Runner& r)
    {
        r.Register(new WarlockArmorExclusive());
    }
}
