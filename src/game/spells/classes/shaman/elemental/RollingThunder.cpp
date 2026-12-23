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

#include "spells/classes/shaman/elemental/RollingThunder.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Rolling Thunder, ranks 1 and 2: a 30 and a 60 percent proc.
    uint32 const ROLLING_THUNDER[] = { 88756, 88764 };

    /// Lightning Shield: the aura whose charges the talent raises.
    uint32 const LIGHTNING_SHIELD = 324;

    /// Lightning Bolt and Chain Lightning, and the copies the Elemental mastery casts of them.
    uint32 const LIGHTNING_BOLT = 403;
    uint32 const CHAIN_LIGHTNING = 421;
    uint32 const LIGHTNING_BOLT_OVERLOAD = 45284;
    uint32 const CHAIN_LIGHTNING_OVERLOAD = 45297;

    /// 88756, 88764: the events the talent takes. The aura's own mask names Lightning Bolt and Chain Lightning, so an
    /// answer of Return(true) is what lets a copy through; every other event answers Return(false).
    SpellHandlerOutcome<bool> RollingThunderCheck(CheckProcContext& ctx)
    {
        uint32 const procSpell = ctx.procSpell ? ctx.procSpell->ID : 0;
        bool const hit = !(ctx.procEx & PROC_EX_CAST_END);
        bool const shield = ctx.owner.Auras().GetSpellAuraHolder(LIGHTNING_SHIELD) != NULL;
        return SpellHandlerOutcome<bool>::Return(Shaman::RollingThunderProcs(procSpell, hit, shield));
    }

    /// 88756, 88764 effect 0: Lightning Shield gains a charge, to the effect's amount; the engine's handler then casts
    /// the mana restore.
    ProcOutcome RollingThunderProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || ctx.triggerAmount <= 0)
        {
            return ProcOutcome::Continue();
        }
        SpellAuraHolder* shield = ctx.caster.Auras().GetSpellAuraHolder(LIGHTNING_SHIELD);
        if (!shield)
        {
            return ProcOutcome::Continue();
        }
        AuraHandle handle(*shield);
        uint32 const charges = handle.Charges();
        uint32 const raised = Shaman::RollingThunderCharges(charges, uint32(ctx.triggerAmount));
        if (raised != charges)
        {
            handle.SetCharges(raised);
        }
        return ProcOutcome::Continue();
    }
}

uint32 Shaman::RegisterRollingThunder(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, ROLLING_THUNDER, &RollingThunderCheck) +
           RegisterRanks<OnProcHook>(registry, ROLLING_THUNDER, &RollingThunderProc);
}

uint32 Shaman::RollingThunderCharges(uint32 charges, uint32 cap)
{
    return charges < cap ? charges + 1 : charges;
}

bool Shaman::RollingThunderProcs(uint32 procSpell, bool hit, bool shield)
{
    if (!hit || !shield)
    {
        return false;
    }
    return procSpell == LIGHTNING_BOLT || procSpell == CHAIN_LIGHTNING || procSpell == LIGHTNING_BOLT_OVERLOAD ||
           procSpell == CHAIN_LIGHTNING_OVERLOAD;
}
