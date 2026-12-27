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

#include "spells/classes/rogue/subtlety/RelentlessStrikes.h"
#include "combat/ForcedProcRoll.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/SpellScriptQueries.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>

/**
 * @file RelentlessStrikes.cpp
 * @brief The talent's proc row reaches every finisher at its hit, and the chance for each combo point is rolled here.
 *
 * The client's own target trigger on the same effect leaves Envenom out, rolls 0% for a finisher on the rogue himself
 * and passes over a target the finisher killed. It still rolls and casts 14181, which does nothing: 14181 takes no
 * handler, or one finisher would pay twice.
 */

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const RELENTLESS_STRIKES_RANKS[] = { 14179, 58422, 58423 };
    uint32 const RELENTLESS_STRIKES_ENERGY = 98440;

    /// The event's victim is not read: a finisher may have killed it, or be on the rogue himself.
    ProcOutcome RelentlessStrikesProc(OnProcContext& ctx)
    {
        SpellEffectEntry const* effect = ctx.spell.GetSpellEffect(ctx.effIndex);
        float const perPoint = effect ? effect->EffectPointsPerResource : 0.0f;
        float const chance = Rogue::FinisherChance(Spells::ComboPointsOf(ctx.caster), perPoint);
        if (!Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), ctx.spell.ID, chance) ||
            !ctx.CastTriggered(ctx.caster, RELENTLESS_STRIKES_ENERGY))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

float Rogue::FinisherChance(uint32 points, float perPoint)
{
    return std::min(float(points) * perPoint, 100.0f);
}

uint32 Rogue::RegisterRelentlessStrikes(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, RELENTLESS_STRIKES_RANKS, &RelentlessStrikesProc);
}
