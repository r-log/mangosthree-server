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

#include "spells/classes/warlock/demonology/Soulburn.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Soulburn: the 15 s aura of the warlock's own Soulburn cast.
    uint32 const SOULBURN = 74434;

    /// Soulburn Dummy: the aura with no duration the retail client sees beside Soulburn.
    uint32 const SOULBURN_DUMMY = 93312;

    uint32 const SOULBURN_IDS[] = { SOULBURN };

    /// 74434: Soulburn is cast. The warlock casts the dummy at himself, triggered, with the Soulburn cast as the trigger.
    SpellHandlerOutcome<void> SoulburnCast(AfterCastContext& ctx)
    {
        ctx.CastTriggered(ctx.caster, SOULBURN_DUMMY);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 74434: Soulburn leaves its holder, however it leaves. The dummy goes with it.
    SpellHandlerOutcome<void> SoulburnRemoved(AuraRemoveContext& ctx)
    {
        ctx.RemoveAura(ctx.target, SOULBURN_DUMMY);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterSoulburn(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AfterCastHook>(registry, SOULBURN_IDS, &SoulburnCast) +
           RegisterRanks<AuraRemoveHook>(registry, SOULBURN_IDS, &SoulburnRemoved);
}

bool Warlock::ConsumeSoulburn(Unit& caster)
{
    if (!caster.Auras().HasAura(SOULBURN))
    {
        return false;
    }
    caster.Auras().RemoveAurasDueToSpell(SOULBURN);
    caster.Auras().RemoveAurasDueToSpell(SOULBURN_DUMMY);
    return true;
}
