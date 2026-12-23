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

#include "spells/classes/paladin/retribution/LongArmOfTheLaw.h"
#include "combat/ForcedProcRoll.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"

#include <cmath>

namespace
{
    /// Long Arm of the Law, rank 2 (100 percent) and rank 1 (50 percent), the higher first, and the speed aura a
    /// landed roll gives.
    uint32 const LONG_ARM_RANKS[] = { 87172, 87168 };
    uint32 const LONG_ARM_SPEED = 87173;

    /// The effect of each rank that holds the chance: the dummy aura's first effect.
    SpellEffectIndex const CHANCE_EFFECT = EFFECT_INDEX_0;

    /// The yards the talent names, from 87168's and 87172's text: "when used on targets at or further than 15 yards
    /// from you". The client data holds the distance in the text alone.
    float const LONG_ARM_YARDS = 15.0f;
}

uint32 Paladin::RegisterLongArmOfTheLaw(SpellHandlerRegistry& /*registry*/)
{
    return 0;
}

void Paladin::LongArmOfTheLawAfter(AfterCastContext& ctx)
{
    if (!ctx.target)
    {
        return;
    }
    for (uint32 rank : LONG_ARM_RANKS)
    {
        SpellAuraHolder* const holder = ctx.caster.Auras().GetSpellAuraHolder(rank);
        if (!holder)
        {
            continue;
        }
        // the roll is made only for a target the talent reaches, so a Judgement at a closer target takes no draw
        if (LongArmReaches(CentreDistance(ctx.caster, *ctx.target)) &&
            Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), rank, float(AuraHandle(*holder).Amount(CHANCE_EFFECT))))
        {
            ctx.CastTriggered(ctx.caster, LONG_ARM_SPEED);
        }
        return;
    }
}

float Paladin::CentreDistance(Unit const& from, Unit const& to)
{
    if (!from.Where().ShareFrame(to.Where()))
    {
        return Geometry::Placement::Unreachable();
    }
    return (to.Where().Pos() - from.Where().Pos()).length();
}

bool Paladin::LongArmReaches(float centreYards)
{
    return std::isfinite(centreYards) && centreYards >= LONG_ARM_YARDS;
}
