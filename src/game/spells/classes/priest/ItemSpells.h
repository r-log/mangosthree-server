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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PRIEST_ITEMSPELLS_H
#define MANGOSSERVER_SPELLS_CLASSES_PRIEST_ITEMSPELLS_H

#include "spells/classes/priest/Priest.h"

/**
 * @file ItemSpells.h
 * @brief The priest's item spells, those that no spell line or talent teaches: the leaf of ItemSpells.cpp.
 *
 * Six proc auras of items and sets, whose rows ItemSpells.cpp registers: the Priest Tier 6 Trinket (40438), Oracle
 * Healing Bonus (26169, the Garments of the Oracle set), Frozen Shadoweave (39372, the Shadow's Embrace set, which no
 * priest alone wears), the Greater Heal bonus of Vestments of Faith (28809, Tier 3), the Priest T10 Healer 2P Bonus
 * (70770), all dummy auras, and the Greater Heal Refund of the Avatar Raiment (37594), a proc-trigger aura.
 */

namespace Priest
{
    /// Registers the item spells' rows on `registry`: the on-proc rows of 40438, 26169, 39372, 28809, 70770 and
    /// 37594; answers 6, the rows registered.
    uint32 RegisterItemSpells(SpellHandlerRegistry& registry);

    /// The spell the Priest Tier 6 Trinket (40438) casts after the proc spell `procSpellId`: 40441 after Shadow Word:
    /// Pain (589, 27605), 40440 after 8129 (the spell the engine's mask took for Renew, which is Mana Burn in the
    /// 4.3.4 data); 0 for any other spell and for none (`procSpellId` 0): the proc fails.
    uint32 TierSixTrinketSpell(uint32 procSpellId);

    /// Whether Greater Heal Refund (37594) casts Efficiency for a heal of `heal` on a unit of `health` of `maxHealth`:
    /// the unit was short of full health (`health` below `maxHealth`) and the heal fills the gap (the missing health is
    /// not above `heal`), both in unsigned arithmetic.
    bool GreaterHealRefundFills(uint32 health, uint32 maxHealth, uint32 heal);

    /// Whether Frozen Shadoweave (39372) takes a proc spell of school mask `schoolMask`: one of the frost or shadow
    /// schools (any bit of either).
    bool FrozenShadoweaveTakes(uint32 schoolMask);

    /// The base point of Oracle Healing Bonus's heal (26170): a tenth of `damage`, the fraction dropped.
    int32 OracleHealingPoints(uint32 damage);

    /// The base point of Frozen Shadoweave's heal (39373): `percent` of `damage`, the fraction dropped.
    int32 FrozenShadoweavePoints(uint32 damage, int32 percent);

    /// The base point of the Priest T10 Healer 2P Bonus's heal over time (70772): `percent` of `damage` split over its
    /// `ticks` (the fraction of the percent dropped, then of the quotient); `ticks` must not be 0.
    int32 BlessedHealingPoints(int32 percent, uint32 damage, uint32 ticks);
}

#endif
