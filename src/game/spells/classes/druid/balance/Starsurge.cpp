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

/**
 * @file Starsurge.cpp
 * @brief Shooting Stars and Glyph of Starsurge.
 */

#include "spells/classes/druid/balance/Starsurge.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const STARSURGE = 78674;
    uint32 const STARFALL = 48505;
    uint32 const SHOOTING_STARS_RANKS[] = { 93398, 93399 };
    uint32 const SHOOTING_STARS_BUFF = 93400;
    uint32 const GLYPH_OF_STARSURGE = 62971;

    /// 93398, 93399: the client's mask lets a tick without class options pass, an item's among them, so the row narrows
    /// it to the druid's own three.
    SpellHandlerOutcome<bool> ShootingStarsCheck(CheckProcContext& ctx)
    {
        if (Druid::StartsShootingStars(ctx.procSpell ? ctx.procSpell->ID : 0))
        {
            return SpellHandlerOutcome<bool>::Continue();
        }
        return SpellHandlerOutcome<bool>::Return(false);
    }

    /// The buff, and Starsurge's cooldown ends whole, on the server and at the client.
    ProcOutcome ShootingStars(OnProcContext& ctx)
    {
        ctx.CastTriggered(ctx.caster, SHOOTING_STARS_BUFF);
        if (SpellEntry const* starsurge = sSpellStore.LookupEntry(STARSURGE))
        {
            ctx.ShortenCooldown(STARSURGE, starsurge->GetRecoveryTime());
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }

    /// The buff's own cast spends it. One that was under way when the buff came keeps it, and the cooldown that cast has
    /// just started ends: the buff is shorter than the cooldown and would run out unused.
    SpellHandlerOutcome<void> SpendShootingStars(LaunchContext& ctx)
    {
        if (Druid::SpendsShootingStars(ctx.castTime))
        {
            ctx.caster.Auras().RemoveAurasDueToSpell(SHOOTING_STARS_BUFF);
        }
        else if (ctx.caster.Auras().HasAura(SHOOTING_STARS_BUFF))
        {
            ctx.caster.Casting().RemoveSpellCooldown(STARSURGE, true);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// A Starsurge that hits, its damage absorbed or not. The glyph's own effect mask does not name Starsurge.
    SpellHandlerOutcome<bool> StarsurgeHits(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(ctx.procSpell && ctx.procSpell->ID == STARSURGE &&
                                                 (ctx.damage > 0 || ctx.absorbed > 0));
    }

    ProcOutcome CutStarfall(OnProcContext& ctx)
    {
        ctx.ShortenCooldown(STARFALL, uint32(ctx.triggerAmount) * IN_MILLISECONDS);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

bool Druid::StartsShootingStars(uint32 procSpell)
{
    return procSpell == 8921 || procSpell == 93402 || procSpell == 5570;    // Moonfire, Sunfire, Insect Swarm
}

bool Druid::SpendsShootingStars(uint32 castTimeMs)
{
    return castTimeMs == 0;
}

uint32 Druid::RegisterStarsurge(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, SHOOTING_STARS_RANKS, &ShootingStarsCheck);
    rows += RegisterRanks<OnProcHook>(registry, SHOOTING_STARS_RANKS, &ShootingStars);
    rows += RegisterScript<LaunchHook>(registry, STARSURGE, &SpendShootingStars) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, GLYPH_OF_STARSURGE, &StarsurgeHits) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, GLYPH_OF_STARSURGE, &CutStarfall) ? 1 : 0;
    return rows;
}
