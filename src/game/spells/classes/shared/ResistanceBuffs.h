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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHARED_RESISTANCEBUFFS_H
#define MANGOSSERVER_SPELLS_CLASSES_SHARED_RESISTANCEBUFFS_H

#include "spells/classes/shared/Shared.h"
#include "data/dbc/DBCEnums.h"

/**
 * @file ResistanceBuffs.h
 * @brief The resistance a level formula gives the buffs of a few classes: the leaves of ResistanceBuffs.cpp.
 *
 * Resistance Aura (19891), Elemental Resistance (8185), Aspect of the Wild (20043) and Shadow Protection (79106,
 * 79107) give the resistance their 4.3.4 client text prints as a function of the level: the level up to 70, the level
 * and 5 for each level above 70 up to 80, and 7 more for each level above 80 besides (195 at 85, 182 at 84). Blessing
 * of Kings (79062, 79063), Mark of the Wild (79060, 79061) and Embrace of the Shale Spider (90363) give half of it,
 * the whole number below. The level is the buffed unit's, a caster below it too (the retail 4.3.4 sniff,
 * build 15595, 2012-05-28: Shadow Protection 195, 182 and 100 at units of level 85, 84 and 75; Blessing of Kings 97,
 * 91, 41, 30 and 16 at 85, 84, 72, 61 and 33, and 53 at 76 from a caster of level 75). That last one, a caster below the
 * unit, was captured for Blessing of Kings alone; the other rows follow the same rule by inference. The client data
 * holds a scaled amount for each of them (Resistance Aura and Shadow Protection a coefficient of the level 85 value,
 * 461 and 145 at 85), which the rows replace; an aura with no caster keeps the amount its data gives.
 *
 * ResistanceBuffs.cpp registers one aura-amount row on the effect each text names, and the dummy-effect row of Mark
 * of the Wild's cast spell (1126). Only the highest resistance aura of
 * a school counts on a unit (Aura::HandleAuraModResistanceExclusive), so the buffs and the racial resistances never
 * add up.
 */

namespace Shared
{
    /// Registers the rows of ResistanceBuffs.cpp: the aura-amount row on each spell of the table, 19891, 20043, 79060,
    /// 79061, 79062, 79063, 79106, 79107, 8185 and 90363, and the dummy-effect row of 1126; answers 11, the rows
    /// registered.
    uint32 RegisterResistanceBuffs(SpellHandlerRegistry& registry);

    /// A spell whose resistance effect the level formula gives its amount: the effect that holds it and whether the
    /// amount is half of the formula.
    struct ResistanceBuffRow
    {
        uint32 spellId;
        SpellEffectIndex effect;                    ///< the aura-143 effect whose amount the row sets
        bool halved;                                ///< the formula's whole half (Kings, Mark, Shale Spider)
    };

    /// The row of `spellId`; NULL for a spell the table does not hold.
    ResistanceBuffRow const* FindResistanceBuff(uint32 spellId);

    /// The resistance the client's text gives at `level` (the buffed unit's): `level` up to 70;
    /// `level` and 5 for each level above 70 up to 80; and 7 for each level above 80 besides. With `halved`, the
    /// whole number below half of it. 195 at 85 (97 halved), 182 at 84 (91), 106 at 76 (53), 100 at 75 (50).
    int32 ResistanceBuffAmount(uint32 level, bool halved = false);
}

#endif
