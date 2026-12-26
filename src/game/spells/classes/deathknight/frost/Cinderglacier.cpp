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

#include "spells/classes/deathknight/frost/Cinderglacier.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// 53386: an event without damage takes no charge. A hit of an area spell takes none yet: it is noted on the buff,
    /// whose charge goes after the cast. Any other event goes on to the proc row's own checks.
    SpellHandlerOutcome<bool> CinderglacierCheckProc(CheckProcContext& ctx)
    {
        if (!DeathKnight::CinderglacierSpends(ctx.damage, ctx.absorbed))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        if (ctx.procSpell && DeathKnight::CinderglacierSpendsAfterCast(ctx.procSpell->ID))
        {
            ctx.aura.ScriptWord(EFFECT_INDEX_0) = 1;
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }
}

bool DeathKnight::CinderglacierSpends(uint32 damage, uint32 absorbed)
{
    return damage != 0 || absorbed != 0;
}

bool DeathKnight::CinderglacierSpendsAfterCast(uint32 spellId)
{
    // Howling Blast alone: the one spell of the proc row's class mask that damages several units in one cast
    return spellId == 49184;
}

void DeathKnight::SpendCinderglacierAfterCast(AfterCastContext& ctx)
{
    SpellAuraHolder* holder = ctx.caster.Auras().GetSpellAuraHolder(CINDERGLACIER_BUFF);
    if (!holder)
    {
        return;
    }
    AuraHandle buff(*holder);
    int32& struck = buff.ScriptWord(EFFECT_INDEX_0);
    if (!struck)
    {
        return;
    }
    struck = 0;
    if (buff.DropCharge())
    {
        ctx.caster.Auras().RemoveAurasDueToSpell(CINDERGLACIER_BUFF);
    }
}

uint32 DeathKnight::RegisterCinderglacier(SpellHandlerRegistry& registry)
{
    return RegisterScript<CheckProcHook>(registry, CINDERGLACIER_BUFF, &CinderglacierCheckProc) ? 1 : 0;
}
