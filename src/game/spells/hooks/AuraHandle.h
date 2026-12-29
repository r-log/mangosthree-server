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

#ifndef MANGOSSERVER_SPELLS_HOOKS_AURAHANDLE_H
#define MANGOSSERVER_SPELLS_HOOKS_AURAHANDLE_H

#include "data/dbc/DBCEnums.h"
#include "entities/unit/UnitDefines.h"
#include "Utilities/ObjectGuid.h"

class Aura;
class Unit;
class SpellAuraHolder;
struct AuraApplyContext;
namespace Combat { class DamageWindow; }

/**
 * @file AuraHandle.h
 * @brief What a script may ask of the aura holder it runs for, without the aura headers.
 *
 * The full text of every member below is in design/spell-script-hooks.md.
 */

/// What a script may ask of the aura holder it runs for, without the aura headers.
class AuraHandle
{
    friend struct AuraApplyContext;

    public:
        explicit AuraHandle(SpellAuraHolder& holder) : m_holder(holder) {}

        /// The holder's charges; 0 when it has none.
        uint32 Charges() const;
        bool Stolen() const;
        /// Sets the holder's charges to `charges` and tells the clients; nothing for 0 (a holder is not emptied here:
        /// DropCharge takes one away, and the engine removes a holder whose last charge went).
        void SetCharges(uint32 charges);
        /// Drops one charge and tells the clients; true when that was the last one.
        bool DropCharge();
        /// The amount of the holder's aura at `eff`; 0 when the holder has no aura there.
        int32 Amount(SpellEffectIndex eff) const;
        float ExactAmount(SpellEffectIndex eff) const;  ///< Amount with a mastery's fraction (Aura::ExactAmount)
        /// Whether the holder has an aura at `eff`.
        bool HasEffect(SpellEffectIndex eff) const;
        /// Writes the amount of the holder's aura at `eff`, when there is one, without applying the aura again.
        void SetAmount(SpellEffectIndex eff, int32 amount);
        void SetExactAmount(SpellEffectIndex eff, float amount);
        /// Writes the amount of the holder's aura at `eff` and applies the aura again with it, as a mastery update
        /// does: the modifier is taken off, the amount written and the modifier put on again, so a stat aura moves the
        /// unit's stat. Nothing when the holder has no aura there or it holds `amount` already.
        void ChangeAmount(SpellEffectIndex eff, int32 amount);
        /// Writes the amount the holder's aura at `eff` holds before its caster's done-side bonus (what a script reads
        /// as PeriodicDamageView::amountBeforeDone), when there is one; the aura's amount is not changed.
        void SetAmountBeforeDone(SpellEffectIndex eff, int32 amount);
        /// Takes the holder off its unit now, with `mode` as the reason (UnitAuras::RemoveSpellAuraHolder), so that the
        /// holder's aura-remove row reads that mode: AURA_REMOVE_BY_DAMAGE is the unit's damage breaking a Seed of
        /// Corruption.
        void Remove(AuraRemoveMode mode);
        Combat::DamageWindow& DamageRecord(uint32 keepMs);
        /// The holder's stack count.
        uint32 Stacks() const;
        /// Sets the holder's stack count to `stacks`; a change, or any count on a holder that ticks for its caster's
        /// power, recomputes and re-applies the amounts. A count not below the holder's refreshes its duration.
        void SetStacks(uint32 stacks);
        void CarryTickTimersOf(uint32 spellId);     ///< takes over the due ticks of its caster's `spellId` there
        /// Takes the holder's aura at `eff` off its target and out of the holder, then tells the clients the effects
        /// the holder keeps.
        void RemoveEffect(SpellEffectIndex eff);
        /// Holds the holder's stack to `stacks` in place of its spell's limit, so a re-application by its caster at
        /// that count refreshes the holder instead of adding a stack; 0 gives the spell's limit back.
        void CapStacks(uint32 stacks);
        /// Sets the time the holder has left to 0: the unit removes it as expired at its next update, after any tick
        /// due in that update; a permanent or passive holder is never removed this way.
        void Expire();
        /// Takes `ms` off the time the holder has left and makes what is left its whole duration as well, as the 4.3.4
        /// client is shown a debuff cut short, then tells the clients; a holder left with no time runs out at its
        /// unit's next update...
        void Shorten(int32 ms);
        void Extend(int32 ms);
        /// The script's word for `eff`: zero when the holder is made, never saved or sent.
        int32& ScriptWord(SpellEffectIndex eff);
        /// Why the holder is removed; AURA_REMOVE_BY_DEFAULT until a removal sets it.
        AuraRemoveMode RemoveMode() const;
        /// The guid of the holder's caster.
        ObjectGuid CasterGuid() const;
        /// The holder's caster: its unit when the aura is its own, else the unit of the caster's guid (a player on any
        /// map, a creature on the holder's map); NULL when it is not found.
        Unit* Caster() const;
        /// The milliseconds the holder has left; -1 when it does not run out.
        int32 Duration() const;
        /// The holder's whole duration in milliseconds, the one it was made with (a periodic spell's cut to whole
        /// hasted periods included) or the one a refresh, a re-application or a shortening gave it (a prolonging keeps
        /// it)...
        int32 MaxDuration() const;
        /// The milliseconds between the ticks of the holder's aura at `eff`, the caster's haste included (the period
        /// the aura ticks at, not the spell's data), whether that aura ticks or not; 0 when no aura is there.
        int32 Period(SpellEffectIndex eff) const;
        /// The ticks the holder's aura at `eff` has made, the one being dealt at a tick included (the aura's own count,
        /// Aura::GetAuraTicks: the first tick reads 1); 0 when no aura is there.
        uint32 Ticks(SpellEffectIndex eff) const;
        /// Adds `ms` to the time the holder has left, at most up to its whole duration (the one a new holder of the
        /// spell gets for its caster now) plus the time to the next tick of its first periodic aura...
        void Prolong(int32 ms);
        /// Makes the holder's time left its whole duration again and keeps the tick that is due, as a re-application by
        /// the holder's caster does (UnitAuras::AddSpellAuraHolder)...
        void Refresh();
        /// Makes the holder's time left its current maximum duration and tells the clients (SpellAuraHolder::
        /// RefreshHolder): the whole duration is not reckoned again; the amounts, periods and tick counts stay.
        void ResetDuration();
        void SetDuration(int32 ms);                 ///< whole and left become `ms`, clients told; an endless too
        /// Refresh's duration and due tick alone: amounts and periods are not reckoned again.
        void RestartDuration();
        void Lengthen(int32 ms);

    private:
        /// The holder's aura at `eff`; NULL when it has none there.
        Aura* Effect(SpellEffectIndex eff) const;

        SpellAuraHolder& m_holder;
};

#endif
