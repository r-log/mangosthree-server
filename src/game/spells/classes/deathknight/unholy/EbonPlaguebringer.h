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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_EBONPLAGUEBRINGER_H
#define MANGOSSERVER_SPELLS_CLASSES_DEATHKNIGHT_EBONPLAGUEBRINGER_H

#include "spells/classes/deathknight/DeathKnight.h"

/**
 * @file EbonPlaguebringer.h
 * @brief Ebon Plaguebringer (51099, 51160): a landed Plague Strike, Icy Touch, Chains of Ice or Outbreak puts Ebon
 * Plague (65142) on the target.
 *
 * The ranks have no spell_proc_event row: the check-proc row alone says which event counts, and the on-proc row casts
 * the plague with the rank's number (15, 30) as the share his diseases gain. The plague's second effect triggers 40515,
 * which the client's data lacks, so a pre-hit row takes that effect off; the 8% magic damage is read from the spell's
 * own data (Spells::MagicVulnerabilityWithoutAura). EbonPlaguebringer.cpp registers five rows.
 */

namespace DeathKnight
{
    /// Whether a proc event puts Ebon Plague on its target: of `procSpell` (0 for a white swing), one of Plague
    /// Strike, Icy Touch, Chains of Ice and Outbreak that landed (a normal or critical hit) on a unit (`victim`).
    bool PutsEbonPlague(uint32 procSpell, bool victim, uint32 procEx);

    /// Registers the rows of the two ranks and of Ebon Plague on `registry`; answers 5, the rows registered.
    uint32 RegisterEbonPlaguebringer(SpellHandlerRegistry& registry);
}

#endif
