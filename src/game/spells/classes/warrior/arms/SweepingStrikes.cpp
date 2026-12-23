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

#include "spells/classes/warrior/arms/SweepingStrikes.h"
#include "spells/classes/warrior/arms/ArmsShared.h"
#include "spells/classes/warrior/arms/Bladestorm.h"
#include "spells/classes/warrior/arms/StrikesOfOpportunity.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitCombat.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 12328: the aura's spell.
    uint32 const SWEEPING_STRIKES = 12328;

    /// The script words of the aura's holder: the last proc spell and the server update it came in (FirstProcOfCast).
    SpellEffectIndex const LAST_SPELL_WORD = EFFECT_INDEX_0;
    SpellEffectIndex const LAST_UPDATE_WORD = EFFECT_INDEX_1;

    /// 12328, its first effect: a hit of his melee attacks that dealt damage, the first of its cast, casts the copy at
    /// another unfriendly unit close to him with the damage it dealt. The copies' own events, a miss, a dodge and a hit that
    /// dealt nothing copy nothing, and a cast with no other unit close by copies nothing. A tick of Bladestorm's whirlwind
    /// (50622, with the off-hand's 95738 as part of the same tick) copies once, as a weapon strike of the earlier copy
    /// (26654, 100 percent of the weapon, no damage handed to it): the hotfix of 2009-12-17 gave Bladestorm one.
    ProcOutcome SweepingStrikesProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        if ((ctx.procSpell && Warrior::IsSweepingStrikesCopy(ctx.procSpell->ID)) ||
            !(ctx.procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)) || !ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        bool const tick = ctx.procSpell && Warrior::IsBladestormTick(ctx.procSpell->ID);
        // a tick's two casts are one cast: both are counted under the whirlwind's id; an Opportunity Strike comes inside
        // another cast's hit and keeps no key, so that cast's later targets stay later targets
        bool const first = (ctx.procSpell && Warrior::SweepingStrikesOwnStrike(ctx.procSpell->ID)) || (tick
            ? Warrior::FirstOfCast(ctx.aura.ScriptWord(LAST_SPELL_WORD), ctx.aura.ScriptWord(LAST_UPDATE_WORD),
                                   Warrior::BLADESTORM_WHIRLWIND, int32(GameTime::GetGameTimeMS()))
            : Warrior::FirstProcOfCast(ctx.aura, ctx.procSpell, LAST_SPELL_WORD, LAST_UPDATE_WORD));
        if (!first || !ctx.damage)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        Unit* const other = ctx.caster.Combat().SelectRandomUnfriendlyTarget(ctx.victim);
        if (!other)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (tick)
        {
            return ProcOutcome::Return(ctx.CastTriggered(*other, Warrior::SWEEPING_STRIKES_OLD_COPY)
                                           ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { int32(ctx.damage), 0, 0 };
        return ProcOutcome::Return(ctx.CastTriggered(*other, Warrior::SWEEPING_STRIKES_COPY, basePoints)
                                       ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Warrior::RegisterSweepingStrikes(SpellHandlerRegistry& registry)
{
    return RegisterScript<OnProcHook>(registry, SWEEPING_STRIKES, &SweepingStrikesProc);
}

bool Warrior::IsSweepingStrikesCopy(uint32 procSpellId)
{
    return procSpellId == SWEEPING_STRIKES_COPY || procSpellId == SWEEPING_STRIKES_OLD_COPY;
}

bool Warrior::SweepingStrikesOwnStrike(uint32 procSpellId)
{
    return procSpellId == OPPORTUNITY_STRIKE;
}
