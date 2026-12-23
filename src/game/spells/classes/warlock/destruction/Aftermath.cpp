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

#include "spells/classes/warlock/destruction/Aftermath.h"
#include "entities/unit/Unit.h"
#include "Utilities/Util.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Aftermath's two ranks: the first effect is the proc that triggers the daze, the second holds the stun's percent.
    uint32 const AFTERMATH[] = { 85113, 85114 };

    /// Conflagrate: a hit of it gives the daze.
    uint32 const CONFLAGRATE = 17962;

    /// Rain of Fire's tick, the spell the channel's aura casts at each target in its area: a hit of it gives the stun.
    uint32 const RAIN_OF_FIRE_TICK = 42223;

    /// The daze (18118: a 70 percent snare of 5 s) and the stun (85387: 2 s).
    uint32 const DAZE = 18118;
    uint32 const STUN = 85387;

    /// The effect of the talent that holds the stun's percent.
    SpellEffectIndex const STUN_CHANCE_EFFECT = EFFECT_INDEX_1;

    /// The percent a chance is of.
    int32 const PERCENT = 100;

    /// The draws a roll is made from: 0 to 99.
    int32 const ROLL_RANGE = 100;

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 85113, 85114: Aftermath: the on-proc row. CANT_TRIGGER for an effect but the first (the second has no aura, which
    /// the engine never reaches a row for), for an event with no spell or no unit it hit, and for a spell that is no
    /// Aftermath event (Warlock::AftermathEvent). For Conflagrate's hit the roll is at the talent's own proc chance (the
    /// aura options' 50 or 100) and, won, casts the daze at the unit; for the tick of Rain of Fire the roll is at the
    /// second effect's value (6 or 12) and, won, casts the stun at the unit the tick hit. FAILED for a lost roll and for
    /// a cast that was not made (the unit died); OK once the cast is made. Return: the engine's own trigger of 18118 is
    /// not cast.
    ProcOutcome AftermathProcs(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.procSpell || !ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        Warlock::AftermathKind const kind = Warlock::AftermathEvent(ctx.procSpell->ID);
        if (kind == Warlock::AFTERMATH_NONE)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        int32 const chance = kind == Warlock::AFTERMATH_DAZE
            ? int32(ctx.spell.GetProcChance())
            : Warlock::AftermathStunChance(ctx.spell.CalculateSimpleValue(STUN_CHANCE_EFFECT));
        if (!Warlock::AftermathRolls(chance, irand(0, ROLL_RANGE - 1)))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        uint32 const spellId = kind == Warlock::AFTERMATH_DAZE ? DAZE : STUN;
        return ProcOutcome::Return(ctx.CastTriggered(*ctx.victim, spellId) ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Warlock::RegisterAftermath(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, AFTERMATH, &AftermathProcs);
}

Warlock::AftermathKind Warlock::AftermathEvent(uint32 procSpellId)
{
    switch (procSpellId)
    {
        case CONFLAGRATE:
            return AFTERMATH_DAZE;
        case RAIN_OF_FIRE_TICK:
            return AFTERMATH_STUN;
        default:
            return AFTERMATH_NONE;
    }
}

int32 Warlock::AftermathStunChance(int32 effect1Value)
{
    return effect1Value < 0 ? 0 : effect1Value > PERCENT ? PERCENT : effect1Value;
}

bool Warlock::AftermathRolls(int32 chance, int32 roll)
{
    return chance >= PERCENT || (chance > 0 && roll < chance);
}
