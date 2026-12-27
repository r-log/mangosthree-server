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

#include "spells/classes/rogue/assassination/Eviscerate.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/SpellScriptQueries.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const EVISCERATE = 2098;
    /// An item's dummy aura that adds its amount to Eviscerate and Envenom for every combo point.
    uint32 const FINISHER_PER_POINT_ITEM = 37169;

    /// The share of attack power each combo point adds: only the spell's text holds it.
    float const EVISCERATE_ATTACK_POWER_PER_POINT = 0.091f;

    /// The points are still there at the hit (the cast's finish clears them), and an avoided Eviscerate runs no effect.
    SpellHandlerOutcome<void> EviscerateValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.target || !ctx.target->IsAlive() ||
            ctx.caster.GetTypeId() != TYPEID_PLAYER)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        uint32 const points = Spells::ComboPointsOf(ctx.caster);
        if (points)
        {
            ctx.value += Rogue::EviscerateAttackPowerPart(ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK), points) +
                         Rogue::FinisherItemBonus(ctx.caster, points);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Rogue::EviscerateAttackPowerPart(float attackPower, uint32 comboPoints)
{
    return int32(EVISCERATE_ATTACK_POWER_PER_POINT * attackPower * float(comboPoints) + 0.5f);
}

int32 Rogue::FinisherItemBonus(Unit& caster, uint32 comboPoints)
{
    SpellAuraHolder* item = caster.Auras().GetSpellAuraHolder(FINISHER_PER_POINT_ITEM);
    return item ? int32(comboPoints) * AuraHandle(*item).Amount(EFFECT_INDEX_0) : 0;
}

uint32 Rogue::RegisterEviscerate(SpellHandlerRegistry& registry)
{
    return RegisterScript<EffectValueHook>(registry, EVISCERATE, &EviscerateValue) ? 1 : 0;
}
