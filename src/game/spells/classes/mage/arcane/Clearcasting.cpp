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
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellModMgr.h"
#include "spells/SpellScriptQueries.h"
#include "spells/PeriodicTiming.h"
#include "combat/SpellBonus.h"
#include "combat/ThreatManager.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "data/dbc/DBCStores.h"
#include "Time/GameTime.h"
#include "Log/Log.h"
#include "Utilities/Util.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>
#include <iterator>
#include <vector>

namespace
{
    uint32 const SCORCH = 2948;
    uint32 const FREE_SCORCH = 11367;

    /// 12536: Clearcasting: the proc that takes its charge goes on to the other checks only for a spell its cost
    /// modifier makes cheaper (IsCostReducedByModifier: a mage spell of its class mask with a mana cost above 0).
    /// Every other event is refused, so Pyroblast! (92315), the free Flamestrike (88148), Blizzard's damage (42208), a
    /// spell with no class options (an item's use among them) and an event with no spell leave Clearcasting on. So does
    /// a Scorch under Improved Scorch rank 2 (11367: its mana cost 100 percent lower), which is free without it.
    SpellHandlerOutcome<bool> ClearcastingCheckProc(CheckProcContext& ctx)
    {
        if (!ctx.procSpell || !IsCostReducedByModifier(&ctx.spell, EFFECT_INDEX_0, ctx.procSpell))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        if (ctx.procSpell->ID == SCORCH && ctx.owner.Auras().HasAura(FREE_SCORCH))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }

    uint32 const CLEARCASTING[] = { 12536 };
}

namespace Mage
{
    uint32 RegisterClearcasting(SpellHandlerRegistry& registry)
    {
        return RegisterRanks<CheckProcHook>(registry, CLEARCASTING, &ClearcastingCheckProc);
    }
}
