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

#ifndef MANGOS_H_SPELLCOOLDOWNMGR
#define MANGOS_H_SPELLCOOLDOWNMGR

#include "Platform/Define.h"
#include "Common/TimeConstants.h"
#include "Utilities/ObjectGuid.h"
#include <ctime>
#include <functional>
#include <map>
#include <vector>

struct SpellCooldownRow;
struct ItemPrototype;
struct SpellEntry;

/**
 * @brief Structure to hold spell cooldown information
 */
struct SpellCooldown
{
    time_t end;    ///< End time of the cooldown
    uint16 itemid; ///< Item ID associated with the cooldown
    uint16 lagMs;  ///< How far the client's end runs past `end`, below a second, after a cut of part of a second
};

typedef std::map<uint32, SpellCooldown> SpellCooldowns;

/// A cooldown started for the client: the spell whose timer starts (possibly at 0) and its owner.
struct CooldownEventFact
{
    uint32 spellId = 0;
    ObjectGuid owner;
};

/// Reports a CooldownEventFact; the owner turns it into the client's packet.
typedef std::function<void(CooldownEventFact const& fact)> CooldownEventSink;

/// Every cooldown of an owner cleared at once: the owner and the spell ids, in spell id order.
struct CooldownsClearedFact
{
    ObjectGuid owner;
    std::vector<uint32> spellIds;
};

/// Reports a CooldownsClearedFact; the owner turns it into the client's packet.
typedef std::function<void(CooldownsClearedFact const& fact)> CooldownsClearedSink;

/// A running cooldown cut short: the spell, its owner and the milliseconds the client moves the
/// cooldown's end by, negative for a cut.
struct CooldownModifiedFact
{
    uint32 spellId = 0;
    ObjectGuid owner;
    int32 deltaMs = 0;
};

/// Reports a CooldownModifiedFact; the owner turns it into the client's packet.
typedef std::function<void(CooldownModifiedFact const& fact)> CooldownModifiedSink;

/**
 * @brief A character's active spell cooldowns and the rules over them, held apart from the object
 * that plays the character.
 *
 * The state is the map from spell id to the cooldown's end (wall-clock seconds) and the item that
 * started it. The owner holds one by value, fills it row by row at login (LoadRow), and saves it
 * with the rest of the character (SaveToDB).
 *
 * The object carries no owner. What it reads from the owner is handed in at the call -- the
 * clock (`now`, the owner's `time(NULL)`), the owner's guid, and for a cast the facts in
 * CastInputs -- and what it writes to the owner goes out through a callback called at the point
 * of the write: the cooldown event, the clear of every cooldown and the cut of a running one (a
 * CooldownEventSink, a CooldownsClearedSink and a CooldownModifiedSink, the facts the owner turns
 * into the client's packets), the owner's
 * one-spell clear (a ClearSink) and the owner's cooldown spell mods (the in/out CooldownMod).
 * Callbacks are parameters only, never stored, and an empty one at a report fails an assertion.
 * So `mangos_tests` builds one from nothing, with fixed clocks, and reads every fact.
 *
 * It reads three global stores itself, as before: the spell store (a loaded row's spell must
 * exist; the arena reset reads each spell's recovery times), the spell category sets (the
 * category cooldowns) and, through the spell entry, the spell cooldown and category rows. The
 * item prototype is a lookup the owner passes in (CastInputs::itemPrototype).
 *
 * What stays with the owner, and why: the potion bookkeeping (UpdatePotionCooldown reads and
 * clears the owner's last-potion id, its combat state and the cast), and the one-spell clear
 * packet itself (the owner sends it for its pet's spells as well).
 *
 * KEPT SEMANTICS, stated rather than fixed (backlog): the item id is held as uint16, so an item id
 * above 65535 is truncated here, in the save and in the login's spell list; an end is in whole
 * seconds (a recovery's milliseconds are divided down, so under a second ends at once); a
 * one-spell remove with `update` sends its clear even when the spell had no cooldown.
 */
class SpellCooldownMgr
{
    public:
        static uint32 const infinityCooldownDelay = MONTH; // used for set "infinity cooldowns" for spells and check
        static uint32 const infinityCooldownDelayCheck = MONTH / 2;

        /// Sends the owner's one-spell clear for `spellId`.
        typedef std::function<void(uint32 spellId)> ClearSink;
        /// The item prototype store's lookup: `ObjectMgr::GetItemPrototype`.
        typedef std::function<ItemPrototype const*(uint32 itemId)> ItemPrototypeLookup;
        /// Applies the owner's cooldown spell mods to `cooldown` in place:
        /// `ApplySpellMod(spellId, SPELLMOD_COOLDOWN, cooldown)` on the owner's spell modifiers.
        typedef std::function<void(uint32 spellId, int32& cooldown)> CooldownMod;

        /// What a cast's cooldown needs from the owner, read by the owner just before the call.
        /// The scalars default to false and 0 so that no field is ever indeterminate; every builder
        /// (the owner's ReadCastInputs, the test's Wire) sets every field anyway.
        struct CastInputs
        {
            ItemPrototypeLookup itemPrototype;      ///< the item prototype store
            bool autoRepeatRanged = false;          ///< the spell is an auto-repeat ranged spell (IsAutoRepeatRangedSpell)
            uint32 rangedAttackTime = 0;            ///< the owner's ranged attack time, GetAttackTime(RANGED_ATTACK)
            CooldownMod applyCooldownMod;           ///< the owner's cooldown spell mods
        };

        SpellCooldowns const& GetSpellCooldownMap() const { return m_cooldowns; }

        bool HasSpellCooldown(uint32 spell_id, time_t now) const
        {
            SpellCooldowns::const_iterator itr = m_cooldowns.find(spell_id);
            return itr != m_cooldowns.end() && itr->second.end > now;
        }

        time_t GetSpellCooldownDelay(uint32 spell_id, time_t now) const
        {
            SpellCooldowns::const_iterator itr = m_cooldowns.find(spell_id);
            time_t t = now;
            return itr != m_cooldowns.end() && itr->second.end > t ? itr->second.end - t : 0;
        }

        void AddSpellAndCategoryCooldowns(SpellEntry const* spellInfo, uint32 itemId, time_t now, CastInputs const& inputs, bool infinityCooldown = false);
        void AddSpellCooldown(uint32 spell_id, uint32 itemid, time_t end_time);

        /// The proc cooldown store: the hidden cooldown of a `spell_proc_event` row, in milliseconds on the
        /// world timer (`getMSTime()`), kept apart from the spell store above, which holds whole seconds of a
        /// spell's own cooldown. The caller hands the clock in (`nowMs`). An entry keeps its start and its
        /// length, not an end, so the test stays right when the 32-bit timer wraps (`getMSTimeDiff`).
        /// Starts a proc cooldown of `durationMs` for `spellId` at `nowMs`, replacing one it holds.
        void AddProcCooldown(uint32 spellId, uint32 nowMs, uint32 durationMs);
        /// True while a proc cooldown of `spellId` runs at `nowMs`: it is free once its whole length has passed.
        bool HasProcCooldown(uint32 spellId, uint32 nowMs) const;
        /// Ends the proc cooldown of `spellId`; true when one ran.
        bool RemoveProcCooldown(uint32 spellId);
        /// Puts `cooldown` whole (its end, item and lag) as the cooldown of `spellId`, replacing one the spell holds: a
        /// cooldown read from the map before a cast, put back after it.
        void PutSpellCooldown(uint32 spellId, SpellCooldown const& cooldown) { m_cooldowns[spellId] = cooldown; }
        void SendCooldownEvent(SpellEntry const* spellInfo, uint32 itemId, time_t now, CastInputs const& inputs, ObjectGuid ownerGuid, CooldownEventSink const& sendEvent);
        /// Takes `ms` off the cooldown of `spellId` that runs at `now`, then reports the cut, -`ms`,
        /// through `sendModified`, the exact delta the client moves its own end by. The store keeps
        /// whole seconds: it ends at the whole second at or before the client's end and keeps the
        /// rest (SpellCooldown::lagMs) for the next cut, so it never refuses a cast the client allows
        /// and two 500 ms cuts take one second, not two; a cooldown left with less than a second ends.
        /// Nothing, and no report, for a cut of 0, for a spell with no running cooldown, or for one
        /// held while its aura stands (the infinity mark), which starts whole when the aura goes.
        /// Answers whether it cut.
        bool ShortenCooldown(uint32 spellId, uint32 ms, time_t now, ObjectGuid ownerGuid,
                             CooldownModifiedSink const& sendModified);
        void RemoveSpellCooldown(uint32 spell_id, bool update, ClearSink const& sendClear);
        void RemoveSpellCategoryCooldown(uint32 cat, bool update, ClearSink const& sendClear);
        void RemoveArenaSpellCooldowns(ClearSink const& sendClear);
        void RemoveAllSpellCooldown(ObjectGuid ownerGuid, CooldownsClearedSink const& sendCleared);
        /// One row of the login holder's cooldown result: spell, item, end time. `now` is the
        /// owner's clock, read once before the first row; `ownerGuidLow` is for the log lines.
        void LoadRow(SpellCooldownRow const& row, time_t now, uint32 ownerGuidLow);
        void SaveToDB(uint32 ownerGuidLow, time_t now);

    private:
        /// A proc cooldown: when it started and how long it runs, both in milliseconds of the world timer.
        struct ProcCooldown
        {
            uint32 startMs;
            uint32 durationMs;
        };

        SpellCooldowns m_cooldowns;
        std::map<uint32, ProcCooldown> m_procCooldowns;
};

#endif
