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

#include "spells/classes/deathknight/unholy/ResilientInfection.h"
#include "combat/ForcedProcRoll.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    SpellHandlerOutcome<void> BloodPlagueRemoved(AuraRemoveContext& ctx)
    {
        DeathKnight::AnswerDispel(ctx, RUNE_UNHOLY);
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool DeathKnight::DispelAnswers(AuraRemoveMode mode, bool hostile)
{
    return mode == AURA_REMOVE_BY_DISPEL && hostile;
}

void DeathKnight::AnswerDispel(AuraRemoveContext& ctx, RuneType rune)
{
    if (!ctx.caster || !ctx.dispeller || !DispelAnswers(ctx.mode, ctx.dispeller->IsHostileTo(ctx.caster)))
    {
        return;
    }

    std::initializer_list<uint32> const ranks = { RESILIENT_INFECTION_RANK_2, RESILIENT_INFECTION_RANK_1 };
    uint32 const rank = HeldRank(*ctx.caster, ranks);
    if (rank && Combat::ProcChanceLands(ctx.caster->GetObjectGuid(), rank,
                                        float(HeldRankAmount(*ctx.caster, ranks, EFFECT_INDEX_0))))
    {
        // one effect of the client's spell for each rune type; the other keeps its own amount, none
        int32 const one = 1;
        ctx.caster->CastCustomSpell(ctx.caster, RESILIENT_INFECTION_RUNE, rune == RUNE_FROST ? &one : NULL,
                                    rune == RUNE_UNHOLY ? &one : NULL, NULL, true);
    }
}

uint32 DeathKnight::RegisterResilientInfection(SpellHandlerRegistry& registry)
{
    return RegisterScript<AuraRemoveHook>(registry, RESILIENT_INFECTION_DISEASE, &BloodPlagueRemoved) ? 1 : 0;
}
