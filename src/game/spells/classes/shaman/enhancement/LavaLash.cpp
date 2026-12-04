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

#include "spells/classes/shaman/enhancement/LavaLash.h"
#include "spells/classes/shaman/enhancement/StaticShock.h"
#include "spells/data/SpellMgr.h"
#include "entities/Unit.h"
#include "entities/Item.h"
#include "DBCStores.h"

namespace
{
    uint32 const LAVA_LASH = 60103;

    /// The Flametongue enchantment (8024's effect 0), as FlametongueWeapon.cpp tests it.
    uint32 const FLAMETONGUE_ENCHANTMENT = 5;

    /// 60103: the cast is refused without an off-hand weapon.
    SpellHandlerOutcome<SpellCastResult> LavaLashCheck(CheckCastContext& ctx)
    {
        bool const offHandWeapon = ctx.caster.GetWeaponForAttack(OFF_ATTACK, true, true) != NULL;
        if (!Shaman::LavaLashCastable(offHandWeapon))
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_EQUIPPED_ITEM_CLASS_OFFHAND);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }

    /// 60103: the hit deals effect 1's percent more (40) when the off-hand weapon holds Flametongue.
    SpellHandlerOutcome<void> LavaLashDamage(DamageDoneContext& ctx)
    {
        Item* weapon = ctx.caster.GetWeaponForAttack(OFF_ATTACK, true, true);
        bool const flametongue = weapon && weapon->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT) == FLAMETONGUE_ENCHANTMENT;
        SpellEffectEntry const* bonusEffect = ctx.spell.GetSpellEffect(EFFECT_INDEX_1);
        int32 const percent = bonusEffect ? bonusEffect->CalculateSimpleValue() : 0;
        ctx.doneTotalMod *= Shaman::LavaLashBonus(flametongue, percent);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 60103: Static Shock's roll for the hit.
    SpellHandlerOutcome<void> LavaLashHit(AfterHitContext& ctx)
    {
        Shaman::StaticShockOnHit(ctx, 1);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterLavaLash(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckCastHook>(registry, LAVA_LASH, &LavaLashCheck) ? 1 : 0;
    rows += RegisterScript<DamageDoneHook>(registry, LAVA_LASH, &LavaLashDamage) ? 1 : 0;
    rows += RegisterScript<AfterHitHook>(registry, LAVA_LASH, &LavaLashHit) ? 1 : 0;
    return rows;
}

float Shaman::LavaLashBonus(bool flametongueOffHand, int32 percent)
{
    return flametongueOffHand ? float(100 + percent) / 100.0f : 1.0f;
}

bool Shaman::LavaLashCastable(bool offHandWeapon)
{
    return offHandWeapon;
}
