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

#include "spells/classes/priest/shadow/Dispersion.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const DISPERSION[] = { 47585 };

    /// The two spells Dispersion carries: the mana regeneration and the immunity to snares and slows its holder keeps
    /// while it stands.
    uint32 const DISPERSION_REGENERATION = 60069;
    uint32 const DISPERSION_SNARE_IMMUNITY = 63230;

    /// 47585: Dispersion: once its holder is added to the priest and its auras applied (not at the call before the
    /// stacking checks), the priest casts the two spells at himself, triggered, for the caster of the aura (the
    /// holder's boosts' casts), the regeneration first. The holder is not locked in use between the two casts, and the
    /// second is cast though the first deleted the holder (neither can: both are self-buffs).
    SpellHandlerOutcome<void> DispersionApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.CastTriggered(ctx.target, DISPERSION_REGENERATION);
        ctx.CastTriggered(ctx.target, DISPERSION_SNARE_IMMUNITY);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 47585: Dispersion: once its holder is taken off (not when the holder is deleted with its unit), the two spells
    /// the apply cast go with it: the auras of them that the aura's caster put on the priest.
    SpellHandlerOutcome<void> DispersionRemoved(AuraRemoveContext& ctx)
    {
        ctx.RemoveAuraOfCaster(ctx.target, DISPERSION_REGENERATION);
        ctx.RemoveAuraOfCaster(ctx.target, DISPERSION_SNARE_IMMUNITY);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Priest::RegisterDispersion(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<AuraApplyHook>(registry, DISPERSION, &DispersionApplied);
    rows += RegisterRanks<AuraRemoveHook>(registry, DISPERSION, &DispersionRemoved);
    return rows;
}
