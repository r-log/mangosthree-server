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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_HEALINGRAIN_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_HEALINGRAIN_H

#include "spells/classes/shaman/Shaman.h"

class Unit;

/**
 * @file HealingRain.h
 * @brief Healing Rain (73920): the leaves of HealingRain.cpp.
 *
 * The cast (2 s, 10 s) makes a ground area (effect 0, a persistent area aura of 10 yards) and a dummy aura on the shaman
 * (effect 1) that ticks every 2 s. Each tick casts Healing Rain's heal (73921) at the point of the shaman's area, which
 * heals every ally within 10 yards of it. HealingRain.cpp casts it with no triggering aura (PeriodicTickContext::
 * CastTriggeredAt): the cast is the shaman's own, with the shaman as its caster and its original caster, and a cast of
 * that kind starts procs (Spell::prepareDataForTriggerSystem, m_canTrigger), so the heal can proc Earthliving Weapon at
 * the chance its own row gives a heal of that spell.
 *
 * The split past six: effect 0 of 73920 holds 6 ("healing effectiveness diminishes for each player beyond 6"). A
 * target-selection row on the heal (effect 0) counts the living units the engine's fill kept and writes the count into
 * the 73920 holder's effect 1 script word; a done row on the heal multiplies the done total by HealingRainShare, the
 * share of the tick each ally takes (6 / n for n allies past six, 1 otherwise), before the target's taken effects and
 * the crit. With no holder the count is 1, so a heal cast alone heals in full. The rule is the general area-heal cap:
 * the total spread over the targets past the cap.
 *
 * A launch row on the cast carries Focused Insight (FocusedInsight.h) to the heal: it takes off every 96300 the shaman
 * holds (the carrier of an earlier rain, which must not outlive it), then, when the buff 77800 stands, casts 96300 on him
 * with the buff's healing percent. 96300 is a ten second modifier on Healing Rain's heal 73921 alone, so every tick's heal
 * takes the percent, the first included; the buff's charge falls at the cast end as for any masked cast.
 */

namespace Shaman
{
    /// Registers Healing Rain's periodic-tick row (73920, effect 1), launch row (73920), target-selection row (73921,
    /// effect 0) and done row (73921) on `registry`; answers 4, the rows registered.
    uint32 RegisterHealingRain(SpellHandlerRegistry& registry);

    /// The share of a Healing Rain tick each ally takes when `allies` units are healed and `cap` is the most healed in
    /// full: 1 for `allies` up to `cap` (and for a `cap` of 0 or less, which splits nothing), `cap` / `allies` above it.
    float HealingRainShare(uint32 allies, int32 cap);

    /// The share for the count in `caster`'s own 73920 holder, effect 1's script word (a count of 1 with no holder or no count
    /// written), against `cap`.
    float HealingRainHolderShare(Unit& caster, int32 cap);
}

#endif
