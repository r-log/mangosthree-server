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

#include "Scenario.h"
#include "QuestFixture.h"
#include "Harness.h"
#include "HarnessAI.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "entities/creature/TemporarySummon.h"
#include "data/world/ObjectMgr.h"
#include "maps/Map.h"
#include "maps/GridMap.h"
#include "data/dbc/DBCStores.h"
#include "Log/Log.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "maps/MapManager.h"
#include "data/hooks/GameConfig.h"
#include "entities/player/spells/SkillLevelSpells.h"
#include "maps/InstanceDataCache.h"
#include "session/WorldSession.h"
#include "Auth/BigNumber.h"
#include "movement/MoveSpline.h"
#include "session/packets/PlayerPacketSinks.h"
#include "entities/player/talents/PrimaryTalentTree.h"
#include "entities/player/talents/TalentMgr.h"
#include "entities/unit/CharmInfo.h"
#include "entities/unit/UnitAuras.h"

#include <cstdarg>
#include <cstdio>

namespace
{
    /// sLog names the global class Log, and Scenario::Log hides that name inside the
    /// class's own scope, so the macro cannot be written in a member of Scenario. This
    /// free function keeps the lookup out of it.
    void Out(std::string const& line)
    {
        sLog.outString("%s", line.c_str());
    }
}

namespace Harness
{
    float Spread(std::vector<Pt> const& samples)
    {
        float spread = 0.0f;
        for (size_t k = 1; k < samples.size(); ++k)
        {
            const float d = Dist2(samples[0].x, samples[0].y, samples[k].x, samples[k].y);
            if (d > spread) { spread = d; }
        }
        return spread;
    }

    Motion::TargetMotion TargetMotionOf(Creature const& target)
    {
        Motion::TargetMotionInput in;
        if (target.movespline->Finalized() || !target.movespline->Initialized())
        {
            return Motion::ClassifyTargetMotion(in);   // nothing running: it stands
        }

        // NativeBehaviour::SeeTarget's spline half, field for field. No frame conversion:
        // FromWorld is the identity in the world frame and a harness actor is never boarded.
        const Movement::Location live = target.movespline->ComputePosition();
        in.splineRunning = true;
        in.splineLinear = !target.movespline->isSmooth();
        in.splineCyclic = target.movespline->isCyclic();
        in.splineAirborne = target.movespline->Airborne();
        in.splineFrom = Motion::Vector3(live.x, live.y, live.z);
        in.splineTo = target.movespline->CurrentDestination();
        in.speed = target.movespline->Velocity();
        if (!in.splineLinear && !in.splineCyclic && !in.splineAirborne)
        {
            const Movement::Vector3 heading = target.movespline->ComputeDirection();
            if (heading.x != 0.0f || heading.y != 0.0f || heading.z != 0.0f)
            {
                in.splineHeading = heading;
                in.splineHeadingValid = true;
            }
        }
        return Motion::ClassifyTargetMotion(in);
    }

    void Scenario::Reset()
    {
        m_timeline = Timeline();
        m_finished = false;
        m_spawned.clear();
        m_players.clear();
        m_found.clear();
        m_informs.clear();
    }

    Map* Scenario::GetMap() const
    {
        return sHarness.GetMap();
    }

    void Scenario::Load(float x, float y)
    {
        if (Map* map = GetMap())
        {
            if (!map->IsLoaded(x, y))
            {
                map->ForceLoadGrid(x, y);
            }
        }
    }

    float Scenario::Ground(float x, float y, float z) const
    {
        Map* map = GetMap();
        if (!map)
        {
            return z;
        }
        const float h = map->GetHeight(1, x, y, z);
        return h > INVALID_HEIGHT + 1.0f ? h : z;
    }

    int32 FirstGlyphSlot(uint32 glyphType, uint32 const (&slotTypes)[MAX_GLYPH_SLOT_INDEX], uint32 enabledMask,
                         uint32 const (&glyphs)[MAX_GLYPH_SLOT_INDEX])
    {
        for (uint32 slot = 0; slot < MAX_GLYPH_SLOT_INDEX; ++slot)
        {
            if (slotTypes[slot] == glyphType && (enabledMask & (1u << slot)) && !glyphs[slot])
            {
                return int32(slot);
            }
        }
        return -1;
    }

    Creature* Scenario::Spawn(uint32 entry, float x, float y, float z, float o)
    {
        return SpawnAtLevel(entry, 0, x, y, z, o);
    }

    Creature* Scenario::SpawnTarget(uint32 entry, uint32 level, float x, float y, float z, float o)
    {
        CreatureInfo const* cinfo = ObjectMgr::GetCreatureTemplate(entry);
        if (cinfo && (level < cinfo->MinLevel || level > cinfo->MaxLevel) &&
            !sObjectMgr.GetCreatureClassLvlStats(level, cinfo->UnitClass, cinfo->Expansion))
        {
            Log("ERR spawn target %u: level %u is outside its template's %u..%u and has no class level stats for class %u, expansion %d",
                entry, level, cinfo->MinLevel, cinfo->MaxLevel, cinfo->UnitClass, int32(cinfo->Expansion));
            return NULL;
        }
        Creature* c = SpawnAtLevel(entry, level, x, y, z, o);
        if (!c)
        {
            return NULL;
        }
        c->SetDefaultMovementType(CREATURE_MOVEMENT_IDLE);
        c->GetMotionMaster()->Initialize();
        Silence(c);
        return c;
    }

    Creature* Scenario::SpawnAtLevel(uint32 entry, uint32 level, float x, float y, float z, float o)
    {
        Map* map = GetMap();
        CreatureInfo const* cinfo = ObjectMgr::GetCreatureTemplate(entry);
        if (!map || !cinfo)
        {
            Log("ERR spawn %u: no map or template", entry);
            return NULL;
        }
        Load(x, y);
        TemporarySummon* c = new TemporarySummon(ObjectGuid());
        CreatureCreatePos pos(map, x, y, z, o, 1);
        if (!c->Create(map->GenerateLocalLowGuid(cinfo->GetHighGuid()), pos, cinfo))
        {
            delete c;
            Log("ERR spawn %u at %.1f %.1f failed", entry, x, y);
            return NULL;
        }
        if (level)
        {
            // Before the add, as a summon's level is chosen: the stats of that level come with it.
            c->SelectLevel(level);
        }
        c->SetSpawn(pos);
        // No player stands on the harness map, and Map::Update ticks only the cells
        // around players plus the active objects: without this the actor is in the
        // world but never updated, so its movement behaviours never run at all. The
        // flag is set before the add because Map::Add is the single registration
        // point for a new object; setting it afterwards would register through the
        // setter instead - either works, one is enough.
        c->SetActiveObjectState(true);
        c->Summon(TEMPSPAWN_MANUAL_DESPAWN, 0);   // adds it to the map; despawned by the runner's sweep
        c->SetAI(new HarnessAI(c, c->AI(), this));
        m_spawned.push_back(c->GetObjectGuid());
        return c;
    }

    Player* Scenario::SpawnPlayer(float x, float y, float z, float o, uint8 classId)
    {
        // The determinism guarantee says so itself rather than waiting to be asked. The runner
        // reads UsesPlayer() to decide both where a scenario sorts in the queue and whether to
        // reset the map's grids behind it; a scenario that spawns a player without overriding
        // the flag would run mid-queue with no reset after it, and every scenario following it
        // would read grids it did not establish -- a silent baseline drift nobody could
        // attribute. Refused before the session exists, so there is nothing to unwind.
        if (!UsesPlayer())
        {
            // Scenario::Log already prefixes the scenario's own name, so the line names it.
            Log("ERR spawn player refused: this scenario calls SpawnPlayer but does not override UsesPlayer() to true; without it the runner neither sorts it last nor resets the map behind it");
            return NULL;
        }
        Map* map = GetMap();
        if (!map)
        {
            Log("ERR spawn player: no map");
            return NULL;
        }
        // The reserved block is what Runner::Start proved free of real characters; a guid past
        // its end was never checked, so it is not ours to hand out.
        if (m_players.size() >= kHarnessPlayerGuidCount)
        {
            Log("ERR spawn player: the harness guid block holds only %u", kHarnessPlayerGuidCount);
            return NULL;
        }
        const uint32 guidlow = kHarnessPlayerGuidFirst + uint32(m_players.size());

        // The body is a human of the scenario's class (a dwarf for the shaman, whom the human race cannot be:
        // StagedRace), a warrior unless it asks for another
        // (decoupling D4f0: a death knight is the one class that turns a quest's bonus talent into
        // a free point). The race and class are load-bearing, so they are checked rather than
        // trusted: Create fires REPLACE INTO character_phase_data for any race/class whose
        // playercreateinfo row carries a phase map (Player.cpp:898-901), and this player has no
        // character row to own such a write. Every human class's phaseMap is 0 on the database
        // this was written against, but playercreateinfo is a table a server owner may edit, so
        // the "the harness never writes to the character database" constraint enforces itself
        // here instead of resting on what one database happens to hold -- for any class. Refused
        // before the session exists, so there is nothing to unwind.
        const uint8 race = StagedRace(classId);
        const uint8 class_ = classId;
        PlayerInfo const* pInfo = sObjectMgr.GetPlayerInfo(race, class_);
        if (!pInfo)
        {
            Log("ERR spawn player %u: no playercreateinfo for race %u class %u", guidlow, race, class_);
            return NULL;
        }
        if (pInfo->phaseMap != 0)
        {
            Log("ERR spawn player %u refused: race %u class %u has playercreateinfo.phaseMap %u, and Create would write character_phase_data for a character that does not exist",
                guidlow, race, class_, pInfo->phaseMap);
            return NULL;
        }
        // The second write Create can make. It puts him on his start map first
        // (SetMap(sMapMgr.CreateMap(info->mapId, this)), Player.cpp:686), and a map that does not
        // exist yet is created there and then; a non-instanceable one then loads its script's
        // saved state, and when the `world` table holds no row for it, Map::CreateInstanceData
        // INSERTs one ("for non-instanceable map always add data", Map.cpp). The boot creates the
        // continents, which hold every human warrior's start map; a class that starts elsewhere
        // (the death knight's Ebon Hold, map 609) would create its map here. So the spawn goes on
        // only when the start map exists already or its `world` row is known to the cache that
        // stands beside every writer of that table -- the two cases in which the INSERT cannot
        // fire -- and an instanceable start map, which would open an instance and its saves, is
        // refused outright. Refused before the session exists.
        MapEntry const* startMap = sMapStore.LookupEntry(pInfo->mapId);
        if (!startMap || startMap->Instanceable())
        {
            Log("ERR spawn player %u refused: race %u class %u starts on map %u, which is %s",
                guidlow, race, class_, pInfo->mapId, startMap ? "instanceable: Create would open an instance of it" : "not in Map.dbc");
            return NULL;
        }
        if (!sMapMgr.FindMap(pInfo->mapId, 0) && !sInstanceDataCache.GetWorld(pInfo->mapId).present)
        {
            Log("ERR spawn player %u refused: race %u class %u starts on map %u, which does not exist yet and has no `world` row, so creating it in Create would INSERT one",
                guidlow, race, class_, pInfo->mapId);
            return NULL;
        }

        // A null socket and a null mailbox are safe, but NOT because the session is left alone:
        // Map::Update calls pSession->Update(updater) for every in-world player on the map
        // (Map.cpp:913-924), so this session is updated from the tick its player is added. What
        // makes that harmless is the filter and the null socket, not the absence of the call.
        // MapSessionFilter::ProcessLogout() is false (WorldSession.h:249-252), so the logout
        // block at WorldSession.cpp:599-611 -- which logs out exactly a session whose socket is
        // gone -- is skipped; and with m_Socket null the packet loop (WorldSession.cpp:458) and
        // UpdateSecondStream (WorldSession.cpp:1545-1548) each return before doing anything.
        // The consequence for whoever builds on this: because that loop is gated on m_Socket, a
        // harness session can never dispatch a mailbox packet. Pushing a WorldPacket into
        // m_mailbox will NOT work -- drive the server through its own methods instead.
        WorldSession* session = new WorldSession(kHarnessAccountId, "harness", nullptr, nullptr,
                                                 SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());

        Player* player = new Player(session);
        InstallPlayerPacketSinks(*player);
        player->GetMotionMaster()->Initialize();         // as login does, before the player ever moves

        // The phase-map refusal above is what makes this call safe to make against any database:
        // with phaseMap 0 the REPLACE INTO character_phase_data at Player.cpp:909-912 cannot
        // fire, and nothing else in Create touches the character database.
        if (!player->Create(guidlow, "HarnessMover", race, class_, GENDER_MALE, 0, 0, 0, 0, 0, 0))
        {
            // The player was never seated, so the session holds nothing to clear.
            delete player;
            delete session;
            Log("ERR spawn player %u: create failed", guidlow);
            return NULL;
        }

        // Seated only now, as login seats a player only after LoadFromDB: SetPlayer reads the
        // player's guid, and his update fields exist only once Create has run.
        session->SetPlayer(player);

        player->SetSaveTimer(0xFFFFFFFF);                // never let Player::Update save a character
                                                         // that does not exist

        // Create put him on his race's start map at his race's start point; put him where the
        // scenario asked for, on the harness map, before Map::Add reads the placement.
        // SetMap alone carries the map identity here -- it writes the map and instance ids and
        // re-bases the placement frame (WorldObjectSummon.cpp:66-74), which is all the
        // SetLocationMapId the design named would have done, and that one is protected anyway.
        player->SetMap(map);
        player->Place().MoveTo(x, y, z, o);

        // An assertion, not a recovery. Map::Add(Player*) returns true unconditionally
        // (Map.cpp:687-719), and by the point it could return anything else the player has
        // already been linked into m_mapRefManager and added to his cell -- so the obvious
        // recovery, deleting him, would leave a freed player in the map's reference list and
        // in the grid, and be a worse bug than the failure it handled. There is no correct
        // unwind to write against a branch that cannot be taken; whoever gives Map::Add a real
        // failure path owes this call site a real unwind with it. MANGOS_ASSERT is fatal in
        // Release too and evaluates its condition exactly once (Errors.h:45-70), so the add
        // still happens.
        const bool added = map->Add(player);
        MANGOS_ASSERT(added);

        // Map::Add does NOT do this, and ObjectLookup resolves a player guid only through the
        // registry (ObjectLookup.cpp:37-49), so without it nothing -- a pet's owner least of all --
        // can find him.
        sPlayerRegistry.Add(player);

        // The initial self grant. RevokeMover flips a unit to ServerDriven only when its mover
        // session is this one (WorldSession.cpp:161-164), so a fear's revoke against an ungranted
        // player is a silent no-op and the scenario would pass while proving nothing.
        player->SetClientControl(player, 1);

        // Both halves, recorded together and now: from here on the scenario owns this player
        // and this session, and the runner's teardown works from this record rather than
        // rediscovering either of them (Scenario.h OwnedPlayer, Ownership.h). Recorded after
        // every refusal above, so a record only ever describes a player who exists.
        OwnedPlayer owned;
        owned.guid = player->GetObjectGuid();
        owned.player = player;
        owned.session = session;
        m_players.push_back(owned);
        return player;
    }

    Creature* Scenario::Find(uint32 lowGuid, uint32 entry)
    {
        Map* map = GetMap();
        if (!map)
        {
            return NULL;
        }
        Creature* c = map->GetCreature(ObjectGuid(HIGHGUID_UNIT, entry, lowGuid));
        if (c)
        {
            if (!dynamic_cast<HarnessAI*>(c->AI()))
            {
                c->SetAI(new HarnessAI(c, c->AI(), this));
            }
            // A found creature is the world's own and is not ticked without a player
            // nearby unless it is on the map's active list; the runner hands it back
            // whole when the scenario ends (its factory AI restored, and deactivated
            // again if it was Find that activated it) instead of despawning it.
            FoundActor fa;
            fa.guid = c->GetObjectGuid();
            fa.wasActive = c->IsActiveObject();
            fa.wasListed = map->IsActive(c);
            c->SetActiveObjectState(true);
            m_found.push_back(fa);
        }
        return c;
    }

    Creature* Scenario::Get(ObjectGuid guid) const
    {
        Map* map = GetMap();
        return map ? map->GetCreature(guid) : NULL;
    }

    void Scenario::Silence(Creature* c)
    {
        if (!c)
        {
            return;
        }
        // A Find'd creature is the world's own and the runner hands it back by installing the AI
        // this decorator was wrapping; deleting that AI here would hand the world a creature with
        // none at all. Spawned actors only, and the runner despawns those.
        bool spawned = false;
        for (size_t i = 0; i < m_spawned.size() && !spawned; ++i)
        {
            spawned = m_spawned[i] == c->GetObjectGuid();
        }
        if (!spawned)
        {
            Log("ERR Silence refused for guid %u: not an actor this scenario spawned", c->GetGUIDLow());
            return;
        }
        if (HarnessAI* recording = dynamic_cast<HarnessAI*>(c->AI()))
        {
            delete recording->Release();   // the decorator stays; the AI it forwarded to is gone
        }
    }

    Motion::Kind Scenario::Type(Creature* c) const
    {
        // The selected kind: the kernel's own answer, the label the verdicts print.
        return c ? c->GetMotionMaster()->ActiveKind() : Motion::Kind::Idle;
    }

    uint32 Scenario::Node(Creature* c) const
    {
        return c ? c->GetMotionMaster()->SelectedPatrolNode() : 0;
    }

    Motion::RelayCounts const* Scenario::Relays(Creature* c) const
    {
        return c ? c->GetMotionMaster()->SelectedRelays() : NULL;
    }

    Pet* Scenario::BuildOwnedPet(Player* owner, uint32 entry, float x, float y, float o, bool keepAI)
    {
        Map* map = GetMap();
        CreatureInfo const* cinfo = ObjectMgr::GetCreatureTemplate(entry);
        if (!map || !owner || !cinfo)
        {
            Log("ERR pet: no map, no owner, or no creature template %u", entry);
            return NULL;
        }
        Load(x, y);
        Pet* pet = new Pet(SUMMON_PET);
        CreatureCreatePos pos(map, x, y, Ground(x, y, owner->Where().Z()), o, 1);
        const uint32 petNumber = sObjectMgr.GeneratePetNumber();
        if (!pet->Create(map->GenerateLocalLowGuid(HIGHGUID_PET), pos, cinfo, petNumber))
        {
            delete pet;
            Log("ERR pet: Pet::Create failed for entry %u", entry);
            return NULL;
        }
        pet->SetSpawn(pos);
        pet->SetOwnerGuid(owner->GetObjectGuid());     // before AIM_Initialize and InitStatsForLevel
        pet->SetCreatorGuid(owner->GetObjectGuid());
        pet->setFaction(owner->getFaction());          // the owner's enemies are its enemies
        pet->SetUInt32Value(UNIT_FIELD_PET_NAME_TIMESTAMP, 0);
        pet->InitStatsForLevel(owner->getLevel());
        pet->GetCharmInfo()->SetPetNumber(petNumber, pet->isControlled());
        pet->GetCharmInfo()->SetReactState(REACT_DEFENSIVE);
        pet->InitPetCreateSpells();                    // memory only: the action bar, the family passives, the owner's pet auras
        pet->SetActiveObjectState(true);               // before Map::Add
        map->Add<Creature>(pet);
        pet->AIM_Initialize();
        // The factory AI dropped from under a recording decorator, as Scenario::Silence does
        // it for a spawned actor -- which cannot be used here, because Silence refuses
        // anything Spawn did not hand out and a Pet is not a TemporarySummon. It is not
        // optional: PetAI::UpdateAI draws from urand for its autocast pick (PetAI.cpp:399),
        // re-lays a follow on its owner and selects hostile targets, so a live one would both
        // perturb the seeded stream every other scenario shares and fight the claims under
        // test for the wheel. A scenario whose subject is the pet's own AI keeps it (keepAI).
        pet->SetAI(new HarnessAI(pet, pet->AI(), this));
        HarnessAI* recording = keepAI ? NULL : dynamic_cast<HarnessAI*>(pet->AI());
        if (recording)
        {
            delete recording->Release();
        }
        owner->SetPet(pet);                            // UNIT_FIELD_SUMMON
        return pet;
    }

    void Scenario::SelfCast(Unit* caster, uint32 spellId)
    {
        if (!caster)
        {
            return;
        }
        caster->CastSpell(caster, spellId, true);
    }

    void Scenario::SetLevelAsResetDoes(Player* p, uint32 level)
    {
        p->_ApplyAllLevelScaleItemMods(false);
        p->SetLevel(level);
        p->InitRunes();
        p->InitStatsForLevel(true);
        p->InitTaxiNodesForLevel();
        p->InitGlyphsForLevel();
        p->InitTalentForLevel();
        p->SetUInt32Value(PLAYER_XP, 0);
        p->_ApplyAllLevelScaleItemMods(true);
    }

    bool Scenario::StagePlayer(Player& player, StagePlan const& plan)
    {
        if (plan.level)
        {
            if (plan.level > sGameConfig.getConfig(CONFIG_UINT32_MAX_PLAYER_LEVEL))
            {
                Log("ERR stage level: %u is above the max player level %u", plan.level,
                    sGameConfig.getConfig(CONFIG_UINT32_MAX_PLAYER_LEVEL));
                return false;
            }
            SetLevelAsResetDoes(&player, plan.level);
            LearnSkillLevelSpells(player);
            if (Pet* pet = player.GetPet())
            {
                pet->SynchronizeLevelWithOwner();
            }
        }

        for (size_t i = 0; i < plan.talents.size(); ++i)
        {
            const uint32 talent = plan.talents[i].first;
            const uint32 rank = plan.talents[i].second;
            if (!player.LearnTalent(talent, rank))
            {
                Log("ERR stage talent: LearnTalent(%u, rank index %u) refused with %u free points", talent, rank,
                    player.GetTalentMgr().FreePoints());
                return false;
            }
        }
        if (plan.primaryTree && !player.GetTalentMgr().PrimaryTree(player.GetTalentMgr().ActiveSpec()))
        {
            ApplyPrimaryTalentTree(player, plan.primaryTree);
        }
        if (!plan.talents.empty())
        {
            player.SendTalentsInfoData(false);
        }

        for (size_t i = 0; i < plan.glyphs.size(); ++i)
        {
            const uint32 glyph = plan.glyphs[i];
            GlyphPropertiesEntry const* gp = sGlyphPropertiesStore.LookupEntry(glyph);
            if (!gp)
            {
                Log("ERR stage glyph: %u is not in GlyphProperties.dbc", glyph);
                return false;
            }
            if (player.Auras().HasAura(gp->SpellID))
            {
                Log("ERR stage glyph: %u is already applied (its aura %u is on the player)", glyph, gp->SpellID);
                return false;
            }
            uint32 slotTypes[MAX_GLYPH_SLOT_INDEX];
            uint32 glyphs[MAX_GLYPH_SLOT_INDEX];
            for (uint8 slot = 0; slot < MAX_GLYPH_SLOT_INDEX; ++slot)
            {
                GlyphSlotEntry const* gs = sGlyphSlotStore.LookupEntry(player.GetGlyphSlot(slot));
                slotTypes[slot] = gs ? gs->Type : uint32(-1);
                glyphs[slot] = player.GetGlyph(slot);
            }
            const int32 slot = FirstGlyphSlot(gp->GlyphSlotFlags, slotTypes, player.GetUInt32Value(PLAYER_GLYPHS_ENABLED), glyphs);
            if (slot < 0)
            {
                Log("ERR stage glyph: %u (type %u) has no free slot of its type open at level %u", glyph, gp->GlyphSlotFlags,
                    player.getLevel());
                return false;
            }
            player.ApplyGlyph(uint8(slot), false);
            player.SetGlyph(uint8(slot), glyph);
            player.ApplyGlyph(uint8(slot), true);
            player.SendTalentsInfoData(false);
        }

        if (plan.spellPower)
        {
            player.ApplySpellPowerBonus(plan.spellPower, true);
        }
        if (plan.attackPower)
        {
            player.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, float(plan.attackPower), true);
            player.HandleStatModifier(UNIT_MOD_ATTACK_POWER_RANGED, TOTAL_VALUE, float(plan.attackPower), true);
        }
        if (plan.hasteRating)
        {
            player.ApplyRatingMod(CR_HASTE_MELEE, plan.hasteRating, true);
            player.ApplyRatingMod(CR_HASTE_RANGED, plan.hasteRating, true);
            player.ApplyRatingMod(CR_HASTE_SPELL, plan.hasteRating, true);
        }
        if (plan.masteryRating)
        {
            player.ApplyRatingMod(CR_MASTERY, plan.masteryRating, true);
        }

        for (size_t i = 0; i < plan.spells.size(); ++i)
        {
            const uint32 spell = plan.spells[i];
            if (!sSpellStore.LookupEntry(spell))
            {
                Log("ERR stage spell: %u is not in the spell store", spell);
                return false;
            }
            player.learnSpell(spell, false);
            if (!player.HasSpell(spell))
            {
                Log("ERR stage spell: learnSpell(%u) left it unknown", spell);
                return false;
            }
        }
        return true;
    }

    void Scenario::Log(char const* fmt, ...) const
    {
        char text[512];
        va_list ap;
        va_start(ap, fmt);
        vsnprintf(text, sizeof(text), fmt, ap);
        va_end(ap);
        Out(std::string("MVTEST ") + m_name + " " + text);
    }

    void Scenario::Verdict(std::string const& body)
    {
        if (m_finished)
        {
            return;
        }
        Out("MVTEST " + VerdictLine(m_name, body));
        m_finished = true;
    }
}
