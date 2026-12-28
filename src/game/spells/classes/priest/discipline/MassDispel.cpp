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

#include "spells/classes/priest/discipline/MassDispel.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "spells/SpellScriptQueries.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <algorithm>
#include <vector>

namespace
{
    uint32 const MASS_DISPEL_CAST[] = { 32375 };
    uint32 const MASS_DISPEL_SPELLS[] = { 32375, 32592 };
    uint32 const MASS_DISPEL_ENEMIES = 32592;
    uint32 const MASS_DISPEL_SHIELDS = 39897;       // takes Divine Shield and Ice Block off

    /// The most friendly and the most enemy targets, as the cast's tooltip and the hotfix of 2012-02-02 give them.
    std::size_t const MASS_DISPEL_TARGETS = 10;

    struct Candidate
    {
        Unit* unit;
        bool dispellable;
        float distance;
    };

    /// 32375, 32592: effect 0, the dispel: at most 10 units, the ones with something to dispel first, then the
    /// nearest to the point. A unit immune to the spell has nothing it can take. Effect 1 only carries the next spell
    /// (32592, 39897) to every enemy of the area: it lists none, and the cast sends each of the two once.
    SpellHandlerOutcome<void> MassDispelTargets(SelectTargetsContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_1)
        {
            ctx.targets.clear();
        }
        if (ctx.effIndex != EFFECT_INDEX_0 || ctx.targets.size() <= MASS_DISPEL_TARGETS)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        std::vector<Candidate> found;
        for (Unit* unit : ctx.targets)
        {
            bool const dispellable = !unit->IsImmuneToSpell(&ctx.spell, false) &&
                                     HoldsDispellableMagic(*unit, ctx.caster.IsFriendlyTo(unit));
            found.push_back({ unit, dispellable, ctx.DistanceFromDestination(*unit) });
        }
        std::stable_sort(found.begin(), found.end(), [](Candidate const& a, Candidate const& b)
        {
            return Priest::MassDispelTakenBefore(a.dispellable, a.distance, b.dispellable, b.distance);
        });
        ctx.targets.clear();
        for (std::size_t i = 0; i < MASS_DISPEL_TARGETS; ++i)
        {
            ctx.targets.push_back(found[i].unit);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 32375: Mass Dispel: the enemy side, 32592, and the breaking of shields, 39897, once each, at the cast's point.
    SpellHandlerOutcome<void> MassDispelEnemySide(AfterCastContext& ctx)
    {
        if (ctx.hasDestination)
        {
            ctx.CastTriggeredAt(ctx.destX, ctx.destY, ctx.destZ, MASS_DISPEL_ENEMIES);
            ctx.CastTriggeredAt(ctx.destX, ctx.destY, ctx.destZ, MASS_DISPEL_SHIELDS);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Priest::RegisterMassDispel(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<SelectTargetsHook>(registry, MASS_DISPEL_SPELLS, &MassDispelTargets);
    rows += RegisterRanks<AfterCastHook>(registry, MASS_DISPEL_CAST, &MassDispelEnemySide);
    return rows;
}

bool Priest::MassDispelTakenBefore(bool dispellable, float distance, bool otherDispellable, float otherDistance)
{
    if (dispellable != otherDispellable)
    {
        return dispellable;
    }
    return distance < otherDistance;
}
