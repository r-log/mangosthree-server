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

#include "spells/classes/warlock/demonology/Decimation.h"
#include "spells/classes/warlock/affliction/DeathsEmbrace.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Decimation's two ranks: the second effect is the dummy that holds the health percent (25).
    uint32 const DECIMATION[] = { 63156, 63158 };
    SpellEffectIndex const THRESHOLD_EFFECT = EFFECT_INDEX_1;

    /// 63156, 63158: the check-proc row: a hit at a victim at or below the talent's percent goes on to the engine's own
    /// rules (the proc that casts the buff), every other event is refused for the whole holder. Refused too: an event
    /// with no victim and a holder without the second effect.
    SpellHandlerOutcome<bool> DecimationCheck(CheckProcContext& ctx)
    {
        bool const takes = ctx.victim && ctx.aura.HasEffect(THRESHOLD_EFFECT) &&
                           Warlock::DecimationTakes(ctx.victim->GetHealth(), ctx.victim->GetMaxHealth(),
                                                    ctx.aura.Amount(THRESHOLD_EFFECT));
        return takes ? SpellHandlerOutcome<bool>::Continue() : SpellHandlerOutcome<bool>::Return(false);
    }
}

uint32 Warlock::RegisterDecimation(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, DECIMATION, &DecimationCheck);
}

bool Warlock::DecimationTakes(uint32 health, uint32 maxHealth, int32 percent)
{
    return AtOrBelowPercent(health, maxHealth, percent);
}
