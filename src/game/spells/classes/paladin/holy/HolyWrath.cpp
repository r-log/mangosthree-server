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

#include "spells/classes/paladin/holy/HolyWrath.h"
#include "entities/Unit.h"
#include "DisableMgr.h"

#include <algorithm>
#include <list>

namespace
{
    uint32 const HOLY_WRATH = 2812;
    /// Glyph of Holy Wrath: the stun also takes Dragonkin and Elementals.
    uint32 const GLYPH_OF_HOLY_WRATH = 56420;

    /// The share of the caster's Holy spell power the damage adds to its base, from 2812's text: "${0.61 x $SPH +
    /// m1} Holy damage divided among all targets".
    float const SPELL_POWER_SHARE = 0.61f;

    /// 2812 effect 0's targets, at the area fill (the effect's second target, the enemies around the caster: the first,
    /// the caster's own point, holds no unit): the units the engine will hit are counted and the count is the cast's
    /// word, for the damage each of them takes. The hook runs before Spell::FillTargetMap drops the units
    /// Spell::CheckTarget refuses, so the count applies the line-of-sight test CheckTarget applies to this spell
    /// (unless the spell ignores line of sight, by its attribute or by a disables row for it, a target other than the
    /// caster must be seen from the caster); the dead, a null entry and a critter (Paladin::HolyWrathCountsType: the
    /// count the damage is divided by leaves them out, the engine still hits them) are not counted. Any other refusal
    /// of CheckTarget the area fill has not made already is not mirrored. The list is the engine's.
    SpellHandlerOutcome<void> HolyWrathTargets(SelectTargetsContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || ctx.targetMode != TARGET_ALL_ENEMY_IN_AREA)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        bool const ignoresSight = ctx.spell.HasAttribute(SPELL_ATTR_EX2_IGNORE_LOS) ||
                                  DisableMgr::IsLineOfSightIgnoredFor(ctx.spell.ID);
        int32 struck = 0;
        for (std::list<Unit*>::const_iterator i = ctx.targets.begin(); i != ctx.targets.end(); ++i)
        {
            Unit* unit = *i;
            if (!unit || !unit->IsAlive() || !Paladin::HolyWrathCountsType(unit->GetCreatureType()))
            {
                continue;
            }
            if (unit != &ctx.caster && !ignoresSight && !HasLineOfSight(*unit, ctx.caster))
            {
                continue;
            }
            ++struck;
        }
        ctx.SetCastWord(struck);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 2812 effect 0: the value is the base and the spell power share, divided among the units the cast counted (the
    /// word the target row wrote, critters left out; 0 outside a cast counts 1). The done percents follow on each
    /// unit's part.
    SpellHandlerOutcome<void> HolyWrathValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const struck = ctx.CastWord();
        ctx.value = Paladin::HolyWrathShare(ctx.value, ctx.caster.SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY),
                                            struck > 0 ? uint32(struck) : 1u);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 2812: the stun (the second effect) takes only a unit of the types the text names; any other unit is hit by the
    /// damage alone. The two effects share one target list, so the stun is taken off the unit here, not off the list.
    SpellHandlerOutcome<void> HolyWrathPreHit(PreHitContext& ctx)
    {
        if (!Paladin::HolyWrathStuns(ctx.target.GetCreatureType(), ctx.caster.HasAura(GLYPH_OF_HOLY_WRATH)))
        {
            ctx.SkipEffect(EFFECT_INDEX_1);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 2812 at the cast's end: the roll of Divine Purpose, once for the cast whatever the number of units it struck
    /// (at least one).
    SpellHandlerOutcome<void> HolyWrathAfterCast(AfterCastContext& ctx)
    {
        Paladin::RollDivinePurpose(ctx, true);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterHolyWrath(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<SelectTargetsHook>(registry, HOLY_WRATH, &HolyWrathTargets) ? 1 : 0;
    rows += RegisterScript<EffectValueHook>(registry, HOLY_WRATH, &HolyWrathValue) ? 1 : 0;
    rows += RegisterScript<PreHitHook>(registry, HOLY_WRATH, &HolyWrathPreHit) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, HOLY_WRATH, &HolyWrathAfterCast) ? 1 : 0;
    return rows;
}

int32 Paladin::HolyWrathShare(int32 value, int32 spellPower, uint32 targets)
{
    int32 const share = int32(SPELL_POWER_SHARE * float(std::max(spellPower, 0)));
    return (value + share) / int32(std::max(targets, 1u));
}

bool Paladin::HolyWrathCountsType(uint32 creatureType)
{
    return creatureType != CREATURE_TYPE_CRITTER;
}

bool Paladin::HolyWrathStuns(uint32 creatureType, bool glyph)
{
    switch (creatureType)
    {
        case CREATURE_TYPE_DEMON:
        case CREATURE_TYPE_UNDEAD:
            return true;
        case CREATURE_TYPE_DRAGONKIN:
        case CREATURE_TYPE_ELEMENTAL:
            return glyph;
        default:
            return false;
    }
}
