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

#ifndef MANGOSSERVER_SPELLS_HOOKS_DISPELWATCH_H
#define MANGOSSERVER_SPELLS_HOOKS_DISPELWATCH_H

#include "entities/unit/Unit.h"

#include <map>
#include <utility>

class Unit;

/**
 * @file DispelWatch.h
 * @brief What a unit has lost of the auras a dispel can take.
 *
 * The full text of every member below is in design/spell-script-hooks.md.
 */

/// What a unit has lost of the auras a dispel can take: the stacks it holds of the auras whose spells' dispel types a
/// mask names, noted by spell and caster when the watch is made, against those it holds when Taken is asked. A dispel
/// names the holder it takes by its spell and its caster (UnitAuras::RemoveAuraHolderDueToSpellByDispel) and takes it a
/// stack at a time. Its bodies sit in SpellScriptHooks.cpp.
class DispelWatch
{
    public:
        /// Notes the stacks of each holder of `unit` whose spell's dispel type is one of `dispelMask`'s (the bits of
        /// GetDispellMask), by its spell id and its caster's guid.
        DispelWatch(Unit const& unit, uint32 dispelMask);

        /// The stacks noted that `unit` no longer holds: of each holder noted, the stacks it has lost, all of them for
        /// one it no longer holds, whatever took them.
        uint32 Taken() const;

    private:
        typedef std::map<std::pair<uint32, uint64>, uint32> Stacks;   ///< stacks by (spell id, raw caster guid)

        /// The stacks of `unit`'s holders whose spells' dispel types `dispelMask` names, by spell and caster.
        static Stacks Held(Unit const& unit, uint32 dispelMask);

        Unit const& m_unit;
        uint32 m_mask;
        Stacks m_before;
};

#endif
