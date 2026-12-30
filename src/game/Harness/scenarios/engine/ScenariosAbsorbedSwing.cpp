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
 * @file ScenariosAbsorbedSwing.cpp
 * @brief A charged control and a white swing the absorbs take whole (4104).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S4104 `engine-absorbed-swing-keeps-gouge`: the Camel Gouges the player (1776, a stun of one charge that damage
         * breaks), who then holds Power Word: Shield (17) of 1,000,000 by call; in the same act the Camel swings at
         * him with a hit armed, the shield is taken off and the Camel swings again with a hit armed.
         *
         * `gouge`: `applied=<he holds 1776>,absorbed=<the first swing took no health>,kept=<he holds 1776 after it>,
         * hurt=<the second took health>,broken=<he holds 1776 no more>`. OK at all five 1; a server that spends the
         * charge on any hit reads `kept=0`.
         */
        class AbsorbedSwingKeepsGouge : public WarriorProofScenario
        {
        public:
            AbsorbedSwingKeepsGouge() : WarriorProofScenario("engine-absorbed-swing-keeps-gouge", 4104, "gouge") {}

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(1000, 500) }; }

            std::vector<SpellPrint> Prints() const override { return WarriorPrints(); }
            bool TakesDamage() const override { return true; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                p->SetHealth(p->GetMaxHealth());
                camel->CastSpell(p, kGouge, true);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["applied"] = p->Auras().HasAura(kGouge) ? 1 : 0;
                int32 const absorb = 1000000;
                p->CastCustomSpell(p, kPowerWordShield, &absorb, NULL, NULL, true);
                uint32 const before = p->GetHealth();
                Swing(*camel, *p);
                reads["absorbed"] = p->GetHealth() == before ? 1 : 0;
                reads["kept"] = p->Auras().HasAura(kGouge) ? 1 : 0;
                p->Auras().RemoveAurasDueToSpell(kPowerWordShield);
                Swing(*camel, *p);
                reads["hurt"] = p->GetHealth() < before ? 1 : 0;
                reads["broken"] = p->Auras().HasAura(kGouge) ? 0 : 1;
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
                for (char const* name : { "applied", "absorbed", "kept", "hurt", "broken" })
                {
                    int64 const read = Kept(st, 0, name);
                    ok = ok && read == 1;
                    value += (value.empty() ? "" : ",") + std::string(name) + "=" + std::to_string(read);
                }
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a swing absorbed whole leaves Gouge and a swing that deals damage ends it)";
            }

        private:
            static constexpr uint32 kGouge = 1776;
            static constexpr uint32 kPowerWordShield = 17;

            /// One white swing of `camel` at `p` by call, a hit armed, its own attack stopped after it.
            static void Swing(Creature& camel, Player& p)
            {
                Force(camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                camel.Combat().AttackerStateUpdate(&p);
                camel.Combat().AttackStop();
            }
        };
    }

    void RegisterAbsorbedSwingScenarios(Runner& r)
    {
        r.Register(new AbsorbedSwingKeepsGouge());
    }
}
