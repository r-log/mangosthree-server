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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DEMONSOUL_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DEMONSOUL_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file DemonSoul.h
 * @brief Demon Soul (77801): the leaves of DemonSoul.cpp.
 *
 * The client's text of Demon Soul reads "You and your summoned demon fuse souls, granting the Warlock a temporary
 * power depending on the demon currently enslaved", and names one power for each demon: the Imp's (79459), the
 * Voidwalker's (79464), the Succubus' (79463), the Felhunter's (79460) and the Felguard's (79462). The spell's one
 * effect is a script effect aimed at the demon. The retail 4.3.4 sniff (build 15595, 2012-05-28) shows the cast (packet
 * 189058) followed by the Felhunter's power on the warlock (packet 189110), 20 s (packet 182284). DemonSoul.cpp
 * registers the after-cast row of 77801: when the cast has gone through, the warlock's demon is looked up by its
 * creature entry (DemonSoulSpellOf) and the power of that demon is cast at the warlock, triggered. The powers
 * themselves are the client's auras; their numbers that follow the warlock's specialization are the spec waves'.
 * The Voidwalker's power (79464) redirects all his threat to the Voidwalker for 15 s: its first effect is the engine's
 * threat redirection (Spell::EffectRedirectThreat), set when the power is cast and reset by nothing at its end, so the
 * aura-remove row of 79464 resets it (HostileRefManager::ResetThreatRedirection) when the power's holder leaves him.
 */

namespace Warlock
{
    /// Registers Demon Soul's rows on `registry`: the after-cast row of 77801 and the aura-remove row of 79464; answers
    /// 2, the rows registered.
    uint32 RegisterDemonSoul(SpellHandlerRegistry& registry);

    /// The power Demon Soul gives a warlock whose demon is the creature of entry `demonEntry`: the Imp's (416) 79459,
    /// the Felhunter's (417) 79460, the Voidwalker's (1860) 79464, the Succubus' (1863) 79463 and the Felguard's
    /// (17252) 79462; 0 for any other creature.
    uint32 DemonSoulSpellOf(uint32 demonEntry);
}

#endif
