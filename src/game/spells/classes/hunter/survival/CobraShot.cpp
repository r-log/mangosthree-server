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
 * @file CobraShot.cpp
 * @brief Cobra Shot's focus, by the rule of Steady Shot (Hunter::ShotFocusOf).
 */

#include "spells/classes/hunter/survival/CobraShot.h"
#include "spells/classes/hunter/marksmanship/ShotFocus.h"
#include "spells/classes/hunter/marksmanship/SteadyShot.h"
#include "data/dbc/DBCEnums.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const COBRA_SHOT = 77767;

    /// The focus comes when the cast goes off, before the arrow lands (the retail 4.3.4 order), so a miss pays too.
    SpellHandlerOutcome<void> Launched(LaunchContext& ctx)
    {
        int32 const own = Hunter::ShotFocusOf(ctx.caster, Hunter::COBRA_SHOT_FOCUS, ctx.target);
        int32 const focus = Hunter::ShotFocusFor(ctx.caster, ctx.target, own);
        int32 basePoints[MAX_EFFECT_INDEX] = { focus, 0, 0 };
        ctx.CastTriggered(ctx.caster, Hunter::COBRA_SHOT_FOCUS, basePoints);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Hunter::RegisterCobraShot(SpellHandlerRegistry& registry)
{
    return RegisterScript<LaunchHook>(registry, COBRA_SHOT, &Launched) ? 1 : 0;
}
