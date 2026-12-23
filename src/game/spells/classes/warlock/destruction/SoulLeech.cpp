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

#include "spells/classes/warlock/destruction/SoulLeech.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Soul Leech's two ranks: the first effect is a proc-trigger aura with a value (2 and 4).
    uint32 const SOUL_LEECH[] = { 30293, 30295 };

    /// The heal: a percent of the maximum health (the first effect) and of the maximum mana (the second).
    uint32 const SOUL_LEECH_HEAL = 30294;

    /// Replenishment, which the warlock casts at himself: the engine's targeting gives it the raid's members.
    uint32 const REPLENISHMENT = 57669;

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 30293, 30295: Soul Leech: the on-proc row. CANT_TRIGGER for an effect but the first. For each hit of the three
    /// spells the world's proc row names, the warlock casts the heal at himself (Warlock::SoulLeechPoints: the aura's
    /// value as the percent of his maximum health and of his maximum mana) and Replenishment, triggered by the aura.
    /// FAILED when the aura holds no value; OK once a cast is made. Return: the engine's own cast of the heal, whose
    /// value reaches the first effect alone, is not made.
    ProcOutcome SoulLeechProcs(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        if (ctx.triggerAmount <= 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        Warlock::SoulLeechBasePoints const heal = Warlock::SoulLeechPoints(ctx.triggerAmount);
        bool const healed = ctx.CastTriggered(ctx.caster, SOUL_LEECH_HEAL, heal.points);
        bool const replenished = ctx.CastTriggered(ctx.caster, REPLENISHMENT);
        return ProcOutcome::Return(healed || replenished ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Warlock::RegisterSoulLeech(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, SOUL_LEECH, &SoulLeechProcs);
}

Warlock::SoulLeechBasePoints Warlock::SoulLeechPoints(int32 triggerAmount)
{
    SoulLeechBasePoints heal = { { triggerAmount, triggerAmount, 0 } };
    return heal;
}
