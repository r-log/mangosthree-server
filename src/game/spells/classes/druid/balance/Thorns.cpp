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


#include "spells/classes/druid/balance/Thorns.h"
#include "spells/classes/shared/Vengeance.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/Register.h"

#include <cmath>

namespace
{
    uint32 const THORNS = 467;
    uint32 const MANGLE_CAT = 33876;                ///< the spell the client's text asks for attack power

    /// The attack power the caster's Thorns scales with: his melee attack power without Vengeance's part.
    int32 ThornsAttackPower(Unit& caster)
    {
        float power = caster.GetTotalAttackPowerValue(BASE_ATTACK);
        if (SpellAuraHolder* holder = caster.Auras().GetSpellAuraHolder(Shared::VENGEANCE_BUFF))
        {
            power = Druid::PowerWithoutVengeance(power, AuraHandle(*holder).Amount(EFFECT_INDEX_0),
                                                 1.0f + caster.GetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER));
        }
        return int32(std::floor(power + 0.5f));
    }

    SpellHandlerOutcome<void> ThornsAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0 && ctx.caster)
        {
            // Read at the cast, not at each hit: this is the one place to move it if the hit's power should count.
            int32 const power = ctx.caster->HasSpell(MANGLE_CAT)
                                    ? ThornsAttackPower(*ctx.caster)
                                    : ctx.caster->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE);
            ctx.amount += Druid::ThornsShare(power);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Druid::ThornsShare(int32 power)
{
    return power > 0 ? int32(std::floor(power * 0.168 + 0.5)) : 0;
}

float Druid::PowerWithoutVengeance(float attackPower, int32 vengeance, float multiplier)
{
    return attackPower - float(vengeance) * multiplier;
}

uint32 Druid::RegisterThorns(SpellHandlerRegistry& registry)
{
    return RegisterScript<AuraAmountHook>(registry, THORNS, &ThornsAmount) ? 1 : 0;
}
