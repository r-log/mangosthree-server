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

#include "combat/WeaponPoison.h"

#include "combat/ForcedProcRoll.h"
#include "data/dbc/DBCStores.h"
#include "entities/item/Item.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/SpellModMgr.h"
#include "spells/data/SpellMgr.h"

namespace
{
    /// The poison of a weapon and where it sits.
    struct WornPoison
    {
        SpellItemEnchantmentEntry const* enchant;
        uint32 effect;
        SpellEntry const* spell;
    };

    bool FindPoison(Item const& weapon, WornPoison& poison)
    {
        // every poison is a temporary enchantment
        SpellItemEnchantmentEntry const* enchant =
            sSpellItemEnchantmentStore.LookupEntry(weapon.GetEnchantmentId(TEMP_ENCHANTMENT_SLOT));
        if (!enchant)
        {
            return false;
        }
        for (uint32 effect = 0; effect < 3; ++effect)
        {
            if (enchant->Effect[effect] != ITEM_ENCHANTMENT_TYPE_COMBAT_SPELL)
            {
                continue;
            }
            SpellEntry const* spell = sSpellStore.LookupEntry(enchant->EffectArg[effect]);
            if (spell && spell->GetDispel() == DISPEL_POISON)
            {
                poison = { enchant, effect, spell };
                return true;
            }
        }
        return false;
    }

    /// The attacker's weapon in `hand` and its poison; NULL when he holds none (only a player holds one) or it bears no
    /// poison.
    Item* PoisonedWeapon(Unit& attacker, WeaponAttackType hand, WornPoison& poison)
    {
        Item* weapon = attacker.GetWeaponForAttack(hand, true, false);
        return weapon && FindPoison(*weapon, poison) ? weapon : NULL;
    }
}

bool Combat::SwingStartsEnchants(MeleeHitOutcome outcome)
{
    return outcome != MELEE_HIT_EVADE && outcome != MELEE_HIT_MISS && outcome != MELEE_HIT_DODGE &&
           outcome != MELEE_HIT_PARRY;
}

float Combat::EnchantChance(float perMinute, uint32 delayMs, uint32 ownChance, float weaponDefault)
{
    if (perMinute > 0.0f)
    {
        return delayMs * perMinute / 600.0f;
    }
    return ownChance ? float(ownChance) : weaponDefault;
}

SpellEntry const* Combat::PoisonOn(Item const& weapon)
{
    WornPoison poison;
    return FindPoison(weapon, poison) ? poison.spell : NULL;
}

float Combat::EnchantProcChance(Unit& owner, Item const& weapon, SpellItemEnchantmentEntry const& enchant,
                                uint32 effect)
{
    uint32 const spellId = enchant.EffectArg[effect];
    float chance = EnchantChance(sSpellMgr.GetItemEnchantProcChance(spellId), weapon.GetProto()->Delay,
                                 enchant.EffectPointsMin[effect], owner.Auras().GetWeaponProcChance());
    if (SpellModMgr* mods = owner.GetSpellMods())
    {
        mods->ApplySpellMod(spellId, SPELLMOD_CHANCE_OF_SUCCESS, chance);
        mods->ApplySpellMod(spellId, SPELLMOD_FREQUENCY_OF_SUCCESS, chance);
    }
    return chance;
}

bool Combat::RollWeaponPoison(Unit& attacker, Unit& target, WeaponAttackType hand, float share)
{
    WornPoison poison;
    Item* weapon = PoisonedWeapon(attacker, hand, poison);
    if (!weapon)
    {
        return false;
    }
    float const chance = share * EnchantProcChance(attacker, *weapon, *poison.enchant, poison.effect);
    if (!ProcChanceLands(attacker.GetObjectGuid(), poison.spell->ID, chance))
    {
        return false;
    }
    attacker.CastSpell(&target, poison.spell, true, weapon);
    return true;
}

bool Combat::CastWeaponPoison(Unit& attacker, Unit& target, WeaponAttackType hand)
{
    WornPoison poison;
    Item* weapon = PoisonedWeapon(attacker, hand, poison);
    if (!weapon)
    {
        return false;
    }
    attacker.CastSpell(&target, poison.spell, true, weapon);
    return true;
}
