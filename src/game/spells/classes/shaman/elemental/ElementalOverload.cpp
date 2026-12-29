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

#include "spells/classes/shaman/elemental/ElementalOverload.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "Utilities/Util.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Elemental Overload, the Elemental mastery.
    uint32 const ELEMENTAL_OVERLOAD = 77222;

    /// Lightning Bolt, Chain Lightning and Lava Burst, and the copies the mastery casts of them.
    uint32 const LIGHTNING_BOLT = 403;
    uint32 const CHAIN_LIGHTNING = 421;
    uint32 const LAVA_BURST = 51505;
    uint32 const LIGHTNING_BOLT_OVERLOAD = 45284;
    uint32 const CHAIN_LIGHTNING_OVERLOAD = 45297;
    uint32 const LAVA_BURST_OVERLOAD = 77451;

    /// Chain Lightning rolls on each target it hits at a third of the mastery's chance: the 4.3 theorycraft's reading of
    /// the text, not a client number.
    int32 const CHAIN_LIGHTNING_OVERLOAD_SHARE = 3;

    /// 77222: the hit of Lightning Bolt, Chain Lightning or Lava Burst is admitted, every other event refused. The mask
    /// of the mastery's first effect refuses the originals, so the row answers Return(true) for what it admits.
    SpellHandlerOutcome<bool> ElementalOverloadCheck(CheckProcContext& ctx)
    {
        bool const hit = !(ctx.procEx & PROC_EX_CAST_END);
        uint32 const procSpell = ctx.procSpell ? ctx.procSpell->ID : 0;
        return SpellHandlerOutcome<bool>::Return(hit && Shaman::OverloadCopyOf(procSpell) != 0);
    }

    /// 77222 effect 0: the roll of the chance on the struck unit; a success casts the copy at it. Effect 1 never procs.
    ProcOutcome ElementalOverloadProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        uint32 const procSpell = ctx.procSpell ? ctx.procSpell->ID : 0;
        uint32 const copy = Shaman::OverloadCopyOf(procSpell);
        if (!copy || !ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        // the mastery's amount with its fraction, while the event's whole amount still stands for it
        float const exact = ctx.aura.ExactAmount(EFFECT_INDEX_0);
        float const amount = int32(exact) == ctx.triggerAmount ? exact : float(ctx.triggerAmount);
        if (!roll_chance_f(Shaman::OverloadChance(amount, procSpell)))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (!ctx.CastTriggered(*ctx.victim, copy))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Shaman::RegisterElementalOverload(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<CheckProcHook>(registry, ELEMENTAL_OVERLOAD, &ElementalOverloadCheck) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, ELEMENTAL_OVERLOAD, &ElementalOverloadProc) ? 1 : 0;
    return rows;
}

uint32 Shaman::OverloadCopyOf(uint32 spellId)
{
    switch (spellId)
    {
        case LIGHTNING_BOLT:
            return LIGHTNING_BOLT_OVERLOAD;
        case CHAIN_LIGHTNING:
            return CHAIN_LIGHTNING_OVERLOAD;
        case LAVA_BURST:
            return LAVA_BURST_OVERLOAD;
        default:
            return 0;
    }
}

float Shaman::OverloadChance(float amount, uint32 spellId)
{
    if (!OverloadCopyOf(spellId))
    {
        return 0;
    }
    return spellId == CHAIN_LIGHTNING ? amount / float(CHAIN_LIGHTNING_OVERLOAD_SHARE) : amount;
}
