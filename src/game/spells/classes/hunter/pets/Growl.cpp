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

#include "spells/classes/hunter/pets/Growl.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

namespace
{
    constexpr uint32 GROWL = 2649;
    constexpr uint32 GUARD_DOG_RANK_1 = 53178;
    constexpr uint32 GUARD_DOG_RANK_2 = 53179;
    constexpr uint32 SILVERBACK_RANK_1 = 62764;
    constexpr uint32 SILVERBACK_RANK_2 = 62765;
    constexpr uint32 SILVERBACK_HEAL_RANK_1 = 62800;
    constexpr uint32 SILVERBACK_HEAL_RANK_2 = 62801;

    /// 2649's threat effect: Guard Dog's share on its value, and Silverback's heal. The effect runs only when Growl
    /// hits, and a threat effect has neither a heal nor a damage an after-hit row would see.
    SpellHandlerOutcome<void> GrowlTalents(EffectValueContext& ctx)
    {
        ctx.value = Hunter::GrowlThreat(ctx.value, Hunter::HeldRankAmount(ctx.caster,
            { GUARD_DOG_RANK_2, GUARD_DOG_RANK_1 }, EFFECT_INDEX_0));
        if (uint32 rank = Hunter::HeldRank(ctx.caster, { SILVERBACK_RANK_2, SILVERBACK_RANK_1 }))
        {
            ctx.caster.CastSpell(&ctx.caster,
                                 rank == SILVERBACK_RANK_2 ? SILVERBACK_HEAL_RANK_2 : SILVERBACK_HEAL_RANK_1, true);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Hunter::GrowlThreat(int32 value, int32 percent)
{
    return value * (100 + percent) / 100;
}

uint32 Hunter::RegisterGrowl(SpellHandlerRegistry& registry)
{
    return RegisterScript<EffectValueHook>(registry, GROWL, &GrowlTalents) ? 1 : 0;
}
