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

/**
 * @file AspectOfTheFox.cpp
 * @brief The focus of Aspect of the Fox, and what One with Nature adds to it. The aura's own proc flags (melee swing
 * or melee ability taken, chance 100) need no database row.
 */

#include "spells/classes/hunter/beast_mastery/AspectOfTheFox.h"
#include "entities/unit/Unit.h"
#include "spells/classes/hunter/Hunter.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const ASPECT_OF_THE_FOX = 82661;

    /// The first effect's amount is the focus, to which One with Nature (its second effect) adds. It is given straight
    /// to the power, with no energize line, and the second effect keeps its own handler.
    ProcOutcome Struck(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        ctx.caster.ModifyPower(POWER_FOCUS, ctx.triggerAmount +
                               Hunter::HeldRankAmount(ctx.caster, { 82684, 82683, 82682 }, EFFECT_INDEX_1));
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Hunter::RegisterAspectOfTheFox(SpellHandlerRegistry& registry)
{
    return RegisterScript<OnProcHook>(registry, ASPECT_OF_THE_FOX, &Struck) ? 1 : 0;
}
