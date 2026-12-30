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
 * @file ScenariosEmpowerWill.cpp
 * @brief Empower Will's dispel reaching a charmed ally and leaving an enemy alone (4152).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S4152 `engine-empower-will-charmed-ally`: the player summons a Spirestone Warlord (9216) and a Firegut Ogre
         * Mage (7034) of its faction. He casts Dominate Mind (14515) on the mage, which turns it against the Warlord,
         * and the Camel casts Polymorph (118) on him; the Warlord then casts Empower Will (16171).
         *
         * `dispel`: `charmed=<the mage was charmed>,freed=<it holds no charm after the dispel>,enemy=<the player still
         * holds 118>`. OK at all three 1; a server that reaches friendly units alone reads `freed=0`.
         */
        class EmpowerWillCharmedAlly : public WarriorProofScenario
        {
        public:
            EmpowerWillCharmedAlly() : WarriorProofScenario("engine-empower-will-charmed-ally", 4152, "dispel") {}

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
                Creature* boss = Summon(*p, kWarlord, 3.0f);
                Creature* ally = Summon(*p, kOgreMage, 5.0f);
                if (!boss || !ally)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                p->CastSpell(ally, kDominateMind, true);
                reads["charmed"] = ally->IsCharmed() ? 1 : 0;
                camel->CastSpell(p, kPolymorph, true);
                boss->CastSpell(boss, kEmpowerWill, true);
                reads["freed"] = !ally->IsCharmed() && !ally->Auras().HasAura(kDominateMind) ? 1 : 0;
                reads["enemy"] = p->Auras().HasAura(kPolymorph) ? 1 : 0;
                p->Auras().RemoveAurasDueToSpell(kPolymorph);
                ally->Auras().RemoveAurasDueToSpell(kDominateMind);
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
                for (char const* name : { "charmed", "freed", "enemy" })
                {
                    int64 const read = Kept(st, 0, name);
                    ok = ok && read == 1;
                    value += (value.empty() ? "" : ",") + std::string(name) + "=" + std::to_string(read);
                }
                return value + (ok ? "(OK: " : "(BUG: ") + "Empower Will frees a charmed ally and leaves an enemy)";
            }

        private:
            static constexpr uint32 kWarlord = 9216;
            static constexpr uint32 kOgreMage = 7034;
            static constexpr uint32 kDominateMind = 14515;
            static constexpr uint32 kPolymorph = 118;
            static constexpr uint32 kEmpowerWill = 16171;

            static Creature* Summon(Player& summoner, uint32 entry, float ahead)
            {
                return summoner.SummonCreature(entry, summoner.Where().X(), summoner.Where().Y() + ahead,
                                               summoner.Where().Z(), 0.0f, TEMPSPAWN_TIMED_DESPAWN, 2000);
            }
        };
    }

    void RegisterEmpowerWillScenarios(Runner& r)
    {
        r.Register(new EmpowerWillCharmedAlly());
    }
}
