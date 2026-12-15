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

#include "spells/classes/warrior/protection/GagOrder.h"
#include "entities/Unit.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 12311, 12958: the ranks of Gag Order.
    uint32 const GAG_ORDER_RANKS[] = { Warrior::GAG_ORDER_RANK_1, Warrior::GAG_ORDER_RANK_2 };

    /// The effect of each rank that names the silence (the dummy aura); the second effect is the cooldown cut.
    SpellEffectIndex const SILENCE_EFFECT = EFFECT_INDEX_0;

    /// 12311, 12958, their dummy effect, at a spell of his that the proc row admits (Pummel, Heroic Throw): he casts
    /// the silence at the unit the spell struck, triggered, and the proc is done. The chance is the aura's own, rolled
    /// by the engine before the row runs. An event of no spell (a swing) or with no victim casts nothing and fails; the
    /// other effect of the rank is not the row's.
    ProcOutcome GagOrderProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != SILENCE_EFFECT)
        {
            return ProcOutcome::Continue();
        }
        if (!ctx.procSpell || !ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(ctx.CastTriggered(*ctx.victim, Warrior::GAG_ORDER_SILENCE)
                                       ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Warrior::RegisterGagOrder(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, GAG_ORDER_RANKS, &GagOrderProc);
}
