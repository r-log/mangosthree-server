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

#ifndef MANGOS_HARNESS_SPELLSCENARIO_H
#define MANGOS_HARNESS_SPELLSCENARIO_H

#include "Scenario.h"
#include "Harness.h"
#include "RecordedScenario.h"
#include "SpellRecorder.h"
#include "QuestFixture.h"
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "spells/auras/SpellAuras.h"
#include "maps/grid/GridNotifiers.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "entities/unit/UnitCasting.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

/**
 * @file SpellScenario.h
 * @brief What every scenario of the spell family shares, wherever its file: the guard's parts (the
 * fingerprints CheckReachedSpell compares, CheckActor, CheckSpellPlan), the reads of a unit's holders and
 * cooldowns, and SpellScenario, the recorder and the cast as the CAST_SPELL handler makes it.
 * ScenariosSpell.cpp and the mage's scenario files, scenarios/mage/[<spec>/]ScenariosMage<Mechanic>.cpp, include
 * it.
 */

namespace Harness
{
    /// The spell scenarios' helpers. Every file that includes this header reads them unqualified.
    namespace SpellScenarioTools
    {
        inline const Pt P0 = { -3122.6f, -261.3f, 46.0f };   // Mulgore, the plain every family starts on

        std::string U(uint64 v);

        /// A float field as its bits, so the fingerprint compares it exactly.
        int64 Bits(float f);

        typedef std::vector<std::pair<std::string, int64> > SpellFields;

        /// Every field of the spell's three SpellEffect rows, by name: `eff<i>.present`, then,
        /// for a present row, every column of SpellEffect.dbc the server loads (floats as their
        /// bits). A row that is absent contributes its `present` field alone.
        SpellFields ReadSpellEffectFields(SpellEntry const* spell);

        /// "" when every field equals `expected` (a field `expected` does not name counting as 0,
        /// so every zero is compared too), else the first difference.
        std::string CompareSpellFields(uint32 spellId, SpellFields const& actual,
                                       std::map<std::string, int64> const& expected);

        /// The fingerprint's FNV: "<name>=<value>\n" for every field, in order.
        uint32 FieldsFnv(SpellFields const& fields);

        /// What the spell guard found. `refusal` is empty when the scenario may run.
        struct SpellPreCheck
        {
            std::string refusal;
            uint32 fields = 0;
            uint32 fnv = 0;
            std::string facts;      ///< the spell row's facts the record depends on, for the template text
        };

        /**
         * The spell family's guard, before any server call and before the spawn:
         *  1. the spell exists and its SpellEffect rows match the fingerprint, every field of the
         *     three rows compared, zeros included;
         *  2. every present row is SCHOOL_DAMAGE, targets A=6 (TARGET_CHAIN_DAMAGE) and B=0: no
         *     dummy or script effect, no aura, no random chain fill;
         *  3. the family is not SPELLFAMILY_GENERIC, which holds all twelve dynamic labels of
         *     Spell::GetSpellRangeAndRadius (the urand draws, the difficulty switch, the effect-index
         *     copy, the aura-duration and caster-scale radii);
         *  4. no SD3 binding (script_binding, SCRIPTED_SPELL or SCRIPTED_AURASPELL), no db_scripts
         *     chain on DBS_ON_SPELL, no spell_script_target row;
         *  5. the target creature exists, runs no AI of its own (AIName empty: no EventAI and so
         *     no CreatureEventAI.cpp:641 draw) and binds no script.
         */
        SpellPreCheck CheckSpellPlan(uint32 spellId, uint32 creatureEntry,
                                     std::map<std::string, int64> const& expected);

        /// Every aura holder on `unit` that a proc can trigger, but those of a spell in `except`: its
        /// proc flags -- the spell's own or spell_proc_event's, as UnitAuras::IsTriggeredAtSpellProcEvent
        /// reads them -- not zero. "" when none; a holder that is not in this list never reaches a
        /// proc handler.
        std::string ProcHolders(Unit* unit, std::set<uint32> const& except);
        inline std::string ProcHolders(Unit* unit) { return ProcHolders(unit, std::set<uint32>()); }

        // ---- the reached-spell guard: every spell fingerprinted, no dynamic radius or raw rand()
        // label, no random chain, no script binding, every triggered spell fingerprinted too -------

        /// One spell a scenario reaches, and the fields its SpellEffect rows must hold (every
        /// field compared, a field the map does not name compared against 0, as 930's fingerprint).
        /// A print whose map holds `absent` 1 names a spell the store must not hold: a trigger spell
        /// the client's data lacks, which no cast can reach.
        struct SpellPrint
        {
            uint32 spell;
            std::map<std::string, int64> fields;
        };

        /// The twelve dynamic labels of Spell::GetSpellRangeAndRadius, by spell id: the three urand
        /// draws (Spell.cpp:1489-1496), the difficulty switch (:1498), the effect-index copy
        /// (:1592-1598), the six aura-duration radii (:1600-1618) and the caster-scale radius
        /// (:1619-1623). A spell outside the list reaches only that function's constant labels or
        /// its defaults.
        inline constexpr uint32 kDynamicRadiusLabels[] = { 61916, 46771, 63482, 74452, 24811, 28241, 54363, 66881, 67638, 67639, 67640, 56438 };

        /// The spell-ID labels whose bodies pick at random; the guard refuses them. Righteous Defense (31789) is
        /// not one: its body draws only when the friend has more than three attackers, and then only picks which
        /// three, so a scenario that stages more than three attackers judges how many were taken, never which ones.
        inline constexpr uint32 kRawRandLabels[] = { 51690, 45449, 46203, 66741 };

        /// True for the three targets of SpellTargeting.cpp:322-324's random chain fill.
        bool RandomChain(uint32 target);

        /// "" when `print` is safe to reach, else why not: the spell exists and its SpellEffect rows
        /// match the fingerprint; it is none of the dynamic radius labels and none of kRawRandLabels;
        /// no effect targets a random chain (RandomChain); it binds no SD3 spell or aura script, no
        /// db_scripts chain on DBS_ON_SPELL and no spell_script_target row; and every spell its
        /// effects trigger is itself in `reach`. A print marked `absent` is safe when the store holds
        /// no such spell; its `fields` and `fnv` are 0.
        std::string CheckReachedSpell(SpellPrint const& print, std::set<uint32> const& reach, uint32& fields,
                                      uint32& fnv);

        /// "" when a creature the scenario spawns runs nothing of its own: the template exists, its
        /// AIName is empty (no EventAI, so no CreatureEventAI.cpp:641 draw) and it binds no script.
        std::string CheckActor(uint32 entry);

        /// A spawned actor's default movement named idle and its MotionMaster re-initialised: a
        /// creature's own default is a random wander around its spawn (a silenced one keeps it),
        /// whose legs would put SMSG_MONSTER_MOVE into the digested windows. The same three lines
        /// ScenariosChaseMoving.cpp and ScenariosTracking.cpp keep behind their own anonymous
        /// namespaces.
        void Park(Creature* c);

        /// The login's time-sync pair (Player::SendInitialPacketsAfterAddToMap, Player.cpp:4930-4931:
        /// ResetTimeSync, then SendTimeSync), which Scenario::SpawnPlayer does not run. Without it a
        /// harness player's m_timeSyncCounter and m_timeSyncTimer are never set (Player.h:4198-4199
        /// have no initialiser and only ResetTimeSync writes them), and Player::Update sends
        /// SMSG_TIME_SYNC_REQ on a timer and with a counter read out of uninitialised memory -- two
        /// runs recorded different counters. With it the first request goes out here, counter 0,
        /// and the next every 10 s of the stepped clock.
        void StartTimeSync(Player* p);

        /// The stored keys of the player's cooldown map, ascending, comma-separated.
        std::string CooldownKeys(Player* p);

        /// The holder of `spell` on `unit` as "<effect mask> charges <n> stack <n>", or "none".
        std::string HolderOf(Unit* unit, uint32 spell);

        /// The periodic timing of `spell`'s holder on `unit`: the period of its first periodic aura and the time to that
        /// aura's next tick, and the holder's duration left and its maximum. False when the unit holds no such holder or
        /// the holder no periodic aura.
        bool PeriodicOf(Unit* unit, uint32 spell, int32& period, int32& timer, int32& duration,
                        int32& maxDuration);

        /// The holders ProcHolders lists, split by the chance UnitAuras::IsTriggeredAtSpellProcEvent
        /// rolls (UnitAuraProcs.cpp): the spell's own proc chance, spell_proc_event's
        /// custom chance over it, a PPM rate over both. `live` true: those with a chance or a PPM
        /// rate; false: those with neither -- roll_chance_f(0) never passes (a chance-of-success
        /// spell mod could raise it; the scenario that uses this reads the owner's mods: none).
        std::string ProcHoldersByChance(Unit* unit, bool live);
        inline std::string LiveProcHolders(Unit* unit) { return ProcHoldersByChance(unit, true); }
        inline std::string DeadProcHolders(Unit* unit) { return ProcHoldersByChance(unit, false); }
    }

    using namespace SpellScenarioTools;

    /**
     * What every scenario of the spell family shares: the recorder, and the cast as the
     * CAST_SPELL handler makes it.
     */
    class SpellScenario : public RecordedScenario
    {
    public:
        SpellScenario(char const* name, int order, std::vector<char const*> const& categories)
            : RecordedScenario(name, order, categories) {}

    protected:
        Recorder const& Rec() const override { return m_rec; }

        /**
         * The CAST_SPELL handler's calls (SpellHandlers.cpp, SpellHandlers::HandleCastSpell)
         * for a player casting at a unit, in window `window`: the spellbook check (HasActiveSpell,
         * not passive), the rank chosen for the target's level (SelectAuraRankForLevel), then
         * `new Spell(caster, info, false, caster guid, NULL)` with the cast count and glyph index
         * the client would send, and SpellStart. It skips the handler's mover, raid-marker and
         * action-bar override branches; CastAsClient runs them. Returns the spell id
         * cast, or 0 when the spellbook check refused it (the handler's silent return).
         */
        uint32 CastAsHandler(Player* p, uint32 spellId, Unit* target, uint8 castCount);

        /**
         * The cast as the 4.3.4 client sends it for a player casting at a unit (Spell_C.cpp, the CMSG_CAST_SPELL branch
         * of the cast packet's writer, then SpellPutCastTargets in SpellCast.cpp): the cast count (uint8), the spell id
         * (uint32), the glyph index (uint32, 0), the cast flags (uint8, 0), then the targets as WriteCastTargets writes
         * them, here the unit target's mask and packed guid. The packet goes to the CAST_SPELL handler itself
         * (SpellHandlers::HandleCastSpell), which reads it in that order and runs its own checks, the action-bar override
         * swap among them, before it starts the spell. Returns the spell id sent.
         */
        uint32 CastAsClient(Player* p, uint32 spellId, Unit* target, uint8 castCount);

        /**
         * A new item of entry `itemEntry` for him: equipped when the item can be equipped (Player::CanEquipNewItem, then
         * EquipNewItem), in his bags otherwise (CanStoreNewItem, then StoreNewItem). Returns the item, or NULL when there
         * is no such item or no room takes it, the refusal noted.
         */
        Item* GiveItem(Player* p, uint32 itemEntry);

        /**
         * The use of his item of entry `itemEntry` as the 4.3.4 client sends it (Spell_C.cpp, the CMSG_USE_ITEM branch of
         * the cast packet's writer, then SpellPutCastTargets in SpellCast.cpp): the item's bag (uint8, the bag's slot, or
         * INVENTORY_SLOT_BAG_0 for an item he wears or holds in his backpack), its slot (uint8), the cast count (uint8),
         * the spell id (uint32), the item's guid (uint64), the glyph index (uint32, 0), the cast flags (uint8, 0), then
         * the targets as WriteCastTargets writes them, here none: the spell's own target, himself. The packet goes to the
         * use-item handler itself (SpellHandlers::HandleUseItem), which runs its own checks before it casts the item's
         * spells. Returns the spell id sent, or 0 when he holds no such item.
         */
        uint32 UseItemAsClient(Player* p, uint32 itemEntry, uint32 spellId, uint8 castCount);

        /**
         * The guard a scenario's Prepare calls before any server call and before the spawn: every spell
         * the scenario reaches -- cast, triggered by an effect, or cast by a handler's case body it
         * reaches -- passes CheckReachedSpell against its fingerprint, and every creature it spawns
         * passes CheckActor; then the achievement closure (CheckQuestPlan) for what the scenario
         * moves. On a refusal every category prints INVALID(reason) and false is returned;
         * otherwise `templateOk` holds the template category's OK text.
         */
        bool Qualify(std::vector<SpellPrint> const& prints, std::vector<uint32> const& actors, QuestPlan const& plan, std::string& templateOk,
                     QuestPreCheck* preOut = NULL);

        /// Every packet of `opcode` in `window`, as its TRACE line records it (without the name).
        std::vector<std::string> Records(std::string const& window, uint16 opcode) const;

        /// "[a; b; ...]".
        static std::string Joined(std::vector<std::string> const& v);

        /// The CMSG_PET_CAST_SPELL handler's calls (PetHandlers.cpp,
        /// PetHandlers::HandlePetCastSpell) for `pet` -- the player's pet or his charm --
        /// casting `spellId` at `target`: the pet GCD's silent return, the spellbook check (no
        /// client-triggering aura), `new Spell(pet, info, false, pet guid, NULL)` with the cast
        /// count and the unit target, ClearMovingLatches, CheckPetCast(NULL); then on OK
        /// AddCreatureSpellCooldown and SpellStart, otherwise the pet form of SendCastResult to the
        /// owner and, when the pet holds no cooldown for the spell, SendClearCooldown -- then
        /// finish(false) and the delete. Returns the CheckPetCast result, or -1 for a silent return.
        int PetCastAsHandler(Player* owner, Creature* pet, uint32 spellId, Unit* target, uint8 castCount);

        SpellRecorder              m_rec;
    };
}

#endif
