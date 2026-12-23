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

#include "spells/classes/warlock/demonology/FelArmor.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

#include <cstdint>

namespace
{
    /// Fel Armor: its second effect is a dummy aura whose value, 3, is the percent of the damage he is healed for.
    uint32 const FEL_ARMOR[] = { 28176 };

    /// The heal the aura casts at the warlock: one heal effect, whose points the script sets.
    uint32 const FEL_ARMOR_HEAL = 96379;

    /// The percent is of a hundred.
    int32 const PERCENT = 100;

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 28176: Fel Armor: the check-proc row. True for the damage a hit or a tick of his single-target spell dealt
    /// (Warlock::FelArmorTakes), false for every other event, which no longer reaches the aura's effects.
    SpellHandlerOutcome<bool> FelArmorCheckProc(CheckProcContext& ctx)
    {
        bool const spellKnown = ctx.procSpell != NULL;
        // Hellfire's burn of himself is its own effect, not an area target, but it is an area spell's damage
        bool const areaSpell = spellKnown && (IsAreaOfEffectSpell(ctx.procSpell) || ctx.victim == &ctx.owner);
        return SpellHandlerOutcome<bool>::Return(
            Warlock::FelArmorTakes(spellKnown, areaSpell, ctx.procFlag, ctx.procEx, ctx.damage));
    }

    /// 28176: Fel Armor: for the damage a hit or a tick of his single-target spell dealt, he casts the heal (96379) at
    /// himself, triggered by the aura, with the aura's dummy value (effect 1) percent of that damage as its points
    /// (Warlock::FelArmorHeal). CANT_TRIGGER for an effect but the second, which the aura's other effects reach the row
    /// for, and for an event the check-proc row refuses; FAILED, with nothing cast, when the heal comes to 0; OK once
    /// the heal is cast. There is no hidden cooldown.
    ProcOutcome FelArmorProc(OnProcContext& ctx)
    {
        bool const spellKnown = ctx.procSpell != NULL;
        bool const areaSpell = spellKnown && (IsAreaOfEffectSpell(ctx.procSpell) || ctx.victim == &ctx.caster);
        if (ctx.effIndex != EFFECT_INDEX_1 ||
            !Warlock::FelArmorTakes(spellKnown, areaSpell, ctx.procFlag, ctx.procEx, ctx.damage))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        int32 const heal = Warlock::FelArmorHeal(ctx.triggerAmount, ctx.damage);
        if (heal <= 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { heal, 0, 0 };
        return ProcOutcome::Return(ctx.CastTriggered(ctx.caster, FEL_ARMOR_HEAL, basePoints)
                                   ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Warlock::RegisterFelArmor(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, FEL_ARMOR, &FelArmorCheckProc) +
           RegisterRanks<OnProcHook>(registry, FEL_ARMOR, &FelArmorProc);
}

bool Warlock::FelArmorTakes(bool spellKnown, bool areaSpell, uint32 procFlag, uint32 procEx, uint32 damage)
{
    bool const dealt = (procFlag & (PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT | PROC_FLAG_ON_DO_PERIODIC)) != 0;
    bool const landed = (procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)) != 0;
    bool const periodicHeal = (procEx & PROC_EX_PERIODIC_POSITIVE) != 0;
    return spellKnown && !areaSpell && dealt && landed && !periodicHeal && damage > 0;
}

int32 Warlock::FelArmorHeal(int32 percent, uint32 damage)
{
    if (percent <= 0)
    {
        return 0;
    }
    uint64 const heal = uint64(percent) * damage / uint64(PERCENT);
    return heal < uint64(INT32_MAX) ? int32(heal) : INT32_MAX;
}
