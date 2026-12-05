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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ITEMSPELLS_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ITEMSPELLS_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file ItemSpells.h
 * @brief The set spells of old shaman armor, Lightning Shield (28820) and Totemic Mastery (38443), and the Stormstrike
 * set bonus (38432): the leaves of ItemSpells.cpp.
 *
 * Both are auras whose periodic trigger names a spell the 4.3.4 data lacks (18350), so the engine's periodic-trigger path
 * runs their hook rows first and ends the tick there. They moved here unchanged from the engine's trigger-spell switch.
 * 28820 (put on by 28821, ticking every 5 s) takes itself off its holder when he holds no Lightning Shield (324). 38443
 * (ticking every 3 s) casts Totemic Mastery (38437) on its holder while all four of his totem slots hold a totem, and
 * takes it off him when they do not. The Skyshatter set's bonus (38432, an override-class-scripts aura on Stormstrike)
 * gives its holder 35 Agility for 12 s (38430) with each Stormstrike cast: the row sits on Stormstrike's cast end,
 * since 17364 itself carries the aura and its two weapon hits as triggers.
 *
 * Eight proc spells moved here from the engine's proc cases, each an OnProc row that ends the proc itself. 23551 (The
 * Ten Storms) casts the free Lightning Shield (23552) at the unit healed and 23552 its hit (27635) at the attacker; both
 * trigger spells the 4.3.4 data lacks (18350, 26545). 23572 (The Earthfury) energizes 35 percent of the heal's base
 * cost, read from its power-cost percentage of his base mana (the flat cost field is 0 for every 4.3.4 heal). 28823
 * (The Earthshatterer) gives the unit healed a buff by its class. 40463 (the Tier 6 trinket) keys on Healing Surge,
 * Lightning Bolt and Stormstrike by id, as its text names them: Earthquake's shake (77478), which the old mask let in, no
 * longer procs it. The T8, T9 Elemental and T10 Restoration bonuses (64928, 67228, 70808) cast their spells as before.
 */

namespace Shaman
{
    /// Registers the two periodic-tick rows (28820 and 38443), the after-cast row of Stormstrike (17364) and the eight
    /// proc rows of the old set and item spells (23551, 23552, 23572, 28823, 40463, 64928, 67228, 70808) on
    /// `registry`; answers 11, the rows registered.
    uint32 RegisterItemSpells(SpellHandlerRegistry& registry);

    /// Whether the tick of 28820 leaves the aura on its holder: he holds a Lightning Shield.
    bool LightningShieldSetKeeps(bool holdsLightningShield);

    /// Whether the tick of 38443 casts Totemic Mastery (38437) at its holder: all four of his totem slots hold a totem.
    /// Otherwise the tick takes it off him.
    bool TotemicMasteryCasts(bool allTotemSlotsUsed);

    /// Whether a Stormstrike cast gives its caster the set's Agility buff (38430): he holds the set bonus (38432).
    bool StormstrikeSetBuffs(bool holdsSetBonus);

    /// The mana Mana Surge (23572) gives: 35 percent of the base cost of the heal that procced it, the heal's cost
    /// percentage (`costPercent`, its power-cost row) of his base mana (`baseMana`).
    uint32 ManaSurgeAmount(uint32 costPercent, uint32 baseMana);

    /// The Totemic Power buff (28823) for a unit healed of class `classId`: 28824 (mana regeneration: paladin, priest,
    /// shaman, druid), 28825 (damage and healing: mage, warlock), 28826 (attack power: hunter, rogue), 28827 (armor:
    /// warrior); 0 for a death knight and any other class.
    uint32 TotemicPowerBuff(uint8 classId);

    /// The Tier 6 trinket (40463): whether the proc spell `procSpellId` can proc it, and what it then casts and with
    /// what chance in percent: Healing Surge (8004) 40465 at 10, Lightning Bolt (403) 40465 at 15, Stormstrike
    /// (17364) 40466 at 50. False, and the outputs untouched, for any other spell.
    bool Tier6TrinketProc(uint32 procSpellId, uint32& spellId, uint32& chance);

    /// The base points of the periodic spell a T8 / T9 Elemental or T10 Restoration set bonus casts: `percent` of the
    /// event's `damage`, split over the spell's `ticks`; 0 for no ticks.
    int32 SetBonusDotPoints(int32 percent, uint32 damage, uint32 ticks);
}

#endif
