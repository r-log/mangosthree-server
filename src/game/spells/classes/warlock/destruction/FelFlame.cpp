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

#include "spells/classes/warlock/destruction/FelFlame.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Fel Flame.
    uint32 const FEL_FLAME[] = { 77799 };

    /// The two damage over time spells Fel Flame lengthens: Immolate and Unstable Affliction.
    uint32 const IMMOLATE = 348;
    uint32 const UNSTABLE_AFFLICTION = 30108;

    /// A second in milliseconds.
    int32 const MILLISECONDS_PER_SECOND = 1000;

    /// 77799: Fel Flame's hit. The warlock's own holder of Immolate and of Unstable Affliction on the target, each when
    /// he has it, is lengthened by the seconds of the spell's second effect, up to its whole duration plus the time to
    /// its next tick.
    SpellHandlerOutcome<void> FelFlameHit(AfterHitContext& ctx)
    {
        if (ctx.heal)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const prolong = Warlock::FelFlameMilliseconds(ctx.spell.CalculateSimpleValue(EFFECT_INDEX_1));
        for (uint32 spellId : { IMMOLATE, UNSTABLE_AFFLICTION })
        {
            if (SpellAuraHolder* holder = ctx.target.Auras().GetSpellAuraHolder(spellId, ctx.caster.GetObjectGuid()))
            {
                AuraHandle(*holder).Prolong(prolong);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterFelFlame(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AfterHitHook>(registry, FEL_FLAME, &FelFlameHit);
}

int32 Warlock::FelFlameMilliseconds(int32 seconds)
{
    return seconds > 0 ? seconds * MILLISECONDS_PER_SECOND : 0;
}
