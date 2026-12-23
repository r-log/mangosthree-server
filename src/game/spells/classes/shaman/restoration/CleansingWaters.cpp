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

#include "spells/classes/shaman/restoration/CleansingWaters.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Cleanse Spirit (51886): the cast the row follows.
    uint32 const CLEANSE_SPIRIT = 51886;
    /// The talent's ranks, the best first.
    uint32 const RANK_2 = 86962;
    uint32 const RANK_1 = 86959;
    uint32 const RANKS_BEST_FIRST[] = { RANK_2, RANK_1 };

    /// 51886: the cast has finished. When it removed anything and its target lives, a shaman who holds a rank heals the
    /// target with the rank's heal. The heal's own cooldown (6 seconds) refuses a second heal inside that time.
    SpellHandlerOutcome<void> CleanseSpiritCast(AfterCastContext& ctx)
    {
        if (ctx.Dispelled() == 0 || !ctx.target || !ctx.target->IsAlive())
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        for (uint32 rankId : RANKS_BEST_FIRST)
        {
            if (!ctx.caster.Auras().GetSpellAuraHolder(rankId))
            {
                continue;
            }
            ctx.CastTriggered(*ctx.target, Shaman::CleansingWatersHeal(rankId));
            break;
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterCleansingWaters(SpellHandlerRegistry& registry)
{
    return RegisterScript<AfterCastHook>(registry, CLEANSE_SPIRIT, &CleanseSpiritCast) ? 1 : 0;
}

uint32 Shaman::CleansingWatersHeal(uint32 rankSpell)
{
    switch (rankSpell)
    {
        case RANK_2:
            return 86958;
        case RANK_1:
            return 86961;
        default:
            return 0;
    }
}
