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

#include "spells/classes/paladin/retribution/Repentance.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Repentance: the stun with one proc charge, whose proc spends the charge at the first damage taken.
    uint32 const REPENTANCE = 20066;

    /// Censure, Seal of Truth's damage over time: the one spell by id that the text of Repentance names.
    uint32 const CENSURE = 31803;

    /// 20066: an event that is no damage (a heal: the stun's proc flags hold the positive spell hits, and the event of
    /// a heal carries no PROC_FLAG_TAKEN_ANY_DAMAGE), an event of Censure and an event of a disease are refused, so
    /// they spend no charge and the stun stays; the damage of any other spell, and a melee one, goes on to the
    /// engine's proc handling, which spends the charge and ends it. The row only narrows what the engine accepts, so
    /// it never answers true.
    SpellHandlerOutcome<bool> RepentanceCheckProc(CheckProcContext& ctx)
    {
        if (!(ctx.procFlag & PROC_FLAG_TAKEN_ANY_DAMAGE))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        if (ctx.procSpell && Paladin::RepentanceKeptBy(ctx.procSpell->ID, ctx.procSpell->GetDispel()))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }
}

uint32 Paladin::RegisterRepentance(SpellHandlerRegistry& registry)
{
    return RegisterScript<CheckProcHook>(registry, REPENTANCE, &RepentanceCheckProc) ? 1 : 0;
}

bool Paladin::RepentanceKeptBy(uint32 spellId, uint32 dispelType)
{
    return spellId == CENSURE || dispelType == DISPEL_DISEASE;
}
