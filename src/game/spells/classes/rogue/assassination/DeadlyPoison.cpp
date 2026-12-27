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

#include "spells/classes/rogue/assassination/DeadlyPoison.h"

#include "combat/WeaponPoison.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The hand `item` is held in; RANGED_ATTACK for the thrown weapon.
    WeaponAttackType HandOf(Unit const& caster, Item const& item)
    {
        for (WeaponAttackType hand : { BASE_ATTACK, OFF_ATTACK })
        {
            if (caster.GetWeaponForAttack(hand, false, false) == &item)
            {
                return hand;
            }
        }
        return RANGED_ATTACK;
    }

    /// The dose has landed and the holder has not counted it yet, so a full stack is one that was full before it. Two
    /// weapons with Deadly Poison start nothing more.
    SpellHandlerOutcome<void> StartOtherPoison(PreHitContext& ctx)
    {
        SpellAuraHolder* doses = ctx.target.Auras().GetSpellAuraHolder(ctx.spell.ID, ctx.caster.GetObjectGuid());
        if (!ctx.castItem || !doses || AuraHandle(*doses).Stacks() < ctx.spell.GetStackAmount())
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        WeaponAttackType const hand = Rogue::OtherWeapon(HandOf(ctx.caster, *ctx.castItem));
        Item const* weapon = ctx.caster.GetWeaponForAttack(hand, true, false);
        SpellEntry const* poison = weapon ? Combat::PoisonOn(*weapon) : NULL;
        if (poison && poison->ID != ctx.spell.ID)
        {
            Combat::CastWeaponPoison(ctx.caster, ctx.target, hand);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

WeaponAttackType Rogue::OtherWeapon(WeaponAttackType hand)
{
    return hand == BASE_ATTACK ? OFF_ATTACK : BASE_ATTACK;
}

uint32 Rogue::RegisterDeadlyPoison(SpellHandlerRegistry& registry)
{
    return RegisterScript<PreHitHook>(registry, Rogue::DEADLY_POISON, &StartOtherPoison) ? 1 : 0;
}
