/**
 * ScriptDev3 is an extension for mangos providing enhanced features for
 * area triggers, creatures, game objects, instances, items, and spells beyond
 * the default database scripting in mangos.
 *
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
 * SDName:      Echo_Isles_Sea_Witch
 * SD%Complete: 100
 * SDComment:   Quest support: 24812, 24813, 24814, the visions of 24814 and of More Than Expected.
 * SDCategory:  Durotar
 * EndScriptData
 */

/**
 * ContentData
 * npc_voljin_ancient_enemy
 * npc_ancient_enemy_actor
 * npc_fire_of_the_seas
 * npc_vanira_ancient_enemy
 * npc_spitescale_flag
 * item_territorial_fetish
 * npc_morakki
 * npc_zuni_companion
 * npc_voljin_visions
 * EndContentData
 */

#include "legacy/include/precompiled.h"
#include "entities/creature/TemporarySummon.h"
#include "entities/player/quests/QuestStatusMgr.h"
#include "data/records/CreatureRecords.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "entities/unit/UnitCombat.h"
#include "spells/auras/SpellAuras.h"
#include "spells/pipeline/Spell.h"

#include <algorithm>
#include <iterator>
#include <list>
#include <vector>

enum
{
    QUEST_NO_MORE_MERCY         = 24812,
    QUEST_TERRITORIAL_FETISH    = 24813,
    QUEST_AN_ANCIENT_ENEMY      = 24814,

    NPC_SMOKE_BUNNY             = 38003,
    NPC_VOLJIN_EVENT            = 38225,
    NPC_MANIFESTATION           = 38302,
    NPC_ZARJIRA                 = 38306,
    NPC_ZUNI_EVENT              = 38423,
    NPC_VANIRA                  = 38437,
    NPC_FIRE_OF_THE_SEAS        = 38542,
    NPC_SPITESCALE_FLAG         = 38560,
    NPC_ZUNI_LEVEL_2            = 38930,
    NPC_ZUNI_LEVEL_4            = 38932,
    NPC_VISION_GARROSH          = 38938,
    NPC_VISION_THRALL           = 38939,
    NPC_VISION_VOLJIN           = 38953,

    ITEM_TERRITORIAL_FETISH     = 52065,

    SPELL_SHOOT                 = 20463,
    SPELL_FEIGN_DEATH           = 29266,
    SPELL_FROSTBOLT             = 46987,
    SPELL_FROST_EXPLOSION       = 69252,
    SPELL_PLACE_FETISH          = 72070,
    SPELL_FETISH_AURA           = 72072,
    SPELL_DELUGE_OF_SHADOW      = 72044,
    SPELL_FROZEN_TORRENT        = 72045,
    SPELL_FIRE_OF_THE_SEAS      = 72250,
    SPELL_FREEZING_TOUCH        = 73004,
    SPELL_SEE_QUEST_INVIS_1     = 73147,
    SPELL_SEE_QUEST_INVIS_2     = 73148,
    SPELL_RITES_OF_VISION       = 73169,
    SPELL_HEALING_WAVE          = 73253,
    SPELL_LIGHTNING_BOLT        = 73254,
    SPELL_EARTH_SHOCK           = 73255,
    SPELL_FIRE_BEAM             = 73294,
    SPELL_STAMP_OUT_FIRE        = 73296,

    SAY_EVENT_VOLJIN_OPENING    = -1001300,
    SAY_EVENT_ZARJIRA_OPENING   = -1001301,
    SAY_EVENT_VANIRA_SPIRITS    = -1001302,
    SAY_EVENT_VOLJIN_FIRES      = -1001303,
    SAY_EVENT_ZARJIRA_LEAVE     = -1001304,
    SAY_EVENT_ZARJIRA_FOOL      = -1001305,
    SAY_EVENT_ZUNI_FIRES        = -1001306,
    SAY_EVENT_ZARJIRA_NOT_SO    = -1001307,
    SAY_EVENT_ZARJIRA_WANING    = -1001308,
    SAY_EVENT_VANIRA_ZUNI       = -1001309,
    SAY_EVENT_VOLJIN_DONE_1     = -1001310,
    SAY_EVENT_VOLJIN_DONE_2     = -1001311,
    SAY_EVENT_VOLJIN_DONE_3     = -1001312,
    SAY_EVENT_VANIRA_SOUL       = -1001313,
    SAY_EVENT_VANIRA_WATCHERS   = -1001314,
    SAY_EVENT_VANIRA_BACK       = -1001315,

    SAY_ZUNI_JOINS              = -1001320,
    SAY_ZUNI_KILL_FIRST         = -1001321,     // eight lines, -1001321 to -1001328
    SAY_ZUNI_DONE               = -1001329,

    SAY_THRALL_FIRST            = -1001330,     // the lines of the first vision, -1001330 on
    SAY_GARROSH_FIRST           = -1001350,     // the lines of the second, -1001350 on

    GOSSIP_MENU_VOLJIN_EVENT    = 11020,
    GOSSIP_MENU_VANIRA          = 11107,

    EVENT_CREDIT_RANGE          = 60            // the radius of the two credit spells (73589, 73534)
};

namespace
{
    /// Every player within `range` of `source` who holds `questId` unfinished is credited for `entry`.
    void CreditNearby(Creature* source, uint32 questId, uint32 entry, float range)
    {
        Map::PlayerList const& players = source->GetMap()->GetPlayers();
        for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
        {
            Player* player = itr->getSource();
            if (player && InReach(*source, *player, range) &&
                player->GetQuestStatusMgr().GetQuestStatus(questId) == QUEST_STATUS_INCOMPLETE)
            {
                player->KilledMonsterCredit(entry);
            }
        }
    }

    /// Puts `spellId`'s holder on `unit` as its own: Freezing Touch targets an area, which would catch the players.
    void PutOwnAura(Unit* unit, uint32 spellId)
    {
        SpellEntry const* spell = GetSpellStore()->LookupEntry(spellId);
        if (!spell || unit->Auras().HasAura(spellId))
        {
            return;
        }
        SpellAuraHolder* holder = CreateSpellAuraHolder(spell, unit, unit);
        for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            SpellEffectEntry const* effect = spell->GetSpellEffect(SpellEffectIndex(i));
            if (effect && effect->Effect == SPELL_EFFECT_APPLY_AURA)
            {
                holder->AddAura(CreateAura(spell, SpellEffectIndex(i), NULL, holder, unit), SpellEffectIndex(i));
            }
        }
        unit->Auras().AddSpellAuraHolder(holder);
    }
}

/*######
## npc_voljin_ancient_enemy
##
## The fight of An Ancient Enemy. Vol'jin runs it; every other actor is one the world spawns beside him. The lines and
## their order are the ones players of the time recorded; no source gives the times between them or the health at which
## the two ice phases start, so the phases run by time and these are chosen. Players may strike Zar'jira while the allies
## fight her, though only the script brings her down. While the fires burn she is out of reach and holds nobody in
## combat: a player in combat could not stamp them out.
## Also chosen, with no source: the times of the spirits and casts, a heal below 60% health, the two minutes the fires
## wait, the 15 s an empty hill waits before the event starts anew and its ten minute limit.
######*/

struct npc_voljin_ancient_enemy : public CreatureScript
{
    npc_voljin_ancient_enemy() : CreatureScript("npc_voljin_ancient_enemy") {}

    enum Phase
    {
        PHASE_IDLE,
        PHASE_INTRO,
        PHASE_ENGAGE,
        PHASE_FIGHT_ONE,
        PHASE_FIRES,
        PHASE_FIGHT_TWO,
        PHASE_LAST_ICE,
        PHASE_ZUNI_FALLS,
        PHASE_ENDING,
        PHASE_AFTER
    };

    struct npc_voljin_ancient_enemyAI : public ScriptedAI
    {
        npc_voljin_ancient_enemyAI(Creature* pCreature) : ScriptedAI(pCreature) { Reset(); }

        Phase m_phase = PHASE_IDLE;
        uint32 m_timer = 0;             ///< time left in the phase, or to the next line
        uint32 m_castTimer = 0;
        uint32 m_summonTimer = 0;
        uint32 m_emptyTimer = 0;        ///< time no player with the quest has been near
        uint32 m_runTimer = 0;          ///< time since the event began, the watchdog of a stuck one
        uint32 m_step = 0;              ///< line of the ending
        bool m_saidLeave = false;
        bool m_wasActive = false;
        std::vector<ObjectGuid> m_spirits;

        void Reset() override {}
        void EnterEvadeMode() override {}
        void AttackStart(Unit* /*who*/) override {}
        void MoveInLineOfSight(Unit* /*who*/) override {}

        void ReceiveAIEvent(AIEventType eventType, Creature* /*sender*/, Unit* invoker, uint32 /*misc*/) override
        {
            if (eventType != AI_EVENT_CUSTOM_A || !invoker)
            {
                return;
            }
            Player* player = invoker->ToPlayer();
            if (!player ||
                player->GetQuestStatusMgr().GetQuestStatus(QUEST_AN_ANCIENT_ENEMY) != QUEST_STATUS_INCOMPLETE)
            {
                return;
            }
            if (m_phase == PHASE_IDLE)
            {
                if (!Actor(NPC_ZARJIRA) || !Actor(NPC_VANIRA) || !Actor(NPC_ZUNI_EVENT))
                {
                    return;
                }
                // it runs on, and so resets, when every player has gone
                m_wasActive = m_creature->IsActiveObject();
                m_creature->SetActiveObjectState(true);
                CreditNearby(m_creature, QUEST_AN_ANCIENT_ENEMY, NPC_VOLJIN_EVENT, EVENT_CREDIT_RANGE);
                DoScriptText(SAY_EVENT_VOLJIN_OPENING, m_creature);
                m_runTimer = 0;
                m_emptyTimer = 0;
                Enter(PHASE_INTRO, 4000);
            }
            // one who comes while it runs hears nothing twice: talking to him is enough
            player->KilledMonsterCredit(NPC_VOLJIN_EVENT);
        }

        Creature* Actor(uint32 entry) const
        {
            return GetClosestCreatureWithEntry(m_creature, entry, 100.0f);
        }

        std::list<Creature*> Fires() const
        {
            std::list<Creature*> fires;
            if (Creature* zarjira = Actor(NPC_ZARJIRA))
            {
                GetCreatureListWithEntryInGrid(fires, zarjira, NPC_FIRE_OF_THE_SEAS, 20.0f);
            }
            return fires;
        }

        void Enter(Phase phase, uint32 ms)
        {
            m_phase = phase;
            m_timer = ms;
            m_castTimer = 1000;
            m_summonTimer = 1000;
        }

        bool AnyoneLeft() const
        {
            Map::PlayerList const& players = m_creature->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
            {
                Player* player = itr->getSource();
                if (player && player->IsAlive() && InReach(*m_creature, *player, 90.0f) &&
                    player->GetQuestStatusMgr().IsActiveQuest(QUEST_AN_ANCIENT_ENEMY))
                {
                    return true;
                }
            }
            return false;
        }

        /// Whoever fights the actor, or left a wound that still bleeds, is let out of combat.
        void LetGo(Creature* actor)
        {
            actor->Auras().RemoveAllAurasOnEvade();
            actor->Combat().DeleteThreatList();
            actor->Combat().CombatStop();
            actor->LoadCreatureAddon(true);
        }

        /// Each actor back where the world spawned him, standing, whole and without the fight's marks.
        void Restore(Creature* actor)
        {
            if (!actor)
            {
                return;
            }
            actor->Auras().RemoveAurasDueToSpell(SPELL_FREEZING_TOUCH);
            actor->Auras().RemoveAurasDueToSpell(SPELL_FEIGN_DEATH);
            actor->Auras().RemoveAurasDueToSpell(SPELL_DELUGE_OF_SHADOW);
            actor->Auras().RemoveAurasDueToSpell(SPELL_FROZEN_TORRENT);
            LetGo(actor);
            actor->Casting().InterruptNonMeleeSpells(false);
            actor->GetMotionMaster()->Clear();
            actor->GetMotionMaster()->MoveIdle();
            actor->SetStandState(UNIT_STAND_STATE_STAND);
            actor->SetVisibility(VISIBILITY_ON);
            actor->SetHealth(actor->GetMaxHealth());
            actor->NearTeleportTo(actor->Spawn().X(), actor->Spawn().Y(), actor->Spawn().Z(), actor->Spawn().Facing());
        }

        void DespawnSpirits()
        {
            for (ObjectGuid const& guid : m_spirits)
            {
                if (Creature* spirit = m_creature->GetMap()->GetCreature(guid))
                {
                    spirit->ForcedDespawn();
                }
            }
            m_spirits.clear();
        }

        void SetFires(bool lit, bool stampable)
        {
            for (Creature* fire : Fires())
            {
                if (lit)
                {
                    fire->CastSpell(fire, SPELL_FIRE_OF_THE_SEAS, true);
                }
                if (stampable)
                {
                    fire->SetFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                    if (Creature* zarjira = Actor(NPC_ZARJIRA))
                    {
                        fire->CastSpell(zarjira, SPELL_FIRE_BEAM, true);
                        // a fire in combat takes no click
                        fire->Combat().CombatStop();
                    }
                }
                else
                {
                    fire->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                }
            }
        }

        void ResetEvent()
        {
            DespawnSpirits();
            SetFires(true, false);
            Restore(Actor(NPC_ZARJIRA));
            Restore(Actor(NPC_VANIRA));
            Restore(Actor(NPC_ZUNI_EVENT));
            Restore(m_creature);
            if (Creature* zarjira = Actor(NPC_ZARJIRA))
            {
                zarjira->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_OOC_NOT_ATTACKABLE | UNIT_FLAG_PASSIVE);
                zarjira->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
            }
            m_phase = PHASE_IDLE;
            m_creature->SetActiveObjectState(m_wasActive);
        }

        void Approach(Creature* who, Creature* to, float yards, float side)
        {
            if (!who)
            {
                return;
            }
            float const angle = atan2(who->Where().Y() - to->Where().Y(), who->Where().X() - to->Where().X()) + side;
            who->SetWalk(false);
            who->GetMotionMaster()->MovePoint(1, to->Where().X() + yards * cos(angle),
                                              to->Where().Y() + yards * sin(angle), to->Where().Z());
        }

        /// A spirit of the Sea Witch for the fighters; never more than two stand.
        void SummonSpirit()
        {
            uint32 standing = 0;
            for (ObjectGuid const& guid : m_spirits)
            {
                Creature* spirit = m_creature->GetMap()->GetCreature(guid);
                standing += spirit && spirit->IsAlive() ? 1 : 0;
            }
            Creature* zarjira = Actor(NPC_ZARJIRA);
            if (standing >= 2 || !zarjira)
            {
                return;
            }
            float const angle = m_creature->Where().Facing() + 3.14159f * (m_spirits.size() % 2 ? 0.75f : 1.25f);
            Creature* spirit = m_creature->SummonCreature(NPC_MANIFESTATION,
                zarjira->Where().X() + 7.0f * cos(angle), zarjira->Where().Y() + 7.0f * sin(angle),
                zarjira->Where().Z(), 0.0f, TEMPSPAWN_TIMED_OOC_OR_DEAD_DESPAWN, 20000);
            if (!spirit)
            {
                return;
            }
            if (m_spirits.empty())
            {
                if (Creature* vanira = Actor(NPC_VANIRA))
                {
                    DoScriptText(SAY_EVENT_VANIRA_SPIRITS, vanira);
                }
            }
            m_spirits.push_back(spirit->GetObjectGuid());
            Map::PlayerList const& players = m_creature->GetMap()->GetPlayers();
            for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
            {
                Player* player = itr->getSource();
                if (player && player->IsAlive() && InReach(*spirit, *player, 50.0f) &&
                    player->GetQuestStatusMgr().IsActiveQuest(QUEST_AN_ANCIENT_ENEMY))
                {
                    spirit->AI()->AttackStart(player);
                    break;
                }
            }
        }

        /// The allies' blows, and the help they give a hurt player and Vol'jin's side against the spirits.
        void FightCasts()
        {
            Creature* zarjira = Actor(NPC_ZARJIRA);
            if (!zarjira)
            {
                return;
            }
            Creature* spirit = Actor(NPC_MANIFESTATION);
            m_creature->CastSpell(zarjira, SPELL_SHOOT, true);
            zarjira->CastSpell(m_creature, SPELL_FROSTBOLT, true);
            if (Creature* zuni = Actor(NPC_ZUNI_EVENT))
            {
                if (!zuni->Auras().HasAura(SPELL_FREEZING_TOUCH))
                {
                    zuni->CastSpell(spirit ? spirit : zarjira, SPELL_LIGHTNING_BOLT, true);
                }
            }
            if (Creature* vanira = Actor(NPC_VANIRA))
            {
                if (vanira->Auras().HasAura(SPELL_FREEZING_TOUCH))
                {
                    return;
                }
                Map::PlayerList const& players = m_creature->GetMap()->GetPlayers();
                for (Map::PlayerList::const_iterator itr = players.begin(); itr != players.end(); ++itr)
                {
                    Player* player = itr->getSource();
                    if (player && player->IsAlive() && player->GetHealth() * 100 < player->GetMaxHealth() * 60 &&
                        InReach(*vanira, *player, 40.0f))
                    {
                        vanira->CastSpell(player, SPELL_HEALING_WAVE, true);
                        break;
                    }
                }
            }
        }

        bool AllFiresOut() const
        {
            for (Creature* fire : Fires())
            {
                if (fire->Auras().HasAura(SPELL_FIRE_OF_THE_SEAS))
                {
                    return false;
                }
            }
            return true;
        }

        void Say(uint32 entry, int32 textId)
        {
            if (Creature* actor = Actor(entry))
            {
                DoScriptText(textId, actor);
            }
        }

        void UpdateAI(uint32 const diff) override
        {
            if (m_phase == PHASE_IDLE)
            {
                return;
            }
            m_runTimer += diff;
            m_emptyTimer = m_phase >= PHASE_ENDING || AnyoneLeft() ? 0 : m_emptyTimer + diff;
            if (m_emptyTimer >= 15000 || m_runTimer >= 10 * MINUTE * IN_MILLISECONDS ||
                !Actor(NPC_ZARJIRA) || !Actor(NPC_VANIRA) || !Actor(NPC_ZUNI_EVENT))
            {
                ResetEvent();
                return;
            }

            if ((m_phase == PHASE_FIGHT_ONE || m_phase == PHASE_FIGHT_TWO))
            {
                if (m_castTimer <= diff)
                {
                    FightCasts();
                    m_castTimer = 3000;
                }
                else
                {
                    m_castTimer -= diff;
                }
                if (m_summonTimer <= diff)
                {
                    SummonSpirit();
                    m_summonTimer = 7000;
                }
                else
                {
                    m_summonTimer -= diff;
                }
            }

            if (m_phase == PHASE_FIRES)
            {
                for (Creature* fire : Fires())
                {
                    if (!m_saidLeave && !fire->Auras().HasAura(SPELL_FIRE_OF_THE_SEAS))
                    {
                        m_saidLeave = true;
                        Say(NPC_ZARJIRA, SAY_EVENT_ZARJIRA_LEAVE);
                    }
                }
                if (AllFiresOut())
                {
                    Creature* vanira = Actor(NPC_VANIRA);
                    Creature* zuni = Actor(NPC_ZUNI_EVENT);
                    vanira->Auras().RemoveAurasDueToSpell(SPELL_FREEZING_TOUCH);
                    zuni->Auras().RemoveAurasDueToSpell(SPELL_FREEZING_TOUCH);
                    m_creature->Auras().RemoveAurasDueToSpell(SPELL_DELUGE_OF_SHADOW);
                    SetFires(false, false);
                    Say(NPC_ZARJIRA, SAY_EVENT_ZARJIRA_FOOL);
                    Actor(NPC_ZARJIRA)->RemoveFlag(UNIT_FIELD_FLAGS,
                                                   UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_OOC_NOT_ATTACKABLE);
                    Enter(PHASE_FIGHT_TWO, 12000);
                }
                else if (m_timer <= diff)
                {
                    ResetEvent();
                }
                else
                {
                    m_timer -= diff;
                }
                return;
            }

            if (m_timer > diff)
            {
                m_timer -= diff;
                return;
            }

            Creature* zarjira = Actor(NPC_ZARJIRA);
            Creature* vanira = Actor(NPC_VANIRA);
            Creature* zuni = Actor(NPC_ZUNI_EVENT);
            switch (m_phase)
            {
                case PHASE_INTRO:
                    DoScriptText(SAY_EVENT_ZARJIRA_OPENING, zarjira);
                    Approach(m_creature, zarjira, 14.0f, 0.0f);
                    Approach(vanira, zarjira, 16.0f, 0.4f);
                    Approach(zuni, zarjira, 10.0f, -0.4f);
                    zarjira->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_OOC_NOT_ATTACKABLE | UNIT_FLAG_PASSIVE);
                    Enter(PHASE_ENGAGE, 4000);
                    break;
                case PHASE_ENGAGE:
                    Enter(PHASE_FIGHT_ONE, 16000);
                    break;
                case PHASE_FIGHT_ONE:
                    DespawnSpirits();
                    LetGo(zarjira);
                    PutOwnAura(vanira, SPELL_FREEZING_TOUCH);
                    PutOwnAura(zuni, SPELL_FREEZING_TOUCH);
                    zarjira->CastSpell(m_creature, SPELL_DELUGE_OF_SHADOW, true);
                    DoScriptText(SAY_EVENT_VOLJIN_FIRES, m_creature);
                    m_saidLeave = false;
                    SetFires(true, true);
                    zarjira->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE);
                    Enter(PHASE_FIRES, 2 * MINUTE * IN_MILLISECONDS);
                    break;
                case PHASE_FIGHT_TWO:
                    DespawnSpirits();
                    PutOwnAura(m_creature, SPELL_FREEZING_TOUCH);
                    PutOwnAura(vanira, SPELL_FREEZING_TOUCH);
                    DoScriptText(SAY_EVENT_ZUNI_FIRES, zuni);
                    Approach(zuni, zarjira, 4.0f, 0.0f);
                    Enter(PHASE_LAST_ICE, 3000);
                    break;
                case PHASE_LAST_ICE:
                    DoScriptText(SAY_EVENT_ZARJIRA_NOT_SO, zarjira);
                    zarjira->CastSpell(zuni, SPELL_FROZEN_TORRENT, true);
                    zuni->GetMotionMaster()->Clear();
                    zuni->GetMotionMaster()->MoveIdle();
                    zuni->CastSpell(zuni, SPELL_FEIGN_DEATH, true);
                    Enter(PHASE_ZUNI_FALLS, 4000);
                    break;
                case PHASE_ZUNI_FALLS:
                    DoScriptText(SAY_EVENT_ZARJIRA_WANING, zarjira);
                    LetGo(zarjira);
                    zarjira->CastSpell(zarjira, SPELL_FROST_EXPLOSION, true);
                    zarjira->CastSpell(zarjira, SPELL_FEIGN_DEATH, true);
                    zarjira->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PASSIVE);
                    m_creature->Auras().RemoveAurasDueToSpell(SPELL_FREEZING_TOUCH);
                    vanira->Auras().RemoveAurasDueToSpell(SPELL_FREEZING_TOUCH);
                    // the speak credit again for whoever came too late to hear it offered
                    CreditNearby(zarjira, QUEST_AN_ANCIENT_ENEMY, NPC_VOLJIN_EVENT, EVENT_CREDIT_RANGE);
                    CreditNearby(zarjira, QUEST_AN_ANCIENT_ENEMY, NPC_ZARJIRA, EVENT_CREDIT_RANGE);
                    m_step = 0;
                    Enter(PHASE_ENDING, 2000);
                    break;
                case PHASE_ENDING:
                    switch (m_step++)
                    {
                        case 0:
                            DoScriptText(SAY_EVENT_VANIRA_ZUNI, vanira);
                            Approach(vanira, zuni, 1.5f, 0.0f);
                            m_timer = 3000;
                            break;
                        case 1:
                            DoScriptText(SAY_EVENT_VOLJIN_DONE_1, m_creature);
                            m_timer = 4000;
                            break;
                        case 2:
                            DoScriptText(SAY_EVENT_VOLJIN_DONE_2, m_creature);
                            m_timer = 5000;
                            break;
                        case 3:
                        {
                            DoScriptText(SAY_EVENT_VOLJIN_DONE_3, m_creature);
                            m_creature->SetWalk(false);
                            m_creature->GetMotionMaster()->MovePoint(2, m_creature->Spawn().X() - 20.0f,
                                m_creature->Spawn().Y() - 20.0f, m_creature->Spawn().Z());
                            m_timer = 4000;
                            break;
                        }
                        case 4:
                            m_creature->SetVisibility(VISIBILITY_OFF);
                            vanira->SetStandState(UNIT_STAND_STATE_KNEEL);
                            DoScriptText(SAY_EVENT_VANIRA_SOUL, vanira);
                            m_timer = 5000;
                            break;
                        case 5:
                            DoScriptText(SAY_EVENT_VANIRA_WATCHERS, vanira);
                            m_timer = 5000;
                            break;
                        default:
                            DoScriptText(SAY_EVENT_VANIRA_BACK, vanira);
                            Enter(PHASE_AFTER, 45000);      // time to ask Vanira for the way home; chosen
                            break;
                    }
                    break;
                case PHASE_AFTER:
                    ResetEvent();
                    break;
                default:
                    break;
            }
        }
    };

    bool OnGossipSelect(Player* pPlayer, Creature* pCreature, uint32 /*sender*/, uint32 /*action*/) override
    {
        if (pPlayer->PlayerTalkClass->GetGossipMenu().GetMenuId() != GOSSIP_MENU_VOLJIN_EVENT)
        {
            return false;
        }
        pPlayer->CLOSE_GOSSIP_MENU();
        pCreature->AI()->ReceiveAIEvent(AI_EVENT_CUSTOM_A, pCreature, pPlayer, 0);
        return true;
    }

    CreatureAI* GetAI(Creature* pCreature) override
    {
        return new npc_voljin_ancient_enemyAI(pCreature);
    }
};

/*######
## npc_ancient_enemy_actor
##
## Zar'jira and Zuni on the hill: they act only as the fight's script says, and no blow kills either.
######*/

struct npc_ancient_enemy_actor : public CreatureScript
{
    npc_ancient_enemy_actor() : CreatureScript("npc_ancient_enemy_actor") {}

    struct npc_ancient_enemy_actorAI : public ScriptedAI
    {
        npc_ancient_enemy_actorAI(Creature* pCreature) : ScriptedAI(pCreature) {}

        void Reset() override {}
        void AttackStart(Unit* /*who*/) override {}
        void MoveInLineOfSight(Unit* /*who*/) override {}

        void DamageTaken(Unit* /*dealer*/, uint32& damage) override
        {
            damage = std::min(damage, m_creature->GetHealth() > 1 ? m_creature->GetHealth() - 1 : 0);
        }

        void UpdateAI(uint32 const /*diff*/) override {}
    };

    CreatureAI* GetAI(Creature* pCreature) override
    {
        return new npc_ancient_enemy_actorAI(pCreature);
    }
};

/*######
## npc_fire_of_the_seas
######*/

struct npc_fire_of_the_seas : public CreatureScript
{
    npc_fire_of_the_seas() : CreatureScript("npc_fire_of_the_seas") {}

    struct npc_fire_of_the_seasAI : public ScriptedAI
    {
        npc_fire_of_the_seasAI(Creature* pCreature) : ScriptedAI(pCreature)
        {
            // its click row gives the template the flag; the fire offers it only in the fight
            m_creature->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
        }

        void Reset() override {}
        void AttackStart(Unit* /*who*/) override {}

        void SpellHit(Unit* /*caster*/, SpellEntry const* spell) override
        {
            // it can be stamped only while the fight offers it
            if (spell->ID == SPELL_STAMP_OUT_FIRE && m_creature->HasFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK))
            {
                m_creature->Auras().RemoveAurasDueToSpell(SPELL_FIRE_OF_THE_SEAS);
                m_creature->RemoveFlag(UNIT_NPC_FLAGS, UNIT_NPC_FLAG_SPELLCLICK);
                m_creature->Casting().InterruptNonMeleeSpells(false);
            }
        }

        void UpdateAI(uint32 const /*diff*/) override {}
    };

    CreatureAI* GetAI(Creature* pCreature) override
    {
        return new npc_fire_of_the_seasAI(pCreature);
    }
};

/*######
## npc_vanira_ancient_enemy
######*/

struct npc_vanira_ancient_enemy : public CreatureScript
{
    npc_vanira_ancient_enemy() : CreatureScript("npc_vanira_ancient_enemy") {}

    bool OnGossipSelect(Player* pPlayer, Creature* /*pCreature*/, uint32 /*sender*/, uint32 /*action*/) override
    {
        if (pPlayer->PlayerTalkClass->GetGossipMenu().GetMenuId() != GOSSIP_MENU_VANIRA)
        {
            return false;
        }
        pPlayer->CLOSE_GOSSIP_MENU();
        if (pPlayer->IsInCombat())
        {
            return true;
        }
        // beside Vol'jin in Darkspear Hold, where the quest is handed in
        pPlayer->TeleportTo(1, -1316.6f, -5601.4f, 23.8f, 3.98f);
        return true;
    }
};

/*######
## npc_spitescale_flag and item_territorial_fetish
##
## Place Territorial Fetish (72070) credits the caster at each cast, so a flag that carries a fetish must not take
## another. No source gives how long a fetish stays; a minute is chosen.
######*/

struct npc_spitescale_flag : public CreatureScript
{
    npc_spitescale_flag() : CreatureScript("npc_spitescale_flag") {}

    struct npc_spitescale_flagAI : public ScriptedAI
    {
        npc_spitescale_flagAI(Creature* pCreature) : ScriptedAI(pCreature) {}

        uint32 m_wearTimer = 0;

        void Reset() override {}
        void AttackStart(Unit* /*who*/) override {}

        void SpellHit(Unit* /*caster*/, SpellEntry const* spell) override
        {
            if (spell->ID == SPELL_PLACE_FETISH)
            {
                m_creature->CastSpell(m_creature, SPELL_FETISH_AURA, true);
                m_wearTimer = MINUTE * IN_MILLISECONDS;
            }
        }

        void UpdateAI(uint32 const diff) override
        {
            if (!m_wearTimer)
            {
                return;
            }
            if (m_wearTimer <= diff)
            {
                m_wearTimer = 0;
                m_creature->Auras().RemoveAurasDueToSpell(SPELL_FETISH_AURA);
            }
            else
            {
                m_wearTimer -= diff;
            }
        }
    };

    CreatureAI* GetAI(Creature* pCreature) override
    {
        return new npc_spitescale_flagAI(pCreature);
    }
};

struct item_territorial_fetish : public ItemScript
{
    item_territorial_fetish() : ItemScript("item_territorial_fetish") {}

    bool OnUse(Player* pPlayer, Item* pItem, const SpellCastTargets& /*pTargets*/) override
    {
        // the spell takes the nearest flag of its ten yards, with a fetish on it or not
        Creature* flag = GetClosestCreatureWithEntry(pPlayer, NPC_SPITESCALE_FLAG, 10.0f);
        if (!flag || !flag->Auras().HasAura(SPELL_FETISH_AURA))
        {
            return false;
        }
        pPlayer->SendEquipError(EQUIP_ERR_NONE, pItem, nullptr);
        if (SpellEntry const* spell = GetSpellStore()->LookupEntry(SPELL_PLACE_FETISH))
        {
            Spell::SendCastResult(pPlayer, spell, 1, SPELL_FAILED_BAD_TARGETS);
        }
        return true;
    }
};

/*######
## npc_morakki and npc_zuni_companion
##
## Zuni goes into Spitescale Cove with whoever takes No More Mercy. He leaves when the quest is handed in or given up,
## and when his player leaves the cove, logs out or goes to another map; Morakki calls him back.
## No source for the cove's centre and radius, his health (twice his player's), when he heals or how often he
## casts; chosen.
######*/

namespace
{
    float const COVE_X = -720.0f;
    float const COVE_Y = -5580.0f;
    float const COVE_RADIUS = 160.0f;

    /// The Zuni who follows `player`, if one stands.
    Creature* CompanionOf(Player* player)
    {
        for (uint32 entry : { uint32(NPC_ZUNI_LEVEL_2), uint32(NPC_ZUNI_LEVEL_4) })
        {
            std::list<Creature*> found;
            GetCreatureListWithEntryInGrid(found, player, entry, 200.0f);
            for (Creature* zuni : found)
            {
                if (zuni->IsTemporarySummon() &&
                    static_cast<TemporarySummon*>(zuni)->GetSummonerGuid() == player->GetObjectGuid())
                {
                    return zuni;
                }
            }
        }
        return NULL;
    }

    bool InCove(Player* player)
    {
        float const dx = player->Where().X() - COVE_X;
        float const dy = player->Where().Y() - COVE_Y;
        return dx * dx + dy * dy <= COVE_RADIUS * COVE_RADIUS;
    }

    bool WantsZuni(Player* player)
    {
        QuestStatus const status = player->GetQuestStatusMgr().GetQuestStatus(QUEST_NO_MORE_MERCY);
        return (status == QUEST_STATUS_INCOMPLETE || status == QUEST_STATUS_COMPLETE) &&
               !player->GetQuestRewardStatus(QUEST_NO_MORE_MERCY);
    }

    void CallZuni(Player* player)
    {
        if (!InCove(player) || !WantsZuni(player) || CompanionOf(player))
        {
            return;
        }
        // the client's level 2 and level 4 forms of him (73302 and 73571)
        uint32 const entry = player->getLevel() >= 4 ? NPC_ZUNI_LEVEL_4 : NPC_ZUNI_LEVEL_2;
        float const angle = player->Where().Facing() + 1.9f;
        Creature* zuni = player->SummonCreature(entry, player->Where().X() + 2.0f * cos(angle),
            player->Where().Y() + 2.0f * sin(angle), player->Where().Z(), player->Where().Facing(),
            TEMPSPAWN_MANUAL_DESPAWN, 0);
        if (zuni)
        {
            zuni->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_OOC_NOT_ATTACKABLE | UNIT_FLAG_PASSIVE);
            zuni->SetMaxHealth(player->GetMaxHealth() * 2);
            zuni->SetHealth(zuni->GetMaxHealth());
            DoScriptText(SAY_ZUNI_JOINS, zuni, player);
        }
    }
}

struct npc_morakki : public CreatureScript
{
    npc_morakki() : CreatureScript("npc_morakki") {}

    bool OnGossipHello(Player* pPlayer, Creature* /*pCreature*/) override
    {
        CallZuni(pPlayer);
        return false;
    }

    bool OnQuestAccept(Player* pPlayer, Creature* /*pCreature*/, Quest const* pQuest) override
    {
        if (pQuest->GetQuestId() == QUEST_NO_MORE_MERCY)
        {
            CallZuni(pPlayer);
        }
        return false;
    }
};

struct npc_zuni_companion : public CreatureScript
{
    npc_zuni_companion() : CreatureScript("npc_zuni_companion") {}

    struct npc_zuni_companionAI : public ScriptedAI
    {
        npc_zuni_companionAI(Creature* pCreature) : ScriptedAI(pCreature) {}

        uint32 m_thinkTimer = 500;
        uint32 m_castTimer = 2000;
        uint32 m_talkTimer = 0;
        ObjectGuid m_prey;
        bool m_saidDone = false;

        void Reset() override {}

        /// He is a helper, not a victim: nothing in the cove brings him down.
        void DamageTaken(Unit* /*dealer*/, uint32& damage) override
        {
            damage = std::min(damage, m_creature->GetHealth() > 1 ? m_creature->GetHealth() - 1 : 0);
        }

        void EnterEvadeMode() override
        {
            m_creature->Combat().CombatStop(true);
            m_creature->Combat().DeleteThreatList();
            m_creature->GetMotionMaster()->Clear();
        }

        Player* Owner() const
        {
            if (!m_creature->IsTemporarySummon())
            {
                return NULL;
            }
            return m_creature->GetMap()->GetPlayer(static_cast<TemporarySummon*>(m_creature)->GetSummonerGuid());
        }

        void Follow(Player* owner)
        {
            m_creature->SetWalk(false);
            m_creature->GetMotionMaster()->MoveFollow(owner, 2.0f, 1.9f);
        }

        void UpdateAI(uint32 const diff) override
        {
            m_talkTimer -= std::min(m_talkTimer, diff);
            m_castTimer -= std::min(m_castTimer, diff);
            if (m_thinkTimer > diff)
            {
                m_thinkTimer -= diff;
                if (m_creature->getVictim())
                {
                    DoMeleeAttackIfReady();
                }
                return;
            }
            m_thinkTimer = 500;

            Player* owner = Owner();
            if (!owner || !WantsZuni(owner) || !InCove(owner))
            {
                if (m_creature->IsTemporarySummon())
                {
                    static_cast<TemporarySummon*>(m_creature)->UnSummon();
                }
                return;
            }
            if (!m_saidDone && owner->GetQuestStatusMgr().GetQuestStatus(QUEST_NO_MORE_MERCY) == QUEST_STATUS_COMPLETE)
            {
                m_saidDone = true;
                DoScriptText(SAY_ZUNI_DONE, m_creature, owner);
            }

            // a naga he had set on has fallen
            if (m_prey)
            {
                Creature* prey = m_creature->GetMap()->GetCreature(m_prey);
                if (!prey || !prey->IsAlive())
                {
                    m_prey.Clear();
                    if (!m_talkTimer)
                    {
                        DoScriptText(SAY_ZUNI_KILL_FIRST - int32(urand(0, 7)), m_creature);
                        m_talkTimer = 12000;
                    }
                }
            }

            if (!InReach(*m_creature, *owner, 40.0f))
            {
                EnterEvadeMode();
                m_creature->NearTeleportTo(owner->Where().X(), owner->Where().Y(), owner->Where().Z(),
                                           owner->Where().Facing());
                Follow(owner);
                return;
            }

            Unit* foe = owner->getVictim();
            if (!foe && !owner->getAttackers().empty())
            {
                foe = *owner->getAttackers().begin();
            }
            if (foe && foe->IsAlive())
            {
                if (m_creature->getVictim() != foe)
                {
                    AttackStart(foe);
                }
                m_prey = foe->GetObjectGuid();
            }
            else if (m_creature->getVictim() && !m_creature->getVictim()->IsAlive())
            {
                EnterEvadeMode();
            }

            if (!m_castTimer)
            {
                m_castTimer = 3000;
                if (owner->IsAlive() && owner->GetHealth() * 100 < owner->GetMaxHealth() * 60)
                {
                    DoCast(owner, SPELL_HEALING_WAVE);
                }
                else if (Unit* victim = m_creature->getVictim())
                {
                    DoCast(victim, urand(0, 3) ? SPELL_LIGHTNING_BOLT : SPELL_EARTH_SHOCK);
                }
            }

            if (!m_creature->getVictim() && m_creature->GetMotionMaster()->ActiveKind() != Motion::Kind::Follow)
            {
                Follow(owner);
            }
            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* pCreature) override
    {
        return new npc_zuni_companionAI(pCreature);
    }
};

/*######
## npc_voljin_visions
##
## Vol'jin in Darkspear Hold shows two visions: Thrall after An Ancient Enemy, his argument with Garrosh after More
## Than Expected. The players who are shown one see its actors (73147 invisibility type 7, 73148 type 8) until it ends
## or they walk away; one who asks while the other plays waits for it. The times between lines are chosen.
######*/

namespace
{
    uint32 const MORE_THAN_EXPECTED[] = { 24643, 24755, 24763, 24769, 24775, 24781, 24787, 26277 };

    enum VisionKind
    {
        VISION_THRALL,
        VISION_GARROSH
    };

    /// Who speaks a line: 0 Vol'jin himself, else the vision actor's entry.
    struct VisionLine
    {
        uint32 speaker;
        uint32 ms;
    };

    // the line a vision's actors appear after, and the line after which they are gone
    uint32 const THRALL_APPEARS = 3;
    uint32 const THRALL_FADES = 13;
    uint32 const GARROSH_APPEARS = 1;
    uint32 const GARROSH_FADES = 12;

    VisionLine const THRALL_LINES[] =
    {
        { 0, 5000 }, { 0, 6000 }, { 0, 5000 },
        { NPC_VISION_THRALL, 4000 }, { 0, 4000 }, { NPC_VISION_THRALL, 6000 }, { 0, 8000 },
        { NPC_VISION_THRALL, 6000 }, { NPC_VISION_THRALL, 6000 }, { NPC_VISION_THRALL, 8000 },
        { NPC_VISION_THRALL, 8000 }, { NPC_VISION_THRALL, 6000 }, { 0, 5000 }, { NPC_VISION_THRALL, 4000 },
        { 0, 5000 }, { 0, 6000 }, { 0, 8000 }, { 0, 6000 }, { 0, 6000 }
    };

    VisionLine const GARROSH_LINES[] =
    {
        { 0, 5000 },
        { NPC_VISION_GARROSH, 6000 }, { NPC_VISION_VOLJIN, 6000 }, { NPC_VISION_VOLJIN, 6000 },
        { NPC_VISION_GARROSH, 6000 }, { NPC_VISION_VOLJIN, 6000 }, { NPC_VISION_GARROSH, 8000 },
        { NPC_VISION_VOLJIN, 8000 }, { NPC_VISION_VOLJIN, 8000 }, { NPC_VISION_VOLJIN, 8000 },
        { NPC_VISION_GARROSH, 4000 }, { NPC_VISION_GARROSH, 4000 }, { NPC_VISION_VOLJIN, 5000 },
        { 0, 6000 }, { 0, 8000 }, { 0, 6000 }
    };

    bool DidMoreThanExpected(Player* player)
    {
        for (uint32 quest : MORE_THAN_EXPECTED)
        {
            if (player->GetQuestRewardStatus(quest))
            {
                return true;
            }
        }
        return false;
    }
}

struct npc_voljin_visions : public CreatureScript
{
    npc_voljin_visions() : CreatureScript("npc_voljin_visions") {}

    struct Vision
    {
        VisionKind kind;
        std::vector<ObjectGuid> audience;
        uint32 line = 0;
        uint32 timer = 1000;
    };

    struct npc_voljin_visionsAI : public ScriptedAI
    {
        npc_voljin_visionsAI(Creature* pCreature) : ScriptedAI(pCreature) {}

        std::vector<Vision> m_queue;

        void Reset() override {}

        void ReceiveAIEvent(AIEventType eventType, Creature* /*sender*/, Unit* invoker, uint32 misc) override
        {
            if (eventType != AI_EVENT_CUSTOM_A || !invoker)
            {
                return;
            }
            VisionKind const kind = VisionKind(misc);
            uint32 const appears = kind == VISION_THRALL ? THRALL_APPEARS : GARROSH_APPEARS;
            for (size_t i = 0; i < m_queue.size(); ++i)
            {
                Vision& vision = m_queue[i];
                // join one of the same kind whose actors have not yet appeared
                if (vision.kind == kind && (i > 0 || vision.line <= appears))
                {
                    if (std::find(vision.audience.begin(), vision.audience.end(), invoker->GetObjectGuid()) ==
                        vision.audience.end())
                    {
                        vision.audience.push_back(invoker->GetObjectGuid());
                    }
                    return;
                }
            }
            Vision vision;
            vision.kind = kind;
            vision.audience.push_back(invoker->GetObjectGuid());
            m_queue.push_back(vision);
        }

        static void Blind(Player* player)
        {
            player->Auras().RemoveAurasDueToSpell(SPELL_SEE_QUEST_INVIS_1);
            player->Auras().RemoveAurasDueToSpell(SPELL_SEE_QUEST_INVIS_2);
        }

        static void Sight(Player* player, uint32 spellId)
        {
            player->CastSpell(player, spellId, true);
            // neither spell ends by itself; should the script never take it back, it runs out
            if (SpellAuraHolder* holder = player->Auras().GetSpellAuraHolder(spellId))
            {
                holder->SetAuraMaxDuration(5 * MINUTE * IN_MILLISECONDS);
                holder->SetAuraDuration(5 * MINUTE * IN_MILLISECONDS);
                holder->SendAuraUpdate(false);
            }
        }

        void Show(Vision const& vision, bool on)
        {
            for (ObjectGuid const& guid : vision.audience)
            {
                if (Player* player = m_creature->GetMap()->GetPlayer(guid))
                {
                    if (!on)
                    {
                        Blind(player);
                        continue;
                    }
                    // type 7 is Garrosh's scene and type 8 Thrall's: with both he would see all of them at once
                    Sight(player, vision.kind == VISION_THRALL ? SPELL_SEE_QUEST_INVIS_2 : SPELL_SEE_QUEST_INVIS_1);
                }
            }
        }

        void Finish()
        {
            Show(m_queue.front(), false);
            m_creature->Auras().RemoveAurasDueToSpell(SPELL_RITES_OF_VISION);
            m_queue.erase(m_queue.begin());
        }

        void UpdateAI(uint32 const diff) override
        {
            if (m_queue.empty())
            {
                return;
            }
            Vision& vision = m_queue.front();

            // those who left or walked away see no more of it
            for (size_t i = 0; i < vision.audience.size();)
            {
                Player* player = m_creature->GetMap()->GetPlayer(vision.audience[i]);
                if (!player || !InReach(*m_creature, *player, 40.0f))
                {
                    if (player)
                    {
                        Blind(player);
                    }
                    vision.audience.erase(vision.audience.begin() + i);
                }
                else
                {
                    ++i;
                }
            }
            if (vision.audience.empty())
            {
                Finish();
                return;
            }
            if (vision.timer > diff)
            {
                vision.timer -= diff;
                return;
            }

            bool const thrall = vision.kind == VISION_THRALL;
            VisionLine const* lines = thrall ? THRALL_LINES : GARROSH_LINES;
            uint32 const count = uint32(thrall ? std::size(THRALL_LINES) : std::size(GARROSH_LINES));
            if (vision.line >= count)
            {
                Finish();
                return;
            }
            if (vision.line == 0)
            {
                m_creature->CastSpell(m_creature, SPELL_RITES_OF_VISION, true);
            }
            if (vision.line == (thrall ? THRALL_APPEARS : GARROSH_APPEARS))
            {
                Show(vision, true);
            }
            if (vision.line == (thrall ? THRALL_FADES + 1 : GARROSH_FADES + 1))
            {
                Show(vision, false);
            }
            VisionLine const& line = lines[vision.line];
            Creature* speaker = line.speaker ? GetClosestCreatureWithEntry(m_creature, line.speaker, 30.0f)
                                             : m_creature;
            if (speaker)
            {
                DoScriptText((thrall ? SAY_THRALL_FIRST : SAY_GARROSH_FIRST) - int32(vision.line), speaker);
            }
            ++vision.line;
            vision.timer = line.ms;
        }
    };

    static void Ask(Creature* voljin, Player* player, VisionKind kind)
    {
        voljin->AI()->ReceiveAIEvent(AI_EVENT_CUSTOM_A, voljin, player, kind);
    }

    bool OnQuestRewarded(Player* pPlayer, Creature* pCreature, Quest const* pQuest) override
    {
        if (pQuest->GetQuestId() == QUEST_AN_ANCIENT_ENEMY)
        {
            Ask(pCreature, pPlayer, VISION_THRALL);
        }
        else if (std::find(std::begin(MORE_THAN_EXPECTED), std::end(MORE_THAN_EXPECTED), pQuest->GetQuestId()) !=
                 std::end(MORE_THAN_EXPECTED))
        {
            Ask(pCreature, pPlayer, VISION_GARROSH);
        }
        return false;
    }

    bool OnGossipHello(Player* pPlayer, Creature* pCreature) override
    {
        uint32 const menu = pCreature->GetCreatureInfo()->GossipMenuId;
        pPlayer->PrepareGossipMenu(pCreature, menu);
        if (pPlayer->GetQuestRewardStatus(QUEST_AN_ANCIENT_ENEMY))
        {
            pPlayer->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "You spoke of communing with Thrall? Did I miss it?",
                                     GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + VISION_THRALL);
        }
        if (DidMoreThanExpected(pPlayer))
        {
            pPlayer->ADD_GOSSIP_ITEM(GOSSIP_ICON_CHAT, "Can you tell me of the time when the Darkspear left "
                                     "Orgrimmar, Vol'jin? I need to see Garrosh's actions for myself.",
                                     GOSSIP_SENDER_MAIN, GOSSIP_ACTION_INFO_DEF + VISION_GARROSH);
        }
        pPlayer->SEND_GOSSIP_MENU(pPlayer->GetGossipTextId(menu, pCreature), pCreature->GetObjectGuid());
        return true;
    }

    bool OnGossipSelect(Player* pPlayer, Creature* pCreature, uint32 sender, uint32 action) override
    {
        if (sender != GOSSIP_SENDER_MAIN)
        {
            return false;
        }
        pPlayer->CLOSE_GOSSIP_MENU();
        Ask(pCreature, pPlayer, action == GOSSIP_ACTION_INFO_DEF + VISION_THRALL ? VISION_THRALL : VISION_GARROSH);
        return true;
    }

    CreatureAI* GetAI(Creature* pCreature) override
    {
        return new npc_voljin_visionsAI(pCreature);
    }
};

void AddSC_echo_isles_sea_witch()
{
    Script* s;
    s = new npc_voljin_ancient_enemy();
    s->RegisterSelf();
    s = new npc_ancient_enemy_actor();
    s->RegisterSelf();
    s = new npc_fire_of_the_seas();
    s->RegisterSelf();
    s = new npc_vanira_ancient_enemy();
    s->RegisterSelf();
    s = new npc_spitescale_flag();
    s->RegisterSelf();
    s = new item_territorial_fetish();
    s->RegisterSelf();
    s = new npc_morakki();
    s->RegisterSelf();
    s = new npc_zuni_companion();
    s->RegisterSelf();
    s = new npc_voljin_visions();
    s->RegisterSelf();
}
