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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_JINX_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_JINX_H

#include "spells/classes/warlock/Warlock.h"

#include <cstddef>
#include <list>

/**
 * @file Jinx.h
 * @brief Jinx (18179, 85479): the leaves of Jinx.cpp.
 *
 * The client's text of Jinx reads "Your Curse of the Elements also affects up to 15 nearby enemy targets within 20
 * yards of the cursed target. Also, your Curse of Weakness increases the target's energy, rage, focus or runic power
 * costs of abilities by 5% while active" (rank 2: 40 yards and 10%). The talent's two dummy effects hold the yards and
 * the percent, and its first rank's third effect holds the 15 targets. Jinx.cpp registers six rows.
 *
 * Curse of the Elements (1490) has a periodic dummy effect, its third, that ticks every 2 s from its application (the
 * spell's attribute that starts a periodic effect at its apply; no haste on its period). A warlock who holds the talent
 * casts its secondary curse at the cursed unit's position at each tick: 85547 (rank 1) or 86105 (rank 2), a 3.5 s copy
 * of the Elements' two effects (the resistances and the magic damage taken) that the client's data aims at a point
 * (the destination and the enemies around it, within 20 or 40 yards). The retail 4.3.4 sniff (build 15595, 2012-05-28)
 * shows 32 casts of 86105 by one warlock, the first 390 ms after the Elements' aura packet (packets 129678, 147878 and
 * 162917) and then one every 1,981 to 2,028 ms while the Elements stood; the cursed unit is in none of the hit lists
 * (three groups of casts), and a secondary ends 3,494 to 3,510 ms after the last cast (packets 132211 and 148681).
 * The secondaries have no dispel type, so the engine's one-curse rule (which names the curses by their dispel type) leaves
 * them alone: a unit that holds another curse of the warlock's keeps it and holds the secondary beside it. The row on
 * each secondary takes out of its target list every unit that holds the warlock's own Elements (the cursed unit, or
 * another unit he cursed) and sets the cut of the list to the talent's 15, so that the cursed unit never takes one of the
 * slots.
 *
 * Curse of Weakness (702) raises the costs of the unit it is on: the client's four auras 85539 (rage), 85540 (energy),
 * 85541 (runic power) and 85542 (focus), each a percent of the cost of the abilities of its power type (the school mask
 * 127), cast on the Weakness's target as it lands, with the talent's percent. They have no duration, so a row on 702's
 * removal, whatever takes the Weakness off, takes them off with it. Only the talent's first dummy effect, whose class
 * mask names Curse of Weakness, procs on the Weakness's hit; the second has no class mask and passes only damaging hits.
 */

namespace Warlock
{
    /// Registers Jinx's rows on `registry`: the periodic-tick row of 1490, the select-targets rows of 85547 and 86105, the
    /// proc rows of 18179 and 85479 and the aura-remove row of 702; answers 6, the rows registered.
    uint32 RegisterJinx(SpellHandlerRegistry& registry);

    /// The secondary curse a warlock casts at each tick of his Curse of the Elements: 86105 for one who holds rank 2 of
    /// Jinx (`rank2`), 85547 for one who holds rank 1 alone (`rank1`); 0 for one who holds neither.
    uint32 JinxSecondary(bool rank2, bool rank1);

    /// The aura that raises the costs of abilities that use `power`: 85539 for rage, 85540 for energy, 85541 for runic
    /// power, 85542 for focus; 0 for every other power, mana among them.
    uint32 JinxPowerAura(Powers power);

    /// How many power auras there are (4) and the `index`th of them in the order rage, energy, runic power, focus; 0 for
    /// an index beyond them. The auras a Curse of Weakness's removal takes off.
    std::size_t JinxPowerAuraCount();
    uint32 JinxPowerAuraAt(std::size_t index);

    /// The most units a secondary takes: the third effect of the talent's first rank in the client's data (15); 0 when the
    /// data lacks it.
    uint32 JinxTargetCount();

    /// Takes out of `targets` every unit that holds a Curse of the Elements of `warlock`'s own; answers how many left.
    uint32 JinxLeaveOut(std::list<Unit*>& targets, ObjectGuid const& warlock);

    /// Whether the proc of a talent's aura is the one that acts: it is the aura's first effect (`effect`; the second,
    /// with no class mask, is reached only by a damaging hit), the spell that started it is Curse of Weakness (`procSpellId`) and the unit it hit lives
    /// (`victimAlive`).
    bool JinxWeaknessProcs(SpellEffectIndex effect, uint32 procSpellId, bool victimAlive);
}

#endif
