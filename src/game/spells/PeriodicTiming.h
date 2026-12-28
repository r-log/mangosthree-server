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

/**
 * @file PeriodicTiming.h
 * @brief The timing of a periodic effect as the 4.3.4 client computes it: the period and the duration a caster's
 * haste gives, the time to an aura's first tick, the number of ticks it deals, how a remaining total is spread over
 * those ticks, and the tick that restores a percent of a maximum. Pure functions over numbers.
 *
 * Every float-to-int rounding here is to the nearest integer with ties to even, the client's conversion; every
 * integer division truncates toward zero.
 */

#ifndef MANGOS_SPELLS_PERIODICTIMING_H
#define MANGOS_SPELLS_PERIODICTIMING_H

#include "Platform/Define.h"

namespace Spells
{
    /// The smallest cast-haste multiplier the client applies; below it the period and the duration stay as they are.
    constexpr float kMinCastHaste = 0.001f;

    /**
     * @brief Whether an aura of this type ticks for an amount its caster's power makes: damage, leech or healing.
     *
     * @param auraType The aura type (AuraType).
     * @return True for SPELL_AURA_PERIODIC_DAMAGE, SPELL_AURA_PERIODIC_LEECH and SPELL_AURA_PERIODIC_HEAL.
     */
    bool TicksForHisPower(uint32 auraType);

    /**
     * @brief The period of a hasted periodic effect.
     *
     * @param period The period after the spell modifiers, in milliseconds.
     * @param castHaste The caster's cast-haste multiplier (UNIT_MOD_CAST_HASTE).
     * @return `period * castHaste` rounded to the nearest, ties to even; `period` unchanged when `castHaste` is below
     *         kMinCastHaste.
     */
    int32 HastedPeriod(int32 period, float castHaste);

    /**
     * @brief The duration of a spell whose tick count is hasted: a whole number of hasted periods.
     *
     * @param duration The duration after the spell modifiers, in milliseconds.
     * @param hastedPeriod The first periodic effect's period, from HastedPeriod.
     * @return `hastedPeriod * round(duration / hastedPeriod)`, ties to even; `duration` unchanged when `hastedPeriod`
     *         is not positive or `duration` is not positive.
     */
    int32 HastedDuration(int32 duration, int32 hastedPeriod);

    /**
     * @brief The duration of a spell whose duration itself is hasted.
     *
     * @param duration The duration after the spell modifiers, in milliseconds.
     * @param castHaste The caster's cast-haste multiplier (UNIT_MOD_CAST_HASTE).
     * @return `duration * castHaste` rounded to the nearest, ties to even; `duration` unchanged when `castHaste` is
     *         below kMinCastHaste or `duration` is not positive.
     */
    int32 HastedDurationDirect(int32 duration, float castHaste);

    /// The timing of a periodic effect whose period and duration the caster's haste both shortens
    /// (SPELL_ATTR_EX5_HASTE_AFFECTS_PERIODIC with SPELL_ATTR_EX8_HASTE_AFFECTS_DURATION), from HastedPeriodAndDuration.
    struct HastedTicks
    {
        int32 period;                                   ///< the hasted period, HastedPeriod's
        int32 duration;                                 ///< the hasted duration, HastedDurationDirect's
        uint32 ticks;                                   ///< the tick count without haste
        int32 lastTick;                                 ///< the time from the apply to the last tick
    };

    /**
     * @brief The hasted period and duration of a periodic effect whose period and duration haste both shortens, the
     *        tick count it keeps and the time of its last tick.
     *
     * The client rounds the hasted period (Spell_C_GetAuraPeriod) and the hasted duration (Spell_C_GetDuration) apart,
     * so the hasted periods can end a few milliseconds past the hasted duration: Evocation (2000 over 6000, a tick at
     * its apply) at 20% haste has a period of 1667 and a duration of 5000, and its fourth tick would come at 5001. The
     * effect keeps the tick count it has without haste, and its last tick comes at the hasted periods' time or at the
     * end of the duration, the sooner.
     *
     * @param period The period after the spell modifiers, in milliseconds.
     * @param duration The duration after the spell modifiers, in milliseconds.
     * @param ticksAtApply True for an effect that deals a tick at its apply (SPELL_ATTR_EX5_START_PERIODIC_AT_APPLY).
     * @param castHaste The caster's cast-haste multiplier (UNIT_MOD_CAST_HASTE).
     * @return HastedPeriod of the period and HastedDurationDirect of the duration; TickCount of the period and the
     *         duration as they are; and the last tick's time, FirstTickDelay of the hasted period plus one hasted period
     *         for each later tick, at most the hasted duration. A tick count and a last tick of 0 when the period or the
     *         duration is not positive.
     */
    HastedTicks HastedPeriodAndDuration(int32 period, int32 duration, bool ticksAtApply, float castHaste);

    /**
     * @brief The time from a periodic aura's tick to its next one.
     *
     * @param ticksDealt The ticks the aura has dealt, the one just dealt included.
     * @param period The aura's period, in milliseconds.
     * @param firstTickDelay The time from the apply to the first tick.
     * @param heldTicks The tick count of an aura whose last tick comes at `lastTick` (HastedPeriodAndDuration); 0 for
     *        any other aura.
     * @param lastTick The time from the apply to that last tick.
     * @return `period`; when the next tick is the held aura's last, the time from this tick to `lastTick` instead when
     *         that is sooner, never below 0.
     */
    int32 TimeToNextTick(uint32 ticksDealt, int32 period, int32 firstTickDelay, uint32 heldTicks, int32 lastTick);

    /**
     * @brief How many ticks a periodic aura whose last tick may be held deals over its duration.
     *
     * @param duration The aura's maximum duration, in milliseconds.
     * @param period The aura's period, in milliseconds.
     * @param firstTickDelay The time from the apply to the first tick.
     * @param heldTicks The tick count of an aura whose last tick comes at `lastTick` (HastedPeriodAndDuration); 0 for
     *        any other aura.
     * @param lastTick The time from the apply to that last tick.
     * @return `heldTicks` when the periods alone fit one tick fewer into `duration` and `lastTick` lies within it;
     *         TickCount(duration, period, firstTickDelay) otherwise.
     */
    uint32 HeldTickCount(int32 duration, int32 period, int32 firstTickDelay, uint32 heldTicks, int32 lastTick);

    /**
     * @brief The time from an aura's apply, or its load from the database, to its first tick.
     *
     * @param period The aura's period, in milliseconds: the hasted one, or the one the aura was saved with.
     * @param ticksAtApply True for an aura that deals a tick at its apply (SPELL_ATTR_EX5_START_PERIODIC_AT_APPLY).
     * @return 0 for an aura that ticks at its apply; `period` otherwise.
     */
    int32 FirstTickDelay(int32 period, bool ticksAtApply);

    /**
     * @brief The time from a load from the database to the first tick of an aura saved in the middle of a period.
     *
     * The time to the next tick is not saved: the last tick of a hasted or refreshed aura falls at its expiry, so the
     * ticks lie whole periods before it.
     *
     * @param remaining The duration the aura has left, in milliseconds.
     * @param period The period the aura was saved with, in milliseconds.
     * @return `remaining % period`; `period` when that is 0, and for an aura that does not run out.
     */
    int32 LoadedTickDelay(int32 remaining, int32 period);

    /// The tick of a heal of `percent` of `maxHealth` spread over `ticks` ticks (Gift of the Naaru); 0 for no ticks or
    /// no percent.
    int32 ShareOfHealthTick(uint32 maxHealth, int32 percent, uint32 ticks);

    /**
     * @brief How many ticks a periodic aura deals over its duration.
     *
     * @param duration The aura's maximum duration, in milliseconds.
     * @param period The aura's period, in milliseconds.
     * @param firstTickDelay The time from the apply to the first tick: one period, 0 for an aura that ticks at its
     *        apply, or the time a refreshed aura carried over.
     * @return `(duration - firstTickDelay) / period + 1`; 0 when `period` or `duration` is not positive, or the first
     *         tick comes after the duration.
     */
    uint32 TickCount(int32 duration, int32 period, int32 firstTickDelay);

    /**
     * @brief The duration of a stacking periodic aura its caster renews: its whole duration and the rest of the running
     *        tick.
     *
     * @param whole The whole duration of a new aura of the spell, in milliseconds, never the one an earlier renewal
     *        set.
     * @param period The aura's period, in milliseconds.
     * @param timeToNextTick The aura's running timer, the time to its next tick.
     * @return `whole + timeToNextTick` for a tick under way (a timer above 0 and below the period); `whole` otherwise:
     *         a timer of a whole period is a tick not yet begun, as at the apply.
     */
    int32 RenewedDuration(int32 whole, int32 period, int32 timeToNextTick);

    /// The tick state of a periodic aura whose holder was refreshed to its whole duration while its timer runs, from
    /// RebasedTicks.
    struct RebasedTickState
    {
        bool rebased;                                   ///< false when the aura keeps the state it has
        int32 firstTickDelay;                           ///< the time from the refresh to the next tick
        uint32 ticks;                                   ///< the ticks the refreshed duration holds from that tick
    };

    /**
     * @brief The tick state of a periodic aura whose holder a same-caster stack bump refreshed to its whole duration.
     *
     * The refresh restarts the holder's duration but not its aura's tick count: the aura keeps the first application's
     * count and the ticks it has dealt, so the ticks it reports left are those of the first duration. The bump is a
     * new start for both the duration and the count, and the ticks keep their phase: the next tick still falls where
     * the running timer says, and every tick after it one period later (the retail 4.3.4 sniff, build 15595,
     * 2012-05-28: Censure's ticks fall 2964 ms apart through every re-application). The aura is then as one whose
     * first tick comes `timeToNextTick` after its apply (TickCount from that delay, no tick dealt yet), which is how
     * a refreshed aura carries its timer (UnitAuras.cpp CarryPeriodicTimers); a held last tick is not kept: the periods
     * that fit the duration from the running timer are the ticks.
     *
     * @param duration The holder's whole duration after the refresh, in milliseconds.
     * @param period The aura's period, in milliseconds.
     * @param timeToNextTick The aura's running timer, the time to its next tick.
     * @return Not rebased unless `duration` and `period` are positive and `timeToNextTick` is within the period (a tick
     *         due at once, or a timer longer than the period, is left alone); otherwise the delay `timeToNextTick` and
     *         TickCount of the duration, the period and that delay.
     */
    RebasedTickState RebasedTicks(int32 duration, int32 period, int32 timeToNextTick);

    /**
     * @brief How many ticks an aura loaded from the database had dealt before it was saved, so that the ticks it deals
     *        after the load end at its tick count.
     *
     * @param maxTicks The aura's tick count over its maximum duration.
     * @param remaining The duration the aura has left, in milliseconds.
     * @param period The aura's period, in milliseconds.
     * @param firstTickDelay The time from the load to the first tick, from FirstTickDelay.
     * @return `maxTicks - TickCount(remaining, period, firstTickDelay)`; 0 when the aura has more ticks left than its
     *         tick count.
     */
    uint32 TicksBeforeLoad(uint32 maxTicks, int32 remaining, int32 period, int32 firstTickDelay);

    /**
     * @brief The per-tick amount of a refreshed damage-over-time effect that carries the damage its old aura had left.
     *
     * @param newAmount The new aura's per-tick amount.
     * @param newTicks The new aura's tick count without the time carried to its first tick.
     * @param oldAmount The old aura's per-tick amount.
     * @param remainingTicks The ticks the old aura had left.
     * @param totalTicks The new aura's tick count with the time carried to its first tick.
     * @return The new total (`newAmount * newTicks`) and the remaining total (`oldAmount * remainingTicks`) spread over
     *         `totalTicks`, the remainder of the division dropped; `newAmount` when `totalTicks` is 0.
     */
    int32 RolledOverTick(int32 newAmount, uint32 newTicks, int32 oldAmount, uint32 remainingTicks, uint32 totalTicks);

    /**
     * @brief The amount of a tick that restores a percent of a maximum (SPELL_AURA_OBS_MOD_MANA).
     *
     * The percent keeps the fraction its spell modifiers gave it, to a thousandth of a point: Mage Armor's 3% raised
     * 20% by Glyph of Mage Armor restores 3.6%. A whole percent restores `maximum * percent / 100`, truncated.
     *
     * @param maximum The maximum the percent is of.
     * @param amount The aura's integer amount.
     * @param exactAmount The aura's amount with its fraction; read only while it truncates to `amount`.
     * @return `maximum * thousandths / 100000`, truncated, with the percent's thousandths rounded to the nearest, ties
     *         to even; 0 when the percent is not above 0.
     */
    uint32 PercentOfMaximumTick(uint32 maximum, int32 amount, float exactAmount);
}

#endif
