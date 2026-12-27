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

#include "spells/classes/rogue/subtlety/Stealth.h"
#include "spells/classes/rogue/Rogue.h"
#include "spells/classes/rogue/subtlety/StealthWindows.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CastStartHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// A player's Stealth cast: whoever still fights him loses him, before the stealth goes on.
    SpellHandlerOutcome<void> StealthCast(CastStartContext& ctx)
    {
        if (ctx.caster.GetTypeId() == TYPEID_PLAYER)
        {
            ctx.CastTriggered(ctx.caster, Rogue::SANCTUARY);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    SpellHandlerOutcome<void> StealthApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && !ctx.target.IsLoading())
        {
            Rogue::StealthBegins(ctx.target, Rogue::STEALTH);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Stealth or the better stealth of Vanish is gone.
    SpellHandlerOutcome<void> StealthRemoved(AuraRemoveContext& ctx)
    {
        Rogue::StealthEnds(ctx.target, ctx.spell.ID);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Rogue::RegisterStealth(SpellHandlerRegistry& registry)
{
    return (RegisterScript<CastStartHook>(registry, STEALTH, &StealthCast) ? 1 : 0) +
           (RegisterScript<AuraApplyHook>(registry, STEALTH, &StealthApplied) ? 1 : 0) +
           (RegisterScript<AuraRemoveHook>(registry, STEALTH, &StealthRemoved) ? 1 : 0) +
           (RegisterScript<AuraRemoveHook>(registry, VANISH_HIDDEN, &StealthRemoved) ? 1 : 0);
}
