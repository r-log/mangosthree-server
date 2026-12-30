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
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"

#include <algorithm>
#include <list>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosSnakeSpread.cpp
 * @brief The spread of Snake Trap's Venomous Snakes, whose effect has no radius (4153).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S4153 `engine-snake-trap-spread`: the player casts the summon of Snake Trap (57879) triggered and reads the
         * places of the four Venomous Snakes (19833) at once.
         *
         * `spread`: `snakes=<how many>,apart=<some two stand more than a yard apart>,near=<all within 10 yards of
         * each other>`. OK at 4, 1 and 1; a server that puts them on one spot reads `apart=0`.
         */
        class SnakeTrapSpread : public WarriorProofScenario
        {
        public:
            SnakeTrapSpread() : WarriorProofScenario("engine-snake-trap-spread", 4153, "spread") {}

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(1000, 500) }; }

            std::vector<SpellPrint> Prints() const override { return WarriorPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                p->CastSpell(p, kSnakeTrap, true);
                std::list<Unit*> around;
                MaNGOS::AnyUnitInObjectRangeCheck check(p, 30.0f);
                MaNGOS::UnitListSearcher<MaNGOS::AnyUnitInObjectRangeCheck> searcher(around, check);
                Cell::VisitAllObjects(p, searcher, 30.0f);
                std::vector<Unit*> snakes;
                for (Unit* unit : around)
                {
                    if (unit->GetEntry() == kVenomous)
                    {
                        snakes.push_back(unit);
                    }
                }
                float widest = 0.0f;
                for (Unit* a : snakes)
                {
                    for (Unit* b : snakes)
                    {
                        float const dx = a->Where().X() - b->Where().X();
                        float const dy = a->Where().Y() - b->Where().Y();
                        widest = std::max(widest, sqrtf(dx * dx + dy * dy));
                    }
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["snakes"] = int64(snakes.size());
                reads["apart"] = widest > 1.0f ? 1 : 0;
                reads["near"] = widest <= 10.5f ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                int64 const snakes = Kept(st, 0, "snakes");
                int64 const apart = Kept(st, 0, "apart");
                int64 const close = Kept(st, 0, "near");
                return "snakes=" + std::to_string(snakes) + ",apart=" + std::to_string(apart) +
                       ",near=" + std::to_string(close) +
                       (snakes == 4 && apart == 1 && close == 1 ? "(OK: " : "(BUG: ") +
                       "the four Venomous Snakes spread within the Vipers' radius)";
            }

        private:
            static constexpr uint32 kSnakeTrap = 57879;
            static constexpr uint32 kVenomous = 19833;
        };
    }

    void RegisterSnakeSpreadScenarios(Runner& r)
    {
        r.Register(new SnakeTrapSpread());
    }
}
