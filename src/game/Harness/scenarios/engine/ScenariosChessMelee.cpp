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
#include "data/records/CreatureRecords.h"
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
        /// it, an orc grunt in the cone, the pieces on their template factions; then with the footman, and then the grunt,
        /// wearing a player's faction as a piece a player controls does. Its verdict is
        /// `melee=OK|BUG(square=<alive|dead>,grunt=<health lost each time>)`: OK with the square alive and the grunt hurt
        /// all three times.
        class ChessMeleeSparesTheSquares : public Scenario
        {
        public:
            ChessMeleeSparesTheSquares() : Scenario("chess-melee-spares-the-squares", 3878) {}
            /// No player, but its place is among the player scenarios: the queue refuses one after them that holds none.
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                const uint32 FOOTMAN = 17211, SQUARE = 17208, GRUNT = 17469;
                const uint32 MELEE = 32227, ATTACK_TIMER = 32226, PLAYER_FACTION = 1;
                const float x = -3134.6f, y = -261.3f, z = 46.0f;
                Creature* footman = Spawn(FOOTMAN, x, y, Ground(x, y, z), 0.0f);
                Creature* square = Spawn(SQUARE, x + 2.0f, y, Ground(x + 2.0f, y, z), 0.0f);
                Creature* grunt = Spawn(GRUNT, x + 4.0f, y, Ground(x + 4.0f, y, z), 3.14f);
                if (!footman || !square || !grunt) { Verdict("melee=INVALID(spawn failed)"); return; }
                Silence(footman);
                Silence(square);
                Silence(grunt);
                const ObjectGuid f = footman->GetObjectGuid();
                const ObjectGuid s = square->GetObjectGuid();
                const ObjectGuid g = grunt->GetObjectGuid();
                auto st = std::make_shared<Read>();

                for (uint32 i = 0; i < 3; ++i)
                {
                    At(500 + 1000 * i, [this, f, g, st, i, MELEE, ATTACK_TIMER, PLAYER_FACTION]()
                    {
                        Creature* footman = Get(f); Creature* grunt = Get(g); if (!footman || !grunt) { return; }
                        footman->Auras().RemoveAurasDueToSpell(ATTACK_TIMER);
                        grunt->Auras().RemoveAurasDueToSpell(ATTACK_TIMER);
                        footman->setFaction(i == 1 ? PLAYER_FACTION : footman->GetCreatureInfo()->FactionAlliance);
                        grunt->setFaction(i == 2 ? PLAYER_FACTION : grunt->GetCreatureInfo()->FactionAlliance);
                        grunt->SetHealth(grunt->GetMaxHealth());
                        footman->CastSpell(footman, MELEE, true);
                        st->lost[i] = grunt->GetMaxHealth() - grunt->GetHealth();
                    });
                }
                At(3500, [this, s, st]()
                {
                    Creature* square = Get(s);
                    if (!square) { Verdict("melee=INVALID(the square is gone)"); return; }
                    const bool alive = square->IsAlive();
                    const bool ok = alive && st->lost[0] && st->lost[1] && st->lost[2];
                    char text[96];
                    snprintf(text, sizeof(text), "melee=%s(square=%s,grunt=%u/%u/%u)", ok ? "OK" : "BUG",
                             alive ? "alive" : "dead", st->lost[0], st->lost[1], st->lost[2]);
                    Verdict(text);
                });
            }

        private:
            struct Read
            {
                uint32 lost[3] = { 0, 0, 0 };   ///< the grunt's health the melee took: as is, footman held, grunt held
            };
        };
    }

    void RegisterChessMeleeScenarios(Runner& r)
    {
        r.Register(new ChessMeleeSparesTheSquares());
    }
}
