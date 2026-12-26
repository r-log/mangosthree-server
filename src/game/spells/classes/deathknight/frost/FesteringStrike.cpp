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

#include "spells/classes/deathknight/frost/FesteringStrike.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const FESTERING_STRIKE = 85948;
    /// Blood Plague, Frost Fever, Chains of Ice and Ebon Plague.
    uint32 const LENGTHENED[] = { 55078, 55095, 45524, 65142 };

    SpellHandlerOutcome<void> FesteringStrikeEffect(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_2)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (ctx.target)
        {
            for (uint32 id : LENGTHENED)
            {
                if (SpellAuraHolder* holder = ctx.target->Auras().GetSpellAuraHolder(id, ctx.caster.GetObjectGuid()))
                {
                    AuraHandle(*holder).Prolong(ctx.value * 1000);
                }
            }
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 DeathKnight::RegisterFesteringStrike(SpellHandlerRegistry& registry)
{
    return RegisterScript<DummyEffectHook>(registry, FESTERING_STRIKE, &FesteringStrikeEffect) ? 1 : 0;
}
