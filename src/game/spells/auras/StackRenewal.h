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

#ifndef MANGOSSERVER_SPELLS_AURAS_STACKRENEWAL_H
#define MANGOSSERVER_SPELLS_AURAS_STACKRENEWAL_H

class SpellAuraHolder;
class Unit;

namespace Spells
{
    /**
     * @brief Sets the maximum duration a stacking periodic holder takes when its caster renews it.
     *
     * The holder keeps its running tick: it lasts the whole duration a new holder of its spell gets on its target for
     * its caster now, and the time to its next tick (Spells::RenewedDuration), as a periodic aura that does not stack
     * does when it is cast again (UnitAuras.cpp CarryPeriodicTimers). The retail 4.3.4 sniff (build 15595, 2012-05-28)
     * shows it in Censure's and Lifebloom's aura updates. The whole duration is reckoned anew each time, so a renewal
     * never adds to the time an earlier one added. A holder of a spell that does not stack, without a periodic aura or
     * that does not run out keeps its maximum duration.
     *
     * @param holder The holder being renewed.
     * @param caster The holder's caster.
     */
    void SetRenewedMaxDuration(SpellAuraHolder& holder, Unit const& caster);
}

#endif
