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
 * @file WildQuiver.cpp
 * @brief Wild Quiver (76659): a chance for each ranged hit of the hunter to fire one more shot (76663).
 */

#include "spells/classes/hunter/marksmanship/WildQuiver.h"
#include "spells/classes/hunter/Hunter.h"
#include "spells/classes/shared/Mastery.h"
#include "combat/ForcedProcRoll.h"
#include "entities/unit/Unit.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const WILD_QUIVER = 76659;
    uint32 const WILD_QUIVER_SHOT = 76663;

    /// Every ranged hit on another unit, never the extra shot's own. A cast's end is not a hit.
    SpellHandlerOutcome<bool> WildQuiverAsk(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(
            (!ctx.procSpell || ctx.procSpell->ID != WILD_QUIVER_SHOT) && ctx.victim && ctx.victim != &ctx.owner &&
            !(ctx.procEx & PROC_EX_CAST_END));
    }

    /// The chance is the mastery's percent at effect 0; the aura's other effect does nothing.
    SpellHandlerOutcome<SpellAuraProcResult> WildQuiverProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.victim || !ctx.victim->IsAlive())
        {
            return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_FAILED);
        }
        float const chance = Hunter::WildQuiverChance(
                                 ctx.triggerAmount, Shared::MasteryPercent(ctx.caster, WILD_QUIVER, EFFECT_INDEX_0));
        if (!Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), WILD_QUIVER, chance))
        {
            return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_FAILED);
        }
        ctx.CastTriggered(*ctx.victim, WILD_QUIVER_SHOT);
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_OK);
    }
}

float Hunter::WildQuiverChance(int32 amount, float exact)
{
    return int32(exact) == amount ? exact : float(amount);
}

uint32 Hunter::RegisterWildQuiver(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckProcHook>(registry, WILD_QUIVER, &WildQuiverAsk) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, WILD_QUIVER, &WildQuiverProc) ? 1 : 0;
    return rows;
}
