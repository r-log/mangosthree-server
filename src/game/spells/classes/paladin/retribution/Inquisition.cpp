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

#include "spells/classes/paladin/retribution/Inquisition.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Inquisition: the Holy damage buff its caster puts on himself for 4 s of each Holy Power the cast spent.
    uint32 const INQUISITION = 84963;

    /// 84963 as it goes off, after the cost is taken and before its effect: the cast uses up the caster's Divine
    /// Purpose, which made it free and counted as 3 Holy Power (so 12 s of the aura before Inquiry of Faith's part).
    SpellHandlerOutcome<void> InquisitionLaunch(LaunchContext& ctx)
    {
        Paladin::SpendDivinePurpose(ctx);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 84963 at the cast's end: the roll of Divine Purpose. Inquisition aims at the caster, so no enemy is needed for
    /// the roll. A Divine Purpose it rolls comes after the launch's spend and stands for the next spender.
    SpellHandlerOutcome<void> InquisitionAfterCast(AfterCastContext& ctx)
    {
        Paladin::RollDivinePurpose(ctx, false);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterInquisition(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<LaunchHook>(registry, INQUISITION, &InquisitionLaunch) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, INQUISITION, &InquisitionAfterCast) ? 1 : 0;
    return rows;
}
