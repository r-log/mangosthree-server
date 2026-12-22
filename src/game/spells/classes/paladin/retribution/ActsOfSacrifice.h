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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_ACTSOFSACRIFICE_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_ACTSOFSACRIFICE_H

#include "spells/classes/paladin/Paladin.h"

#include <cstddef>

/**
 * @file ActsOfSacrifice.h
 * @brief Acts of Sacrifice (the Retribution talent, ranks 85446 and 85795): the leaves of ActsOfSacrifice.cpp.
 *
 * ActsOfSacrifice.cpp registers an after-cast row on Cleanse (4987). The talent's text in the 4.3.4 client data reads
 * "your Cleanse will remove one movement impairing effect if cast on yourself": the rest of the talent (the cut of the
 * cost and the cooldown of three Hands) is the engine's spell modifiers. The row removes one harmful spell the paladin
 * holds, the first whose mechanics (the spell's and its effects') hold a root, else the first that holds a snare.
 * The spells he holds are read from his holder map, which is keyed by spell id, so the first is the lowest id.
 */

namespace Paladin
{
    /// Registers Acts of Sacrifice's after-cast row (Cleanse, 4987) on `registry`; answers 1, the rows registered.
    uint32 RegisterActsOfSacrifice(SpellHandlerRegistry& registry);

    /// A spell the paladin holds, as the pick reads it: its id, the mask of the mechanics of the spell and of its
    /// effects (bit mechanic - 1) and whether the spell is harmful.
    struct HeldSpell
    {
        uint32 spellId;
        uint32 mechanicMask;
        bool harmful;
    };

    /// The spell Cleanse takes off him: the id of the first of the `count` spells of `held`, in that order, that is
    /// harmful and whose mask holds a root (mechanic 7); else of the first harmful one that holds a snare (mechanic
    /// 11); 0 when none does. A spell that is not harmful (a speed buff, a self slow) is never taken.
    uint32 ActsOfSacrificePick(HeldSpell const* held, std::size_t count);
}

#endif
