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
#include "entities/creature/Pet.h"
#include "spells/pipeline/Spell.h"
#include "spells/pipeline/SummonRules.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

/**
 * @file ScenariosSummonSpots.cpp
 * @brief Where the helpers of one summon stand (4103).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S4103 `engine-summon-embers-spots`: a player casts Summon Embers (10869), a creature's spell whose three summon
         * effects hold no distance, by call, and in the same act the Embers (7266) he controls are read: each one's
         * distance from him and its angle from his facing.
         *
         * `spots`: `n=<embers>,at=<their angles in degrees, sorted, with d for one not 3 yards away>`. OK at
         * `n=3,at=0/45/315`: front center, front left and front right, 3 yards from him (as a totem stands); a server
         * that keeps their radius of 0 has all three on his own spot.
         */
        class SummonEmbersSpots : public WarriorProofScenario
        {
        public:
            SummonEmbersSpots() : WarriorProofScenario("engine-summon-embers-spots", 4103, "spots") {}

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(1000, 500) }; }

            std::vector<SpellPrint> Prints() const override { return WarriorPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || atRead || !p)
                {
                    return;
                }
                SpellEntry const* info = sSpellStore.LookupEntry(kSummonEmbers);
                if (!info)
                {
                    return;
                }
                // the spell's own cast takes 2 seconds: cast free and instant, so that the Embers are read before they move
                Spell* spell = new Spell(p, info, true);
                spell->m_freeAndInstant = true;
                SpellCastTargets targets;
                targets.setUnitTarget(p);
                spell->SpellStart(&targets);
                std::vector<int32> angles;
                int64 wrongDistance = 0;
                p->CallForAllControlledUnits([p, &angles, &wrongDistance](Unit* unit)
                {
                    if (unit->GetEntry() != kEmber)
                    {
                        return;
                    }
                    float const dx = unit->Where().X() - p->Where().X();
                    float const dy = unit->Where().Y() - p->Where().Y();
                    float angle = (std::atan2(dy, dx) - p->Where().Facing()) * 180.0f / M_PI_F;
                    int32 const degrees = int32(std::lround(angle));
                    angles.push_back(((degrees % 360) + 360) % 360);
                    wrongDistance += std::fabs(std::sqrt(dx * dx + dy * dy) - Spells::kTotemPlacementDistance) > 0.2f ? 1 : 0;
                }, CONTROLLED_GUARDIANS);
                std::sort(angles.begin(), angles.end());
                m_line.clear();
                for (int32 angle : angles)
                {
                    m_line += (m_line.empty() ? "" : "/") + std::to_string(angle);
                }
                st.seen[k].reads["n"] = int64(angles.size());
                st.seen[k].reads["wrong"] = wrongDistance;
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                std::string const value = "n=" + std::to_string(Kept(st, 0, "n")) + ",at=" + m_line +
                                          (Kept(st, 0, "wrong") ? "d" : "");
                return value + (value == "n=3,at=0/45/315" ? "(OK: " : "(BUG: ") +
                       "the three Embers stand front center, front left and front right, 3 yards from their summoner)";
            }

        private:
            static constexpr uint32 kSummonEmbers = 10869;
            static constexpr uint32 kEmber = 7266;
            std::string m_line;
        };
    }

    void RegisterSummonSpotsScenarios(Runner& r)
    {
        r.Register(new SummonEmbersSpots());
    }
}
