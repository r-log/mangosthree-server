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
 * SDName:      Echo_Isles
 * SD%Complete: 100
 * SDComment:   Quest support: 24642, 24754, 24762, 24768, 24774, 24780, 24786, 26276 (Proving Pit), 24623 (Saving the
 *              Young), 24626 (Young and Vicious), 25035 (Breaking the Line).
 * SDCategory:  Durotar
 * EndScriptData
 */

/**
 * ContentData
 * npc_darkspear_jailor
 * npc_captive_spitescale_scout
 * npc_lost_bloodtalon_hatchling
 * spell_bloodtalon_whistle
 * npc_swiftclaw_ridden
 * spell_raptor_rope
 * npc_jornun
 * npc_bloodtalon_thrasher_ride
 * EndContentData
 */

#include "legacy/include/precompiled.h"
#include "entities/creature/TemporarySummon.h"
#include "entities/player/quests/QuestStatusMgr.h"
#include "entities/unit/UnitAuras.h"

#include <cmath>

namespace
{
    /// A spot on the ground, compared by map distance alone.
    struct Spot
    {
        float x;
        float y;
        float z;

        float YardsTo(WorldObject const& who) const
        {
            float const dx = who.Where().X() - x;
            float const dy = who.Where().Y() - y;
            return std::sqrt(dx * dx + dy * dy);
        }
    };

    bool IsOnQuest(Player& player, uint32 quest)
    {
        return player.GetQuestStatusMgr().GetQuestStatus(quest) == QUEST_STATUS_INCOMPLETE;
    }
}

/*######
## Proving Pit
######*/

enum
{
    SAY_JAILOR_BOY              = -1001401,
    SAY_JAILOR_GIRL             = -1001402,
    EMOTE_JAILOR_OPENS          = -1001403,
    SAY_SCOUT_1                 = -1001404,
    SAY_SCOUT_2                 = -1001405,
    SAY_SCOUT_3                 = -1001406,
    SAY_SCOUT_4                 = -1001407,

    TEXT_ID_CHALLENGE           = 15251,
    TEXT_ID_MID_CHALLENGE       = 15252,

    NPC_DARKSPEAR_JAILOR        = 39062,
    NPC_CAPTIVE_SCOUT           = 38142,
    GO_DARKSPEAR_CAGE           = 201968,

    POINT_CAGE                  = 1,
    POINT_PIT                   = 2,
};

namespace
{
    /// Proving Pit, one quest for each class.
    uint32 const kPitQuests[] = { 24642, 24754, 24762, 24768, 24774, 24780, 24786, 26276 };

    /// The middle of each pit's floor.
    Spot const kPits[] = { { -1148.5f, -5531.0f, 8.1f }, { -1147.5f, -5418.5f, 10.6f } };

    float const kPitFloor = 11.0f;                              ///< from the middle to a corner of the floor
    float const kPitDepth = 2.2f;                               ///< the rim stands three yards and more over the floor
    float const kPitWatch = 35.0f;                              ///< a challenger farther than this has left
    float const kCageStand = 3.0f;                              ///< the jailor opens the cage from here
    float const kCageSearch = 35.0f;
    uint32 const kCageOpenSeconds = 180;

    bool IsPitChallenger(Player& player)
    {
        for (uint32 quest : kPitQuests)
        {
            if (IsOnQuest(player, quest))
            {
                return true;
            }
        }
        return false;
    }

    Spot const& PitNear(WorldObject const& who)
    {
        return kPits[0].YardsTo(who) < kPits[1].YardsTo(who) ? kPits[0] : kPits[1];
    }

    bool IsInPit(WorldObject const& who, Spot const& pit)
    {
        return pit.YardsTo(who) < kPitFloor && who.Where().Z() < pit.z + kPitDepth;
    }

    /// A scout is ready for a challenger while it sits in its cage: the flag goes the moment a jailor calls it out.
    bool IsScoutReady(Creature const& scout)
    {
        return scout.IsAlive() && scout.HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PASSIVE);
    }
}

struct npc_darkspear_jailor : public CreatureScript
{
    npc_darkspear_jailor() : CreatureScript("npc_darkspear_jailor") {}

    struct npc_darkspear_jailorAI : public ScriptedAI
    {
        npc_darkspear_jailorAI(Creature* pCreature) : ScriptedAI(pCreature) { Reset(); }

        uint32 m_uiReturnTimer;                                 // Time, until the jailor walks back to his post

        void Reset() override
        {
            m_uiReturnTimer = 0;
        }

        // A challenger has spoken to him
        void ReceiveAIEvent(AIEventType eventType, Creature* pSender, Unit* pInvoker, uint32 /*uiMiscValue*/) override
        {
            Player* pPlayer = pInvoker ? pInvoker->ToPlayer() : nullptr;
            if (eventType != AI_EVENT_CUSTOM_A || pSender != m_creature || !pPlayer)
            {
                return;
            }

            Creature* pScout = GetClosestCreatureWithEntry(m_creature, NPC_CAPTIVE_SCOUT, kCageSearch);
            GameObject* pCage = GetClosestGameObjectWithEntry(m_creature, GO_DARKSPEAR_CAGE, kCageSearch);
            if (!pScout || !pCage || !IsScoutReady(*pScout))
            {
                return;
            }

            m_uiReturnTimer = 0;
            DoScriptText(pPlayer->getGender() == GENDER_FEMALE ? SAY_JAILOR_GIRL : SAY_JAILOR_BOY, m_creature, pPlayer);
            SendAIEvent(AI_EVENT_CUSTOM_A, pPlayer, pScout);

            float fX, fY, fZ;
            ContactPointNear(*pCage, m_creature, fX, fY, fZ, kCageStand);
            m_creature->SetWalk(true);
            m_creature->GetMotionMaster()->MovePoint(POINT_CAGE, fX, fY, fZ);
        }

        void MovementInform(Motion::Kind uiMotionType, uint32 uiPointId) override
        {
            if (uiMotionType != Motion::Kind::Point || uiPointId != POINT_CAGE)
            {
                return;
            }

            m_uiReturnTimer = 2000;
            // the challenger may have left while he walked: then the cage stays shut
            Creature* pScout = GetClosestCreatureWithEntry(m_creature, NPC_CAPTIVE_SCOUT, kCageSearch);
            if (!pScout || IsScoutReady(*pScout))
            {
                return;
            }

            if (GameObject* pCage = GetClosestGameObjectWithEntry(m_creature, GO_DARKSPEAR_CAGE, kCageSearch))
            {
                pCage->UseDoorOrButton(kCageOpenSeconds);
            }
            DoScriptText(EMOTE_JAILOR_OPENS, m_creature);
            SendAIEvent(AI_EVENT_CUSTOM_B, m_creature, pScout);
        }

        void UpdateAI(const uint32 uiDiff) override
        {
            if (m_uiReturnTimer)
            {
                if (m_uiReturnTimer <= uiDiff)
                {
                    m_uiReturnTimer = 0;
                    m_creature->GetMotionMaster()->MoveTargetedHome();
                }
                else
                {
                    m_uiReturnTimer -= uiDiff;
                }
            }

            if (!m_creature->SelectHostileTarget() || !m_creature->getVictim())
            {
                return;
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* pCreature) override
    {
        return new npc_darkspear_jailorAI(pCreature);
    }

    bool OnGossipHello(Player* pPlayer, Creature* pCreature) override
    {
        if (!IsPitChallenger(*pPlayer))
        {
            pPlayer->PlayerTalkClass->ClearMenus();
            pPlayer->PrepareQuestMenu(pCreature->GetObjectGuid());
            pPlayer->SEND_GOSSIP_MENU(TEXT_ID_CHALLENGE, pCreature->GetObjectGuid());
            return true;
        }

        Creature* pScout = GetClosestCreatureWithEntry(pCreature, NPC_CAPTIVE_SCOUT, kCageSearch);
        if (!pScout || !IsScoutReady(*pScout))
        {
            pPlayer->PlayerTalkClass->ClearMenus();
            pPlayer->PrepareQuestMenu(pCreature->GetObjectGuid());
            pPlayer->SEND_GOSSIP_MENU(TEXT_ID_MID_CHALLENGE, pCreature->GetObjectGuid());
            return true;
        }

        // his own menu, with the option to face the challenge
        return false;
    }

    bool OnGossipSelect(Player* pPlayer, Creature* pCreature, uint32 /*uiSender*/, uint32 /*uiAction*/) override
    {
        pPlayer->CLOSE_GOSSIP_MENU();

        Creature* pScout = GetClosestCreatureWithEntry(pCreature, NPC_CAPTIVE_SCOUT, kCageSearch);
        if (IsPitChallenger(*pPlayer) && pScout && IsScoutReady(*pScout))
        {
            pPlayer->KilledMonsterCredit(NPC_DARKSPEAR_JAILOR, pCreature->GetObjectGuid());
            pCreature->AI()->SendAIEvent(AI_EVENT_CUSTOM_A, pPlayer, pCreature);
        }
        return true;
    }
};

struct npc_captive_spitescale_scout : public CreatureScript
{
    npc_captive_spitescale_scout() : CreatureScript("npc_captive_spitescale_scout") {}

    enum ScoutPhase
    {
        PHASE_CAGED,                                            // waits for a challenger
        PHASE_CALLED,                                           // the jailor is on his way to the cage
        PHASE_ENTERING,                                         // walks to the middle of the pit
        PHASE_WAITING,                                          // stands there until the challenger comes down
        PHASE_FIGHTING,
        PHASE_RETURNING,
    };

    struct npc_captive_spitescale_scoutAI : public ScriptedAI
    {
        npc_captive_spitescale_scoutAI(Creature* pCreature) : ScriptedAI(pCreature) { Cage(); }

        ScoutPhase m_phase;
        ObjectGuid m_challengerGuid;
        uint32 m_uiPhaseTimer;                                  // Time left for the phase, before the scout goes back

        // Everything ends in the cage, open to the next challenger
        void Cage()
        {
            m_phase = PHASE_CAGED;
            m_challengerGuid.Clear();
            m_uiPhaseTimer = 0;
            m_creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_OOC_NOT_ATTACKABLE | UNIT_FLAG_PASSIVE);
            if (!m_creature->IsInWorld())
            {
                return;
            }
            if (GameObject* pCage = GetClosestGameObjectWithEntry(m_creature, GO_DARKSPEAR_CAGE, kCageSearch))
            {
                pCage->ResetDoorOrButton();
            }
        }

        void Enter(ScoutPhase phase, uint32 uiTimer)
        {
            m_phase = phase;
            m_uiPhaseTimer = uiTimer;
        }

        void Reset() override {}

        void JustRespawned() override
        {
            Cage();
        }

        void JustReachedHome() override
        {
            Cage();
        }

        void EnterEvadeMode() override
        {
            if (m_phase == PHASE_CAGED || m_phase == PHASE_CALLED)
            {
                Cage();
                return;
            }
            Enter(PHASE_RETURNING, 30000);
            m_creature->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_OOC_NOT_ATTACKABLE);
            ScriptedAI::EnterEvadeMode();
        }

        // It turns on nobody but its challenger
        void MoveInLineOfSight(Unit* /*pWho*/) override {}

        void EnterCombat(Unit* /*pWho*/) override
        {
            Enter(PHASE_FIGHTING, 0);
        }

        void ReceiveAIEvent(AIEventType eventType, Creature* /*pSender*/, Unit* pInvoker, uint32 /*uiMiscValue*/) override
        {
            if (eventType == AI_EVENT_CUSTOM_A && m_phase == PHASE_CAGED && pInvoker)
            {
                m_challengerGuid = pInvoker->GetObjectGuid();
                m_creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PASSIVE);
                Enter(PHASE_CALLED, 30000);
            }
            else if (eventType == AI_EVENT_CUSTOM_B && m_phase == PHASE_CALLED)
            {
                DoScriptText(SAY_SCOUT_1 - int32(urand(0, 3)), m_creature);
                Spot const& pit = PitNear(*m_creature);
                Enter(PHASE_ENTERING, 20000);
                m_creature->SetWalk(false);
                m_creature->GetMotionMaster()->MovePoint(POINT_PIT, pit.x, pit.y, pit.z, false);
            }
        }

        void MovementInform(Motion::Kind uiMotionType, uint32 uiPointId) override
        {
            if (uiMotionType == Motion::Kind::Point && uiPointId == POINT_PIT && m_phase == PHASE_ENTERING)
            {
                m_creature->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_OOC_NOT_ATTACKABLE);
                Enter(PHASE_WAITING, 60000);
            }
        }

        void UpdateAI(const uint32 uiDiff) override
        {
            if (m_phase == PHASE_CAGED)
            {
                return;
            }

            if (m_uiPhaseTimer)
            {
                if (m_uiPhaseTimer <= uiDiff)
                {
                    m_uiPhaseTimer = 0;
                    if (m_phase == PHASE_RETURNING)
                    {
                        Cage();
                    }
                    else
                    {
                        EnterEvadeMode();
                    }
                    return;
                }
                m_uiPhaseTimer -= uiDiff;
            }

            if (m_phase == PHASE_RETURNING)
            {
                return;
            }

            Player* pChallenger = m_creature->GetMap()->GetPlayer(m_challengerGuid);
            Spot const& pit = PitNear(*m_creature);
            if (!pChallenger || !pChallenger->IsAlive() || pit.YardsTo(*pChallenger) > kPitWatch)
            {
                EnterEvadeMode();
                return;
            }

            if (m_phase == PHASE_WAITING && IsInPit(*pChallenger, pit))
            {
                AttackStart(pChallenger);
                return;
            }

            if (m_phase != PHASE_FIGHTING || !m_creature->SelectHostileTarget() || !m_creature->getVictim())
            {
                return;
            }

            DoMeleeAttackIfReady();
        }
    };

    CreatureAI* GetAI(Creature* pCreature) override
    {
        return new npc_captive_spitescale_scoutAI(pCreature);
    }
};

/*######
## Saving the Young
######*/

enum
{
    EMOTE_HATCHLING_1           = -1001408,                     // to -1001415
    HATCHLING_EMOTES            = 8,

    QUEST_SAVING_THE_YOUNG      = 24623,
    NPC_LOST_HATCHLING          = 39157,
    SPELL_BLOODTALON_WHISTLE    = 70874,
};

struct npc_lost_bloodtalon_hatchling : public CreatureScript
{
    npc_lost_bloodtalon_hatchling() : CreatureScript("npc_lost_bloodtalon_hatchling") {}

    struct npc_lost_bloodtalon_hatchlingAI : public ScriptedAI
    {
        npc_lost_bloodtalon_hatchlingAI(Creature* pCreature) : ScriptedAI(pCreature) { Reset(); }

        ObjectGuid m_leaderGuid;
        uint32 m_uiFollowTimer;                                 // Time left with the one who whistled
        uint32 m_uiCheckTimer;

        void Reset() override
        {
            m_leaderGuid.Clear();
            m_uiFollowTimer = 0;
            m_uiCheckTimer = 1000;
        }

        void MoveInLineOfSight(Unit* /*pWho*/) override {}

        // The whistle has reached it
        void ReceiveAIEvent(AIEventType eventType, Creature* /*pSender*/, Unit* pInvoker, uint32 /*uiMiscValue*/) override
        {
            Player* pPlayer = pInvoker ? pInvoker->ToPlayer() : nullptr;
            if (eventType != AI_EVENT_CUSTOM_A || !pPlayer || m_leaderGuid)
            {
                return;
            }

            DoScriptText(EMOTE_HATCHLING_1 - int32(urand(0, HATCHLING_EMOTES - 1)), m_creature, pPlayer);
            if (!IsOnQuest(*pPlayer, QUEST_SAVING_THE_YOUNG))
            {
                return;
            }

            m_leaderGuid = pPlayer->GetObjectGuid();
            m_uiFollowTimer = 60000;
            m_creature->SetWalk(false);
            m_creature->GetMotionMaster()->MoveFollow(pPlayer, frand(1.5f, 4.0f), frand(0.0f, 2 * M_PI_F));
            pPlayer->KilledMonsterCredit(NPC_LOST_HATCHLING, m_creature->GetObjectGuid());
        }

        void UpdateAI(const uint32 uiDiff) override
        {
            if (!m_leaderGuid)
            {
                return;
            }

            if (m_uiFollowTimer <= uiDiff)
            {
                m_creature->ForcedDespawn();
                return;
            }
            m_uiFollowTimer -= uiDiff;

            if (m_uiCheckTimer > uiDiff)
            {
                m_uiCheckTimer -= uiDiff;
                return;
            }
            m_uiCheckTimer = 1000;

            // it stays until the young are handed in, or its leader is gone
            Player* pLeader = m_creature->GetMap()->GetPlayer(m_leaderGuid);
            if (!pLeader || !InReach(*m_creature, *pLeader, 80.0f) ||
                pLeader->GetQuestRewardStatus(QUEST_SAVING_THE_YOUNG))
            {
                m_creature->ForcedDespawn();
            }
        }
    };

    CreatureAI* GetAI(Creature* pCreature) override
    {
        return new npc_lost_bloodtalon_hatchlingAI(pCreature);
    }
};

struct spell_bloodtalon_whistle : public SpellScript
{
    spell_bloodtalon_whistle() : SpellScript("spell_bloodtalon_whistle") {}

    bool EffectDummy(Unit* pCaster, uint32 uiSpellId, SpellEffectIndex uiEffIndex, Object* pTarget, ObjectGuid /*originalCasterGuid*/) override
    {
        if (uiSpellId != SPELL_BLOODTALON_WHISTLE || uiEffIndex != EFFECT_INDEX_0)
        {
            return false;
        }

        Creature* pHatchling = pTarget->ToCreature();
        if (pHatchling && pHatchling->AI() && pHatchling->GetEntry() == NPC_LOST_HATCHLING)
        {
            pHatchling->AI()->SendAIEvent(AI_EVENT_CUSTOM_A, pCaster, pHatchling);
        }
        return true;
    }
};

/*######
## Young and Vicious
######*/

enum
{
    EMOTE_SWIFTCLAW_RUNS        = -1001416,

    QUEST_YOUNG_AND_VICIOUS     = 24626,
    NPC_SWIFTCLAW               = 37989,
    NPC_SWIFTCLAW_RIDDEN        = 38002,
    SPELL_RAPTOR_ROPE           = 70927,
    SPELL_RIDE_NAMED_RAPTOR     = 70925,
};

namespace
{
    Spot const kRaptorPen = { -1310.8f, -5451.6f, 14.7f };      ///< the fire in the pen north of Darkspear Hold
    float const kRaptorPenYards = 15.0f;
    uint32 const kSwiftclawRideMs = 10 * MINUTE * IN_MILLISECONDS;
    uint32 const kSwiftclawRiderlessMs = 500;                   ///< before the engine's own second, which leaves a body
}

// The client keeps this vehicle running (its Vehicle.dbc flags); the script waits for the pen, or for a rider who got off.
struct npc_swiftclaw_ridden : public CreatureScript
{
    npc_swiftclaw_ridden() : CreatureScript("npc_swiftclaw_ridden") {}

    struct npc_swiftclaw_riddenAI : public ScriptedAI
    {
        npc_swiftclaw_riddenAI(Creature* pCreature) : ScriptedAI(pCreature), m_uiRiderlessTimer(kSwiftclawRiderlessMs) {}

        uint32 m_uiRiderlessTimer;                              // Time, until a raptor nobody rides leaves

        void Reset() override {}
        void MoveInLineOfSight(Unit* /*pWho*/) override {}
        void AttackStart(Unit* /*pWho*/) override {}

        void UpdateAI(const uint32 uiDiff) override
        {
            Unit* pRider = m_creature->GetCharmer();
            Player* pPlayer = pRider ? pRider->ToPlayer() : nullptr;
            if (!pPlayer)
            {
                if (m_uiRiderlessTimer > uiDiff)
                {
                    m_uiRiderlessTimer -= uiDiff;
                }
                else if (m_creature->IsTemporarySummon())
                {
                    static_cast<TemporarySummon*>(m_creature)->UnSummon();
                }
                return;
            }

            m_uiRiderlessTimer = kSwiftclawRiderlessMs;
            if (kRaptorPen.YardsTo(*m_creature) > kRaptorPenYards)
            {
                return;
            }

            pPlayer->KilledMonsterCredit(NPC_SWIFTCLAW_RIDDEN, m_creature->GetObjectGuid());
            // the rider gets off, and the raptor leaves after that
            m_creature->Auras().RemoveSpellsCausingAura(SPELL_AURA_CONTROL_VEHICLE);
        }
    };

    CreatureAI* GetAI(Creature* pCreature) override
    {
        return new npc_swiftclaw_riddenAI(pCreature);
    }
};

struct spell_raptor_rope : public SpellScript
{
    spell_raptor_rope() : SpellScript("spell_raptor_rope") {}

    bool EffectDummy(Unit* pCaster, uint32 uiSpellId, SpellEffectIndex uiEffIndex, Object* pTarget, ObjectGuid /*originalCasterGuid*/) override
    {
        if (uiSpellId != SPELL_RAPTOR_ROPE || uiEffIndex != EFFECT_INDEX_0)
        {
            return false;
        }

        Player* pPlayer = pCaster->ToPlayer();
        Creature* pSwiftclaw = pTarget->ToCreature();
        if (!pPlayer || !pSwiftclaw || pSwiftclaw->GetEntry() != NPC_SWIFTCLAW || pPlayer->IsBoarded() ||
            !IsOnQuest(*pPlayer, QUEST_YOUNG_AND_VICIOUS))
        {
            return true;
        }

        Creature* pMount = pPlayer->SummonCreature(NPC_SWIFTCLAW_RIDDEN, pSwiftclaw->Where().X(), pSwiftclaw->Where().Y(),
                                                   pSwiftclaw->Where().Z(), pSwiftclaw->Where().Facing(),
                                                   TEMPSPAWN_TIMED_DESPAWN, kSwiftclawRideMs);
        if (!pMount)
        {
            return true;
        }

        // a raptor he could not board leaves by itself
        pPlayer->CastSpell(pMount, SPELL_RIDE_NAMED_RAPTOR, true);
        if (!pPlayer->IsBoarded())
        {
            return true;
        }

        // one Swiftclaw: the one on the island is gone until the next comes
        pSwiftclaw->ForcedDespawn();
        pPlayer->KilledMonsterCredit(NPC_SWIFTCLAW, pSwiftclaw->GetObjectGuid());
        DoScriptText(EMOTE_SWIFTCLAW_RUNS, pMount, pPlayer);
        return true;
    }
};

/*######
## Breaking the Line
######*/

enum
{
    SAY_ZUNI_SAVE_SOME          = -1001417,

    QUEST_BREAKING_THE_LINE     = 25035,
    NPC_ZUNI                    = 38931,
    NPC_THRASHER_RIDE           = 38991,
    SPELL_SUMMON_THRASHER       = 73208,
};

namespace
{
    /// From Jornun's cooking fire, out of the Hold and through the training grounds, down to Morakki at the cove.
    Spot const kThrasherRoute[] =
    {
        { -1300.0f, -5560.0f, 21.1f },
        { -1255.0f, -5562.0f, 21.0f },
        { -1225.0f, -5566.0f, 14.8f },
        { -1195.0f, -5586.0f, 12.2f },
        { -1165.0f, -5592.0f, 12.0f },
        { -1090.0f, -5586.0f, 12.2f },
        { -1045.0f, -5572.0f, 15.0f },
        { -985.0f, -5572.0f, 15.0f },
        { -955.0f, -5560.0f, 9.5f },
        { -940.0f, -5558.0f, 3.0f },
        { -925.0f, -5530.0f, -0.8f },
        { -910.0f, -5524.0f, -0.9f },
        { -880.0f, -5532.0f, -0.9f },
        { -850.0f, -5548.0f, -0.6f },
        { -820.0f, -5556.0f, 1.6f },
        { -808.0f, -5557.0f, 3.9f },
    };
    uint32 const kThrasherRouteEnd = sizeof(kThrasherRoute) / sizeof(kThrasherRoute[0]);
}

struct npc_jornun : public CreatureScript
{
    npc_jornun() : CreatureScript("npc_jornun") {}

    // His one option is shown to those who are on the quest (its row's condition)
    bool OnGossipSelect(Player* pPlayer, Creature* pCreature, uint32 /*uiSender*/, uint32 /*uiAction*/) override
    {
        pPlayer->CLOSE_GOSSIP_MENU();
        if (pPlayer->IsBoarded() || pPlayer->IsInCombat() ||
            pPlayer->GetQuestStatusMgr().GetQuestStatus(QUEST_BREAKING_THE_LINE) == QUEST_STATUS_NONE)
        {
            return true;
        }

        pPlayer->CastSpell(pPlayer, SPELL_SUMMON_THRASHER, true);
        if (pPlayer->IsBoarded())
        {
            if (Creature* pZuni = GetClosestCreatureWithEntry(pCreature, NPC_ZUNI, 20.0f))
            {
                DoScriptText(SAY_ZUNI_SAVE_SOME, pZuni, pPlayer);
            }
        }
        return true;
    }
};

struct npc_bloodtalon_thrasher_ride : public CreatureScript
{
    npc_bloodtalon_thrasher_ride() : CreatureScript("npc_bloodtalon_thrasher_ride") {}

    struct npc_bloodtalon_thrasher_rideAI : public ScriptedAI
    {
        npc_bloodtalon_thrasher_rideAI(Creature* pCreature) : ScriptedAI(pCreature),
            m_uiStartTimer(1500), m_uiPoint(0), m_bRuns(false) {}

        uint32 m_uiStartTimer;                                  // Time, until the rider sits and the raptor runs
        uint32 m_uiPoint;
        bool m_bRuns;

        void Reset() override {}
        void MoveInLineOfSight(Unit* /*pWho*/) override {}
        void AttackStart(Unit* /*pWho*/) override {}

        // It knows the way: its rider only sits
        void TakeTheReins(Player& rider)
        {
            rider.SetClientControl(m_creature, 0);
            m_creature->GetMotionMaster()->Uninhibit(Motion::Inhibition::Possessed,
                Motion::InhibitSource(Motion::SourceDomain::Possession, rider.GetObjectGuid().GetCounter()));
            m_creature->SetWalk(false);
            m_bRuns = true;
        }

        void MovementInform(Motion::Kind uiMotionType, uint32 uiPointId) override
        {
            if (uiMotionType == Motion::Kind::Point && uiPointId == m_uiPoint)
            {
                ++m_uiPoint;
                m_uiStartTimer = 1;
            }
        }

        void UpdateAI(const uint32 uiDiff) override
        {
            Unit* pRider = m_creature->GetCharmer();
            Player* pPlayer = pRider ? pRider->ToPlayer() : nullptr;
            if (!pPlayer || !m_uiStartTimer)
            {
                return;
            }

            if (m_uiStartTimer > uiDiff)
            {
                m_uiStartTimer -= uiDiff;
                return;
            }
            m_uiStartTimer = 0;

            if (!m_bRuns)
            {
                TakeTheReins(*pPlayer);
            }

            if (m_uiPoint < kThrasherRouteEnd)
            {
                Spot const& next = kThrasherRoute[m_uiPoint];
                m_creature->GetMotionMaster()->MovePointOnward(m_uiPoint, next.x, next.y, next.z, true);
            }
            else
            {
                m_creature->Auras().RemoveSpellsCausingAura(SPELL_AURA_CONTROL_VEHICLE);
            }
        }
    };

    CreatureAI* GetAI(Creature* pCreature) override
    {
        return new npc_bloodtalon_thrasher_rideAI(pCreature);
    }
};

void AddSC_echo_isles()
{
    Script* s;
    s = new npc_darkspear_jailor();
    s->RegisterSelf();
    s = new npc_captive_spitescale_scout();
    s->RegisterSelf();
    s = new npc_lost_bloodtalon_hatchling();
    s->RegisterSelf();
    s = new spell_bloodtalon_whistle();
    s->RegisterSelf();
    s = new npc_swiftclaw_ridden();
    s->RegisterSelf();
    s = new spell_raptor_rope();
    s->RegisterSelf();
    s = new npc_jornun();
    s->RegisterSelf();
    s = new npc_bloodtalon_thrasher_ride();
    s->RegisterSelf();
}
