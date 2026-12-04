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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_MAELSTROMWEAPON_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_ENHANCEMENT_MAELSTROMWEAPON_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file MaelstromWeapon.h
 * @brief Maelstrom Weapon (51528, 51529, 51530): which events roll the talent, and when a cast keeps the swing timers:
 * the leaves of MaelstromWeapon.cpp.
 *
 * The three ranks proc 53817 on a melee attack of the shaman at 3, 6 and 10 procs a minute of weapon speed (the
 * spell_proc_event rows' PPM), from a white swing, from each of Stormstrike's two weapon hits (32175, 32176), from Lava
 * Lash (60103) and from Primal Strike (73899), and from a swing the target's absorb took whole (the rows' hit-without-
 * damage flag admits it, with no damage). The same flag admits Stormstrike's own cast (17364), which deals no damage:
 * MaelstromWeapon.cpp registers a check-proc row on each rank that refuses it, so that one Stormstrike rolls once for
 * each hit and not for its cast; every other event is left to the rows and the engine's weapon test.
 *
 * 53817's aura 272 (its effect 1) names Healing Wave, Lightning Bolt, Chain Lightning, Chain Heal, Healing Surge, Hex,
 * Healing Rain, Greater Healing Wave and Earthquake: a cast of one of them while he holds the aura does not start his
 * swing timers over. Spell::cast (SpellCast.cpp) asks the held aura before the cast-end proc that drops its charge, and
 * Spell::finish skips the timers' reset when it did.
 */

namespace Shaman
{
    /// Registers the check-proc rows of Maelstrom Weapon (51528, 51529, 51530) on `registry`; answers 3, the rows registered.
    uint32 RegisterMaelstromWeapon(SpellHandlerRegistry& registry);

    /// Whether the event may roll the talent: `procSpell` (0 for none, a white swing) is not Stormstrike's own cast (17364).
    bool MaelstromAdmits(uint32 procSpell);

    /// Whether a cast leaves the shaman's swing timers alone: `holdsAffectedAura` is true when he held an aura 272 whose mask
    /// names the spell when its cast ended (the rule Spell::cast reads before the cast-end proc).
    bool MaelstromKeepsSwing(bool holdsAffectedAura);
}

#endif
