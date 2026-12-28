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

        /**
         * S3611 `bg-pop-leaves-queues`: queued for Warsong Gulch and Arathi Basin, a Warsong Gulch already running pops
         * for him. OK: invited to it, and no longer queued for Arathi Basin.
         */
        class BattlegroundPopLeavesQueues : public OneStepScenario
        {
        public:
            BattlegroundPopLeavesQueues() : OneStepScenario("bg-pop-leaves-queues", 3611) {}

        protected:
            void Read(Player& p) override
            {
                p.SetLevel(85);
                PvPDifficultyEntry const* wsBracket = GetBattlegroundBracketByLevel(489, p.getLevel());
                PvPDifficultyEntry const* abBracket = GetBattlegroundBracketByLevel(529, p.getLevel());
                if (!wsBracket || !abBracket)
                {
                    Verdict("INVALID(no bracket)");
                    return;
                }
                BattleGroundQueueTypeId const ws = BattleGroundMgr::BGQueueTypeId(BATTLEGROUND_WS, ARENA_TYPE_NONE);
                BattleGroundQueueTypeId const ab = BattleGroundMgr::BGQueueTypeId(BATTLEGROUND_AB, ARENA_TYPE_NONE);
                BattleGround* bg = sBattleGroundMgr.CreateNewBattleGround(BATTLEGROUND_WS, wsBracket, ARENA_TYPE_NONE, false);
                if (!bg)
                {
                    Verdict("INVALID(no battleground)");
                    return;
                }
                bg->SetStatus(STATUS_IN_PROGRESS);
                bg->AddToBGFreeSlotQueue();

                sBattleGroundMgr.m_BattleGroundQueues[ws].AddGroup(&p, NULL, BATTLEGROUND_WS, wsBracket, ARENA_TYPE_NONE, false, false, 0);
                p.AddBattleGroundQueueId(ws);
                sBattleGroundMgr.m_BattleGroundQueues[ab].AddGroup(&p, NULL, BATTLEGROUND_AB, abBracket, ARENA_TYPE_NONE, false, false, 0);
                p.AddBattleGroundQueueId(ab);

                sBattleGroundMgr.m_BattleGroundQueues[ws].Update(BATTLEGROUND_WS, wsBracket->GetBracketId(), ARENA_TYPE_NONE, false, 0);

                const bool invited = p.IsInvitedForBattleGroundQueueType(ws);
                const bool abKept = p.GetBattleGroundQueueIndex(ab) < PLAYER_MAX_BATTLEGROUND_QUEUES;
                char out[120];
                snprintf(out, sizeof(out), "bgpop=%s(wsinvited=%d,abqueued=%d)", invited && !abKept ? "OK" : "BUG",
                    invited ? 1 : 0, abKept ? 1 : 0);

                for (BattleGroundQueueTypeId queue : { ws, ab })
                {
                    if (p.GetBattleGroundQueueIndex(queue) < PLAYER_MAX_BATTLEGROUND_QUEUES)
                    {
                        p.RemoveBattleGroundQueueId(queue);
                        sBattleGroundMgr.m_BattleGroundQueues[queue].RemovePlayer(p.GetObjectGuid(), true);
                    }
                }
                // nobody is in the battleground or invited to it now: it deletes itself at its map's next update
                Verdict(out);
            }
        };

        /**
         * S3612 `arena-win-conquest`: the conquest a rated arena win pays, as configured, in hundredths.
         */
        class ArenaWinConquest : public OneStepScenario
        {
        public:
            ArenaWinConquest() : OneStepScenario("arena-win-conquest", 3612) {}

        protected:
            void Read(Player& /*p*/) override
            {
                const uint32 reward = sGameConfig.getConfig(CONFIG_UINT32_CURRENCY_ARENA_CONQUEST_POINTS_REWARD);
                char out[80];
                snprintf(out, sizeof(out), "arenawin=%s(%u)", reward == 18000 ? "OK" : "BUG", reward);
                Verdict(out);
            }
        };

        /**
         * S3613 `text-emote-flood`: 30 text emotes in one step. OK: the chat is muted by the end of them.
         */
        class TextEmoteFlood : public OneStepScenario
        {
        public:
            TextEmoteFlood() : OneStepScenario("text-emote-flood", 3613) {}

        protected:
            void Read(Player& p) override
            {
                WorldSession* session = SessionOf(p);
                const bool speakBefore = p.CanSpeak();
                for (uint32 i = 0; i < 30; ++i)
                {
                    WorldPacket packet(CMSG_TEXT_EMOTE, 16);
                    packet << uint32(101);                   // EmotesText: wave
                    packet << uint32(0);
                    packet << ObjectGuid();
                    ChatHandlers::HandleTextEmote(*session, packet);
                }
                const bool speakAfter = p.CanSpeak();
                char out[80];
                snprintf(out, sizeof(out), "emoteflood=%s(could=%d,can=%d)", speakBefore && !speakAfter ? "OK" : "BUG",
                    speakBefore ? 1 : 0, speakAfter ? 1 : 0);
                Verdict(out);
            }
        };

        /**
         * S3614 `loot-own-faction`: Argaloth's loot (47120) filled 2,000 times for an Alliance owner. OK: no item only
         * the Horde can use, and Alliance items among them.
         */
        class LootOwnFaction : public OneStepScenario
        {
        public:
            LootOwnFaction() : OneStepScenario("loot-own-faction", 3614) {}

        protected:
            void Read(Player& p) override
            {
                uint32 own = 0;
                uint32 other = 0;
                for (uint32 n = 0; n < 2000; ++n)
                {
                    Loot loot(&p);
                    if (!loot.FillLoot(47120, LootTemplates_Creature, &p, true))
                    {
                        Verdict("INVALID(no loot 47120)");
                        return;
                    }
                    for (LootItem const& item : loot.items)
                    {
                        ItemPrototype const* proto = item.type == LOOT_ITEM_TYPE_ITEM ? ObjectMgr::GetItemPrototype(item.itemid) : NULL;
                        if (proto)
                        {
                            own += (proto->Flags2 & ITEM_FLAG2_ALLIANCE_ONLY) ? 1 : 0;
                            other += (proto->Flags2 & ITEM_FLAG2_HORDE_ONLY) ? 1 : 0;
                        }
                    }
                }
                char out[80];
                snprintf(out, sizeof(out), "factionloot=%s(own=%u,other=%u)", own && !other ? "OK" : "BUG", own, other);
                Verdict(out);
            }
        };

        /**
         * S3615 `quest-push-gates`: a grouped player pushes to his partner a quest that cannot be shared (27473), a
         * sharable one he is not on (2158), and the same one once he is on it. OK: the partner is offered it only the
         * third time.
         */
        class QuestPushGates : public OneStepScenario
        {
        public:
            QuestPushGates() : OneStepScenario("quest-push-gates", 3615) {}

        protected:
            void Read(Player& p) override
            {
                Player* partner = SpawnPlayer(P0.x, P0.y + 3.0f, Ground(P0.x, P0.y + 3.0f, P0.z), 0.0f);
                Quest const* sharable = sObjectMgr.GetQuestTemplate(2158);
                Quest const* unsharable = sObjectMgr.GetQuestTemplate(27473);
                if (!partner || !sharable || !unsharable)
                {
                    Verdict("INVALID(partner or quest missing)");
                    return;
                }
                std::unique_ptr<Group> group(new Group());
                p.SetGroup(group.get(), 0);
                partner->SetGroup(group.get(), 0);

                const bool canTake = partner->CanTakeQuest(sharable, false) && partner->CanTakeQuest(unsharable, false);
                const bool offeredUnsharable = Push(p, *partner, 27473);
                const bool offeredNotHeld = Push(p, *partner, 2158);
                p.AddQuest(sharable, NULL);
                const bool offeredHeld = Push(p, *partner, 2158);

                p.SetGroup(NULL);
                partner->SetGroup(NULL);
                char out[120];
                snprintf(out, sizeof(out), "questpush=%s(cantake=%d,unsharable=%d,notheld=%d,held=%d)",
                    canTake && !offeredUnsharable && !offeredNotHeld && offeredHeld ? "OK" : "BUG",
                    canTake ? 1 : 0, offeredUnsharable ? 1 : 0, offeredNotHeld ? 1 : 0, offeredHeld ? 1 : 0);
                Verdict(out);
            }

        private:
            /// Pushes `quest` and answers whether the partner was offered it, clearing the offer.
            static bool Push(Player& p, Player& partner, uint32 quest)
            {
                WorldPacket packet(CMSG_PUSHQUESTTOPARTY, 4);
                packet << uint32(quest);
                QuestHandlers::HandlePushQuestToParty(*SessionOf(p), packet);
                const bool offered = !partner.GetDividerGuid().IsEmpty();
                partner.ClearDividerGuid();
                return offered;
            }
        };
    }

    void RegisterSystemsScenarios(Runner& r)
    {
        r.Register(new GoblinBestDeals());
        r.Register(new BattlegroundPopLeavesQueues());
        r.Register(new ArenaWinConquest());
        r.Register(new TextEmoteFlood());
        r.Register(new LootOwnFaction());
        r.Register(new QuestPushGates());
    }
}
