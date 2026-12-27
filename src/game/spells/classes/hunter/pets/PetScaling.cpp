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

#include "spells/classes/hunter/pets/PetScaling.h"
#include "data/dbc/DBCStores.h"
#include "data/world/ObjectMgr.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Hunter Pet Scaling 01 (maximum health, attack power, spell damage), 02 and 03 (resistances and armor) and 05
    /// (crit, haste, spell penetration). 04 (61017: hit, spell hit, expertise) keeps the 0 of its data.
    uint32 const SCALING_HEALTH_POWER = 34902;
    uint32 const SCALING_FIRE_FROST_NATURE = 34903;
    uint32 const SCALING_SHADOW_ARCANE_ARMOR = 34904;
    uint32 const SCALING_CRIT_PENETRATION = 89446;

    /// The passives that mark a family's pet type.
    uint32 const MARKER_FEROCITY = 87887;
    uint32 const MARKER_CUNNING = 87884;
    uint32 const MARKER_TENACITY = 87891;

    /// A Ferocity pet's share of its owner's maximum health at level 85.
    double const HEALTH_SHARE = 0.637971;
    double const ATTACK_POWER_SHARE = 0.425;
    double const SPELL_DAMAGE_SHARE = 0.125;

    /// 34902: effect 0 the maximum health, effect 1 the attack power, effect 2 the spell damage of every magic school.
    SpellHandlerOutcome<void> ScalingHealthPower(AuraAmountContext& ctx)
    {
        Unit* hunter = Hunter::OwningHunter(ctx.target);
        if (!hunter)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        switch (ctx.effIndex)
        {
            case EFFECT_INDEX_0:
            {
                CreatureInfo const* info = ObjectMgr::GetCreatureTemplate(ctx.target.GetEntry());
                ctx.amount = Hunter::PetHealthShare(hunter->GetMaxHealth(),
                                                    Hunter::PetTypeMarker(info ? info->Family : 0),
                                                    ctx.target.getLevel());
                break;
            }
            case EFFECT_INDEX_1:
                ctx.amount = Hunter::PetAttackPowerShare(hunter->GetTotalAttackPowerValue(RANGED_ATTACK));
                break;
            case EFFECT_INDEX_2:
                ctx.amount = Hunter::PetSpellDamageShare(hunter->GetTotalAttackPowerValue(RANGED_ATTACK));
                break;
            default:
                break;
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 34903: effects 0, 1 and 2 are the fire, frost and nature resistance.
    SpellHandlerOutcome<void> ScalingFireFrostNature(AuraAmountContext& ctx)
    {
        if (Unit* hunter = Hunter::OwningHunter(ctx.target))
        {
            SpellSchools const school = ctx.effIndex == EFFECT_INDEX_0   ? SPELL_SCHOOL_FIRE
                                        : ctx.effIndex == EFFECT_INDEX_1 ? SPELL_SCHOOL_FROST
                                                                         : SPELL_SCHOOL_NATURE;
            ctx.amount = Hunter::PetResistanceShare(hunter->GetResistance(school));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 34904: effects 0 and 1 are the shadow and arcane resistance, effect 2 the armor.
    SpellHandlerOutcome<void> ScalingShadowArcaneArmor(AuraAmountContext& ctx)
    {
        Unit* hunter = Hunter::OwningHunter(ctx.target);
        if (!hunter)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        switch (ctx.effIndex)
        {
            case EFFECT_INDEX_0:
                ctx.amount = Hunter::PetResistanceShare(hunter->GetResistance(SPELL_SCHOOL_SHADOW));
                break;
            case EFFECT_INDEX_1:
                ctx.amount = Hunter::PetResistanceShare(hunter->GetResistance(SPELL_SCHOOL_ARCANE));
                break;
            case EFFECT_INDEX_2:
                ctx.amount = Hunter::PetArmorShare(hunter->GetArmor());
                break;
            default:
                break;
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 89446: effect 0 the crit chance, effect 2 the spell penetration, as the owner's field holds it (the sum of his
    /// penetration auras, negative amounts). Effect 1, the haste, keeps the data's 0.
    SpellHandlerOutcome<void> ScalingCritPenetration(AuraAmountContext& ctx)
    {
        Unit* hunter = Hunter::OwningHunter(ctx.target);
        if (!hunter)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        switch (ctx.effIndex)
        {
            case EFFECT_INDEX_0:
                ctx.amount = Hunter::PetCrit(hunter->GetFloatValue(PLAYER_RANGED_CRIT_PERCENTAGE));
                break;
            case EFFECT_INDEX_2:
                ctx.amount = hunter->GetInt32Value(PLAYER_FIELD_MOD_TARGET_RESISTANCE);
                break;
            default:
                break;
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

Unit* Hunter::OwningHunter(Unit& pet)
{
    // the owner's pet guid is not asked: a loaded pet casts its passives before its owner takes it
    if (!pet.GetObjectGuid().IsPet())
    {
        return NULL;
    }
    Unit* owner = pet.GetOwner();
    return owner && owner->GetTypeId() == TYPEID_PLAYER && owner->getClass() == CLASS_HUNTER ? owner : NULL;
}

uint32 Hunter::PetTypeMarker(uint32 family)
{
    PetFamilySpellsStore::const_iterator const spells = sPetFamilySpellsStore.find(family);
    if (spells != sPetFamilySpellsStore.end())
    {
        for (uint32 marker : { MARKER_FEROCITY, MARKER_CUNNING, MARKER_TENACITY })
        {
            if (spells->second.count(marker))
            {
                return marker;
            }
        }
    }
    return 0;
}

int32 Hunter::PetHealthShare(uint32 ownerMaxHealth, uint32 typeMarker, uint32 level)
{
    if (level <= 1)
    {
        return 0;
    }
    double const type = typeMarker == MARKER_CUNNING    ? 13.0 / 12.0
                        : typeMarker == MARKER_TENACITY ? 14.0 / 12.0
                                                        : 1.0;
    return int32(HEALTH_SHARE * type * double(ownerMaxHealth) * double(level - 1) / 84.0);
}

int32 Hunter::PetAttackPowerShare(float rangedPower)
{
    return rangedPower > 0.0f ? int32(ATTACK_POWER_SHARE * double(rangedPower)) : 0;
}

int32 Hunter::PetSpellDamageShare(float rangedPower)
{
    return rangedPower > 0.0f ? int32(SPELL_DAMAGE_SHARE * double(rangedPower)) : 0;
}

int32 Hunter::PetArmorShare(uint32 armor)
{
    return int32(uint64(armor) * 7 / 10);
}

int32 Hunter::PetResistanceShare(uint32 resistance)
{
    return int32(uint64(resistance) * 2 / 5);
}

int32 Hunter::PetCrit(float rangedCritPercent)
{
    return int32(rangedCritPercent);
}

uint32 Hunter::RegisterPetScaling(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<AuraAmountHook>(registry, SCALING_HEALTH_POWER, &ScalingHealthPower) ? 1 : 0;
    rows += RegisterScript<AuraAmountHook>(registry, SCALING_FIRE_FROST_NATURE, &ScalingFireFrostNature) ? 1 : 0;
    rows += RegisterScript<AuraAmountHook>(registry, SCALING_SHADOW_ARCANE_ARMOR, &ScalingShadowArcaneArmor) ? 1 : 0;
    rows += RegisterScript<AuraAmountHook>(registry, SCALING_CRIT_PENETRATION, &ScalingCritPenetration) ? 1 : 0;
    return rows;
}
