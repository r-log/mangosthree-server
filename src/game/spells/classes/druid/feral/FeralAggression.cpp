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

#include "spells/classes/druid/feral/FeralAggression.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    uint32 const FAERIE_FIRE_FERAL = 16857;
    uint32 const FAERIE_FIRE = 91565;
    uint32 const FAERIE_FIRE_FERAL_DAMAGE = 60089;

    /// 91565 stacks up to 3 times.
    uint32 const FAERIE_FIRE_MOST_STACKS = 3;

    /// The cast's trigger effect has put one stack on by now; a druid with the talent raises the holder to what the
    /// cast gives in all. A stack added to a holder runs no AuraApply hook, and 16857 deals no damage, so no AfterHit.
    SpellHandlerOutcome<void> FaerieFireCast(AfterCastContext& ctx)
    {
        // Outside Cat Form every cast deals its damage too, talent or not; the damage rolls its own hit.
        if (ctx.caster.GetShapeshiftForm() != FORM_CAT)
        {
            ctx.CastTriggeredAtOwnTargets(FAERIE_FIRE_FERAL_DAMAGE);
        }
        if (!ctx.enemiesHit || !ctx.target)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const perCast = Druid::HeldRankAmount(ctx.caster, { 16859, 16858 }, EFFECT_INDEX_0);
        if (perCast <= 1)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        SpellAuraHolder* holder = ctx.target->Auras().GetSpellAuraHolder(FAERIE_FIRE, ctx.caster.GetObjectGuid());
        if (holder)
        {
            AuraHandle stacked(*holder);
            uint32 const now = stacked.Stacks();
            stacked.SetStacks(Druid::FaerieFireStacks(now ? now - 1 : 0, perCast));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Druid::RegisterFeralAggression(SpellHandlerRegistry& registry)
{
    return RegisterScript<AfterCastHook>(registry, FAERIE_FIRE_FERAL, &FaerieFireCast);
}

uint32 Druid::FaerieFireStacks(uint32 before, int32 perCast)
{
    return std::min(FAERIE_FIRE_MOST_STACKS, before + uint32(std::max(1, perCast)));
}
