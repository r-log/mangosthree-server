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

#include "spells/classes/hunter/survival/SerpentSting.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const COBRA_SHOT = 77767;
    uint32 const SERPENT_STING = 1978;

    SpellHandlerOutcome<void> CobraShotEffect(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (ctx.target)
        {
            // another hunter's sting on the target is his own holder
            if (SpellAuraHolder* holder =
                    ctx.target->Auras().GetSpellAuraHolder(SERPENT_STING, ctx.caster.GetObjectGuid()))
            {
                AuraHandle(*holder).Prolong(ctx.value * IN_MILLISECONDS);
            }
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Hunter::RegisterSerpentSting(SpellHandlerRegistry& registry)
{
    return RegisterScript<DummyEffectHook>(registry, COBRA_SHOT, &CobraShotEffect) ? 1 : 0;
}
