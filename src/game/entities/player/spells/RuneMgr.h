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

#ifndef MANGOS_H_RUNEMGR
#define MANGOS_H_RUNEMGR

#include "Platform/Define.h"
#include "Common/TimeConstants.h"
#include "data/dbc/SharedDefines.h"

#include <functional>

class Aura;

#define MAX_RUNES               6

enum RuneCooldowns
{
    RUNE_BASE_COOLDOWN          = 10000,
    RUNE_MISS_COOLDOWN          = 1500     // cooldown applied on runes when the spell misses
};

/// A rune slot is converted: slot `index` now holds a rune of `type`.
struct RuneConvertedFact
{
    uint8 index = 0;
    uint8 type = 0;
};

/// The client's runes are resynchronised: each slot's current rune type and how much of its
/// cooldown has passed (0 none, 255 all of it or no cooldown).
struct RunesResyncedFact
{
    uint8 types[MAX_RUNES] = {};
    uint8 cooldownFractions[MAX_RUNES] = {};
};

/// Rune power is added to slot `index`.
struct RunePowerAddedFact
{
    uint8 index = 0;
};

typedef std::function<void(RuneConvertedFact const&)> RuneConvertedSink;
typedef std::function<void(RunesResyncedFact const&)> RunesResyncedSink;
typedef std::function<void(RunePowerAddedFact const&)> RunePowerAddedSink;

struct RuneInfo
{
    uint8  BaseRune;
    uint8  CurrentRune;
    uint16 BaseCooldown;
    float  Cooldown;                                        // ms of a 10 s recharge left
    Aura const* ConvertAura;
};

struct Runes
{
    RuneInfo runes[MAX_RUNES];
    uint8 runeState;                                        // mask of available runes
    uint32 lastUsedRuneMask;

    void SetRuneState(uint8 index, bool set = true)
    {
        if (set)
        {
            runeState |= (1 << index);                      // usable
        }
        else
        {
            runeState &= ~(1 << index);                     // on cooldown
        }
    }
};

/**
 * @brief Decoupling D4k: a death knight's six runes and the rules over them, held apart from the
 * object that plays the character.
 *
 * The state is the six slots (base type, current type, base cooldown, cooldown, the aura that
 * converted the slot), the mask of usable runes and the mask of the rune types the last cast
 * used. It is runtime-only: Init() rebuilds it at character creation, at login and on the GM
 * commands `.reset level` and `.reset stats`, and nothing saves it. The owner holds one by value
 * and asks for it only for a death knight (its callers check the class first).
 *
 * The object carries no owner. What it used to read from the owner is handed in at the call --
 * the class at Init(), the recharge speed at SetSpeed() and Recharge(), the facts about a slot's convert aura at
 * RestoreBaseRune() -- and what it
 * used to write to the owner goes out through a callback called at the exact point the old body
 * wrote it: the rune facts (a RuneConvertedSink, a RunesResyncedSink and a RunePowerAddedSink,
 * which the session builds into the client's packets), the regeneration fields (a RegenSink) and
 * the removal of a convert aura that no slot holds any more (an AuraDrop). So `mangos_tests`
 * builds one from nothing and reads every fact.
 *
 * THE CONVERT AURA IS AN OPAQUE IDENTITY. A slot stores the `Aura const*` that converted it; this
 * object stores it, compares it and hands it back, and never dereferences it (Aura is only
 * forward-declared here, and CheckHeaderReach keeps SpellAuras.h out of reach of both files).
 *
 * What stays with the owner, and why: the recharge speed and the convert aura's facts (they read
 * the owner's auras and ratings), and AddRuneByAuraEffect (the Death Eater cast of the T11 bonus,
 * then two calls here).
 *
 * KEPT SEMANTICS, stated rather than fixed (backlog): the constructor leaves the state
 * uninitialised, as it always did -- Init() fills it for a death knight only, and it never
 * touches the last-used mask; RemoveRunesByAuraEffect(NULL) restores every slot that has no
 * convert aura, reporting a conversion for each.
 */
class RuneMgr
{
    public:
        /// Writes one rune type's regeneration rate: `SetFloatValue(PLAYER_RUNE_REGEN_1 + runeType, value)`.
        typedef std::function<void(uint32 runeType, float value)> RegenSink;
        /// Takes a convert aura that no slot holds any more off its target.
        typedef std::function<void(Aura const* aura)> AuraDrop;

        /// What the owner knows about a slot's convert aura, read just before RestoreBaseRune.
        /// Each fact is read only for a non-NULL aura; for NULL the owner passes false. The facts
        /// default to false so that none is ever indeterminate; every builder (the owner's
        /// RestoreBaseRune, the test's Facts) sets all three anyway.
        struct ConvertAuraFacts
        {
            bool nonPassive = false;            ///< the aura's spell is not passive
            bool bloodOfTheNorthHeld = false;   ///< the aura is Blood of the North (54637) and the owner has aura 54637
            bool convertsRunes = false;         ///< the aura's modifier is SPELL_AURA_CONVERT_RUNE
        };

        /// The empty body keeps the state default-initialised exactly as before (the owner-bound
        /// constructor did not touch it); Init() remains the only initialiser. `= default` would let
        /// the owner's `make_unique<RuneMgr>()` zero it instead: unobservable today, but not the old code (backlog).
        RuneMgr() {}

        uint8 GetRunesState() const { return m_data.runeState; }
        RuneType GetBaseRune(uint8 index) const { return RuneType(m_data.runes[index].BaseRune); }
        RuneType GetCurrentRune(uint8 index) const { return RuneType(m_data.runes[index].CurrentRune); }
        /// Rounded up, so that a rune is never read as ready before it is.
        uint16 GetRuneCooldown(uint8 index) const;
        uint16 GetBaseRuneCooldown(uint8 index) const { return m_data.runes[index].BaseCooldown; }
        Aura const* GetRuneConvertAura(uint8 index) const { return m_data.runes[index].ConvertAura; }
        uint8 GetRuneCooldownFraction(uint8 index) const;
        /// Every pair recharges for `diff` ms at `speed` (1 without haste): one rune of a pair at a time, the one with
        /// less left first (the lower slot on a tie), and what is left of the time goes into the other. The mask of the
        /// runes that became ready.
        uint8 Recharge(uint32 diff, float speed);
        /// The slot of the pair `pair` (0 blood, 1 unholy, 2 frost) that waits behind the other: both spent, and it is
        /// not the one recharging; -1 for none.
        int32 QueuedSlot(uint8 pair) const;
        /// What one haste aura makes of the speed, as Unit::ApplyAttackTimePercentMod does with the swing: a slow of
        /// 50 makes everything last 1.5 times as long, so the speed is 100 / 150.
        static float HasteFactor(int32 percent)
        {
            return percent > 0 ? (100.0f + percent) / 100.0f : 100.0f / (100.0f - percent);
        }
        /// Writes `0.1 * speed` for all four rune types when `speed` differs from the last one written.
        void SetSpeed(float speed, RegenSink const& setRegen);
        bool IsBaseRuneSlotsOnCooldown(RuneType runeType) const;
        void ClearLastUsedRuneMask() { m_data.lastUsedRuneMask = 0; }
        bool IsLastUsedRune(uint8 index) const { return (m_data.lastUsedRuneMask & (1 << index)) != 0; }
        void SetLastUsedRune(RuneType type) { m_data.lastUsedRuneMask |= 1 << uint32(type); }
        void SetBaseRune(uint8 index, RuneType baseRune) { m_data.runes[index].BaseRune = baseRune; }
        void SetCurrentRune(uint8 index, RuneType currentRune) { m_data.runes[index].CurrentRune = currentRune; }
        void SetRuneCooldown(uint8 index, uint16 cooldown) { m_data.runes[index].Cooldown = cooldown; m_data.SetRuneState(index, (cooldown == 0) ? true : false); }
        void SetBaseRuneCooldown(uint8 index, uint16 cooldown) { m_data.runes[index].BaseCooldown = cooldown; }
        void SetRuneConvertAura(uint8 index, Aura const* aura) { m_data.runes[index].ConvertAura = aura; }
        void RemoveRunesByAuraEffect(Aura const* aura, RuneConvertedSink const& converted);
        void RestoreBaseRune(uint8 index, ConvertAuraFacts const& facts, RuneConvertedSink const& converted, AuraDrop const& dropAura);
        void ConvertRune(uint8 index, RuneType newType, RuneConvertedSink const& converted);
        bool ActivateRunes(RuneType type, uint32 count);
        /// Each slot's BASE type and the share of its recharge that has passed.
        void ResyncRunes(RunesResyncedSink const& resynced) const;
        /// What the client must hear after it entered a world, where it starts from six ready base runes: a resync with
        /// the base types when a rune is not ready, then one conversion for each slot whose type is not its base.
        void SendAll(RunesResyncedSink const& resynced, RuneConvertedSink const& converted) const;
        void AddRunePower(uint8 index, RunePowerAddedSink const& powerAdded) const;
        /// `classId` is the owner's class; anything but a death knight leaves the state untouched.
        void Init(uint8 classId, RegenSink const& setRegen);

    private:
        Runes m_data;
        float m_speed = 1.0f;                                   // the last speed written to the client
};

#endif
