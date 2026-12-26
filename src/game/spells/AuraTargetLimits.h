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

#ifndef MANGOSSERVER_SPELLS_AURATARGETLIMITS_H
#define MANGOSSERVER_SPELLS_AURATARGETLIMITS_H

struct SpellEntry;
class SpellAuraHolder;
class Unit;

namespace Spells
{
    /**
     * @brief Makes room for one more target of a spell its caster may keep on only so many targets at a time.
     *
     * Nothing while the caster holds the aura that lifts the spell's limit (AuraTargetLimitLiftedBy).
     *
     * Reads each of the caster's entries of the spells that count under one limit with it (AuraTargetLimitGroup),
     * those of one spell oldest first, as the target the holder is being added to, a unit the map cannot find, a unit
     * without the caster's aura of the entry's spell, or one holding it, and applies Spells::TargetLimitFates to them:
     * an erased entry leaves the caster's list; a removed one's unit loses the caster's aura of the entry's spell with
     * AURA_REMOVE_BY_TARGET_LIMIT, whose unregister erases the entry (one it leaves is erased here). Entries of two
     * spells are not in age order between them: a group of more than one spell has a limit of 1.
     *
     * @param caster The caster of the holder being added.
     * @param target The unit the holder is being added to.
     * @param spellInfo The holder's spell, which has a target limit (AuraTargetLimit).
     */
    void RemoveTargetsOverLimit(Unit& caster, Unit& target, SpellEntry const* spellInfo);

    /**
     * @brief Applies a spell's target limit again when its caster adds a stack to a holder he already has.
     *
     * The limit may have been lifted when the caster's holders were put on. The holder's own entry leaves the caster's
     * list, RemoveTargetsOverLimit makes room for its target, and the target enters again as the newest.
     *
     * @param holder The holder being stacked on; nothing for a spell with no target limit or a caster not in world.
     * @param target The unit that holds it.
     */
    void RetakeTargetLimit(SpellAuraHolder& holder, Unit& target);
}

#endif
