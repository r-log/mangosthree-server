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
 * @file CobraStrikes.cpp
 * @brief The two stacks of Cobra Strikes, one for each Basic Attack.
 */

#include "spells/classes/hunter/beast_mastery/CobraStrikes.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const COBRA_STRIKES_BUFF = 53257;

    /// The buff starts whole. A second proc adds to the holder, which does not come here, so two stay two; a saved
    /// buff keeps the stacks it had.
    SpellHandlerOutcome<void> Granted(AuraApplyContext& ctx)
    {
        if (ctx.real && !ctx.target.IsLoading())
        {
            ctx.aura.SetStacks(ctx.spell.GetStackAmount());
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

void Hunter::SpendCobraStrike(Unit& hunter)
{
    hunter.Auras().RemoveAuraHolderFromStack(COBRA_STRIKES_BUFF);
}

uint32 Hunter::RegisterCobraStrikes(SpellHandlerRegistry& registry)
{
    return RegisterScript<AuraApplyHook>(registry, COBRA_STRIKES_BUFF, &Granted) ? 1 : 0;
}
