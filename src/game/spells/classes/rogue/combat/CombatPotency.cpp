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

#include "spells/classes/rogue/combat/CombatPotency.h"

#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/classes/rogue/combat/MainGauche.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const COMBAT_POTENCY_RANKS[] = { 35541, 35550, 35551 };

    /// The client's flags and chance stand; the check says which events count, and the rank casts its energy spell.
    SpellHandlerOutcome<bool> CombatPotencyCheckProc(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(Rogue::StartsCombatPotency(
            ctx.procSpell ? ctx.procSpell->ID : 0, (ctx.procFlag & PROC_FLAG_SUCCESSFUL_OFFHAND_HIT) != 0));
    }
}

bool Rogue::StartsCombatPotency(uint32 spellId, bool offHand)
{
    return spellId ? spellId == Rogue::MAIN_GAUCHE_STRIKE : offHand;
}

uint32 Rogue::RegisterCombatPotency(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, COMBAT_POTENCY_RANKS, &CombatPotencyCheckProc);
}
