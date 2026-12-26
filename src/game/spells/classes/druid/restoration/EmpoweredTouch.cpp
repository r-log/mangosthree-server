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

#include "spells/classes/druid/restoration/EmpoweredTouch.h"
#include "combat/ForcedProcRoll.h"
#include "data/dbc/DBCStructure.h"
#include "spells/classes/druid/restoration/Revitalize.h"
#include "spells/data/tables/TargetingTables.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "maps/Map.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    /// Healing Touch, Regrowth and Nourish.
    uint32 const HEALS[] = { 5185, 8936, 50464 };
    /// The client's spell that renews the Lifebloom on the healed unit.
    uint32 const EMPOWERED_TOUCH = 88433;
    uint32 const TREE_OF_LIFE = 33891;
    /// Lifebloom, and the one Tree of Life casts in its place; the two count under one target limit, the first's.
    uint32 const LIFEBLOOM = 33763;
    uint32 const TREE_LIFEBLOOM = 94447;

    /// The druid's Lifebloom on `target`, either of the two; NULL when it has none.
    SpellAuraHolder* OwnLifebloom(Unit& target, ObjectGuid druid)
    {
        SpellAuraHolder* holder = target.Auras().GetSpellAuraHolder(LIFEBLOOM, druid);
        return holder ? holder : target.Auras().GetSpellAuraHolder(TREE_LIFEBLOOM, druid);
    }

    /// Outside Tree of Life only the Lifebloom last cast or renewed is renewed: of those the Tree left on several
    /// targets, the one with the most time left.
    bool RenewsThis(Unit& druid, Unit& target, SpellAuraHolder& holder)
    {
        if (druid.Auras().HasAura(TREE_OF_LIFE))
        {
            return true;
        }
        int32 const left = AuraHandle(holder).Duration();
        for (auto const& entry : druid.Auras().GetTrackedAuraTargets(TRACK_AURA_TYPE_TARGET_LIMIT))
        {
            if (AuraTargetLimitGroup(entry.first->ID) != LIFEBLOOM)
            {
                continue;
            }
            Unit* const other = target.GetMap()->GetUnit(entry.second);
            SpellAuraHolder* const theirs =
                other ? other->Auras().GetSpellAuraHolder(entry.first->ID, druid.GetObjectGuid()) : NULL;
            if (theirs && AuraHandle(*theirs).Duration() > left)
            {
                return false;
            }
        }
        return true;
    }

    /// The heal of a druid with a rank of Empowered Touch casts 88433, at the rank's chance (its effect 1), at a
    /// target that holds the Lifebloom he would renew.
    Outcome RollRenewal(AfterHitContext& ctx)
    {
        uint32 const rank = ctx.heal ? Druid::HeldRank(ctx.caster, { 33880, 33879 }) : 0;
        if (!rank)
        {
            return Outcome::Continue();
        }
        SpellAuraHolder* const holder = OwnLifebloom(ctx.target, ctx.caster.GetObjectGuid());
        if (holder && RenewsThis(ctx.caster, ctx.target, *holder) &&
            Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), rank,
                float(Druid::HeldRankAmount(ctx.caster, { rank }, EFFECT_INDEX_1))))
        {
            ctx.CastTriggered(ctx.target, EMPOWERED_TOUCH);
        }
        return Outcome::Continue();
    }

    /// 88433: the Lifebloom is renewed with its stacks, which takes the druid's power of now for ticks and bloom and
    /// keeps the running tick (SpellAuraHolder::SetStackAmount), and he has Replenishment as at a Lifebloom he casts.
    Outcome Renew(DummyEffectContext& ctx)
    {
        SpellAuraHolder* const holder =
            ctx.target ? OwnLifebloom(*ctx.target, ctx.caster.GetObjectGuid()) : NULL;
        if (holder)
        {
            AuraHandle handle(*holder);
            handle.SetStacks(handle.Stacks());
            Druid::GrantReplenishment(ctx.caster);
        }
        return Outcome::Continue();
    }
}

uint32 Druid::RegisterEmpoweredTouch(SpellHandlerRegistry& registry)
{
    uint32 const rows = RegisterRanks<AfterHitHook>(registry, HEALS, &RollRenewal);
    return rows + (RegisterScript<DummyEffectHook>(registry, EMPOWERED_TOUCH, &Renew) ? 1 : 0);
}
