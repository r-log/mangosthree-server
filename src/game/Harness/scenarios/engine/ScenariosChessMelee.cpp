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

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "entities/creature/Creature.h"
#include "entities/unit/UnitAuras.h"

#include <cstdio>
#include <memory>
#include <string>

// Karazhan chess: a piece's melee cone hits the other side's pieces alone.
namespace Harness
{
    namespace
    {
        /// The footman casts his melee (32227, a script effect on a cone in front of him) with a board square and, past
        /// it, an orc grunt in the cone, both sides' factions as the event gives them. Its verdict is
        /// `melee=OK|BUG(square=<alive|dead>,grunt=<health lost>)`: OK with the square alive and the grunt hurt.
        class ChessMeleeSparesTheSquares : public Scenario
        {
        public:
            ChessMeleeSparesTheSquares() : Scenario("chess-melee-spares-the-squares", 3878) {}
            /// No player, but its place is among the player scenarios: the queue refuses one after them that holds none.
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                const uint32 FOOTMAN = 17211, SQUARE = 17208, GRUNT = 17469;
                const uint32 MELEE = 32227, ATTACK_TIMER = 32226;
                const uint32 ALLIANCE_PIECE = 1690, HORDE_PIECE = 1689;
                const float x = -3134.6f, y = -261.3f, z = 46.0f;
                Creature* footman = Spawn(FOOTMAN, x, y, Ground(x, y, z), 0.0f);
                Creature* square = Spawn(SQUARE, x + 2.0f, y, Ground(x + 2.0f, y, z), 0.0f);
                Creature* grunt = Spawn(GRUNT, x + 4.0f, y, Ground(x + 4.0f, y, z), 3.14f);
                if (!footman || !square || !grunt) { Verdict("melee=INVALID(spawn failed)"); return; }
                Silence(footman);
                Silence(square);
                Silence(grunt);
                footman->setFaction(ALLIANCE_PIECE);
                grunt->setFaction(HORDE_PIECE);
                const ObjectGuid f = footman->GetObjectGuid();
                const ObjectGuid s = square->GetObjectGuid();
                const ObjectGuid g = grunt->GetObjectGuid();
                auto health = std::make_shared<uint32>(0);

                At(500, [this, f, g, health, MELEE, ATTACK_TIMER]()
                {
                    Creature* footman = Get(f); Creature* grunt = Get(g); if (!footman || !grunt) { return; }
                    footman->Auras().RemoveAurasDueToSpell(ATTACK_TIMER);
                    grunt->Auras().RemoveAurasDueToSpell(ATTACK_TIMER);
                    *health = grunt->GetHealth();
                    footman->CastSpell(footman, MELEE, true);
                });
                At(1500, [this, s, g, health]()
                {
                    Creature* square = Get(s); Creature* grunt = Get(g);
                    if (!square || !grunt || !*health) { Verdict("melee=INVALID(a piece is gone)"); return; }
                    const bool alive = square->IsAlive();
                    const uint32 lost = *health - grunt->GetHealth();
                    char text[64];
                    snprintf(text, sizeof(text), "melee=%s(square=%s,grunt=%u)", alive && lost ? "OK" : "BUG",
                             alive ? "alive" : "dead", lost);
                    Verdict(text);
                });
            }
        };
    }

    void RegisterChessMeleeScenarios(Runner& r)
    {
        r.Register(new ChessMeleeSparesTheSquares());
    }
}
