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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SOULSTONE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SOULSTONE_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file Soulstone.h
 * @brief Soulstone Resurrection (20707, the one spell of the Soulstone item) on a dead ally, and the resurrection it
 * casts (95750): the leaves of Soulstone.cpp.
 *
 * The client's text reads "Creates a Soulstone. When cast on live targets, the soul of the target is stored and they
 * will be able to resurrect upon death. If cast on a dead target, they are instantly resurrected. Targets resurrect
 * with 30% health and 30% mana." (the item's text, patch 4.1.0: it can be used in combat). The first effect of 20707
 * stores the soul as an aura, which the engine refuses on a dead unit, and its second effect triggers 6203, which does
 * nothing: a cast on a dead ally changes nothing today. Soulstone.cpp registers two rows: the after-cast row of 20707,
 * which casts the resurrection 95750 at the cast's target when that target is dead (a live target keeps the aura path),
 * the warlock being its caster, so that his Glyph of Soulstone (56231, +40 on 95750's class mask) is part of its value;
 * and the target row of 95750, whose target mode (121) the engine fills with nobody: the list is the cast's own unit
 * target. The resurrect effect then sends the target the request, which he accepts, with 30 percent of his health and
 * mana (70 percent with the glyph: the resurrect effect reads one amount for both, where the glyph's text names health
 * only; a later engine item). A target who already has a request is sent no second one. No limit of battle
 * resurrections is kept.
 */

namespace Warlock
{
    /// Registers Soulstone's rows on `registry`: the after-cast row of 20707 and the select-targets row of 95750;
    /// answers 2, the rows registered.
    uint32 RegisterSoulstone(SpellHandlerRegistry& registry);

    /// Whether a cast of Soulstone Resurrection resurrects its target: when the target is dead (`targetAlive` false).
    bool SoulstoneResurrects(bool targetAlive);
}

#endif
