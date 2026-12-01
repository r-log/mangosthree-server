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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_FEAR_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_FEAR_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file Fear.h
 * @brief Fear (5782) and Glyph of Fear (56244): the leaves of Fear.cpp.
 *
 * The 4.3.4 client data gives Fear three effects: the fear (aura 7), a speed increase (aura 31) and a root (aura 26).
 * The retail 4.3.4 sniff (build 15595, 2012-05-28) shows the aura of Fear on its target with the first two effects
 * only (packet 135944), 8 s on a player. The client's text of the glyph reads "Your Fear causes the target to tremble in
 * place instead of fleeing in fear, but now causes Fear to have a $s1 sec cooldown": the root is the glyph's, and the
 * glyph's first effect holds the 5 of its cooldown. Fear.cpp registers two rows of 5782. The aura-apply row takes the
 * root off the holder before its aura lands, unless the caster holds the glyph. The after-cast row starts the cooldown
 * of the glyph's seconds on Fear when he holds it (AfterCastContext::StartCooldown). Whether a target that keeps the
 * root stands still while it is afraid is the engine's control claim (SpellAuraControl.cpp).
 *
 * Improved Fear (53754, 53759; dummy auras on the warlock) gives the unit his Fear leaves a slow, Nightmare (60946 at
 * -15, 60947 at -30, 5 seconds): the aura-remove row of 5782 casts the rank's Nightmare at the target, for the caster,
 * on every removal but the unit's deletion.
 */

namespace Warlock
{
    /// Registers Fear's rows on `registry`: the aura-apply row, the aura-remove row and the after-cast row of 5782;
    /// answers 3, the rows registered.
    uint32 RegisterFear(SpellHandlerRegistry& registry);

    /// The Nightmare a rank of Improved Fear gives: 60946 for 53754, 60947 for 53759; 0 for any other spell.
    uint32 ImprovedFearNightmare(uint32 talentSpell);

    /// Whether `unit` holds Glyph of Fear (56244); false for no unit.
    bool HoldsGlyphOfFear(Unit const* unit);

    /// The cooldown in milliseconds Glyph of Fear gives Fear: `seconds`, the value of the glyph's first effect, as
    /// milliseconds; 0 for 0 or less.
    uint32 FearGlyphCooldownMs(int32 seconds);
}

#endif
