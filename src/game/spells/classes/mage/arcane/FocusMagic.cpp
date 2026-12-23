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

#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/arcane/FocusMagic.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellScriptQueries.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "Log/Log.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>
#include <iterator>

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Focus Magic's buff: +3% spell crit for 10 seconds, whose one effect is at its caster.
    uint32 const FOCUS_MAGIC_BUFF = 54648;

    /// 54646: Focus Magic: its proc-trigger effect (1, Focus Magic's buff 54648) casts nothing. Cast by the unit Focus
    /// Magic is on, the buff, whose one effect is at its caster, would land on that unit; the mage's own cast of it at
    /// himself comes from the crit-chance effect (0): the mage who cast Focus Magic casts the buff at himself,
    /// triggered by the aura (Mage::FocusMagicBuffCaster), and the proc ends; it fails without him, and for an event
    /// with no spell.
    ProcOutcome FocusMagicProc(OnProcContext& ctx)
    {
        if (Mage::ProcEffectIs(ctx, SPELL_AURA_PROC_TRIGGER_SPELL))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        if (!Mage::ProcEffectIs(ctx, SPELL_AURA_MOD_SPELL_CRIT_CHANCE))
        {
            return ProcOutcome::Continue();
        }
        if (!ctx.procSpell)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        Unit* mage = Mage::FocusMagicBuffCaster(ctx.caster, ctx.aura.Caster());
        if (!mage)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        ctx.CastTriggeredFrom(*mage, *mage, FOCUS_MAGIC_BUFF);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }

    uint32 const FOCUS_MAGIC[] = { 54646 };
}

Unit* Mage::FocusMagicBuffCaster(Unit const& holder, Unit* focusCaster)
{
    if (!focusCaster || focusCaster == &holder || !focusCaster->IsAlive() || focusCaster->FindMap() != holder.FindMap())
    {
        return NULL;
    }
    return focusCaster;
}

namespace Mage
{
    uint32 RegisterFocusMagic(SpellHandlerRegistry& registry)
    {
        return RegisterRanks<OnProcHook>(registry, FOCUS_MAGIC, &FocusMagicProc);
    }
}
