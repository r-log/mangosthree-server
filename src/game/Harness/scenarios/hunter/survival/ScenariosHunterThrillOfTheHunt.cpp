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

#include "Harness/scenarios/hunter/survival/HunterSurvivalPrints.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterThrillOfTheHunt.cpp
 * @brief The scenario of the focus Arcane Shot, Explosive Shot and Black Arrow give back (2776).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2776 `hunter-thrill-of-the-hunt` (Thrill of the Hunt 3/3, 60 focus before each cast, the talent's roll forced
         * to land): an Arcane Shot, an Explosive Shot and a Black Arrow, none critical; an Arcane Shot that misses; an
         * Explosive Shot made free by 56453; a critical Multi-Shot; an Arcane Shot with the roll forced to fail.
         *
         * `shots=<focus 34720 gave>/<...>/<...>,miss=<focus>,free=<focus>,multi=<focus>,fails=<focus>`; `uncast` for a
         * shot that did not go off. OK `shots=10/20/14,miss=10,free=20,multi=0,fails=0`.
         */
        class HunterThrillOfTheHuntRefund : public HunterProofScenario
        {
        public:
            HunterThrillOfTheHuntRefund()
                : HunterProofScenario("hunter-thrill-of-the-hunt", 2776, "hunterThrillOfTheHunt") {}

        protected:
            std::vector<SpellPrint> Prints() const override { return HunterSurvivalPrints(); }

            std::vector<uint32> KitSpells() const override { return { kArcaneShot, kMultiShot }; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kSurvival, { kThrill, kBlackArrow });
            }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, WaitRead(2000, 1800)); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                if (!atRead)
                {
                    Act(k, *p, *camel);
                    return;
                }
                if (!CastsSince(m_rec, m_from, *p, kShots[k]))
                {
                    m_gave[k] = "uncast";
                }
                else
                {
                    int64 gave = 0;
                    for (int64 amount : EnergizesSince(m_rec, m_from, *p, kFocusBack))
                    {
                        gave += amount;
                    }
                    m_gave[k] = std::to_string(gave);
                }
                // no tick of this shot's damage over time falls into the next step
                camel->Auras().RemoveAurasDueToSpell(kShots[k]);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "shots=" + m_gave[0] + "/" + m_gave[1] + "/" + m_gave[2] + ",miss=" +
                                          m_gave[3] + ",free=" + m_gave[4] + ",multi=" + m_gave[5] + ",fails=" +
                                          m_gave[6];
                bool const ok = value == "shots=10/20/14,miss=10,free=20,multi=0,fails=0";
                std::string const detail = "Arcane Shot, Explosive Shot and Black Arrow give 40% of their base cost "
                                           "back, whatever their result";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kThrill = 34499;
            static constexpr uint32 kFocusBack = 34720;
            static constexpr uint32 kArcaneShot = 3044;
            static constexpr uint32 kExplosiveShot = 53301;
            static constexpr uint32 kBlackArrow = 3674;
            static constexpr uint32 kMultiShot = 2643;
            static constexpr uint32 kLockAndLoad = 56453;
            static constexpr uint32 kShots[] = { 3044, 53301, 3674, 3044, 53301, 2643, 3044 };
            static constexpr uint32 kMiss = 3;
            static constexpr uint32 kFree = 4;
            static constexpr uint32 kCritical = 5;
            static constexpr uint32 kFails = 6;
            static constexpr size_t kSteps = kFails + 1;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr float kShotYards = 10.0f;

            void Act(uint32 k, Player& p, Creature& camel)
            {
                uint32 const shot = kShots[k];
                PlaceTarget(p, camel, kShotYards);
                p.Auras().RemoveAurasDueToSpell(kLockAndLoad);
                if (k == kFree)
                {
                    p.CastSpell(&p, kLockAndLoad, true);
                    m_rec.Note(std::string("56453 held: ") + Word(p.Auras().HasAura(kLockAndLoad)));
                }
                ReadyCast(p, shot);
                SetFocus(p, 60);
                // no shot and no tick of his may crit but the Multi-Shot
                p.SetFloatValue(PLAYER_RANGED_CRIT_PERCENTAGE, 0.0f);
                DropForcedProcs();
                ForceProcs(p, kThrill, k != kFails);
                if (k == kCritical)
                {
                    ArmShotCrit(p, Combat::ForcedOutcome::Hit);
                }
                else
                {
                    ArmShot(p, k == kMiss ? Combat::ForcedOutcome::Miss : Combat::ForcedOutcome::Hit);
                }
                m_from = m_rec.Packets().size();
                p.CastSpell(&camel, shot, false);
            }

            size_t m_from = 0;
            std::string m_gave[kSteps] = { "none", "none", "none", "none", "none", "none", "none" };
        };
    }

    void RegisterHunterThrillOfTheHuntScenarios(Runner& r)
    {
        r.Register(new HunterThrillOfTheHuntRefund());
    }
}
