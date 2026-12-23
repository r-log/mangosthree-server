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

#include "spells/classes/warlock/pets/Voidwalker.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Consume Shadows: its first effect is the heal that ticks every 2 seconds.
    uint32 const CONSUME_SHADOWS[] = { 17767 };
    SpellEffectIndex const HEAL_EFFECT = EFFECT_INDEX_0;

    /// 17767: the check-proc row. The proc effect of the channel (the stealth detection, 54501) is reached by the
    /// events the world's row takes, each periodic heal the Voidwalker takes; it is cast at the first tick of the channel's
    /// heal (Warlock::ConsumeShadowsTakes) and refused at each later one. A holder with no heal effect is refused.
    SpellHandlerOutcome<bool> ConsumeShadowsCheck(CheckProcContext& ctx)
    {
        bool const takes = ctx.aura.HasEffect(HEAL_EFFECT) && Warlock::ConsumeShadowsTakes(ctx.aura.Ticks(HEAL_EFFECT));
        return takes ? SpellHandlerOutcome<bool>::Continue() : SpellHandlerOutcome<bool>::Return(false);
    }
}

uint32 Warlock::RegisterVoidwalker(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, CONSUME_SHADOWS, &ConsumeShadowsCheck);
}

bool Warlock::ConsumeShadowsTakes(uint32 ticks)
{
    return ticks <= 1;
}
