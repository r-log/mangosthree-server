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

#include "spells/classes/deathknight/blood/DeathStrike.h"
#include "spells/classes/deathknight/blood/BloodShield.h"
#include "Utilities/Timer.h"
#include "combat/DamageWindow.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DamageTakenHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>
#include <cmath>
#include <limits>

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    uint32 const BLOOD_PRESENCE = 48263;
    /// Improved Death Strike's ranks, the highest first.
    uint32 const IMPROVED_DEATH_STRIKE[] = { 81138, 62908, 62905 };

    /// The hit's damage that reaches his health is recorded: what was absorbed is not damage sustained, and damage with
    /// no other unit behind it (a fall, lava) does not count.
    Outcome RecordDamage(DamageTakenContext& ctx)
    {
        if (ctx.damage && &ctx.attacker != &ctx.victim)
        {
            ctx.aura.DamageRecord(DeathKnight::DEATH_STRIKE_WINDOW_MS).Add(getMSTime(), ctx.damage);
        }
        return Outcome::Continue();
    }

    /// Every Death Strike of a player that went off heals, a missed one too, and leaves its Blood Shield. The strike
    /// reads the record and leaves it as it is. A copy of the strike made by another unit heals and shields nothing.
    Outcome HealAfterStrike(AfterCastContext& ctx)
    {
        Unit& knight = ctx.caster;
        if (knight.GetTypeId() != TYPEID_PLAYER)
        {
            return Outcome::Continue();
        }
        uint32 lost = 0;
        if (SpellAuraHolder* record = knight.Auras().GetSpellAuraHolder(DeathKnight::DEATH_STRIKE_ENABLER))
        {
            lost = AuraHandle(*record).DamageRecord(DeathKnight::DEATH_STRIKE_WINDOW_MS)
                       .Sum(getMSTime(), DeathKnight::DEATH_STRIKE_WINDOW_MS);
        }

        SpellEffectEntry const* strike = ctx.spell.GetSpellEffect(EFFECT_INDEX_0);
        float const percent = strike ? strike->EffectChainAmplitude : 0.0f;
        int32 floorPercent = ctx.spell.CalculateSimpleValue(EFFECT_INDEX_2);
        SpellAuraHolder* succor = knight.Auras().GetSpellAuraHolder(DeathKnight::DARK_SUCCOR);
        if (succor && !knight.Auras().HasAura(BLOOD_PRESENCE))
        {
            floorPercent = AuraHandle(*succor).Amount(EFFECT_INDEX_0);
            knight.Auras().RemoveAurasDueToSpell(DeathKnight::DARK_SUCCOR);
        }

        int32 talentPercent = 0;
        for (uint32 rank : IMPROVED_DEATH_STRIKE)
        {
            if (SpellAuraHolder* talent = knight.Auras().GetSpellAuraHolder(rank))
            {
                talentPercent = AuraHandle(*talent).Amount(EFFECT_INDEX_2);
                break;
            }
        }

        double const heal = DeathKnight::DeathStrikeHeal(lost, knight.GetMaxHealth(), percent, floorPercent,
                                                         talentPercent);
        // the cast takes the nearest whole number; the shield is made from the exact one
        int32 const points[MAX_EFFECT_INDEX] = { int32(std::lround(heal)), 0, 0 };
        if (points[EFFECT_INDEX_0] > 0)
        {
            ctx.CastTriggered(knight, DeathKnight::DEATH_STRIKE_HEAL, points);
        }
        DeathKnight::PutBloodShield(ctx, heal);
        return Outcome::Continue();
    }
}

double DeathKnight::DeathStrikeHeal(uint32 lost, uint32 maxHealth, float percent, int32 floorPercent,
                                    int32 talentPercent)
{
    double const share = double(lost) * percent / 100.0 * (100 + talentPercent) / 100.0;
    double const minimum = double(maxHealth) * floorPercent / 100.0;
    // a cast's base points are an int32
    return std::min(std::max(std::max(share, minimum), 0.0), double(std::numeric_limits<int32>::max()));
}

uint32 DeathKnight::RegisterDeathStrike(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<DamageTakenHook>(registry, DEATH_STRIKE_ENABLER, &RecordDamage) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, DEATH_STRIKE, &HealAfterStrike) ? 1 : 0;
    return rows;
}
