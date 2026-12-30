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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosAbsorbedSpell.cpp
 * @brief A spell the absorbs take whole, a taken-hit aura with no spell_proc_event row and a charged control (4105).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S4105 `engine-absorbed-spell-procs`: the Camel holds Precision (13843, +6% spell hit), so its Fire Blast
         * (2136) cannot miss the player. The player takes Aspect of the Cheetah (5118: chance 100, no spell_proc_event
         * row, Dazed 15571 on a hit taken) and Power Word: Shield (17) of 1,000,000 by call, and the Camel casts Fire
         * Blast at him, triggered. Then both auras and Dazed are taken off, the Camel Gouges him (1776), he takes the
         * shield again and the Camel casts Fire Blast again.
         *
         * `procs`: `absorbed=<neither blast took health>,dazed=<he holds 15571 after the first>,gouge=<he holds 1776
         * after the second>`. OK at all three 1; a server that asks a proc for damage reads `dazed=0`.
         */
        class AbsorbedSpellProcs : public WarriorProofScenario
        {
        public:
            AbsorbedSpellProcs() : WarriorProofScenario("engine-absorbed-spell-procs", 4105, "procs") {}

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(1000, 500) }; }

            std::vector<SpellPrint> Prints() const override { return std::vector<SpellPrint>(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                camel->CastSpell(camel, kPrecision, true);
                p->SetHealth(p->GetMaxHealth());
                std::map<std::string, int64>& reads = st.seen[k].reads;
                p->CastSpell(p, kCheetah, true);
                int32 const absorb = 1000000;
                p->CastCustomSpell(p, kPowerWordShield, &absorb, NULL, NULL, true);
                uint32 const before = p->GetHealth();
                camel->CastSpell(p, kFireBlast, true);
                reads["dazed"] = p->Auras().HasAura(kDazed) ? 1 : 0;
                bool absorbed = p->GetHealth() == before;
                p->Auras().RemoveAurasDueToSpell(kCheetah);
                p->Auras().RemoveAurasDueToSpell(kDazed);
                p->Auras().RemoveAurasDueToSpell(kPowerWordShield);
                camel->CastSpell(p, kGouge, true);
                p->SetHealth(before);
                                p->CastCustomSpell(p, kPowerWordShield, &absorb, NULL, NULL, true);
                camel->CastSpell(p, kFireBlast, true);
                absorbed = absorbed && p->GetHealth() == before;
                reads["absorbed"] = absorbed ? 1 : 0;
                reads["gouge"] = p->Auras().HasAura(kGouge) ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                std::string value;
                bool ok = true;
                for (char const* name : { "absorbed", "dazed", "gouge" })
                {
                    int64 const read = Kept(st, 0, name);
                    ok = ok && read == 1;
                    value += (value.empty() ? "" : ",") + std::string(name) + "=" + std::to_string(read);
                }
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a spell absorbed whole dazes a hunter's aspect and leaves Gouge)";
            }

        private:
            static constexpr uint32 kPrecision = 13843;
            static constexpr uint32 kCheetah = 5118;
            static constexpr uint32 kDazed = 15571;
            static constexpr uint32 kFireBlast = 2136;
            static constexpr uint32 kGouge = 1776;
            static constexpr uint32 kPowerWordShield = 17;
        };
    }

    void RegisterAbsorbedSpellScenarios(Runner& r)
    {
        r.Register(new AbsorbedSpellProcs());
    }
}
