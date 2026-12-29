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
 * @file ScenariosTitansGripLost.cpp
 * @brief A warrior who loses Titan's Grip with a two-hander in his off hand (3915 to 3918): a talent reset with room
 * in his bags and with none, a change of specialization, and a two-hander destroyed. The database is not written.
 */

#include "Harness/StagedWarriorScenario.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "persistence/characters/CharacterTransaction.h"

#include <string>
#include <vector>

namespace Harness
{
    namespace
    {
        const Pt GP = { -3122.6f, -261.3f, 46.0f };

        /// The warrior staging's gear and talents, which its scenarios alone may name.
        struct Fury : StagedWarriorScenario
        {
            using StagedWarriorScenario::kTwoHander;
            using StagedWarriorScenario::kTitanOffHander;
            using StagedWarriorScenario::kTitansGrip;
            using StagedWarriorScenario::kTitansGripPenalty;

            static StagePlan Plan()
            {
                StagePlan plan;
                plan.level = 85;
                std::vector<uint32> path = FuryPath();
                path.push_back(kTitansGrip);
                plan.talents = FuryTalents(path);
                plan.spells.assign(std::begin(kWeaponSkills), std::end(kWeaponSkills));
                return plan;
            }
        };

        std::string Judge(std::string const& name, bool ok, std::string const& seen)
        {
            return name + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        class GripScenario : public Scenario
        {
        public:
            GripScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

            void Prepare() override
            {
                Player* p = SpawnPlayer(GP.x, GP.y, Ground(GP.x, GP.y, GP.z), 0.0f);
                if (!p || !StagePlayer(*p, Fury::Plan()))
                {
                    Verdict("setup=INVALID(no warrior with Titan's Grip)");
                    return;
                }
                CharacterTransaction::Discarding const discard;
                for (uint8 slot : { uint8(EQUIPMENT_SLOT_MAINHAND), uint8(EQUIPMENT_SLOT_OFFHAND) })
                {
                    p->DestroyItem(INVENTORY_SLOT_BAG_0, slot, true);
                }
                Item* main = Wear(*p, EQUIPMENT_SLOT_MAINHAND, Fury::kTwoHander);
                Item* off = Wear(*p, EQUIPMENT_SLOT_OFFHAND, Fury::kTitanOffHander);
                if (!p->CanTitanGrip() || !main || !off)
                {
                    Verdict("setup=INVALID(no two-hander in each hand)");
                    return;
                }
                Verdict(Run(*p, off));
            }

        protected:
            virtual std::string Run(Player& p, Item* off) = 0;

            static Item* Wear(Player& p, uint8 slot, uint32 entry)
            {
                uint16 dest = 0;
                p.setWeaponChangeTimer(0);
                return p.CanEquipNewItem(slot, dest, entry, false) == EQUIP_ERR_OK ? p.EquipNewItem(dest, entry, true) : NULL;
            }

            static Item* InOffHand(Player& p)
            {
                return p.GetInventoryMgr().GetItemByPos(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND);
            }

            /// Titan's Grip gone, the off hand empty and its two-hander in a bag.
            static std::string Bagged(Player& p, ObjectGuid off)
            {
                Item const* held = p.GetInventoryMgr().GetItemByGuid(off);
                bool const ok = !p.CanTitanGrip() && !InOffHand(p) && held && InventoryMgr::IsInventoryPos(held->GetPos());
                return Judge("bagged", ok, std::string(p.CanTitanGrip() ? "grip kept" : "grip lost") +
                             (InOffHand(p) ? ", off hand held" : ", off hand empty") + (held ? ", item his" : ", item gone"));
            }
        };

        /// 3915: a talent reset with room in his bags.
        class GripReset : public GripScenario
        {
        public:
            GripReset() : GripScenario("titans-grip-lost-reset", 3915) {}

        protected:
            std::string Run(Player& p, Item* off) override
            {
                ObjectGuid const id = off->GetObjectGuid();
                p.resetTalents(true);
                return Bagged(p, id);
            }
        };

        /// 3916: a talent reset with full bags: the two-hander comes by mail.
        class GripResetBagsFull : public GripScenario
        {
        public:
            GripResetBagsFull() : GripScenario("titans-grip-lost-bags-full", 3916) {}

        protected:
            std::string Run(Player& p, Item* off) override
            {
                ObjectGuid const id = off->GetObjectGuid();
                uint32 const guidLow = off->GetGUIDLow();
                ItemPosCountVec dest;
                while (p.CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, 2361, 1) == EQUIP_ERR_OK)
                {
                    p.StoreNewItem(dest, 2361, true);
                    dest.clear();
                }
                uint32 const mails = p.GetMailSize();
                p.resetTalents(true);
                bool const ok = !InOffHand(p) && !p.GetInventoryMgr().GetItemByGuid(id) && p.GetMailSize() == mails + 1 &&
                                p.GetMItem(guidLow);
                return Judge("mailed", ok, std::string(InOffHand(p) ? "off hand held" : "off hand empty") +
                             (p.GetMItem(guidLow) ? ", in the mail" : ", not in the mail"));
            }
        };

        /// 3917: a change to a specialization without Titan's Grip.
        class GripSpecChange : public GripScenario
        {
        public:
            GripSpecChange() : GripScenario("titans-grip-lost-spec-change", 3917) {}

        protected:
            std::string Run(Player& p, Item* off) override
            {
                ObjectGuid const id = off->GetObjectGuid();
                p.UpdateSpecCount(2);
                p.ActivateSpec(1);
                return Bagged(p, id);
            }
        };

        /// 3918: the penalty goes with a two-hander that is destroyed, as with one that is taken off.
        class GripDestroyed : public GripScenario
        {
        public:
            GripDestroyed() : GripScenario("titans-grip-penalty-destroyed", 3918) {}

        protected:
            std::string Run(Player& p, Item* /*off*/) override
            {
                bool const had = p.Auras().HasAura(Fury::kTitansGripPenalty);
                p.DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_MAINHAND, true);
                bool const kept = p.Auras().HasAura(Fury::kTitansGripPenalty);
                p.DestroyItem(INVENTORY_SLOT_BAG_0, EQUIPMENT_SLOT_OFFHAND, true);
                bool const left = p.Auras().HasAura(Fury::kTitansGripPenalty);
                return Judge("penalty", had && kept && !left, std::string(had ? "held" : "not held") +
                             (kept ? ", held with one two-hander" : ", gone with one two-hander") + (left ? ", left over" : ", gone"));
            }
        };
    }

    void RegisterTitansGripLostScenarios(Runner& r)
    {
        r.Register(new GripReset());
        r.Register(new GripResetBagsFull());
        r.Register(new GripSpecChange());
        r.Register(new GripDestroyed());
    }
}
