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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SHADOWBURN_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SHADOWBURN_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file Shadowburn.h
 * @brief Shadowburn (17877): the Soul Shards a kill within its marker's five seconds gives, and Glyph of Shadowburn's
 * reset: the leaves of Shadowburn.cpp.
 *
 * The client's text reads "If the target dies within $29341d of Shadowburn, and yields experience or honor, the
 * caster gains $29341s1 Soul Shards": the spell's first effect triggers 29341, a dummy aura of five seconds on the
 * target whose effect 0 holds 3. Shadowburn.cpp registers the aura-remove row of 29341: when the removal is the target's
 * death (AURA_REMOVE_BY_DEATH, which a marker that ran out is not) and the kill yields experience or honor to the player
 * that cast Shadowburn (Warlock::KillPaysAtRemoval), the warlock casts the Soul Shard Energize (95810, an energize of 3)
 * at himself, triggered.
 *
 * Glyph of Shadowburn (56229) reads "If your Shadowburn fails to kill the target at or below $s1% health, your
 * Shadowburn's cooldown is instantly reset. This effect has a $91001d cooldown" (Patch 4.0.1; the glyph's dummy aura
 * holds the 20 and a misc value of 7917, which the engine's 3.3.5 crit script read on override-class-script auras
 * only, so it never saw this dummy). The second row is the
 * after-hit row of 17877, which the engine runs for each hit that landed (a miss never reaches it): when the target is
 * still alive, the warlock holds the glyph and the glyph's own cooldown is not running, Shadowburn's cooldown, which the
 * cast started before its hit, is taken off him (UnitCasting::RemoveSpellCooldown, the client told) and the glyph's own six
 * seconds start in his cooldown store under the glyph's id (AfterHitContext::StartCooldownOf). A hit absorbed in full
 * still counts as a hit that left the target alive.
 */

namespace Warlock
{
    /// Registers Shadowburn's rows on `registry`: the aura-remove row of the marker 29341 and the after-hit row of 17877;
    /// answers 2, the rows registered.
    uint32 RegisterShadowburn(SpellHandlerRegistry& registry);

    /// Whether a Shadowburn hit resets its cooldown: the target is still alive (`targetAlive`), the warlock holds Glyph of
    /// Shadowburn (`holdsGlyph`) and the glyph's own cooldown is not running (`glyphOnCooldown`).
    bool ShadowburnResets(bool targetAlive, bool holdsGlyph, bool glyphOnCooldown);

    /// The glyph's own cooldown, in milliseconds: 6,000.
    uint32 ShadowburnGlyphCooldownMs();
}

#endif
