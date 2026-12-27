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
 * @file CrouchingTiger.cpp
 * @brief Crouching Tiger, Hidden Chimera: hits the hunter takes shorten Disengage and Deterrence.
 */

#include "spells/classes/hunter/beast_mastery/CrouchingTiger.h"
#include "Utilities/Timer.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const DISENGAGE = 781;
    uint32 const DETERRENCE = 19263;

    /// Called once for each effect of the talent. Only the effect the hit works through answers, at most once in the
    /// row's cooldown for the two together: the gate is one word of the holder. It takes the effect's milliseconds off
    /// its spell's cooldown; the wait starts whether or not that spell was cooling down.
    SpellHandlerOutcome<SpellAuraProcResult> CrouchingTiger(OnProcContext& ctx)
    {
        if (ctx.effIndex != Hunter::CrouchingTigerEffect(ctx.procFlag) ||
            !ClassScripts::OpensGate(ctx.aura.ScriptWord(EFFECT_INDEX_0), getMSTime(), ctx.cooldown))
        {
            return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        ctx.ShortenCooldown(ctx.effIndex == EFFECT_INDEX_0 ? DISENGAGE : DETERRENCE, uint32(ctx.triggerAmount));
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_OK);
    }
}

SpellEffectIndex Hunter::CrouchingTigerEffect(uint32 procFlag)
{
    return (procFlag & (PROC_FLAG_TAKEN_MELEE_HIT | PROC_FLAG_TAKEN_MELEE_SPELL_HIT)) ? EFFECT_INDEX_0
                                                                                      : EFFECT_INDEX_1;
}

uint32 Hunter::RegisterCrouchingTiger(SpellHandlerRegistry& registry)
{
    static uint32 const ranks[] = { 82898, 82899 };
    return RegisterRanks<OnProcHook>(registry, ranks, &CrouchingTiger);
}
