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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SHIELDSPECIALIZATION_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_SHIELDSPECIALIZATION_H

#include "spells/classes/warrior/Warrior.h"

/**
 * @file ShieldSpecialization.h
 * @brief Shield Specialization's rage from a reflected spell: the leaves of ShieldSpecialization.cpp.
 *
 * The 4.3.4 client's texts of Shield Specialization (12298, 12724, 12725) read "You generate $/10;23602s1 extra Rage
 * when you block an attack. You generate 20 extra Rage when you Spell Reflect a magic attack." (40 and 60 for the other
 * ranks). The block half is the aura's own: effect 1 casts the rank's energize (23602, 84994, 84993: 5, 10 and 15 rage)
 * and the world database's proc row for the first rank takes a block alone. The reflect half has no spell of its own in
 * the data: the energize the text names is the block's, four times over. Spell Reflection (23920) holds one charge, and
 * the engine's reflect check tells it the event (PROC_EX_REFLECT, taken negative spell hit:
 * UnitCombat::SpellHitResult); the
 * row on 23920 casts the energize of the rank he holds, the highest first, at himself with four times its first
 * effect's rage (the text's 20, 40 and 60 over the block's 5, 10 and 15) and leaves the charge to the engine.
 */

namespace Warrior
{
    /// Registers the on-proc row of Spell Reflection on `registry`; answers the rows registered (1).
    uint32 RegisterShieldSpecialization(SpellHandlerRegistry& registry);

    /// Spell Reflection: one charge, reflects the next spell cast on him (5 seconds); its proc event is the reflect.
    uint32 const SPELL_REFLECTION = 23920;

    /// Shield Specialization, ranks 1 to 3: effect 1 casts the energize of a block.
    uint32 const SHIELD_SPECIALIZATION_RANK_1 = 12298;
    uint32 const SHIELD_SPECIALIZATION_RANK_2 = 12724;
    uint32 const SHIELD_SPECIALIZATION_RANK_3 = 12725;

    /// What a reflected spell pays over what a block pays: the texts' 20, 40 and 60 rage over the block's 5, 10 and 15.
    int32 const SHIELD_SPECIALIZATION_REFLECT_FACTOR = 4;

    /// The rage (in the data's units, tenths) a reflected spell pays when a block pays `blockRage`: four times it.
    int32 ShieldSpecializationReflect(int32 blockRage);

    /// The highest rank held, given which of the three he holds: 12725, else 12724, else 12298; 0 for none.
    uint32 ShieldSpecializationRank(bool holdsRank1, bool holdsRank2, bool holdsRank3);
}

#endif
