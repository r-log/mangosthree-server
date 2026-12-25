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

#include "spells/classes/deathknight/blood/BloodShield.h"
#include "combat/SpellBonus.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"

#include <algorithm>
#include <limits>

namespace
{
    uint32 const BLOOD_PRESENCE = 48263;
    uint32 const MASTERY_BLOOD_SHIELD = 77513;
    uint32 const BLOOD_SHIELD = 77535;

    /// The mastery's percent for `knight`, a player: the coefficient of the mastery's first effect times his mastery
    /// points, exact.
    float MasteryPercent(Unit const& knight)
    {
        SpellEntry const* mastery = sSpellStore.LookupEntry(MASTERY_BLOOD_SHIELD);
        if (!mastery)
        {
            return 0.0f;
        }
        float const coefficient = MasteryCoefficient(mastery, mastery->GetSpellEffect(EFFECT_INDEX_0));
        return Combat::MasteryAmount(coefficient, knight.GetFloatValue(PLAYER_MASTERY));
    }
}

int32 DeathKnight::BloodShieldPoints(float percent, double heal)
{
    double const points = double(percent) * heal / 100.0;
    return int32(std::min(std::max(points, 0.0), double(std::numeric_limits<int32>::max())));
}

int32 DeathKnight::BloodShieldKept(int32 left, int32 added, uint32 maxHealth)
{
    return int32(std::min(int64(left) + added, std::min(int64(maxHealth), int64(std::numeric_limits<int32>::max()))));
}

void DeathKnight::PutBloodShield(AfterCastContext& ctx, double heal)
{
    Unit& knight = ctx.caster;
    if (knight.GetTypeId() != TYPEID_PLAYER || !knight.Auras().HasAura(BLOOD_PRESENCE) ||
        !knight.Auras().HasAura(MASTERY_BLOOD_SHIELD))
    {
        return;
    }

    int32 const added = BloodShieldPoints(MasteryPercent(knight), heal);
    // a base point of 0 would keep the spell's own value
    if (added <= 0)
    {
        return;
    }

    if (SpellAuraHolder* holder = knight.Auras().GetSpellAuraHolder(BLOOD_SHIELD, knight.GetObjectGuid()))
    {
        AuraHandle shield(*holder);
        if (shield.HasEffect(EFFECT_INDEX_0))
        {
            // the amount first: the update the client gets for the refresh carries it
            shield.SetAmount(EFFECT_INDEX_0, BloodShieldKept(shield.Amount(EFFECT_INDEX_0), added,
                                                             knight.GetMaxHealth()));
            shield.Refresh();
            return;
        }
    }

    int32 const points[MAX_EFFECT_INDEX] = { BloodShieldKept(0, added, knight.GetMaxHealth()), 0, 0 };
    ctx.CastTriggered(knight, BLOOD_SHIELD, points);
}

uint32 DeathKnight::RegisterBloodShield(SpellHandlerRegistry& /*registry*/)
{
    return 0;
}
