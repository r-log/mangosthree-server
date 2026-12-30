/**
 * ScriptDev3 is an extension for mangos providing enhanced features for
 * area triggers, creatures, game objects, instances, items, and spells beyond
 * the default database scripting in mangos.
 *
 * Copyright (C) 2006-2013 ScriptDev2 <http://www.scriptdev2.com/>
 * Copyright (C) 2014-2026 MaNGOS <https://www.getmangos.eu>
 *
 * This program is free software; you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation; either version 2 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program; if not, write to the Free Software
 * Foundation, Inc., 59 Temple Place, Suite 330, Boston, MA  02111-1307  USA
 *
 * World of Warcraft, and all World of Warcraft or Warcraft art, images,
 * and lore are copyrighted by Blizzard Entertainment, Inc.
 */

/**
 * ScriptData
 * SDName:      Durotar_Quests
 * SD%Complete: 100
 * SDComment:   Quest support: 25165, 25167, 25171, 25179, 25187, 25194, 25236, 25257, 25258, 25259.
 * SDCategory:  Durotar
 * EndScriptData
 */

/**
 * ContentData
 * npc_northwatch_supply_crate
 * npc_clattering_scorpid
 * npc_raider_jhash
 * npc_drowned_thunder_lizard
 * item_thonks_spyglass
 * npc_wayward_plainstrider
 * npc_injured_razor_hill_grunt
 * npc_durotar_challenger
 * npc_shin_stonepillar
 * npc_fable_wolf
 * EndContentData
 */

#include "legacy/include/precompiled.h"
#include "combat/ThreatManager.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/Path.h"
#include "entities/player/quests/QuestStatusMgr.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <algorithm>
#include <list>
#include <set>
#include <vector>

namespace
{
    /// Whether `player` holds `quest` with its objectives still open.
    bool IsOnQuest(Player* player, uint32 quest)
    {
        return player->GetQuestStatusMgr().GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE;
    }

    /// The player behind `unit` (himself, or the owner of a pet or charm), or NULL.
    Player* PlayerOf(Unit* unit)
    {
        return unit ? unit->GetCharmerOrOwnerPlayerOrPlayerItself() : NULL;
    }

    /// Every player on the creature's threat list, and `extra`, who still needs `quest`.
    std::set<Player*> PlayersOnQuest(Creature* creature, uint32 quest, Unit* extra)
    {
        std::set<Player*> players;
        if (Player* player = PlayerOf(extra))
        {
            players.insert(player);
        }
        ThreatList const& threat = creature->Combat().GetThreatManager().getThreatList();
        for (ThreatList::const_iterator itr = threat.begin(); itr != threat.end(); ++itr)
        {
            if (Player* player = PlayerOf(creature->GetMap()->GetUnit((*itr)->getUnitGuid())))
            {
                players.insert(player);
            }
        }
        for (std::set<Player*>::iterator itr = players.begin(); itr != players.end();)
        {
            if (IsOnQuest(*itr, quest))
            {
                ++itr;
            }
            else
            {
                players.erase(itr++);
            }
        }
        return players;
    }
}

/*######
## npc_northwatch_supply_crate, Breaking the Chain (25167)
######*/

enum
{
    NPC_NORTHWATCH_LUG          = 39245,
    NPC_NORTHWATCH_LUG_ALT      = 39249,

    CRATE_LETS_GO_YARDS         = 50,           ///< past any bow, and well inside the range the world is updated in; chosen
};

/// A crate rides on the lugs that carry it: it is attacked like a creature, it never moves or fights, and when it
/// breaks it falls on its carriers.
struct npc_northwatch_supply_crate : public CreatureScript
{
    npc_northwatch_supply_crate() : CreatureScript("npc_northwatch_supply_crate") {}

    struct npc_northwatch_supply_crateAI : public ScriptedAI
    {
        explicit npc_northwatch_supply_crateAI(Creature* creature) : ScriptedAI(creature) {}

        void Reset() override {}
        void AttackStart(Unit* /*who*/) override {}
        void MoveInLineOfSight(Unit* /*who*/) override {}

        void EnterEvadeMode() override
        {
            m_creature->Combat().DeleteThreatList();
            m_creature->Combat().CombatStop(true);
            m_creature->SetLootRecipient(NULL);
            m_creature->SetHealth(m_creature->GetMaxHealth());
        }

        void UpdateAI(const uint32 /*diff*/) override
        {
            if (!m_creature->IsInCombat())
            {
                return;
            }
            // a crate chases nobody: once all who struck it have gone, they are let out of combat
            ThreatList const& foes = m_creature->Combat().GetThreatManager().getThreatList();
            for (HostileReference const* foe : foes)
            {
                Unit* who = m_creature->GetMap()->GetUnit(foe->getUnitGuid());
                if (who && who->Where().WithinDist(m_creature->Where(), CRATE_LETS_GO_YARDS))
                {
                    return;
                }
            }
            EnterEvadeMode();
        }

        void JustDied(Unit* killer) override
        {
            Player* player = PlayerOf(killer);
            if (!player)
            {
                return;
            }
            uint32 const carriers[] = { NPC_NORTHWATCH_LUG, NPC_NORTHWATCH_LUG_ALT };
            for (uint32 entry : carriers)
            {
                std::list<Creature*> lugs;
                GetCreatureListWithEntryInGrid(lugs, m_creature, entry, 7.0f);
                for (Creature* lug : lugs)
                {
                    if (lug->IsAlive())
                    {
                        // the crate falls on him: the kill is the breaker's
                        player->Combat().DealDamage(lug, lug->GetHealth(), NULL, DIRECT_DAMAGE,
                                                    SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                    }
                }
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) override
    {
        return new npc_northwatch_supply_crateAI(creature);
    }
};

/*######
## npc_clattering_scorpid, Never Trust a Big Barb and a Smile (25165)
######*/

enum
{
    SAY_SCORPID_ENVENOM         = -1001500,

    SPELL_WEAK_POISON_PROC      = 6752,
    SPELL_ENVENOM               = 73672,
    NPC_EXTRACTION_TOTEM        = 39236,
};

/// The totem takes a sample from a scorpid whose Envenom lands within its reach (the radius of its own aura, 73674).
float const TOTEM_REACH = 15.0f;

struct npc_clattering_scorpid : public CreatureScript
{
    npc_clattering_scorpid() : CreatureScript("npc_clattering_scorpid") {}

    struct npc_clattering_scorpidAI : public ScriptedAI
    {
        explicit npc_clattering_scorpidAI(Creature* creature) : ScriptedAI(creature) { Reset(); }

        uint32 m_envenomTimer;

        void Reset() override
        {
            m_envenomTimer = urand(8000, 10000);
            if (!m_creature->Auras().HasAura(SPELL_WEAK_POISON_PROC))
            {
                m_creature->CastSpell(m_creature, SPELL_WEAK_POISON_PROC, true);
            }
        }

        void SpellHitTarget(Unit* /*target*/, SpellEntry const* spell) override
        {
            if (spell->ID != SPELL_ENVENOM)
            {
                return;
            }
            std::list<Creature*> totems;
            GetCreatureListWithEntryInGrid(totems, m_creature, NPC_EXTRACTION_TOTEM, TOTEM_REACH);
            for (Creature* totem : totems)
            {
                if (Player* owner = PlayerOf(totem))
                {
                    owner->KilledMonsterCredit(NPC_EXTRACTION_TOTEM);
                }
            }
        }

        void UpdateAI(const uint32 diff) override
        {
            if (!m_creature->SelectHostileTarget() || !m_creature->getVictim())
            {
                return;
            }

            if (m_envenomTimer <= diff)
            {
                if (DoCastSpellIfCan(m_creature->getVictim(), SPELL_ENVENOM) == CAST_OK)
                {
                    DoScriptText(SAY_SCORPID_ENVENOM, m_creature);
                    m_envenomTimer = urand(15000, 20000);
                }
            }
            else
            {
                m_envenomTimer -= diff;
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* creature) override
    {
        return new npc_clattering_scorpidAI(creature);
    }
};

/*######
## npc_raider_jhash, Riding On (25171)
######*/

enum
{
    QUEST_RIDING_ON             = 25171,
    TEXT_JHASH                  = 15572,
    TAXI_PATH_SENJIN_RAZOR_HILL = 2106,     ///< the client's own path from Sen'jin Village to Razor Hill
    MODEL_DUROTAR_RIDING_WOLF   = 2327,
};

#define GOSSIP_JHASH_RIDE "Can I catch a ride to Razor Hill?"

struct npc_raider_jhash : public CreatureScript
{
    npc_raider_jhash() : CreatureScript("npc_raider_jhash") {}

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        QuestStatus const status = player->GetQuestStatusMgr().GetQuestStatus(QUEST_RIDING_ON);
        if (status != QUEST_STATUS_COMPLETE && status != QUEST_STATUS_INCOMPLETE)
        {
            return false;
        }
        player->PlayerTalkClass->ClearMenus();
        player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, GOSSIP_JHASH_RIDE, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        player->SEND_GOSSIP_MENU(TEXT_JHASH, creature->GetObjectGuid());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 /*sender*/, uint32 action) override
    {
        if (action != GOSSIP_ACTION_INFO_DEF + 1)
        {
            return false;
        }
        player->CLOSE_GOSSIP_MENU();
        if (player->IsInCombat() || player->IsTaxiFlying())
        {
            return true;
        }
        // a mount or a form would refuse the ride
        player->Auras().RemoveSpellsCausingAura(SPELL_AURA_MOUNTED);
        player->Auras().RemoveSpellsCausingAura(SPELL_AURA_MOD_SHAPESHIFT);
        if (TAXI_PATH_SENJIN_RAZOR_HILL >= sTaxiPathNodesByPath.size() ||
            sTaxiPathNodesByPath[TAXI_PATH_SENJIN_RAZOR_HILL].empty())
        {
            return true;
        }
        // The path starts some 40 yards past him, further than a flight may be started from: he is put on its
        // first point, and put back if the ride is refused.
        TaxiPathNodeEntry const& start = sTaxiPathNodesByPath[TAXI_PATH_SENJIN_RAZOR_HILL][0];
        float const x = player->Where().X();
        float const y = player->Where().Y();
        float const z = player->Where().Z();
        float const facing = player->Where().Facing();
        player->SetPosition(start.Loc_0, start.Loc_1, start.Loc_2, facing);
        if (player->ActivateTaxiPathTo(TAXI_PATH_SENJIN_RAZOR_HILL))
        {
            player->Mount(MODEL_DUROTAR_RIDING_WOLF);
        }
        else
        {
            player->SetPosition(x, y, z, facing);
        }
        return true;
    }
};

/*######
## npc_drowned_thunder_lizard, Thunder Down Under (25236)
######*/

enum
{
    QUEST_THUNDER_DOWN_UNDER    = 25236,
    SPELL_ATTACH_TETHER         = 73945,
    SPELL_LIGHTNING_DISCHARGE   = 73958,
    FACTION_DISCHARGE           = 14,       ///< hostile to all, so the discharge strikes whoever stands by
};

struct npc_drowned_thunder_lizard : public CreatureScript
{
    npc_drowned_thunder_lizard() : CreatureScript("npc_drowned_thunder_lizard") {}

    /// It is drowned: hostile for its discharge alone, it fights nobody.
    struct npc_drowned_thunder_lizardAI : public ScriptedAI
    {
        explicit npc_drowned_thunder_lizardAI(Creature* creature) : ScriptedAI(creature) {}

        void Reset() override {}
        void MoveInLineOfSight(Unit* /*who*/) override {}
        void AttackStart(Unit* /*who*/) override {}
        void UpdateAI(const uint32 /*diff*/) override {}
    };

    CreatureAI* GetAI(Creature* creature) override
    {
        return new npc_drowned_thunder_lizardAI(creature);
    }

    bool OnSpellClick(Player* player, Creature* creature, uint32 spellId) override
    {
        if (spellId != SPELL_ATTACH_TETHER)
        {
            return false;
        }
        // one tether a corpse: it cannot be clicked again. It discharges after the two and a half seconds of its spell,
        // time enough to step back, and is hauled away.
        if (!creature->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK) ||
            !IsOnQuest(player, QUEST_THUNDER_DOWN_UNDER))
        {
            return true;
        }
        creature->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        player->CastSpell(creature, SPELL_ATTACH_TETHER, true);
        creature->SetFactionTemporary(FACTION_DISCHARGE, TEMPFACTION_ALL);
        creature->CastSpell(creature, SPELL_LIGHTNING_DISCHARGE, true);
        creature->ForcedDespawn(4000);
        return true;
    }
};

/*######
## item_thonks_spyglass, Lost in the Floods (25187)
######*/

enum
{
    QUEST_LOST_IN_THE_FLOODS    = 25187,
    NPC_THONK                   = 39323,
    NPC_TELESCOPE_CREDIT_FIRST  = 39357,    ///< Raggaran, the flooded hut, Misha, Zen'Taji: 39357 to 39360
    NPC_TELESCOPE_CREDIT_LAST   = 39360,
};

/// The spyglass works from Thonk's tower: each use finds the next one in trouble.
struct item_thonks_spyglass : public ItemScript
{
    item_thonks_spyglass() : ItemScript("item_thonks_spyglass") {}

    bool OnUse(Player* player, Item* item, SpellCastTargets const& /*targets*/) override
    {
        if (!GetClosestCreatureWithEntry(player, NPC_THONK, 15.0f))
        {
            player->SendEquipError(EQUIP_ERR_CANT_DO_RIGHT_NOW, item, NULL);
            return true;
        }
        if (IsOnQuest(player, QUEST_LOST_IN_THE_FLOODS))
        {
            for (uint32 credit = NPC_TELESCOPE_CREDIT_FIRST; credit <= NPC_TELESCOPE_CREDIT_LAST; ++credit)
            {
                if (!player->GetReqKillOrCastCurrentCount(QUEST_LOST_IN_THE_FLOODS, credit))
                {
                    player->KilledMonsterCredit(credit);
                    break;
                }
            }
        }
        return false;
    }
};

/*######
## npc_wayward_plainstrider, Unbidden Visitors (25194)
######*/

enum
{
    QUEST_UNBIDDEN_VISITORS     = 25194,
    NPC_SCARED_PLAINSTRIDER     = 39336,
    PLAINSTRIDER_FLEE_PCT       = 25,
    PLAINSTRIDER_FLEE_MS        = 6000,
};

/// A plainstrider hurt by someone who is to chase it off does not die: at a quarter of its health it gives up and
/// runs west, toward the river.
struct npc_wayward_plainstrider : public CreatureScript
{
    npc_wayward_plainstrider() : CreatureScript("npc_wayward_plainstrider") {}

    struct npc_wayward_plainstriderAI : public ScriptedAI
    {
        explicit npc_wayward_plainstriderAI(Creature* creature) : ScriptedAI(creature) {}

        bool m_fleeing = false;

        void Reset() override { m_fleeing = false; }
        void JustRespawned() override { Reset(); }
        void AttackStart(Unit* who) override
        {
            if (!m_fleeing)
            {
                ScriptedAI::AttackStart(who);
            }
        }

        void DamageTaken(Unit* dealer, uint32& damage) override
        {
            if (m_fleeing)
            {
                damage = 0;
                return;
            }
            uint32 const floor = m_creature->GetMaxHealth() * PLAINSTRIDER_FLEE_PCT / 100;
            if (m_creature->GetHealth() > damage + floor)
            {
                return;
            }
            std::set<Player*> const chasers = PlayersOnQuest(m_creature, QUEST_UNBIDDEN_VISITORS, dealer);
            if (chasers.empty())
            {
                return;
            }
            damage = m_creature->GetHealth() > floor ? m_creature->GetHealth() - floor : 0;
            m_fleeing = true;
            for (Player* player : chasers)
            {
                player->KilledMonsterCredit(NPC_SCARED_PLAINSTRIDER);
            }
            m_creature->Combat().DeleteThreatList();
            m_creature->Combat().CombatStop(true);
            m_creature->SetWalk(false);
            m_creature->GetMotionMaster()->MovePoint(1, m_creature->Where().X(), m_creature->Where().Y() + 40.0f,
                                                     m_creature->Where().Z());
            m_creature->ForcedDespawn(PLAINSTRIDER_FLEE_MS);
        }

        void UpdateAI(const uint32 diff) override
        {
            if (!m_fleeing)
            {
                ScriptedAI::UpdateAI(diff);
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) override
    {
        return new npc_wayward_plainstriderAI(creature);
    }
};

/*######
## npc_injured_razor_hill_grunt, Loss Reduction (25179)
######*/

enum
{
    QUEST_LOSS_REDUCTION        = 25179,
    NPC_INJURED_GRUNT           = 39270,
    SPELL_GRUNT_LOW_HEALTH      = 76143,

    SAY_GRUNT_LYING_1           = -1001501,     ///< to -1001505
    SAY_GRUNT_RESCUED_1         = -1001506,     ///< to -1001509
    SAY_GRUNT_LEAVING_1         = -1001510,     ///< to -1001513

    GRUNT_FOLLOW_MS             = 10000,        ///< no source for how long he follows; chosen
    GRUNT_RESPAWN_S             = 60,           ///< no source for the respawn; chosen
};

struct npc_injured_razor_hill_grunt : public CreatureScript
{
    npc_injured_razor_hill_grunt() : CreatureScript("npc_injured_razor_hill_grunt") {}

    struct npc_injured_razor_hill_gruntAI : public ScriptedAI
    {
        explicit npc_injured_razor_hill_gruntAI(Creature* creature) : ScriptedAI(creature) { Reset(); }

        ObjectGuid m_rescuer;
        uint32 m_followTimer;
        uint32 m_moanTimer;

        void Reset() override
        {
            m_rescuer.Clear();
            m_followTimer = 0;
            m_moanTimer = urand(20000, 60000);
        }

        void JustRespawned() override { Reset(); }

        /// The wounded fight nobody.
        void AttackStart(Unit* /*who*/) override {}
        void MoveInLineOfSight(Unit* /*who*/) override {}

        void ReceiveAIEvent(AIEventType eventType, Creature* /*sender*/, Unit* invoker, uint32 /*value*/) override
        {
            Player* player = invoker ? invoker->ToPlayer() : NULL;
            if (eventType != AI_EVENT_CUSTOM_A || !player)
            {
                return;
            }
            m_rescuer = player->GetObjectGuid();
            m_followTimer = GRUNT_FOLLOW_MS;
            m_creature->Auras().RemoveAurasDueToSpell(SPELL_GRUNT_LOW_HEALTH);
            m_creature->SetUInt32Value(UNIT_NPC_EMOTESTATE, 0);
            m_creature->SetStandState(UNIT_STAND_STATE_STAND);
            DoScriptText(SAY_GRUNT_RESCUED_1 - urand(0, 3), m_creature, player);
            m_creature->SetWalk(false);
            m_creature->GetMotionMaster()->MoveFollow(player, 1.0f, M_PI_F);
        }

        void UpdateAI(const uint32 diff) override
        {
            if (!m_rescuer)
            {
                if (m_moanTimer <= diff)
                {
                    DoScriptText(SAY_GRUNT_LYING_1 - urand(0, 4), m_creature);
                    m_moanTimer = urand(30000, 90000);
                }
                else
                {
                    m_moanTimer -= diff;
                }
                return;
            }
            if (!m_followTimer)
            {
                return;
            }
            if (m_followTimer <= diff)
            {
                m_followTimer = 0;
                DoScriptText(SAY_GRUNT_LEAVING_1 - urand(0, 3), m_creature, m_creature->GetMap()->GetPlayer(m_rescuer));
                m_creature->GetMotionMaster()->MoveIdle();
                m_creature->SetRespawnDelay(GRUNT_RESPAWN_S);
                m_creature->ForcedDespawn(3000);
            }
            else
            {
                m_followTimer -= diff;
            }
        }
    };

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        // a grunt on his feet has lost the look of the injured
        if (!creature->Auras().HasAura(SPELL_GRUNT_LOW_HEALTH) || !IsOnQuest(player, QUEST_LOSS_REDUCTION))
        {
            return false;       // the quest offer, or nothing
        }
        player->KilledMonsterCredit(NPC_INJURED_GRUNT, creature->GetObjectGuid());
        player->CLOSE_GOSSIP_MENU();
        creature->AI()->ReceiveAIEvent(AI_EVENT_CUSTOM_A, creature, player, 0);
        return true;
    }

    CreatureAI* GetAI(Creature* creature) override
    {
        return new npc_injured_razor_hill_gruntAI(creature);
    }
};

/*######
## npc_durotar_challenger, Ghislania, Griswold Hanniston, Gaur Icehorn (25257, 25258, 25259)
######*/

enum
{
    NPC_GHISLANIA               = 39351,
    NPC_GAUR_ICEHORN            = 39352,
    NPC_GRISWOLD_HANNISTON      = 39353,
    FACTION_CHALLENGED          = 14,
    CHALLENGER_YIELD_PCT        = 15,           ///< no source for the health at which they yield; chosen
};

#define GOSSIP_CHALLENGE "I'm here to challenge you in combat."

struct npc_durotar_challenger : public CreatureScript
{
    npc_durotar_challenger() : CreatureScript("npc_durotar_challenger") {}

    static uint32 QuestOf(uint32 entry)
    {
        switch (entry)
        {
            case NPC_GHISLANIA:             return 25257;
            case NPC_GRISWOLD_HANNISTON:    return 25258;
            default:                        return 25259;
        }
    }

    struct npc_durotar_challengerAI : public ScriptedAI
    {
        explicit npc_durotar_challengerAI(Creature* creature) : ScriptedAI(creature) {}

        bool m_challenged = false;
        bool m_yielded = false;

        void Reset() override
        {
            m_challenged = false;
            m_yielded = false;
            m_creature->ClearTemporaryFaction();
        }

        void AttackStart(Unit* who) override
        {
            if (!m_yielded)
            {
                ScriptedAI::AttackStart(who);
            }
        }

        void ReceiveAIEvent(AIEventType eventType, Creature* /*sender*/, Unit* invoker, uint32 /*value*/) override
        {
            Player* player = invoker ? invoker->ToPlayer() : NULL;
            if (eventType != AI_EVENT_CUSTOM_A || !player || m_creature->getVictim())
            {
                return;
            }
            m_challenged = true;
            m_creature->SetFactionTemporary(FACTION_CHALLENGED, TEMPFACTION_ALL);
            AttackStart(player);
        }

        void DamageTaken(Unit* dealer, uint32& damage) override
        {
            uint32 const floor = std::max<uint32>(1, m_creature->GetMaxHealth() * CHALLENGER_YIELD_PCT / 100);
            if (!m_yielded && m_creature->GetHealth() > damage + floor)
            {
                return;
            }
            // he cannot die: he yields
            damage = 0;
            if (m_yielded)
            {
                return;
            }
            m_yielded = true;
            if (!m_challenged)
            {
                return;         // beaten without a challenge: nothing to win
            }
            std::set<Player*> const victors =
                PlayersOnQuest(m_creature, QuestOf(m_creature->GetEntry()), dealer);
            for (Player* player : victors)
            {
                player->KilledMonsterCredit(m_creature->GetEntry(), m_creature->GetObjectGuid());
            }
        }

        void UpdateAI(const uint32 diff) override
        {
            if (!m_yielded)
            {
                ScriptedAI::UpdateAI(diff);
                return;
            }
            // the blow that beat him is over: he stands down, whole and friendly again
            EnterEvadeMode();
            m_creature->SetHealth(m_creature->GetMaxHealth());
        }
    };

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!IsOnQuest(player, QuestOf(creature->GetEntry())) || creature->getVictim())
        {
            return false;
        }
        player->PlayerTalkClass->ClearMenus();
        player->PrepareQuestMenu(creature->GetObjectGuid());
        player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, GOSSIP_CHALLENGE, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        uint32 const text = creature->GetEntry() == NPC_GHISLANIA ? 15641 :
                            creature->GetEntry() == NPC_GAUR_ICEHORN ? 15642 : 15643;
        player->SEND_GOSSIP_MENU(text, creature->GetObjectGuid());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* creature, uint32 /*sender*/, uint32 action) override
    {
        if (action != GOSSIP_ACTION_INFO_DEF + 1)
        {
            return false;
        }
        player->CLOSE_GOSSIP_MENU();
        creature->AI()->ReceiveAIEvent(AI_EVENT_CUSTOM_A, creature, player, 0);
        return true;
    }

    CreatureAI* GetAI(Creature* creature) override
    {
        return new npc_durotar_challengerAI(creature);
    }
};

/*######
## npc_shin_stonepillar, npc_fable_wolf, The Wolf and The Kodo (25205)
######*/

enum
{
    QUEST_WOLF_AND_KODO         = 25205,
    NPC_FABLE_WOLF              = 39364,
    NPC_FABLE_KODO              = 39365,
    TEXT_SHIN                   = 15612,
    SPELL_SUMMON_THE_WOLF       = 73840,
    SPELL_HUNTING               = 73841,
    SPELL_WOLF_DASH             = 73851,
    SPELL_WOLF_AND_KODOS_SIGHT  = 73919,    ///< the client's "Durotar Quest Invis 1": the kodos wear it too
    SAY_FABLE_START             = -1001514,
    SAY_FABLE_DASH_FIRST        = -1001522, ///< eight lines, -1001522 to -1001515
    SAY_FABLE_END_FIRST         = -1001523, ///< four lines, downward to -1001526
    FABLE_DASH_LINES            = 8,
    FABLE_END_LINES             = 4,
    FABLE_END_LINE_MS           = 3000,
};

// no source for how near the wolf must come; chosen
#define FABLE_KODO_RANGE 15.0f
#define GOSSIP_SHIN_FABLE "Can you tell me your fable, Shin?"

struct npc_shin_stonepillar : public CreatureScript
{
    npc_shin_stonepillar() : CreatureScript("npc_shin_stonepillar") {}

    bool OnGossipHello(Player* player, Creature* creature) override
    {
        if (!IsOnQuest(player, QUEST_WOLF_AND_KODO))
        {
            return false;
        }
        player->PlayerTalkClass->ClearMenus();
        player->PrepareQuestMenu(creature->GetObjectGuid());
        player->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, GOSSIP_SHIN_FABLE, GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + 1);
        player->SEND_GOSSIP_MENU(TEXT_SHIN, creature->GetObjectGuid());
        return true;
    }

    bool OnGossipSelect(Player* player, Creature* /*creature*/, uint32 /*sender*/, uint32 action) override
    {
        if (action != GOSSIP_ACTION_INFO_DEF + 1)
        {
            return false;
        }
        player->CLOSE_GOSSIP_MENU();
        if (!IsOnQuest(player, QUEST_WOLF_AND_KODO) || player->IsInCombat() || player->IsTaxiFlying())
        {
            return true;
        }
        player->Auras().RemoveSpellsCausingAura(SPELL_AURA_MOUNTED);
        player->Auras().RemoveSpellsCausingAura(SPELL_AURA_MOD_SHAPESHIFT);
        player->CastSpell(player, SPELL_SUMMON_THE_WOLF, true);
        return true;
    }
};

/// The wolf the player rides through the fable. It dresses its rider, tells a line at each Dash, ends the tale at a
/// kodo and brings him back; if he leaves it any other way, what it put on him comes off.
struct npc_fable_wolf : public CreatureScript
{
    npc_fable_wolf() : CreatureScript("npc_fable_wolf") {}

    struct npc_fable_wolfAI : public ScriptedAI
    {
        npc_fable_wolfAI(Creature* creature) : ScriptedAI(creature) { Reset(); }

        bool m_dressed = false;
        bool m_over = false;
        bool m_dashing = false;
        uint32 m_endLine = 0;
        uint32 m_endTimer = 0;
        std::vector<int32> m_lines;
        float m_homeX = 0.0f;
        float m_homeY = 0.0f;
        float m_homeZ = 0.0f;

        void Reset() override {}
        void AttackStart(Unit* /*who*/) override {}
        void MoveInLineOfSight(Unit* /*who*/) override {}

        Player* Rider()
        {
            return m_creature->GetMap()->GetPlayer(m_creature->GetCreatorGuid());
        }

        void Tell(Player* rider, int32 text)
        {
            DoScriptText(text, m_creature, rider);
        }

        void Undress()
        {
            m_over = true;
            if (Player* rider = Rider())
            {
                rider->Auras().RemoveAurasDueToSpell(SPELL_HUNTING);
                rider->Auras().RemoveAurasDueToSpell(SPELL_WOLF_AND_KODOS_SIGHT);
            }
        }

        void JustDied(Unit* /*killer*/) override
        {
            Undress();
        }

        void Finish(Player* rider)
        {
            rider->KilledMonsterCredit(NPC_FABLE_KODO);
            Undress();
            m_creature->Auras().RemoveSpellsCausingAura(SPELL_AURA_CONTROL_VEHICLE);
            rider->NearTeleportTo(m_homeX, m_homeY, m_homeZ, rider->Where().Facing());
            m_creature->ForcedDespawn(1000);
        }

        void UpdateAI(const uint32 diff) override
        {
            if (m_over)
            {
                return;
            }
            bool const ridden = m_creature->Auras().HasAuraType(SPELL_AURA_CONTROL_VEHICLE);
            Player* rider = Rider();
            if (!ridden || !rider)
            {
                if (m_dressed)
                {
                    Undress();
                    m_creature->ForcedDespawn(1000);
                }
                return;
            }
            if (!m_dressed)
            {
                m_dressed = true;
                // where he is brought back to: the wolf rose beside him at Shin's side
                m_homeX = m_creature->Where().X();
                m_homeY = m_creature->Where().Y();
                m_homeZ = m_creature->Where().Z();
                rider->CastSpell(rider, SPELL_WOLF_AND_KODOS_SIGHT, true);
                rider->CastSpell(rider, SPELL_HUNTING, true);
                for (int32 i = 0; i < FABLE_DASH_LINES; ++i)
                {
                    m_lines.push_back(SAY_FABLE_DASH_FIRST + i);
                }
                Tell(rider, SAY_FABLE_START);
                return;
            }
            if (m_endLine)
            {
                if (m_endTimer > diff)
                {
                    m_endTimer -= diff;
                    return;
                }
                if (m_endLine >= FABLE_END_LINES)
                {
                    Finish(rider);
                    return;
                }
                Tell(rider, SAY_FABLE_END_FIRST - int32(m_endLine));
                ++m_endLine;
                m_endTimer = FABLE_END_LINE_MS;
                return;
            }
            bool const dashing = m_creature->Auras().HasAura(SPELL_WOLF_DASH);
            if (dashing && !m_dashing && !m_lines.empty())
            {
                uint32 const pick = urand(0, m_lines.size() - 1);
                Tell(rider, m_lines[pick]);
                m_lines.erase(m_lines.begin() + pick);
            }
            m_dashing = dashing;
            if (GetClosestCreatureWithEntry(m_creature, NPC_FABLE_KODO, FABLE_KODO_RANGE))
            {
                Tell(rider, SAY_FABLE_END_FIRST);
                m_endLine = 1;
                m_endTimer = FABLE_END_LINE_MS;
            }
        }
    };

    CreatureAI* GetAI(Creature* creature) override
    {
        return new npc_fable_wolfAI(creature);
    }
};

void AddSC_durotar_quests()
{
    Script* s;
    s = new npc_shin_stonepillar();
    s->RegisterSelf();
    s = new npc_fable_wolf();
    s->RegisterSelf();
    s = new npc_northwatch_supply_crate();
    s->RegisterSelf();
    s = new npc_clattering_scorpid();
    s->RegisterSelf();
    s = new npc_raider_jhash();
    s->RegisterSelf();
    s = new npc_drowned_thunder_lizard();
    s->RegisterSelf();
    s = new item_thonks_spyglass();
    s->RegisterSelf();
    s = new npc_wayward_plainstrider();
    s->RegisterSelf();
    s = new npc_injured_razor_hill_grunt();
    s->RegisterSelf();
    s = new npc_durotar_challenger();
    s->RegisterSelf();
}
