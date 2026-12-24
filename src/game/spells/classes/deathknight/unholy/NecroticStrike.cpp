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

#include "spells/classes/deathknight/unholy/NecroticStrike.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    /// Only a death knight's strike is sized here: another caster of 73975 keeps the amount his cast gave. The new
    /// aura is made while the knight's old holder is still on the target, so what is left of it is added.
    SpellHandlerOutcome<void> NecroticStrikeAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.caster || ctx.caster->getClass() != CLASS_DEATH_KNIGHT)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 left = 0;
        if (SpellAuraHolder* holder = ctx.target.Auras().GetSpellAuraHolder(DeathKnight::NECROTIC_STRIKE,
                                                                             ctx.caster->GetObjectGuid()))
        {
            left = AuraHandle(*holder).Amount(EFFECT_INDEX_0);
        }
        float const attackPower = ctx.caster->GetTotalAttackPowerValue(BASE_ATTACK);
        uint32 const share = uint32(DeathKnight::NecroticStrikeShare(attackPower));
        // the new share alone is reduced by resilience; a creature has no rating and keeps all of it
        int32 const reduction = int32(ctx.target.Combat().GetDamageReduction(share));
        ctx.amount = DeathKnight::NecroticStrikeAbsorb(attackPower, reduction, left);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 DeathKnight::RegisterNecroticStrike(SpellHandlerRegistry& registry)
{
    return RegisterScript<AuraAmountHook>(registry, NECROTIC_STRIKE, &NecroticStrikeAmount) ? 1 : 0;
}

int32 DeathKnight::NecroticStrikeShare(float attackPower)
{
    return int32(0.70f * std::max(attackPower, 0.0f));
}

int32 DeathKnight::NecroticStrikeAbsorb(float attackPower, int32 reduction, int32 left)
{
    return std::max(NecroticStrikeShare(attackPower) - std::max(reduction, 0), 0) + std::max(left, 0);
}
