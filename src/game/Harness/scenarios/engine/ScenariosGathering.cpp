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
 * @file ScenariosGathering.cpp
 * @brief Mining, herbalism and skinning: the skill a node or corpse needs, one skill-up a node, and a node's
 *        experience (4520 to 4527).
 */

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "data/hooks/GameConfig.h"
#include "entities/creature/Creature.h"
#include "entities/gameobject/GameObject.h"
#include "entities/item/Item.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "maps/Map.h"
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
        const Pt GP = { -3122.6f, -261.3f, 46.0f };

        uint32 const kMiningSpell = 2575;
        uint32 const kHerbGathering = 2366;
        uint32 const kSkinningSpell = 8613;
        uint32 const kMiningPick = 2901;
        uint32 const kSkinningKnife = 7005;

        uint32 const kTinVein = 1732;               ///< Mining 50
        uint32 const kMageroyal = 1620;             ///< Herbalism 50
        uint32 const kObsidiumDeposit = 202736;     ///< Mining 425, ore of item level 81
        uint32 const kCinderbloom = 202747;         ///< Herbalism 425, herb of item level 81
        uint32 const kDarkwoodLurker = 46508;       ///< a level 85 beast with Savage Leather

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

        /// Gatherers, a node or a corpse beside them, and the casts and packets as a client has them.
        class GatherScenario : public Scenario
        {
        public:
            GatherScenario(char const* name, int order) : Scenario(name, order) {}
            bool UsesPlayer() const override { return true; }

        protected:
            /// A player of `level` who knows `spell`, holds its tool and has `value` in `skill`. Empty guid on failure.
            ObjectGuid Gatherer(uint32 level, uint32 spell, uint32 tool, uint16 skill, uint16 value)
            {
                Player* p = SpawnPlayer(GP.x, GP.y, Ground(GP.x, GP.y, GP.z), 0.0f);
                if (!p)
                {
                    return ObjectGuid();
                }
                StagePlan plan;
                plan.level = level;
                plan.spells.push_back(spell);
                if (!StagePlayer(*p, plan))
                {
                    return ObjectGuid();
                }
                p->SetSkill(skill, value, 525);
                if (tool)
                {
                    ItemPosCountVec dest;
                    if (p->CanStoreNewItem(NULL_BAG, NULL_SLOT, dest, tool, 1) != EQUIP_ERR_OK ||
                        !p->StoreNewItem(dest, tool, true))
                    {
                        return ObjectGuid();
                    }
                }
                return p->GetObjectGuid();
            }

            /// A node of `entry` two yards from the players.
            bool Node(ObjectGuid player, uint32 entry)
            {
                Player* p = sPlayerRegistry.Find(player);
                GameObject* go = p ? p->SummonGameObject(entry, GP.x + 2.0f, GP.y,
                                                         Ground(GP.x + 2.0f, GP.y, GP.z), 0.0f, 600000)
                                   : NULL;
                m_node = go ? go->GetObjectGuid() : ObjectGuid();
                return go != NULL;
            }

            /// A dead, looted creature of `entry` beside the players, ready to be skinned.
            bool Corpse(ObjectGuid killer, uint32 entry, uint32 level)
            {
                Creature* c = SpawnTarget(entry, level, GP.x + 2.0f, GP.y, Ground(GP.x + 2.0f, GP.y, GP.z), 3.14f);
                if (!c)
                {
                    return false;
                }
                c->SetLootRecipient(sPlayerRegistry.Find(killer));   // only who killed it may loot it
                c->SetDeathState(JUST_DIED);
                c->lootForBody = true;
                c->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SKINNABLE);
                m_node = c->GetObjectGuid();
                return true;
            }

            /// CMSG_CAST_SPELL at the node or the corpse, what the server answers kept.
            void Cast(ObjectGuid player, uint32 spell)
            {
                Player* p = sPlayerRegistry.Find(player);
                if (!p)
                {
                    return;
                }
                m_spell = spell;
                m_answer = 0;
                SpellCastTargets targets;
                if (m_node.IsGameObject())
                {
                    GameObject* go = p->GetMap()->GetGameObject(m_node);
                    if (!go)
                    {
                        return;
                    }
                    targets.setGOTarget(go);
                    targets.m_targetMask = TARGET_FLAG_OBJECT;
                }
                else
                {
                    Creature* c = Get(m_node);
                    if (!c)
                    {
                        return;
                    }
                    targets.setUnitTarget(c);
                }
                WorldPacket packet(CMSG_CAST_SPELL, 64);
                packet << uint8(1) << uint32(spell) << uint32(0) << uint8(0);
                WriteCastTargets(packet, targets);
                SessionOf(*p)->SetSocketlessSink(&GatherScenario::Heard, this);
                SpellHandlers::HandleCastSpell(*SessionOf(*p), packet);
            }

            /// Whether the player's loot window stands open on the node or corpse.
            bool Opened(ObjectGuid player)
            {
                Player* p = sPlayerRegistry.Find(player);
                return p && p->GetLootGuid() == m_node;
            }

            /// Closes the window, taking nothing: the node stays with what it holds.
            void Close(ObjectGuid player)
            {
                if (Player* p = sPlayerRegistry.Find(player))
                {
                    if (p->GetLootGuid())
                    {
                        p->GetSession()->DoLootRelease(p->GetLootGuid());
                    }
                }
            }

            uint32 Skill(ObjectGuid player, uint32 skill)
            {
                Player* p = sPlayerRegistry.Find(player);
                return p ? p->GetPureSkillValue(skill) : 0;
            }

            uint32 Xp(ObjectGuid player)
            {
                Player* p = sPlayerRegistry.Find(player);
                return p ? p->GetUInt32Value(PLAYER_XP) : 0;
            }

            /// What a level 81 node gives a level 81 character at the kill rate.
            static uint32 LevelXp()
            {
                return uint32(2500 * sGameConfig.getConfig(CONFIG_FLOAT_RATE_XP_KILL));
            }

            /// The verdict, the node gone with it.
            void Done(std::string const& body)
            {
                for (OwnedPlayer const& owned : SpawnedPlayers())
                {
                    Player* p = sPlayerRegistry.Find(owned.guid);
                    if (!p)
                    {
                        continue;
                    }
                    Close(owned.guid);
                    SessionOf(*p)->SetSocketlessSink(NULL, NULL);
                    if (m_node.IsGameObject())
                    {
                        if (GameObject* go = p->GetMap()->GetGameObject(m_node))
                        {
                            go->SetRespawnTime(0);
                            go->Delete();
                            m_node = ObjectGuid();
                        }
                    }
                }
                Verdict(body);
            }

            ObjectGuid m_node;
            uint32 m_spell = 0;
            uint32 m_answer = 0;        ///< the last cast failure's result, 0 for none
            uint32 m_xpLogs = 0;        ///< SMSG_LOG_XPGAIN packets
            uint32 m_xpKind = 99;       ///< the kind byte of the last one: 1 is experience with no kill

        private:
            static void Heard(void* context, WorldPacket const& packet)
            {
                GatherScenario* self = static_cast<GatherScenario*>(context);
                WorldPacket copy(packet);
                if (packet.GetOpcode() == SMSG_CAST_FAILED)
                {
                    uint8 castCount = 0, result = 0;
                    uint32 spell = 0;
                    copy >> castCount >> spell >> result;
                    if (spell == self->m_spell)
                    {
                        self->m_answer = result;
                    }
                }
                else if (packet.GetOpcode() == SMSG_LOG_XPGAIN)
                {
                    ObjectGuid victim;
                    uint32 total = 0;
                    uint8 kind = 0;
                    copy >> victim >> total >> kind;
                    ++self->m_xpLogs;
                    self->m_xpKind = kind;
                }
            }
        };

        /// 4520 and 4521: a node needing 50 opens at 50 and not at 49.
        class NodeSkillNeeded : public GatherScenario
        {
        public:
            NodeSkillNeeded(char const* name, int order, uint32 node, uint32 spell, uint32 tool, uint16 skill)
                : GatherScenario(name, order), m_entry(node), m_cast(spell), m_tool(tool), m_skill(skill) {}

            void Prepare() override
            {
                m_who = Gatherer(20, m_cast, m_tool, m_skill, 49);
                if (!m_who || !Node(m_who, m_entry))
                {
                    Done("needed=INVALID(spawn failed)");
                    return;
                }
                At(1000, [this]() { Cast(m_who, m_cast); });
                At(7000, [this]()
                {
                    m_early = Opened(m_who);
                    m_refusal = m_answer;
                    if (Player* p = sPlayerRegistry.Find(m_who))
                    {
                        p->SetSkill(m_skill, 50, 525);
                    }
                    Cast(m_who, m_cast);
                });
                At(13000, [this]()
                {
                    bool const opened = Opened(m_who);
                    Done(Judge("needed", !m_early && m_refusal && opened,
                               "opened at 49: " + Num(m_early) + ", answer " + Num(m_refusal) + ", opened at 50: " +
                               Num(opened)));
                });
            }

        private:
            uint32 const m_entry, m_cast, m_tool;
            uint16 const m_skill;
            ObjectGuid m_who;
            bool m_early = false;
            uint32 m_refusal = 0;
        };

        /// 4522: a vein opened twice by one player raises his skill once.
        class OneSkillUp : public GatherScenario
        {
        public:
            OneSkillUp() : GatherScenario("gather-one-skillup", 4522) {}

            void Prepare() override
            {
                m_who = Gatherer(20, kMiningSpell, kMiningPick, SKILL_MINING, 50);
                if (!m_who || !Node(m_who, kTinVein))
                {
                    Done("skillup=INVALID(spawn failed)");
                    return;
                }
                At(1000, [this]() { Cast(m_who, kMiningSpell); });
                At(7000, [this]()
                {
                    m_first = Skill(m_who, SKILL_MINING);
                    Close(m_who);
                    Cast(m_who, kMiningSpell);
                });
                At(13000, [this]()
                {
                    bool const again = Opened(m_who);
                    uint32 const second = Skill(m_who, SKILL_MINING);
                    Done(Judge("skillup", m_first == 51 && again && second == 51,
                               "50 became " + Num(m_first) + ", opened again " + Num(again) + " and " + Num(second)));
                });
            }

        private:
            ObjectGuid m_who;
            uint32 m_first = 0;
        };

        /// 4523: an ore node gives experience once to each player who opens it, logged as experience with no kill.
        class NodeExperience : public GatherScenario
        {
        public:
            NodeExperience() : GatherScenario("gather-node-xp", 4523) {}

            void Prepare() override
            {
                m_who = Gatherer(81, kMiningSpell, kMiningPick, SKILL_MINING, 525);
                m_other = Gatherer(81, kMiningSpell, kMiningPick, SKILL_MINING, 525);
                if (!m_who || !m_other || !Node(m_who, kObsidiumDeposit))
                {
                    Done("xp=INVALID(spawn failed)");
                    return;
                }
                At(1000, [this]()
                {
                    m_before = Xp(m_who);
                    Cast(m_who, kMiningSpell);
                });
                At(7000, [this]()
                {
                    m_first = Xp(m_who) - m_before;
                    Close(m_who);
                    Cast(m_who, kMiningSpell);
                });
                At(13000, [this]()
                {
                    m_again = Xp(m_who) - m_before - m_first;
                    Close(m_who);
                    m_before = Xp(m_other);
                    Cast(m_other, kMiningSpell);
                });
                At(19000, [this]()
                {
                    uint32 const other = Xp(m_other) - m_before;
                    Done(Judge("xp", m_first == LevelXp() && m_xpKind == 1, "gained " + Num(m_first) + " of " +
                               Num(LevelXp()) + ", kind " + Num(m_xpKind)) + " | " +
                         Judge("once", m_first && !m_again && other == LevelXp() && m_xpLogs == 2,
                               "opened again " + Num(m_again) + ", a second miner " + Num(other) + ", logs " +
                               Num(m_xpLogs)));
                });
            }

        private:
            ObjectGuid m_who, m_other;
            uint32 m_before = 0, m_first = 0, m_again = 0;
        };

        /// 4524: a herb gives the same experience, and rested experience doubles it.
        class HerbExperienceRested : public GatherScenario
        {
        public:
            HerbExperienceRested() : GatherScenario("gather-herb-xp-rested", 4524) {}

            void Prepare() override
            {
                m_who = Gatherer(81, kHerbGathering, 0, SKILL_HERBALISM, 525);
                if (!m_who || !Node(m_who, kCinderbloom))
                {
                    Done("rested=INVALID(spawn failed)");
                    return;
                }
                At(1000, [this]()
                {
                    if (Player* p = sPlayerRegistry.Find(m_who))
                    {
                        p->SetRestBonus(100000.0f);
                    }
                    m_before = Xp(m_who);
                    Cast(m_who, kHerbGathering);
                });
                At(7000, [this]()
                {
                    uint32 const gained = Xp(m_who) - m_before;
                    uint32 const both = 2 * LevelXp();
                    Done(Judge("rested", gained == both, "gained " + Num(gained) + " of " + Num(both)));
                });
            }

        private:
            ObjectGuid m_who;
            uint32 m_before = 0;
        };

        /// 4525: a node opened with experience turned off, or at the level cap, gives none.
        class NoNodeExperience : public GatherScenario
        {
        public:
            NoNodeExperience() : GatherScenario("gather-no-xp", 4525) {}

            void Prepare() override
            {
                m_off = Gatherer(81, kMiningSpell, kMiningPick, SKILL_MINING, 525);
                m_capped = Gatherer(85, kMiningSpell, kMiningPick, SKILL_MINING, 525);
                Player* p = sPlayerRegistry.Find(m_off);
                if (!p || !m_capped || !Node(m_off, kObsidiumDeposit))
                {
                    Done("none=INVALID(spawn failed)");
                    return;
                }
                p->SetFlag(PLAYER_FLAGS, PLAYER_FLAGS_XP_USER_DISABLED);
                At(1000, [this]()
                {
                    m_before = Xp(m_off);
                    Cast(m_off, kMiningSpell);
                });
                At(7000, [this]()
                {
                    m_opened = Opened(m_off);
                    m_offGain = Xp(m_off) - m_before;
                    Close(m_off);
                    m_before = Xp(m_capped);
                    Cast(m_capped, kMiningSpell);
                });
                At(13000, [this]()
                {
                    bool const opened = Opened(m_capped);
                    uint32 const gained = Xp(m_capped) - m_before;
                    Done(Judge("none", m_opened && opened && !m_offGain && !gained && !m_xpLogs,
                               "turned off " + Num(m_offGain) + ", at 85 " + Num(gained) + ", logs " + Num(m_xpLogs) +
                               ", opened " + Num(m_opened) + Num(opened)));
                });
            }

        private:
            ObjectGuid m_off, m_capped;
            uint32 m_before = 0, m_offGain = 0;
            bool m_opened = false;
        };

        /// 4526: a level 85 beast needs Skinning 490 (not 425).
        class SkinningNeeded : public GatherScenario
        {
        public:
            SkinningNeeded() : GatherScenario("skinning-skill-needed", 4526) {}

            void Prepare() override
            {
                m_who = Gatherer(85, kSkinningSpell, kSkinningKnife, SKILL_SKINNING, 489);
                if (!m_who || !Corpse(m_who, kDarkwoodLurker, 85))
                {
                    Done("needed=INVALID(spawn failed)");
                    return;
                }
                At(1000, [this]() { Cast(m_who, kSkinningSpell); });
                At(7000, [this]()
                {
                    m_early = Opened(m_who);
                    m_refusal = m_answer;
                    if (Player* p = sPlayerRegistry.Find(m_who))
                    {
                        p->SetSkill(SKILL_SKINNING, 490, 525);
                    }
                    Cast(m_who, kSkinningSpell);
                });
                At(13000, [this]()
                {
                    bool const opened = Opened(m_who);
                    Done(Judge("needed", !m_early && m_refusal && opened,
                               "opened at 489: " + Num(m_early) + ", answer " + Num(m_refusal) + ", opened at 490: " +
                               Num(opened)));
                });
            }

        private:
            ObjectGuid m_who;
            bool m_early = false;
            uint32 m_refusal = 0;
        };

        /// 4527: at 490 a level 85 corpse is orange (one skill point for sure), and skinning gives no experience.
        class SkinningUp : public GatherScenario
        {
        public:
            SkinningUp() : GatherScenario("skinning-skillup-no-xp", 4527) {}

            void Prepare() override
            {
                m_who = Gatherer(81, kSkinningSpell, kSkinningKnife, SKILL_SKINNING, 490);
                if (!m_who || !Corpse(m_who, kDarkwoodLurker, 85))
                {
                    Done("skinned=INVALID(spawn failed)");
                    return;
                }
                At(1000, [this]()
                {
                    m_before = Xp(m_who);
                    Cast(m_who, kSkinningSpell);
                });
                At(7000, [this]()
                {
                    bool const opened = Opened(m_who);
                    uint32 const skill = Skill(m_who, SKILL_SKINNING);
                    uint32 const gained = Xp(m_who) - m_before;
                    Done(Judge("skinned", opened && skill == 491 && !gained && !m_xpLogs,
                               "opened " + Num(opened) + ", 490 became " + Num(skill) + ", experience " + Num(gained)));
                });
            }

        private:
            ObjectGuid m_who;
            uint32 m_before = 0;
        };
    }

    void RegisterGatheringScenarios(Runner& r)
    {
        r.Register(new NodeSkillNeeded("gather-vein-skill", 4520, kTinVein, kMiningSpell, kMiningPick, SKILL_MINING));
        r.Register(new NodeSkillNeeded("gather-herb-skill", 4521, kMageroyal, kHerbGathering, 0, SKILL_HERBALISM));
        r.Register(new OneSkillUp());
        r.Register(new NodeExperience());
        r.Register(new HerbExperienceRested());
        r.Register(new NoNodeExperience());
        r.Register(new SkinningNeeded());
        r.Register(new SkinningUp());
    }
}
