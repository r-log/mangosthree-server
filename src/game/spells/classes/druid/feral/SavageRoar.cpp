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

#include "spells/classes/druid/feral/SavageRoar.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const SAVAGE_ROAR = 52610;
    uint32 const SAVAGE_ROAR_BUFF = 62071;
    uint32 const INVOLUNTARY_TRANSFORMATION = 23398;    ///< Nefarian's druid call: Cat Form by another spell than 768

    typedef SpellHandlerOutcome<void> Outcome;

    Outcome RoarApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && ctx.target.GetShapeshiftForm() == FORM_CAT)
        {
            ctx.CastTriggeredFrom(ctx.target, ctx.target, SAVAGE_ROAR_BUFF);
        }
        return Outcome::Continue();
    }

    /// A forced Cat Form follows the Roar as his own does.
    Outcome TransformationApplied(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            Druid::SavageRoarEntered(ctx, ctx.target.GetShapeshiftForm());
        }
        return Outcome::Continue();
    }

    Outcome RoarRemoved(AuraRemoveContext& ctx)
    {
        ctx.RemoveAura(ctx.target, SAVAGE_ROAR_BUFF);
        return Outcome::Continue();
    }
}

void Druid::SavageRoarEntered(AuraApplyContext& ctx, ShapeshiftForm form)
{
    if (form == FORM_CAT && ctx.target.GetTypeId() == TYPEID_PLAYER && ctx.target.Auras().HasAura(SAVAGE_ROAR))
    {
        ctx.CastTriggeredFrom(ctx.target, ctx.target, SAVAGE_ROAR_BUFF);
    }
}

uint32 Druid::RegisterSavageRoar(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraApplyHook>(registry, SAVAGE_ROAR, &RoarApplied) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, SAVAGE_ROAR, &RoarRemoved) ? 1 : 0;
    rows += RegisterScript<AuraApplyHook>(registry, INVOLUNTARY_TRANSFORMATION, &TransformationApplied) ? 1 : 0;
    return rows;
}
