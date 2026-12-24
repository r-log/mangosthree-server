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

#include "spells/classes/deathknight/unholy/DeathGrip.h"
#include "data/dbc/DBCStores.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    Outcome DeathGripDummy(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return Outcome::Continue();
        }
        if (ctx.target)
        {
            ctx.CastTriggered(*ctx.target, DeathKnight::DEATH_GRIP_PULL);
        }
        return Outcome::Return();
    }

    /// The target jumps to a point in front of the death knight, half a yard up: it casts the jump itself.
    Outcome DeathGripPullDummy(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return Outcome::Continue();
        }
        Unit* target = ctx.target;
        if (!target || target == &ctx.caster)
        {
            return Outcome::Return();
        }

        uint32 const jump = ctx.spell.CalculateSimpleValue(EFFECT_INDEX_0);
        Geometry::Vector3 const near_ = PointNear(ctx.caster,
            ctx.caster.Where().Extent() + target->Where().Extent(), ctx.caster.Where().Facing());
        ctx.CastTriggeredFromAt(*target, near_.x, near_.y, ctx.caster.Where().Z() + 0.5f, jump);
        return Outcome::Return();
    }

    /// Whether `target` refuses a cast of `spell` as immune: the two immunity tests of UnitCombat::SpellHitResult.
    bool RefusedAsImmune(Unit& caster, Unit& target, SpellEntry const& spell)
    {
        return target.IsImmuneToSpell(&spell, &target == &caster) ||
               target.Auras().IsImmunedToDamage(GetSpellSchoolMask(&spell));
    }

    /// Run for a grip the target was immune to as well (that cast has no effect at all), after its cooldown started. A
    /// creature immune to the pull is still taunted. The glyph gives back a grip that failed because its target is
    /// immune, to the grip or to its pull, by mechanic or by school; an evade is no immunity.
    Outcome ImmuneGrip(AfterCastContext& ctx)
    {
        SpellEntry const* pull = sSpellStore.LookupEntry(DeathKnight::DEATH_GRIP_PULL);
        if (!ctx.target || !pull)
        {
            return Outcome::Continue();
        }
        bool const immuneToPull = ctx.target->IsImmuneToSpellEffect(pull, EFFECT_INDEX_0, false);
        if (immuneToPull && ctx.target->GetTypeId() == TYPEID_UNIT)
        {
            ctx.CastTriggered(*ctx.target, DeathKnight::DEATH_GRIP_TAUNT);
        }
        if (ctx.caster.Auras().HasAura(DeathKnight::GLYPH_OF_RESILIENT_GRIP) && !ctx.target->IsInEvadeMode() &&
            (immuneToPull || RefusedAsImmune(ctx.caster, *ctx.target, ctx.spell) ||
             RefusedAsImmune(ctx.caster, *ctx.target, *pull)))
        {
            ctx.caster.Casting().RemoveSpellCooldown(DeathKnight::DEATH_GRIP, true);
        }
        return Outcome::Continue();
    }
}

uint32 DeathKnight::RegisterDeathGrip(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<DummyEffectHook>(registry, DEATH_GRIP, &DeathGripDummy) ? 1 : 0;
    rows += RegisterScript<DummyEffectHook>(registry, DEATH_GRIP_PULL, &DeathGripPullDummy) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, DEATH_GRIP, &ImmuneGrip) ? 1 : 0;
    return rows;
}
