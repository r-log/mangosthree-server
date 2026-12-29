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
 * @file ScenariosDisenchant.cpp
 * @brief Disenchanting by the client's brackets (3930 and 3931).
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "session/WorldSession.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "session/packets/spells/CastTargetsPacket.h"
#include "spells/pipeline/Spell.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <cstdio>
#include <string>

namespace Harness
{
    namespace
    {
        const Pt DP = { -3122.6f, -261.3f, 46.0f };
        const uint32 kDisenchant = 13262;

        std::string Num(uint32 v)
        {
            char buf[16];
            snprintf(buf, sizeof(buf), "%u", v);
            return buf;
        }

        std::string Judge(char const* name, bool ok, std::string const& seen)
        {
            return std::string(name) + (ok ? "=OK(" : "=BUG(") + seen + ")";
        }

        /// A player who knows Disenchant, one item in his bags, casting at it as the client does.
        class DisenchantScenario : public Scenario
        {
        public:
            DisenchantScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

        protected:
            bool Hand(uint32 entry, uint16 skill)
            {
                Player* p = SpawnPlayer(DP.x, DP.y, Ground(DP.x, DP.y, DP.z), 0.0f);
                if (!p)
                {
                    return false;
                }
                p->learnSpell(kDisenchant, false);
                p->SetSkill(SKILL_ENCHANTING, skill, 525);
                ItemPosCountVec dest;
                if (p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, entry, 1) != EQUIP_ERR_OK)
                {
                    return false;
                }
                Item* item = p->StoreNewItem(dest, entry, true);
                if (!item)
                {
                    return false;
                }
                m_player = p->GetObjectGuid();
                m_item = item->GetObjectGuid();
                return true;
            }

            void Cast()
            {
                Player* p = sPlayerRegistry.Find(m_player);
                Item* item = p ? p->GetInventoryMgr().GetItemByGuid(m_item) : NULL;
                if (!item)
                {
                    return;
                }
                SpellCastTargets targets;
                targets.setItemTarget(item);
                WorldPacket packet(CMSG_CAST_SPELL, 64);
                packet << uint8(1) << uint32(kDisenchant) << uint32(0) << uint8(0);
                WriteCastTargets(packet, targets);
                SpellHandlers::HandleCastSpell(*SessionOf(*p), packet);
            }

            /// Whether the cast has opened the item's loot.
            bool Opened()
            {
                Player* p = sPlayerRegistry.Find(m_player);
                Item* item = p ? p->GetInventoryMgr().GetItemByGuid(m_item) : NULL;
                return item && item->HasGeneratedLoot();
            }

            /// Closes the loot window, which puts what is in it in the bags and uses the item up.
            Player* Close()
            {
                Player* p = sPlayerRegistry.Find(m_player);
                if (p)
                {
                    p->GetSession()->DoLootRelease(m_item);
                }
                return p;
            }

            ObjectGuid m_player, m_item;
        };

        /// 3930: a level 66-79 blue item (22843, Blood Guard's Chain Greaves) needs Enchanting 225: at 224 the cast
        /// opens nothing and is answered with the skill failure, at 225 it gives a Small Prismatic Shard or a Nexus
        /// Crystal and the item is gone.
        class DisenchantSkillNeeded : public DisenchantScenario
        {
        public:
            DisenchantSkillNeeded() : DisenchantScenario("disenchant-skill", 3930) {}

            void Prepare() override
            {
                if (!Hand(22843, 224))
                {
                    Verdict("refused=INVALID(spawn or store failed)");
                    return;
                }
                if (Player* p = sPlayerRegistry.Find(m_player))
                {
                    SessionOf(*p)->SetSocketlessSink(&DisenchantSkillNeeded::Heard, this);
                    Cast();
                    SessionOf(*p)->SetSocketlessSink(NULL, NULL);
                }
                At(4000, [this]()
                {
                    m_early = Opened();
                    if (Player* p = sPlayerRegistry.Find(m_player))
                    {
                        p->SetSkill(SKILL_ENCHANTING, 225, 525);
                    }
                    Cast();
                });
                At(8000, [this]()
                {
                    const bool opened = Opened();
                    Player* p = Close();
                    if (!p)
                    {
                        Verdict("refused=INVALID(the player was gone)");
                        return;
                    }
                    const uint32 got = p->GetInventoryMgr().GetItemCount(22448) + p->GetInventoryMgr().GetItemCount(20725);
                    const bool gone = !p->GetInventoryMgr().GetItemByGuid(m_item);
                    Verdict(Judge("refused", !m_early && m_answer == SPELL_FAILED_CANT_BE_DISENCHANTED_SKILL,
                                  "loot opened at 224: " + Num(m_early) + ", answer " + Num(m_answer)) + " | " +
                            Judge("taken", opened && gone && got > 0, "loot opened at 225: " + Num(opened) + ", item gone " +
                                  Num(gone) + ", materials " + Num(got)));
                });
            }

        private:
            static void Heard(void* context, WorldPacket const& packet)
            {
                if (packet.GetOpcode() != SMSG_CAST_FAILED)
                {
                    return;
                }
                WorldPacket copy(packet);
                uint8 castCount = 0, result = 0;
                uint32 spell = 0;
                copy >> castCount >> spell >> result;
                if (spell == kDisenchant)
                {
                    static_cast<DisenchantSkillNeeded*>(context)->m_answer = result;
                }
            }

            bool m_early = false;
            uint32 m_answer = 0;
        };

        /// 3931: a blue item of item level 41-45 (13398, Boots of the Shrieker) gives one Small Radiant Shard.
        class DisenchantRadiant : public DisenchantScenario
        {
        public:
            DisenchantRadiant() : DisenchantScenario("disenchant-small-radiant", 3931) {}

            void Prepare() override
            {
                if (!Hand(13398, 300))
                {
                    Verdict("shard=INVALID(spawn or store failed)");
                    return;
                }
                Cast();
                At(4000, [this]()
                {
                    Player* p = Close();
                    if (!p)
                    {
                        Verdict("shard=INVALID(the player was gone)");
                        return;
                    }
                    const uint32 radiant = p->GetInventoryMgr().GetItemCount(11177);
                    const uint32 brilliant = p->GetInventoryMgr().GetItemCount(14344);
                    Verdict(Judge("shard", radiant == 1 && !brilliant, "Small Radiant " + Num(radiant) + ", Large Brilliant " +
                                  Num(brilliant)));
                });
            }
        };
    }

    void RegisterDisenchantScenarios(Runner& r)
    {
        r.Register(new DisenchantSkillNeeded());
        r.Register(new DisenchantRadiant());
    }
}
