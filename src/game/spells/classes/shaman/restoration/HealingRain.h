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

/**
 * @file HealingRain.h
 * @brief Healing Rain (73920): the leaves of HealingRain.cpp.
 *
 * The cast (2 s, 10 s) makes a ground area (effect 0, a persistent area aura of 10 yards) and a dummy aura on the shaman
 * (effect 1) that ticks every 2 s. Each tick casts Healing Rain's heal (73921) at the point of the shaman's area, which
 * heals every ally within 10 yards of it. HealingRain.cpp casts it with no triggering aura (PeriodicTickContext::
 * CastTriggeredAt): the cast is the shaman's own, with the shaman as its caster and its original caster, and a cast of
 * that kind starts procs (Spell::prepareDataForTriggerSystem, m_canTrigger), so the heal can proc Earthliving Weapon at
 * the chance its own row gives a heal of that spell. The falloff the text names ("diminishes for each player beyond the
 * sixth", effect 0's value 6) is not built: no source gives its numbers, and the effect-value hook does not know the
 * cast's target count, so every ally in the area is healed in full.
 *
 * A launch row on the cast carries Focused Insight (FocusedInsight.h) to the heal: it takes off every 96300 the shaman
 * holds (the carrier of an earlier rain, which must not outlive it), then, when the buff 77800 stands, casts 96300 on him
 * with the buff's healing percent. 96300 is a ten second modifier on Healing Rain's heal 73921 alone, so every tick's heal
 * takes the percent, the first included; the buff's charge falls at the cast end as for any masked cast.
 */

namespace Shaman
{
    /// Registers Healing Rain's periodic-tick row (73920, effect 1) and launch row on `registry`; answers 2, the rows
    /// registered.
    uint32 RegisterHealingRain(SpellHandlerRegistry& registry);
}

#endif
