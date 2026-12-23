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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_FIREANDBRIMSTONE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_FIREANDBRIMSTONE_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file FireAndBrimstone.h
 * @brief Fire and Brimstone (47266, 47267, 47268): the leaves of FireAndBrimstone.cpp.
 *
 * The client's text reads "Increases the damage done by your Incinerate and Chaos Bolt spells to targets afflicted by
 * your Immolate by $s1%, and the critical strike chance of your Conflagrate spell is increased by $s2%": the talent's
 * first effect is a dummy aura whose base points hold the percent (5, 10 and 15 at its three ranks, Patch 4.3.0's
 * values), its second a flat spell modifier on Conflagrate's critical chance, which the engine's spell modifiers apply
 * as they are. The first effect's class mask names Immolate, not the spells it raises, so the damage half is a script:
 * FireAndBrimstone.cpp registers a damage-done row on each of the three ranks, which the engine runs for every damage
 * spell of a warlock that holds the dummy aura (UnitCombat::SpellDamageBonusDone runs the row of each dummy aura, keyed by its
 * spell): a direct hit of Incinerate (29722) or Chaos Bolt (50796) at a target that holds the caster's own Immolate (348)
 * is multiplied by the rank's percent, with the rest of the caster's multipliers. Incinerate's own sixth for any
 * Immolate (Incinerate.cpp) stays. A damage over time is never raised: Immolate's ticks are not these spells.
 */

namespace Warlock
{
    /// Registers Fire and Brimstone's rows on `registry`: a damage-done row on each of the three ranks; answers 3, the
    /// rows registered.
    uint32 RegisterFireAndBrimstone(SpellHandlerRegistry& registry);

    /// The percent the talent rank `talentSpell` (47266, 47267 or 47268) raises the damage by: the first effect's base
    /// points in the client's data (5, 10, 15); 0 for any other spell and for a rank the data lacks.
    int32 FireAndBrimstonePercent(uint32 talentSpell);

    /// Whether the damage of `spellId` of kind `type` takes the talent's percent: a direct hit (SPELL_DIRECT_DAMAGE) of
    /// Incinerate or Chaos Bolt, while the target holds the caster's own Immolate (`holdsOwnImmolate`).
    bool FireAndBrimstoneTakes(uint32 spellId, DamageEffectType type, bool holdsOwnImmolate);
}

#endif
