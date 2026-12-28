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
#include <set>

class Aura;

#define MAX_RUNES               6

enum RuneCooldowns
{
    RUNE_BASE_COOLDOWN          = 10000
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
    bool ConvertLasts;                                      // that aura does not run out
};

struct RuneSet
{
    RuneInfo runes[MAX_RUNES];
    uint8 runeState;                                        // mask of available runes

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

/// What an ability takes in runes: blood, unholy and frost, in RuneType order. A count of 0 or less takes none.
struct RuneCost
{
    int32 of[RUNE_DEATH];
};

/**
 * @brief Decoupling D4k: a death knight's six runes and the rules over them, held apart from the
 * object that plays the character.
 *
 * The state is the six slots (base type, current type, base cooldown, cooldown, the aura that
 * converted the slot), the mask of usable runes and the slots the last paying cast spent. It is
 * runtime-only: Init() rebuilds it at character creation, at login and on the GM
 * commands `.reset level` and `.reset stats`, and nothing saves it. The owner holds one by value
 * and asks for it only for a death knight (its callers check the class first).
 *
 * The object carries no owner. What it used to read from the owner is handed in at the call --
 * the class at Init(), the recharge speed at SetSpeed() and Recharge(), the aura that converts at
 * ConvertFor() -- and what it used to write to the owner goes out through a callback called at the
 * exact point the old body wrote it: the rune facts (a RuneConvertedSink, a RunesResyncedSink and
 * a RunePowerAddedSink, which the session builds into the client's packets) and the regeneration
 * fields (a RegenSink). So `mangos_tests` builds one from nothing and reads every fact.
 *
 * THE CONVERT AURA IS AN OPAQUE IDENTITY. A slot stores the `Aura const*` that converted it; this
 * object stores it and compares it, and never dereferences it (Aura is only forward-declared
 * here, and CheckHeaderReach keeps SpellAuras.h out of reach of both files).
 *
 * ONE RULE FOR A CONVERTED SLOT: a slot an aura owns keeps its type until that aura goes
 * (RemoveRunesByAuraEffect); any other death rune returns to its base type when it is spent.
 *
 * What stays with the owner: the recharge speed and the reading of a convert aura's types and
 * count (they read the owner's auras and ratings).
 *
 * KEPT SEMANTICS, stated rather than fixed (backlog): the constructor leaves the slots
 * uninitialised, as it always did -- Init() fills them for a death knight only;
 * RemoveRunesByAuraEffect(NULL) restores every slot that has no convert aura, reporting a
 * conversion for each.
 */
class RuneMgr
{
    public:
        /// Writes one rune type's regeneration rate: `SetFloatValue(PLAYER_RUNE_REGEN_1 + runeType, value)`.
        typedef std::function<void(uint32 runeType, float value)> RegenSink;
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
        /// HasteFactor of an aura's `percent`, or 1 for a spell already in `counted`: two casters' copies of one spell's
        /// haste count once where `oncePerSpell` says so.
        static float HasteFactorOnce(std::set<uint32>& counted, uint32 spellId, bool oncePerSpell, int32 percent)
        {
            return oncePerSpell && !counted.insert(spellId).second ? 1.0f : HasteFactor(percent);
        }
        /// Writes `0.1 * speed` for all four rune types when `speed` differs from the last one written.
        void SetSpeed(float speed, RegenSink const& setRegen);
        void SetBaseRune(uint8 index, RuneType baseRune) { m_data.runes[index].BaseRune = baseRune; }
        void SetCurrentRune(uint8 index, RuneType currentRune) { m_data.runes[index].CurrentRune = currentRune; }
        void SetRuneCooldown(uint8 index, uint16 cooldown) { m_data.runes[index].Cooldown = cooldown; m_data.SetRuneState(index, (cooldown == 0) ? true : false); }
        void SetBaseRuneCooldown(uint8 index, uint16 cooldown) { m_data.runes[index].BaseCooldown = cooldown; }
        void SetRuneConvertAura(uint8 index, Aura const* aura, bool lasts = true)
        {
            m_data.runes[index].ConvertAura = aura;
            m_data.runes[index].ConvertLasts = lasts;
        }
        void RemoveRunesByAuraEffect(Aura const* aura, RuneConvertedSink const& converted);
        void ConvertRune(uint8 index, RuneType newType, RuneConvertedSink const& converted);
        /// Whether the ready runes of each own type, with the ready death runes, cover `cost`.
        bool CanPay(RuneCost const& cost) const;
        /// Pays with ready runes of the own type, then with ready death runes, each in slot order. A death rune that no
        /// aura owns returns to its base type. Answers the slots spent and keeps them as SpentSlots().
        uint8 Pay(RuneCost const& cost, RuneConvertedSink const& converted);
        /// The slots of the last cast that paid runes: a cast that pays none (runic power, no rune row) leaves them.
        uint8 SpentSlots() const { return m_spent; }
        void ClearSpentSlots() { m_spent = 0; }
        /// Readies up to `count` runes of the current type `type`, in slot order; the slots.
        uint8 ReadyRunes(RuneType type, uint32 count);
        /// Readies one rune of base type `base` that is not ready: the lowest one no aura owns that still has that
        /// type, else the lowest no aura owns, else the lowest. It is the slot the next ConvertFor takes first. The
        /// slot's mask, 0 when all are ready.
        uint8 ReadyForConversion(RuneType base);
        /// `aura` takes slots of base type `from` that no aura owns, ready or not, until it owns `count`, and turns
        /// them to `to`; slots still of type `from` go first. The slots taken now. `lasts` is false for an aura that
        /// runs out.
        uint8 ConvertFor(Aura const* aura, RuneType from, RuneType to, uint32 count,
                         RuneConvertedSink const& converted, bool lasts = true);
        /// The slots among `slots` that are spent, of a base type in the mask `baseTypes` (1 << RuneType) and owned by
        /// no aura turn to death runes; the slots turned. Such a slot owned by an aura that runs out is taken from
        /// it, so that it stays a death rune past that aura; it was one already and is not among the slots turned.
        uint8 ConvertSlots(uint8 slots, uint32 baseTypes, RuneConvertedSink const& converted);
        /// Each slot's BASE type and the share of its recharge that has passed.
        void ResyncRunes(RunesResyncedSink const& resynced) const;
        /// What the client must hear after it entered a world, where it starts from six ready base runes: a resync with
        /// the base types when a rune is not ready, then one conversion for each slot whose type is not its base.
        void SendAll(RunesResyncedSink const& resynced, RuneConvertedSink const& converted) const;
        void AddRunePower(uint8 index, RunePowerAddedSink const& powerAdded) const;
        /// `classId` is the owner's class; anything but a death knight leaves the state untouched.
        void Init(uint8 classId, RegenSink const& setRegen);

    private:
        /// Puts slot `index` on a full recharge.
        void Spend(uint8 index);

        RuneSet m_data;
        float m_speed = 1.0f;                                   // the last speed written to the client
        uint8 m_spent = 0;                                      // the slots the last paying cast spent
        int32 m_next = -1;                                      // the slot the next ConvertFor takes first
};

#endif
