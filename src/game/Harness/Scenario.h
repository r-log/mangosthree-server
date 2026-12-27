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

#ifndef MANGOS_HARNESS_SCENARIO_H
#define MANGOS_HARNESS_SCENARIO_H

#include "Timeline.h"
#include "Ownership.h"
#include "Utilities/ObjectGuid.h"
#include "data/dbc/SharedDefines.h"
#include "entities/motion/MotionMaster.h"
#include "Arbiter.h"
#include "TargetKinematics.h"

#include <string>
#include <vector>

class Creature;
class Map;
class Pet;
class Player;
class Unit;
class WorldSession;

namespace Harness
{
    /// A sampled point (x, y, z): shared by every family that records where an actor
    /// stood over a run (ScenariosFlee.cpp's original, moved here so a later family
    /// does not carry its own copy).
    struct Pt { float x, y, z; };

    /// The distance from the first sample to the farthest one: how far the unit got.
    float Spread(std::vector<Pt> const& samples);

    /// THE KERNEL'S OWN ANSWER to "may a native lead on this target's velocity right now, and
    /// along what?", asked of a harness actor: it builds the same TargetMotionInput
    /// NativeBehaviour::SeeTarget hands the kernel and runs the real
    /// Motion::ClassifyTargetMotion over it.
    ///
    /// It exists because two scenario files had each hand-copied that trust rule -- the
    /// chase-moving family's WouldTrust and the tracking family's AimCentreHere -- and a
    /// scenario measuring where a chase AIMS has to take its bearings from the point the chase
    /// actually used. Both copies read "a smooth spline is never trusted", which stopped being
    /// the rule when the kernel learned to take a curve's heading from its own derivative; the
    /// first scored a correct lead as a 178 deg walk-around and the second reported the lead
    /// disengaged when it was engaged. One rule, in one place, so there cannot be a third.
    ///
    /// The world frame is assumed, which is the only frame a harness actor stands in.
    Motion::TargetMotion TargetMotionOf(Creature const& target);

    /// One event the recording AI saw: a MovementInform (the kind and the id the native gave),
    /// an external path's WaypointPathInform, the home reached, or the death; where the creature
    /// stood, and whose.
    /// kind, id, pathId and pathEvent are meaningful only for the event named in each field's doc; a
    /// ReachedHome or Died record carries their defaults (kind reads Idle).
    struct Inform
    {
        enum class Event : uint8 { Inform, PathInform, ReachedHome, Died };
        Event  event = Event::Inform;
        Motion::Kind kind = Motion::Kind::Idle;   ///< Inform: the kind that informed
        uint32 id = 0;                    ///< Inform: the id; PathInform: the node
        uint32 pathId = 0;                ///< PathInform: the external path's id
        Motion::PathEvent pathEvent = Motion::PathEvent::NodeReached;   ///< PathInform: what happened
        float  x = 0.0f;
        float  y = 0.0f;
        uint32 guidLow = 0;
    };

    /// One creature Find resolved: its guid, whether the world already had it
    /// active before Find set the flag, and whether the map already listed it on
    /// m_activeNonPlayers before that (a camera can list a creature without ever
    /// flagging it active) - so the runner's sweep restores both exactly.
    struct FoundActor
    {
        ObjectGuid guid;
        bool       wasActive;
        bool       wasListed;
    };

    /// One player SpawnPlayer built, and the scenario's handle on BOTH halves of him: the
    /// Player, the WorldSession allocated under him, and the guid he was created on. These
    /// two allocations are the scenario's own -- nothing else in the server made them and
    /// nothing else will free them -- so the teardown works from this record instead of
    /// looking the player up again in the global registry, which indexes logged-in players
    /// and is nobody's ownership table (Ownership.h). The guid is kept beside the pointer
    /// because it stays readable after the object does not: it is what the teardown asks the
    /// registry about and what its error lines name.
    struct OwnedPlayer
    {
        ObjectGuid    guid;
        Player*       player;
        WorldSession* session;
    };

    /// What Scenario::StagePlayer gives a harness player, each part through the path the game itself takes for it.
    struct StagePlan
    {
        uint32 level = 0;                                   ///< 0 leaves the created level
        std::vector<std::pair<uint32, uint32> > talents;    ///< (talent id, rank index) as Player::LearnTalent takes them
        uint32 primaryTree = 0;                             ///< a TalentTab id, chosen when no talent named a tree; 0 none
        std::vector<uint32> glyphs;                         ///< GlyphProperties ids, each into the first free slot of its type
        int32 spellPower = 0;                               ///< added as an item's spell power stat adds it
        int32 attackPower = 0;                              ///< added as an item's attack power stat adds it
        int32 hasteRating = 0;                              ///< added as an item's haste rating adds it
        int32 masteryRating = 0;                            ///< added as an item's mastery rating adds it
        std::vector<uint32> spells;                         ///< each learned by Player::learnSpell(id, false)
    };

    /// The glyph slot index a glyph of `glyphType` (GlyphProperties::GlyphSlotFlags) goes into: the lowest slot whose
    /// GlyphSlot type is `glyphType`, whose bit is set in `enabledMask` (PLAYER_GLYPHS_ENABLED) and which holds no
    /// glyph. -1 when there is none.
    int32 FirstGlyphSlot(uint32 glyphType, uint32 const (&slotTypes)[MAX_GLYPH_SLOT_INDEX], uint32 enabledMask,
                         uint32 const (&glyphs)[MAX_GLYPH_SLOT_INDEX]);

    /**
     * One headless scenario (design v2 §12): it spawns its actors, drives the
     * MotionMaster facade from a step timeline, samples positions and behaviour
     * kinds, and prints its verdict. The runner owns the map and the clock; the
     * scenario re-resolves every actor by guid on each step, as the old Lua did.
     */
    class Scenario
    {
    public:
        /// `order` is the scenario's place in the old harness's run order (1-16).
        Scenario(char const* name, int order) : m_name(name), m_order(order), m_finished(false) {}
        virtual ~Scenario() {}

        char const* Name() const { return m_name; }
        int Order() const { return m_order; }
        /// Spawn what the first step needs and fill the timeline; called once at start.
        virtual void Prepare() = 0;
        void Tick(uint32 nowMs) { m_timeline.Advance(nowMs); }
        bool Finished() const { return m_finished; }
        /// True while the timeline has no pending steps left to run.
        bool Idle() const { return m_timeline.Idle(); }
        /// The timeline ran dry, or the runner's per-scenario ceiling fired, without a
        /// verdict: reads BROKEN (or `reason`, for the ceiling) instead of wedging the runner.
        void Abandon(char const* reason = "BROKEN(no verdict: the timeline ran dry)") { Verdict(reason); }
        /// Every guid Spawn handed out: the runner despawns them at the end.
        std::vector<ObjectGuid> const& Spawned() const { return m_spawned; }
        /// Every player SpawnPlayer built, owned. Kept apart from Spawned() -- which holds
        /// guids, because a creature is the map's to own and the runner only asks it to
        /// unsummon one -- because a player leaves by a different door and through allocations
        /// that are the scenario's: the runner revokes his movers, unregisters him, removes
        /// him from the map and deletes the session underneath him.
        std::vector<OwnedPlayer> const& SpawnedPlayers() const { return m_players; }
        /// True for a scenario that puts a player on the map (SpawnPlayer). A player
        /// promotes the grids around it to full state and changes Map::Update's own
        /// visitation order for as long as he is in world, so the runner requires every
        /// scenario answering true here to run after every scenario that does not, and
        /// resets the map's grids behind it once it ends. Default false; a scenario that
        /// calls SpawnPlayer overrides it to true.
        virtual bool UsesPlayer() const { return false; }
        /// Every creature Find resolved and activated: the runner hands each back
        /// whole at the end (a Find'd creature is the world's own; it is never
        /// despawned).
        std::vector<FoundActor> const& Found() const { return m_found; }
        std::vector<Inform>& Informs() { return m_informs; }
        /// A MovementInform the recording AI just saw, delivered synchronously from inside
        /// the inform: a scenario that must act while the behaviour's Tick is still on
        /// the stack overrides this. The default records nothing more.
        virtual void OnInform(Creature* /*creature*/, Motion::Kind /*kind*/, uint32 /*id*/) {}
        /// An external waypoint path's progress, as MovementInform above but for the second hook.
        virtual void OnPathInform(Creature* /*creature*/, uint32 /*pathId*/, Motion::PathEvent /*event*/, uint32 /*node*/) {}
        void Reset();

    protected:
        void At(uint32 ms, std::function<void()> step) { m_timeline.At(ms, step); }
        uint32 Now() const { return m_timeline.Now(); }
        /// A TemporarySummon with no summoner, on the harness map, the grid loaded,
        /// the recording AI installed; NULL (and a logged ERR) when the template is
        /// missing or the create fails.
        Creature* Spawn(uint32 entry, float x, float y, float z, float o);
        /// A Player with no client behind him, on the harness map: a real Player object on a
        /// real WorldSession whose socket and mailbox are null, holding a guid out of the
        /// harness's own reserved block and never written to the database. He exists so the
        /// player-only halves of the kernel - the control handoff above all - get a scenario
        /// instead of a manual live test. A human of `classId`, a warrior unless the scenario
        /// asks otherwise (decoupling D4f0). NULL when there is no map, when the block is spent,
        /// when the race and class would make Create write (a phase map, or a start map it
        /// would have to create with no `world` row), or when the create fails.
        Player* SpawnPlayer(float x, float y, float z, float o, uint8 classId = CLASS_WARRIOR);
        /**
         * Applies `plan` to a harness player, in this order: the level, the talents, the glyphs, the spell power, the
         * haste and mastery ratings, the spells. False, and an ERR line naming the step, on the first refusal; the
         * player is left as far as it got.
         *  - The level by the `.reset level` sequence (SetLevelAsResetDoes), which ends in InitGlyphsForLevel and
         *    InitTalentForLevel, so the glyph slots and the free talent points are the level's own; then the two
         *    calls Player::GiveLevel adds to it: LearnSkillLevelSpells (the level's skill spells) and, for a pet,
         *    Pet::SynchronizeLevelWithOwner.
         *  - Each talent by Player::LearnTalent, in the plan's order, as the talent-group handler learns them (the
         *    first talent learned names the primary tree); then the talent data is sent and a pet's owner-talent
         *    auras are cast again, as that handler ends.
         *  - The primary tree, when the plan names one and no talent learned has: as the client's choice of a tree
         *    gives it (ApplyPrimaryTalentTree).
         *  - Each glyph as the glyph effect applies one (Spell::EffectApplyGlyph): refused when its aura is on the
         *    player already, as the cast check refuses a second copy (SPELL_FAILED_UNIQUE_GLYPH); else into
         *    FirstGlyphSlot's slot, by ApplyGlyph(slot, false), SetGlyph, ApplyGlyph(slot, true), then the talent
         *    data sent.
         *  - Spell power, attack power, haste rating and mastery rating as an item's stats add them
         *    (Player::_ApplyItemBonuses): ApplySpellPowerBonus; HandleStatModifier on the melee and the ranged attack
         *    power, TOTAL_VALUE; ApplyRatingMod for the melee, ranged and spell haste ratings; ApplyRatingMod for
         *    mastery.
         *  - Each spell by Player::learnSpell(id, false).
         * Nothing here writes to a database: the level sequence reaches neither GiveLevel's level mail nor its
         * REACH_LEVEL criteria. GiveLevel is not used for that reason: its REACH_LEVEL criteria complete achievement
         * 13 ("Level 80") on the way to 85, whose reward is mailed.
         */
        bool StagePlayer(Player& player, StagePlan const& plan);
        /// A creature of `entry` on the harness map, its level and the stats of that level chosen by
        /// Creature::SelectLevel(level) before it is added (as Unit::TakePossessOf chooses a summon's), its default
        /// movement idle, the recording AI installed and silenced. NULL and an ERR line when the template is missing,
        /// when `level` lies outside the template's MinLevel..MaxLevel and has no class level stats row for its class
        /// and expansion (SelectLevel would guess the health), or when the create fails. Never written to a database.
        Creature* SpawnTarget(uint32 entry, uint32 level, float x, float y, float z, float o);
        /// The `.reset level` sequence (PlayerMiscCommands.cpp, HandleResetLevelCommand) to `level` instead of the start
        /// level: the level-scaled item mods off, SetLevel, InitRunes, InitStatsForLevel(true), the taxi nodes, glyphs
        /// and talents for the level, XP 0, the mods back on. It reaches neither GiveLevel's REACH_LEVEL criteria nor its
        /// level mail. The command's sCharacterCache.UpdateLevel is left out: the cache holds no harness guid, so it does
        /// nothing (CharacterCache.cpp), and the harness keeps out of global state.
        static void SetLevelAsResetDoes(Player* p, uint32 level);
        /**
         * A player-owned pet of `entry`, in memory, at (x, y) facing `o` on the harness map, with no
         * row in `character_pet` and no write to the character database: Spell::DoSummonPet's own
         * recipe (SpellEffectSummonLock.cpp:937-1011), in its order, minus its last line,
         * `SavePetToDB(PET_SAVE_AS_CURRENT)`. The pet is a SUMMON_PET, its owner and creator the
         * player, his faction, its stats for his level, react defensive, its create spells (the
         * action bar, the family passives, the owner's pet auras -- memory only), active, added to
         * the map, its MotionMaster initialised, and its factory AI dropped from under a recording
         * decorator, or kept under it when `keepAI` is set, so the pet acts on its own; then
         * Unit::SetPet on the owner. NULL (and a logged ERR) when there is no map,
         * no owner or no template, or Pet::Create fails. Its order is load-bearing (SetOwnerGuid
         * before AIM_Initialize and InitStatsForLevel; SetActiveObjectState before Map::Add): the
         * reasons are written at player-owned-pet-possession's use of it (ScenariosControl.cpp).
         * THE SCENARIO OWNS IT: the runner's teardown neither despawns nor saves a Pet, so a
         * scenario ends it itself, owner guid cleared first (SavePetToDB's owner gate,
         * PetDatabase.cpp:407). Moved here from ScenariosControl.cpp's BuildPet (decoupling D11
         * PR 2), verbatim but for the entry and the place, so the spell family builds its pet the
         * same way.
         */
        Pet* BuildOwnedPet(Player* owner, uint32 entry, float x, float y, float o, bool keepAI = false);
        /// A creature from the world database (S8's patroller), on the harness map.
        Creature* Find(uint32 lowGuid, uint32 entry);
        Creature* Get(ObjectGuid guid) const;
        /// Drops the factory AI from under the recording decorator: the creature still records
        /// its informs and its home arrival, but never reacts on its own again - no AttackStart
        /// when something hits it, no evade when a leg goes unreachable, no threat selection
        /// turning it to face an attacker. A scenario that SCRIPTS where an actor goes needs
        /// that, or the AI takes the wheel back the moment a scripted leg ends. Spawned actors
        /// only: the runner despawns those, and hands a Find'd creature its own AI back.
        void Silence(Creature* c);
        void Load(float x, float y);
        /// The map's height at (x, y) near z; the caller's z when the map has none.
        float Ground(float x, float y, float z) const;
        /// The selected kind of the creature's facade (ActiveKind()), Idle for NULL.
        Motion::Kind Type(Creature* c) const;
        /// Motion::KindName(Type(c)): the label the verdicts print (mt=...).
        char const* TypeName(Creature* c) const { return Motion::KindName(Type(c)); }
        /// The current waypoint node when the selected behaviour is a patrol, else 0.
        uint32 Node(Creature* c) const;
        /// The selected tracking native's re-lay counters (routine, cut, partial, blocked,
        /// finished, first), else NULL: nothing selected, a legacy binding, or a native that
        /// counts nothing. Only the chase and the follow keep them.
        Motion::RelayCounts const* Relays(Creature* c) const;
        /// A scenario's self-cast: `caster->CastSpell(caster, spellId, true)`, NOTHING refused.
        /// UnitCombat::SpellHitResult answers SPELL_MISS_NONE for a cast's own caster before its damage
        /// class is read, so whatever that class, the aura draws no miss, dodge, parry or resist
        /// against him; evade and immunity still decide first.
        void SelfCast(Unit* caster, uint32 spellId);
        /// "MVTEST <name> " + the formatted text.
        void Log(char const* fmt, ...) const;
        /// Prints "MVTEST VERDICT <name> <body>" and ends the scenario.
        void Verdict(std::string const& body);
        Map* GetMap() const;

    private:
        /// Spawn's body: `level` 0 keeps the level Create chose from the template.
        Creature* SpawnAtLevel(uint32 entry, uint32 level, float x, float y, float z, float o);

        char const*              m_name;
        int                      m_order;
        Timeline                 m_timeline;
        bool                     m_finished;
        std::vector<ObjectGuid>  m_spawned;
        std::vector<OwnedPlayer> m_players;
        std::vector<FoundActor>  m_found;
        std::vector<Inform>      m_informs;
    };
}

#endif
