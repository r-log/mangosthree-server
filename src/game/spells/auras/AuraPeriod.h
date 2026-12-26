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

#ifndef MANGOSSERVER_SPELLS_AURAS_AURAPERIOD_H
#define MANGOSSERVER_SPELLS_AURAS_AURAPERIOD_H

#include "spells/PeriodicTiming.h"

struct SpellEntry;
class SpellAuraHolder;
class Unit;

namespace Spells
{
    /**
     * @brief The timing a new periodic aura of a spell gets for its caster now.
     *
     * The period takes the caster's modifiers, then his cast haste where the spell's ticks take it, as the client's
     * Spell_C_GetAuraPeriod does. A spell whose duration the haste shortens too keeps the ticks it deals without haste,
     * its last one at the latest at the end of its hasted duration (HastedPeriodAndDuration).
     *
     * @param spell The spell.
     * @param period The effect's period in the client data, in milliseconds; 0 gives all zeroes.
     * @param caster The caster; NULL for none.
     * @return The period; the duration, tick count and last tick's time only where the haste shortens the duration,
     *         0 otherwise.
     */
    HastedTicks NewAuraTiming(SpellEntry const& spell, uint32 period, Unit* caster);

    /**
     * @brief Gives each periodic aura of a renewed stack the period a new one would get now.
     *
     * Retail's renewed Censure ticks at the period of the caster's present haste once the running tick is dealt (the
     * retail 4.3.4 sniff, build 15595). Called after the holder's ticks are counted again from the renewal, which
     * needs the period the running tick was set with. A spell that does not stack keeps its periods.
     *
     * @param holder The holder renewed.
     * @param caster The holder's caster.
     */
    void SetRenewedPeriods(SpellAuraHolder& holder, Unit& caster);
}

#endif
