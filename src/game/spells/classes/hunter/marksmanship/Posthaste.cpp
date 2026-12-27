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

/**
 * @file Posthaste.cpp
 * @brief Posthaste: every Disengage is followed by a burst of speed.
 */

#include "spells/classes/hunter/marksmanship/Posthaste.h"
#include "spells/classes/hunter/Hunter.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const DISENGAGE = 781;
    uint32 const POSTHASTE_1 = 83558;
    uint32 const POSTHASTE_2 = 83560;
    uint32 const POSTHASTE_SPEED = 83559;

    /// The speed is the second effect of the held rank; the buff's own value is empty.
    SpellHandlerOutcome<void> SpeedAfterDisengage(AfterCastContext& ctx)
    {
        int32 const speed = Hunter::HeldRankAmount(ctx.caster, { POSTHASTE_2, POSTHASTE_1 }, EFFECT_INDEX_1);
        if (speed > 0)
        {
            int32 basePoints[MAX_EFFECT_INDEX] = { speed, 0, 0 };
            ctx.CastTriggered(ctx.caster, POSTHASTE_SPEED, basePoints);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Hunter::RegisterPosthaste(SpellHandlerRegistry& registry)
{
    return RegisterScript<AfterCastHook>(registry, DISENGAGE, &SpeedAfterDisengage) ? 1 : 0;
}
