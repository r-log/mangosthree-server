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
 * @file TierNine.cpp
 * @brief The tier 9 four piece bonus (67151): a ranged hit may give the pet attack power (68130).
 */

#include "spells/classes/hunter/marksmanship/TierNine.h"
#include "spells/classes/hunter/Hunter.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const TIER_NINE_FOUR_PIECE = 67151;
    uint32 const GREATNESS = 68130;

    /// The hunter casts it; its target is his pet. The chance and the events are the aura's and its proc row's.
    SpellHandlerOutcome<SpellAuraProcResult> GreatnessProc(OnProcContext& ctx)
    {
        ctx.CastTriggered(ctx.caster, GREATNESS);
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Hunter::RegisterTierNine(SpellHandlerRegistry& registry)
{
    return RegisterScript<OnProcHook>(registry, TIER_NINE_FOUR_PIECE, &GreatnessProc) ? 1 : 0;
}
