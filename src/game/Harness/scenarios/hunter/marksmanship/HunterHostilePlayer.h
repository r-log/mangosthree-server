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

#ifndef MANGOS_HARNESS_SCENARIOS_HUNTER_HUNTERHOSTILEPLAYER_H
#define MANGOS_HARNESS_SCENARIOS_HUNTER_HUNTERHOSTILEPLAYER_H

#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"

#include <string>

/**
 * @file HunterHostilePlayer.h
 * @brief A hunter proof scenario with a second level 85 player who is his enemy.
 */

namespace Harness
{
    /// HunterProofScenario with a second player, a human warrior, `Ahead()` yards ahead of the hunter and `kAcross`
    /// to his side, the free-for-all PvP state on both.
    class HunterHostilePlayerScenario : public HunterProofScenario
    {
    public:
        HunterHostilePlayerScenario(char const* name, int order, char const* ownCategory)
            : HunterProofScenario(name, order, ownCategory) {}

    protected:
        static constexpr float kAcross = 6.0f;

        virtual float Ahead() const { return 15.0f; }

        void AfterStage(Player& p) override
        {
            HunterProofScenario::AfterStage(p);
            m_other = ObjectGuid();
            m_otherStaged = false;
            float const x = P0.x + Ahead();
            float const y = P0.y + kAcross;
            Player* other = SpawnPlayer(x, y, Ground(x, y, P0.z), 3.14159f);
            if (!other)
            {
                m_rec.Note("the second player did not spawn");
                return;
            }
            m_other = other->GetObjectGuid();
            StagePlan plan;
            plan.level = 85;
            m_otherStaged = StagePlayer(*other, plan);
            p.SetFFAPvP(true);
            other->SetFFAPvP(true);
            m_rec.Note(std::string("the second player: level ") + U(other->getLevel()) +
                       (m_otherStaged ? ", staged" : ", not staged") +
                       "; his enemy: " + (p.IsHostileTo(other) ? "yes" : "no"));
        }

        Player* Other() const { return sPlayerRegistry.Find(m_other); }

        ObjectGuid m_other;
        bool m_otherStaged = false;
    };
}

#endif
