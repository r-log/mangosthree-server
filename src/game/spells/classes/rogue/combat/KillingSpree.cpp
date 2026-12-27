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

#include "spells/classes/rogue/combat/KillingSpree.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"
#include "Utilities/Util.h"

#include <iterator>
#include <list>

namespace
{
    /// The visible enemies within Killing Spree's range of the rogue.
    std::list<Unit*> EnemiesInReach(Unit const& rogue, SpellEntry const& spell)
    {
        float const radius = GetSpellMaxRange(sSpellRangeStore.LookupEntry(spell.RangeIndex));
        std::list<Unit*> enemies;
        MaNGOS::AnyUnfriendlyVisibleUnitInObjectRangeCheck check(&rogue, &rogue, radius);
        MaNGOS::UnitListSearcher<MaNGOS::AnyUnfriendlyVisibleUnitInObjectRangeCheck> searcher(enemies, check);
        Cell::VisitAllObjects(&rogue, searcher, radius);
        return enemies;
    }

    SpellHandlerOutcome<SpellCastResult> KillingSpreeCheck(CheckCastContext& ctx)
    {
        if (EnemiesInReach(ctx.caster, ctx.spell).empty())
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_OUT_OF_RANGE);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }

    /// The bonus stands for the spree; the client's Glyph of Killing Spree raises it as a spell modifier.
    SpellHandlerOutcome<void> KillingSpreeApply(AuraApplyContext& ctx)
    {
        if (ctx.real && !ctx.target.IsLoading())
        {
            ctx.CastTriggered(ctx.target, Rogue::KILLING_SPREE_BONUS);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    SpellHandlerOutcome<void> KillingSpreeRemove(AuraRemoveContext& ctx)
    {
        ctx.RemoveAura(ctx.target, Rogue::KILLING_SPREE_BONUS);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// One assault on a random enemy in reach, none while he is stunned or feared. The two casts are his own, with no
    /// aura as the trigger, so that their hits start his procs.
    SpellHandlerOutcome<void> KillingSpreeAssault(PeriodicTickContext& ctx)
    {
        if (ctx.target.Blocked(Motion::ReasonStunned) || ctx.target.Auras().isFeared())
        {
            return SpellHandlerOutcome<void>::Return();
        }

        std::list<Unit*> const enemies = EnemiesInReach(ctx.target, ctx.spell);
        if (enemies.empty())
        {
            return SpellHandlerOutcome<void>::Return();
        }

        std::list<Unit*>::const_iterator itr = enemies.begin();
        std::advance(itr, urand(0, enemies.size() - 1));
        ctx.target.CastSpell(*itr, Rogue::KILLING_SPREE_STEP, true);
        ctx.target.CastSpell(*itr, Rogue::KILLING_SPREE_STRIKE, true);
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Rogue::RegisterKillingSpree(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<CheckCastHook>(registry, KILLING_SPREE, &KillingSpreeCheck) ? 1 : 0;
    rows += RegisterScript<AuraApplyHook>(registry, KILLING_SPREE, &KillingSpreeApply) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, KILLING_SPREE, &KillingSpreeRemove) ? 1 : 0;
    rows += RegisterScript<PeriodicTickHook>(registry, KILLING_SPREE, &KillingSpreeAssault) ? 1 : 0;
    return rows;
}
