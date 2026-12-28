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
#include "data/dbc/DBCStores.h"
#include "data/hooks/GameConfig.h"
#include "data/world/LootStore.h"
#include "data/world/ObjectMgr.h"
#include "data/world/QuestDef.h"
#include "economy/LootMgr.h"
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"

#include "pvp/battleground/BattleGround.h"
#include "pvp/battleground/BattleGroundMgr.h"
#include "session/WorldSession.h"
#include "WorldPacket.h"
#include "session/handlers/entities/QuestHandlers.h"
#include "session/handlers/social/ChatHandlers.h"
#include "social/groups/Group.h"
#include "Opcodes.h"

#include <cstdio>
#include <memory>
#include <string>

// Orders 3610 on: rules of groups, battlegrounds, currencies, vendors and loot.
namespace Harness
{
    namespace
    {
        const Pt P0 = { -3122.6f, -261.3f, 46.0f };   // Mulgore, the plain every family starts on

        /// A scenario that reads everything in one step, 500 ms after the player is spawned.
        class OneStepScenario : public Scenario
        {
        public:
            OneStepScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Player* p = SpawnPlayer(P0.x, P0.y, Ground(P0.x, P0.y, P0.z), 0.0f);
                if (!p)
                {
                    Verdict("INVALID(spawn failed)");
                    return;
                }
                const ObjectGuid g = p->GetObjectGuid();
                At(500, [this, g]()
                {
                    if (Player* player = sPlayerRegistry.Find(g))
                    {
                        Read(*player);
                    }
                });
            }

        protected:
            virtual void Read(Player& p) = 0;
        };

        /**
         * S3610 `goblin-best-deals`: the price multiplier of a Stormwind vendor (1213) and of the same creature given
         * the reputation-less faction 35, before and after Best Deals Anywhere (69044) is learned, and the multiplier a
         * flight master of that faction would charge. OK: the vendor 0.80, the other 1.00, the flight as before.
         */
        class GoblinBestDeals : public OneStepScenario
        {
        public:
            GoblinBestDeals() : OneStepScenario("goblin-best-deals", 3610) {}

        protected:
            void Read(Player& p) override
            {
                Creature* vendor = Spawn(1213, P0.x + 4.0f, P0.y, Ground(P0.x + 4.0f, P0.y, P0.z), 0.0f);
                Creature* plain = Spawn(1213, P0.x - 4.0f, P0.y, Ground(P0.x - 4.0f, P0.y, P0.z), 0.0f);
                if (!vendor || !plain)
                {
                    Verdict("INVALID(vendor spawn failed)");
                    return;
                }
                plain->setFaction(35);
                const float before = p.GetReputationPriceDiscount(vendor->getFactionTemplateEntry());
                p.learnSpell(69044, false);
                const float rep = p.GetReputationPriceDiscount(vendor);
                const float none = p.GetReputationPriceDiscount(plain);
                const float flight = p.GetReputationPriceDiscount(vendor->getFactionTemplateEntry());
                char out[200];
                snprintf(out, sizeof(out), "goblin=%s(vendor=%.2f,norep=%.2f,flight=%.2f,was=%.2f)",
                    (rep > 0.79f && rep < 0.81f && none > 0.99f && flight == before) ? "OK" : "BUG", rep, none, flight, before);
                Verdict(out);
            }
        };
    }

    void RegisterSystemsScenarios(Runner& r)
    {
        r.Register(new GoblinBestDeals());
    }
}
