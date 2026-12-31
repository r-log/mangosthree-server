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

/**
 * @file ScenariosTailorCloth.cpp
 * @brief A tailor's extra cloth from a corpse (4790 to 4792): alone, in a group with one who is no tailor, and just
 * under the skill. The corpse's loot is rolled anew until it holds what the step needs.
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "data/world/ObjectMgr.h"
#include "economy/LootMgr.h"
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "persistence/characters/social/GroupRepository.h"
#include "session/WorldSession.h"
#include "session/handlers/economy/LootHandlers.h"
#include "social/groups/Group.h"
#include "social/groups/GroupRegistry.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace Harness
{
    namespace
    {
        const Pt CP = { -3122.6f, -261.3f, 46.0f };

        uint32 const kWight = 23992;                        ///< Putrid Wight, whose loot can hold cloth

        std::string Num(uint64 v) { return std::to_string(v); }

        std::string Judge(char const* name, bool ok, std::string const& seen)
        {
            return std::string(name) + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        /// What a loot window showed: the slots with their item and count.
        typedef std::map<uint8, std::pair<uint32, uint32> > Window;

        class TailorScenario : public Scenario
        {
        public:
            TailorScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

        protected:
            /// A level 85 player with Tailoring at `skill`, none at 0.
            Player* Stand(uint16 skill, float off = 0.0f)
            {
                Player* p = SpawnPlayer(CP.x, CP.y + off, Ground(CP.x, CP.y + off, CP.z), 0.0f);
                StagePlan plan;
                plan.level = 85;
                if (!p || !StagePlayer(*p, plan))
                {
                    return NULL;
                }
                if (skill)
                {
                    p->SetSkill(SKILL_TAILORING, skill, 525);
                }
                return p;
            }

            /// A dead creature beside the players that `killer` and his group may loot.
            Creature* Corpse(Player& killer)
            {
                Creature* c = Spawn(kWight, CP.x + 2.0f, CP.y, Ground(CP.x + 2.0f, CP.y, CP.z), 3.14f);
                if (c)
                {
                    c->SetLootRecipient(&killer);
                    c->SetDeathState(JUST_DIED);
                    c->PrepareBodyLootState();              // as a kill leaves the body
                }
                return c;
            }

            /// Opens the corpse for `p` and answers what his window shows.
            Window Open(Player& p, Creature& c)
            {
                m_window.clear();
                SessionOf(p)->SetSocketlessSink(&TailorScenario::Heard, this);
                p.SendLoot(c.GetObjectGuid(), LOOT_CORPSE);
                SessionOf(p)->SetSocketlessSink(NULL, NULL);
                return m_window;
            }

            /// Rolls the corpse's loot anew as `p` opens it, the loot before left unreleased.
            void Reroll(Player& p, Creature& c)
            {
                p.SetLootGuid(ObjectGuid());
                c.lootForBody = false;
                Open(p, c);
            }

            /// Whether a drop on a condition came with the roll: not every player may see one, whatever he sews.
            static bool Conditional(Loot const& loot)
            {
                for (LootItem const& item : loot.items)
                {
                    if (item.conditionId)
                    {
                        return true;
                    }
                }
                return false;
            }

            /// Rerolls until the loot holds cloth and, with `extra`, the tailor's extra of it.
            bool RollCloth(Player& p, Creature& c, bool extra)
            {
                for (uint32 i = 0; i < 400; ++i)
                {
                    Reroll(p, c);
                    if (Cloth(c.loot) && !Conditional(c.loot) && (!extra || Copies(c.loot)))
                    {
                        return true;
                    }
                }
                return false;
            }

            static bool IsCloth(uint32 entry)
            {
                ItemPrototype const* proto = ObjectMgr::GetItemPrototype(entry);
                return proto && proto->Class == ITEM_CLASS_TRADE_GOODS && proto->SubClass == ITEM_SUBCLASS_CLOTH;
            }

            /// The cloth the creature rolled, the tailors' copies left out.
            static uint32 Cloth(Loot const& loot)
            {
                uint32 count = 0;
                for (LootItem const& item : loot.items)
                {
                    count += !item.tailorCopy && IsCloth(item.itemid) ? item.count : 0;
                }
                return count;
            }

            static uint32 Copies(Loot const& loot)
            {
                uint32 count = 0;
                for (LootItem const& item : loot.items)
                {
                    count += item.tailorCopy ? item.count : 0;
                }
                return count;
            }

            static uint32 HeldCloth(Player& p, Loot const& loot)
            {
                std::map<uint32, uint32> held;
                for (LootItem const& item : loot.items)
                {
                    if (IsCloth(item.itemid))
                    {
                        held[item.itemid] = p.GetInventoryMgr().GetItemCount(item.itemid);
                    }
                }
                uint32 count = 0;
                for (std::pair<uint32 const, uint32> const& entry : held)
                {
                    count += entry.second;
                }
                return count;
            }

            static void Take(Player& p, uint8 slot)
            {
                WorldPacket data(CMSG_AUTOSTORE_LOOT_ITEM, 1);
                data << uint8(slot);
                LootHandlers::HandleAutostoreLootItem(*SessionOf(p), data);
            }

            /// Takes the money and every slot of the window but the tailors' extras, and closes it.
            void TakeShared(Player& p, Creature& c)
            {
                Window const window = Open(p, c);
                WorldPacket money(CMSG_LOOT_MONEY, 0);
                LootHandlers::HandleLootMoney(*SessionOf(p), money);
                for (Window::value_type const& slot : window)
                {
                    if (slot.first >= c.loot.items.size() || !c.loot.items[slot.first].tailorCopy)
                    {
                        Take(p, slot.first);
                    }
                }
                p.GetSession()->DoLootRelease(c.GetObjectGuid());
            }

            void TakeExtra(Player& p, Creature& c)
            {
                Window const window = Open(p, c);
                for (Window::value_type const& slot : window)
                {
                    Take(p, slot.first);
                }
                p.GetSession()->DoLootRelease(c.GetObjectGuid());
            }

            static bool Lootable(Player& p, Creature& c)
            {
                return c.HasFlag(UNIT_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE) && p.isAllowedToLoot(&c);
            }

        private:
            static void Heard(void* context, WorldPacket const& packet)
            {
                if (packet.GetOpcode() != SMSG_LOOT_RESPONSE)
                {
                    return;
                }
                TailorScenario* self = static_cast<TailorScenario*>(context);
                WorldPacket copy(packet);
                ObjectGuid guid;
                uint8 type = 0, items = 0, currencies = 0;
                uint32 gold = 0;
                copy >> guid >> type >> gold >> items >> currencies;
                for (uint8 i = 0; i < items; ++i)
                {
                    uint8 slot = 0, slotType = 0;
                    uint32 entry = 0, count = 0, display = 0, suffix = 0, property = 0;
                    copy >> slot >> entry >> count >> display >> suffix >> property >> slotType;
                    self->m_window[slot] = std::make_pair(entry, count);
                }
            }

            Window m_window;
        };

        /// 4790: a tailor alone is offered the same cloth once more, takes both, and only then is the corpse empty.
        class TailorAlone : public TailorScenario
        {
        public:
            TailorAlone() : TailorScenario("tailor-extra-cloth-alone", 4790) {}

            void Prepare() override
            {
                Player* p = Stand(400);
                Creature* c = p ? Corpse(*p) : NULL;
                if (!c || !RollCloth(*p, *c, false))
                {
                    Verdict("extra=INVALID(no player, corpse or cloth)");
                    return;
                }
                if (!RollCloth(*p, *c, true))
                {
                    Verdict("extra=BUG(400 corpses with cloth, never an extra)");
                    return;
                }
                uint32 const rolled = Cloth(c->loot), extra = Copies(c->loot);
                uint32 const before = HeldCloth(*p, c->loot);
                std::vector<LootItem> const items = c->loot.items;

                TakeShared(*p, *c);
                uint32 const afterShared = Held(*p, items) - before;
                bool const still = Lootable(*p, *c);
                TakeExtra(*p, *c);
                uint32 const afterBoth = Held(*p, items) - before;
                bool const empty = !c->HasFlag(UNIT_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE) && c->loot.items.empty();
                Verdict(Judge("extra", extra == rolled, "rolled " + Num(rolled) + ", extra " + Num(extra)) + " | " +
                        Judge("shared", afterShared == rolled && still,
                              "taken " + Num(afterShared) + ", still lootable " + Num(still)) + " | " +
                        Judge("both", afterBoth == rolled + extra && empty,
                              "taken " + Num(afterBoth) + ", corpse empty " + Num(empty)));
            }

        private:
            static uint32 Held(Player& p, std::vector<LootItem> const& items)
            {
                Loot loot(&p);
                loot.items = items;
                return HeldCloth(p, loot);
            }
        };

        /// 4791: in a group of a tailor and one who is none, only the tailor sees the extra; once nothing else is
        /// left the corpse is lootable for him alone, and it is empty when both have looted. A second tailor of the
        /// group, far off, gets none.
        class TailorInAGroup : public TailorScenario
        {
        public:
            TailorInAGroup() : TailorScenario("tailor-extra-cloth-group", 4791) {}

            void Prepare() override
            {
                Player* tailor = Stand(525);
                Player* other = Stand(0, 1.0f);
                Player* away = Stand(400, 200.0f);          // beyond the group reward distance
                if (!tailor || !other || !away)
                {
                    Verdict("seen=INVALID(spawn failed)");
                    return;
                }
                // a registered party with no rows: the load sets its id and ends at its unknown leader
                std::unique_ptr<Group> group(new Group());
                GroupDataRow row;
                row.groupId = 0x00F00001;
                group->LoadGroupFromDB(row);
                sGroupRegistry.Add(group.get());
                tailor->SetGroup(group.get(), 0);
                other->SetGroup(group.get(), 0);
                away->SetGroup(group.get(), 0);

                Verdict(Run(*tailor, *other, *away));

                tailor->SetGroup(NULL);
                other->SetGroup(NULL);
                away->SetGroup(NULL);
                sGroupRegistry.Remove(group.get());
            }

        private:
            /// Whether a tailor's copy stands in the player's own list.
            static bool CopyListed(Loot const& loot, Player const& p)
            {
                QuestItemMap::const_iterator list = loot.GetPlayerFFAItems().find(p.GetGUIDLow());
                if (list == loot.GetPlayerFFAItems().end())
                {
                    return false;
                }
                for (QuestItem const& entry : *list->second)
                {
                    if (loot.items[entry.index].tailorCopy)
                    {
                        return true;
                    }
                }
                return false;
            }

            std::string Run(Player& tailor, Player& other, Player& away)
            {
                Creature* c = Corpse(tailor);
                if (!c || !RollCloth(tailor, *c, false))
                {
                    return "seen=INVALID(no corpse or cloth)";
                }
                if (!RollCloth(tailor, *c, true))
                {
                    return "seen=BUG(400 corpses with cloth, never an extra)";
                }
                tailor.GetSession()->DoLootRelease(c->GetObjectGuid());

                // over many rolls the one far off wins nothing
                uint32 farWon = 0;
                for (uint32 i = 0; i < 100; ++i)
                {
                    if (!RollCloth(tailor, *c, false))
                    {
                        break;
                    }
                    farWon += CopyListed(c->loot, away) ? 1 : 0;
                }
                if (!RollCloth(tailor, *c, true))
                {
                    return "seen=BUG(400 corpses with cloth, never an extra)";
                }
                tailor.GetSession()->DoLootRelease(c->GetObjectGuid());

                uint32 const rolled = Cloth(c->loot), extra = Copies(c->loot);
                uint32 shared = 0;
                uint8 copySlot = 0;
                for (uint8 i = 0; i < c->loot.items.size(); ++i)
                {
                    if (c->loot.items[i].tailorCopy)
                    {
                        copySlot = i;
                    }
                    else
                    {
                        ++shared;
                    }
                }
                Window const his = Open(tailor, *c);
                tailor.GetSession()->DoLootRelease(c->GetObjectGuid());
                Window const theirs = Open(other, *c);
                Take(other, copySlot);                      // not his to take
                bool const refused = !HeldCloth(other, c->loot);
                other.GetSession()->DoLootRelease(c->GetObjectGuid());
                bool const only = refused && his.count(copySlot) && !theirs.count(copySlot) && theirs.size() == shared &&
                                  his.size() > theirs.size();

                TakeShared(other, *c);
                bool const forHim = Lootable(tailor, *c);
                bool const notThem = !other.isAllowedToLoot(c);
                TakeExtra(tailor, *c);
                bool const empty = !c->HasFlag(UNIT_DYNAMIC_FLAGS, UNIT_DYNFLAG_LOOTABLE) && c->loot.items.empty();
                return Judge("extra", extra == rolled, "rolled " + Num(rolled) + ", extra " + Num(extra)) + " | " +
                       Judge("seen", only, "tailor " + Num(his.size()) + " slots, other " + Num(theirs.size()) +
                             " of " + Num(shared)) + " | " +
                       Judge("left", forHim && notThem,
                             "tailor may loot " + Num(forHim) + ", other may not " + Num(notThem)) + " | " +
                       Judge("empty", empty, "corpse empty " + Num(empty)) + " | " +
                       Judge("far", !farWon, Num(farWon) + " of 100 rolls gave the one far off an extra");
            }
        };

        /// 4792: at 399 Tailoring no corpse with cloth holds an extra.
        class TailorUnderSkill : public TailorScenario
        {
        public:
            TailorUnderSkill() : TailorScenario("tailor-extra-cloth-under-skill", 4792) {}

            void Prepare() override
            {
                Player* p = Stand(399);
                Creature* c = p ? Corpse(*p) : NULL;
                uint32 withCloth = 0, withExtra = 0;
                for (uint32 i = 0; c && i < 400 && withCloth < 40; ++i)
                {
                    Reroll(*p, *c);
                    withCloth += Cloth(c->loot) ? 1 : 0;
                    withExtra += Copies(c->loot) ? 1 : 0;
                }
                if (withCloth < 20)
                {
                    Verdict("under=INVALID(corpses with cloth " + Num(withCloth) + ")");
                    return;
                }
                Verdict(Judge("under", !withExtra, Num(withExtra) + " extras on " + Num(withCloth) + " corpses with cloth"));
            }
        };
    }

    void RegisterTailorClothScenarios(Runner& r)
    {
        r.Register(new TailorAlone());
        r.Register(new TailorInAGroup());
        r.Register(new TailorUnderSkill());
    }
}
