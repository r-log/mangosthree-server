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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_MASSREGENERATION_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_MASSREGENERATION_H

#include "spells/classes/druid/Druid.h"

class AuraHandle;
class Unit;

/**
 * @file MassRegeneration.h
 * @brief Tier 13, four pieces (105735): Frenzied Regeneration shared with the raid, as Mass Regeneration's aura
 * (105737) and its heal (105739). Bear Form's passive (1178) and Frenzied Regeneration carry the time they began.
 */

namespace Druid
{
    uint32 RegisterMassRegeneration(SpellHandlerRegistry& registry);

    /// Writes the time `aura` began, in whole seconds of the game's clock, into its script word.
    void StampAuraStart(AuraHandle& aura);

    /// Whether the Frenzied Regeneration `druid` holds is shared with his raid: he has the four pieces, and it began
    /// the set's seconds (its second effect) or more after his Bear Form.
    bool SharesRegeneration(Unit const& druid);

    /// Whether an aura applied at `regenerationSince` came `seconds` or more after a form entered at `formSince`; both
    /// in whole seconds of one clock.
    bool LongEnoughInForm(int64 formSince, int64 regenerationSince, int32 seconds);
}

#endif
