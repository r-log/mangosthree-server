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

#include "spells/classes/deathknight/unholy/ScourgeStrike.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCombat.h"
#include "spells/SpellScriptQueries.h"
#include "spells/classes/deathknight/ItemSpells.h"
#include "spells/classes/deathknight/unholy/Diseases.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/Register.h"

#include <cmath>

namespace
{
    uint32 const SCOURGE_STRIKE = 55090;
    uint32 const SCOURGE_STRIKE_SHADOW = 70890;
    uint32 const GLYPH_OF_SCOURGE_STRIKE = 58642;

    /// 55090's weapon hit: its own Fire of tier 12, then the Shadow part on a target that lives and holds a disease of
    /// the death knight's. The share is effect 2's.
    SpellHandlerOutcome<void> ScourgeStrikeAfterHit(AfterHitContext& ctx)
    {
        DeathKnight::CastFlamingTorment(ctx);

        uint32 const diseases = ctx.target.IsAlive() ? DeathKnight::OwnDiseases(ctx.caster, ctx.target) : 0;
        if (!diseases)
        {
            return SpellHandlerOutcome<void>::Return();
        }

        int32 const points[MAX_EFFECT_INDEX] =
        {
            DeathKnight::ScourgeStrikeShadow(
                ctx.amount + ctx.absorbed, diseases,
                ctx.caster.Combat().CalculateSpellDamage(&ctx.target, &ctx.spell, EFFECT_INDEX_2),
                DeathKnight::HeldRankAmount(ctx.caster, { GLYPH_OF_SCOURGE_STRIKE }, EFFECT_INDEX_0),
                DeathKnight::TierEightRaise(ctx.caster),
                Spells::NonPhysicalDamageDone(ctx.caster, SPELL_SCHOOL_MASK_SHADOW),
                Spells::DamagePercentTaken(ctx.target, SPELL_SCHOOL_MASK_SHADOW, true)),
            0, 0
        };
        // a base point of 0 would keep the spell's own value (1): a part of a point is no hit
        if (points[0] > 0)
        {
            ctx.CastTriggered(ctx.target, SCOURGE_STRIKE_SHADOW, points);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 DeathKnight::RegisterScourgeStrike(SpellHandlerRegistry& registry)
{
    return RegisterScript<AfterHitHook>(registry, SCOURGE_STRIKE, &ScourgeStrikeAfterHit) ? 1 : 0;
}

int32 DeathKnight::ScourgeStrikeShadow(uint32 hit, uint32 diseases, int32 share, int32 glyph, int32 tierEight,
                                       float shadowDone, float magicTaken)
{
    double const points = double(hit) * double(diseases) * double(share) / 100.0 * double(100 + glyph) / 100.0 *
                          double(100 + tierEight) / 100.0 * double(shadowDone) * double(magicTaken);
    return points > 0.0 ? int32(std::floor(points + 0.5)) : 0;
}
