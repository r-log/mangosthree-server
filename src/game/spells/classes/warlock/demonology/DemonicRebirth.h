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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DEMONICREBIRTH_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DEMONICREBIRTH_H

#include "spells/classes/warlock/Warlock.h"

class Unit;

/**
 * @file DemonicRebirth.h
 * @brief Demonic Rebirth (88446 and 88447) and the two auras it puts on the warlock (88448, 89140): the leaves of
 * DemonicRebirth.cpp.
 *
 * The client's text reads "If your summoned demon dies, you gain the Demonic Rebirth effect reducing the cast time of
 * your next summon demon spell by $s1%. Lasts for $88448d. This effect has a $89140d cooldown." The two ranks are
 * dummy auras on the warlock (50 and 100, the share of the cast time), 88448 is the buff (10 s, one charge, a
 * casting-time percent modifier of -50 on the five summons' class mask) and 89140 the marker that holds for 120 s. No
 * hook sees a demon die but PetDeath, which Pet::SetDeathState runs once for a summoned pet, keyed by the spell that
 * summoned it. DemonicRebirth.cpp registers six rows. The PetDeath rows of the five summons (688, 691, 697, 712 and
 * 30146): the owner, when he is a living player who holds a rank of the talent and not the marker, casts 88448 at
 * himself with the rank's cut in its first effect (the data's own -50 is the first rank's) and 89140 at himself, both
 * triggered, and clears 88448's 180 s recovery (the client data's, which the triggered cast starts; the talent's 2 min
 * is the marker's). The cast time of his next summon is reckoned from the buff when he begins it, and the buff's one
 * charge falls at that summon's cast end, the engine's charge of a modifier aura. The check-proc row of 88448 leaves
 * that to the engine for the five summons and refuses every other cast end (a spell with no class options passes the
 * engine's class-mask check), so a summon interrupted leaves the buff for the next one and no other spell uses it up.
 */

namespace Warlock
{
    /// Registers the talent's rows on `registry`: the PetDeath rows of 688, 691, 697, 712 and 30146 and the
    /// check-proc row of 88448; answers 6, the rows registered.
    uint32 RegisterDemonicRebirth(SpellHandlerRegistry& registry);

    /// The cut of the next summon's cast time, in percent, that rank `rank` of the talent gives: -50 for rank 1 and -100
    /// for rank 2 (the talent's own 50 and 100, 88446 and 88447); 0 for no rank.
    int32 DemonicRebirthCut(uint32 rank);

    /// Whether a death of his demon gives the warlock the buff: he holds a rank of the talent (`rank` 1 or 2) and not the
    /// marker.
    bool DemonicRebirthFires(uint32 rank, bool holdsMarker);

    /// Whether the cast end of `spellId` may take the buff's one charge: true for the five summons, false for every
    /// other spell.
    bool DemonicRebirthTakes(uint32 spellId);
}

#endif
