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
 * @file SpellMgrEffects.cpp
 * @brief SpellMgr's spell effect, aura and mechanic queries over a spell record.
 */

#include "Utilities/Errors.h"
#include "spells/data/SpellMgr.h"

float GetSpellMinRange(SpellRangeEntry const* range, bool friendly)
{
    if (!range)
    {
        return 0;
    }
    return (friendly ? range->RangeMin_1 : range->RangeMin_0);
}

float GetSpellMaxRange(SpellRangeEntry const* range, bool friendly)
{
    if (!range)
    {
        return 0;
    }
    return (friendly ? range->RangeMax_1 : range->RangeMax_0);
}

uint32 GetSpellRecoveryTime(SpellEntry const *spellInfo)
{
    if (SpellCooldownsEntry const* cooldowns = spellInfo->GetSpellCooldowns())
    {
        return cooldowns->RecoveryTime > cooldowns->CategoryRecoveryTime ? cooldowns->RecoveryTime : cooldowns->CategoryRecoveryTime;
    }
    return 0;
}

bool IsSpellHaveEffect(SpellEntry const* spellInfo, SpellEffects effect)
{
    for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        if (SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(SpellEffectIndex(i)))
            if (SpellEffects(effectEntry->Effect) == effect)
            {
                return true;
            }
    }
    return false;
}

bool IsAuraApplyEffect(SpellEntry const* spellInfo, SpellEffectIndex effecIdx)
{
    SpellEffectEntry const* spellEffect = spellInfo->GetSpellEffect(SpellEffectIndex(effecIdx));
    if (!spellEffect)
    {
        return false;
    }

    switch (spellEffect->Effect)
    {
        case SPELL_EFFECT_APPLY_AURA:
        case SPELL_EFFECT_APPLY_AREA_AURA_PARTY:
        case SPELL_EFFECT_APPLY_AREA_AURA_RAID:
        case SPELL_EFFECT_APPLY_AREA_AURA_PET:
        case SPELL_EFFECT_APPLY_AREA_AURA_FRIEND:
        case SPELL_EFFECT_APPLY_AREA_AURA_ENEMY:
        case SPELL_EFFECT_APPLY_AREA_AURA_OWNER:
        case SPELL_EFFECT_174:
            return true;
    }
    return false;
}

bool IsSpellAppliesAura(SpellEntry const* spellInfo, uint32 effectMask)
{
    for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
        if (effectMask & (1 << i))
            if (IsAuraApplyEffect(spellInfo, SpellEffectIndex(i)))
            {
                return true;
            }

    return false;
}

bool IsEffectHandledOnDelayedSpellLaunch(SpellEntry const* spellInfo, SpellEffectIndex effecIdx)
{
    SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(effecIdx);
    if (!effectEntry)
    {
        return false;
    }
    switch (effectEntry->Effect)
    {
        case SPELL_EFFECT_SCHOOL_DAMAGE:
        case SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL:
        case SPELL_EFFECT_WEAPON_PERCENT_DAMAGE:
        case SPELL_EFFECT_WEAPON_DAMAGE:
        case SPELL_EFFECT_NORMALIZED_WEAPON_DMG:
            return true;
        default:
            return false;
    }
}

bool IsPeriodicRegenerateEffect(SpellEntry const* spellInfo, SpellEffectIndex effecIdx)
{
    SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(effecIdx);
    if (!effectEntry)
    {
        return false;
    }

    switch (AuraType(effectEntry->EffectAura))
    {
        case SPELL_AURA_PERIODIC_ENERGIZE:
        case SPELL_AURA_PERIODIC_HEAL:
        case SPELL_AURA_PERIODIC_HEALTH_FUNNEL:
            return true;
        default:
            return false;
    }
}

bool IsSpellHaveAura(SpellEntry const* spellInfo, AuraType aura, uint32 effectMask)
{
    for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
        if (effectMask & (1 << i))
            if (SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(SpellEffectIndex(i)))
                if (AuraType(effectEntry->EffectAura) == aura)
                {
                    return true;
                }
    return false;
}

bool IsSpellLastAuraEffect(SpellEntry const* spellInfo, SpellEffectIndex effecIdx)
{
    for (int i = effecIdx + 1; i < MAX_EFFECT_INDEX; ++i)
    {
        if (SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(SpellEffectIndex(i)))
            if (effectEntry->EffectAura)
            {
                return false;
            }
    }

    return true;
}

bool IsExplicitDiscoverySpell(SpellEntry const* spellInfo)
{
    SpellEffectEntry const* spellEffect0 = spellInfo->GetSpellEffect(EFFECT_INDEX_0);
    SpellEffectEntry const* spellEffect1 = spellInfo->GetSpellEffect(EFFECT_INDEX_1);
    return ((spellEffect0 && (spellEffect0->Effect == SPELL_EFFECT_CREATE_RANDOM_ITEM ||
        spellEffect0->Effect == SPELL_EFFECT_CREATE_ITEM_2) &&
        (spellEffect1 && spellEffect1->Effect == SPELL_EFFECT_SCRIPT_EFFECT)) ||
        spellInfo->ID == 64323);                         // Book of Glyph Mastery (Effect0==SPELL_EFFECT_SCRIPT_EFFECT without any other data)
}

bool IsLootCraftingSpell(SpellEntry const* spellInfo)
{
    SpellEffectEntry const* spellEffect0 = spellInfo->GetSpellEffect(EFFECT_INDEX_0);
    if (!spellEffect0)
    {
        return false;
    }

    SpellTotemsEntry const* totems = spellInfo->GetSpellTotems();

    return ((spellEffect0->Effect == SPELL_EFFECT_CREATE_RANDOM_ITEM) ||
        // different random cards from Inscription (121==Virtuoso Inking Set category) or without explicit item or explicit spells
        ((spellEffect0->Effect == SPELL_EFFECT_CREATE_ITEM_2) && ((totems && totems->RequiredTotemCategoryID[0] != 0) || (spellEffect0->EffectItemType == 0))) ||
        (spellInfo->ID == 62941));
}

bool IsPassiveSpellStackableWithRanks(SpellEntry const* spellProto)
{
    MANGOS_ASSERT(IsPassiveSpell(spellProto));
    return !IsSpellHaveEffect(spellProto, SPELL_EFFECT_APPLY_AURA);
}

bool IsSpellRemoveAllMovementAndControlLossEffects(SpellEntry const* spellProto)
{
    SpellEffectEntry const* spellEffect0 = spellProto->GetSpellEffect(EFFECT_INDEX_0);
    if (!spellEffect0)
    {
        return false;
    }

    return spellEffect0->EffectAura == SPELL_AURA_MECHANIC_IMMUNITY &&
        spellEffect0->EffectMiscValue_0 == 1 &&
        spellProto->GetEffectApplyAuraNameByIndex(EFFECT_INDEX_1) == SPELL_AURA_NONE &&
        spellProto->GetEffectApplyAuraNameByIndex(EFFECT_INDEX_2) == SPELL_AURA_NONE &&
        spellProto->HasAttribute(SPELL_ATTR_EX_DISPEL_AURAS_ON_IMMUNITY)/* && -- all above selected spells have SPELL_ATTR_EX5_* mask
        ((spellProto->AttributesEx5 &
            (SPELL_ATTR_EX5_USABLE_WHILE_CONFUSED|SPELL_ATTR_EX5_USABLE_WHILE_FEARED|SPELL_ATTR_EX5_USABLE_WHILE_STUNNED)) ==
            (SPELL_ATTR_EX5_USABLE_WHILE_CONFUSED|SPELL_ATTR_EX5_USABLE_WHILE_FEARED|SPELL_ATTR_EX5_USABLE_WHILE_STUNNED))*/;
}

bool IsNeedCastSpellAtFormApply(SpellEntry const* spellInfo, ShapeshiftForm form)
{
    if ((!spellInfo->HasAttribute(SPELL_ATTR_PASSIVE) && !spellInfo->HasAttribute(SPELL_ATTR_UNK7)) || !form)
    {
        return false;
    }

    SpellShapeshiftEntry const* shapeShift = spellInfo->GetSpellShapeshift();
    if (!shapeShift)
    {
        return false;
    }

    // passive spells with SPELL_ATTR_EX2_NOT_NEED_SHAPESHIFT are already active without shapeshift, do no recast!
    return (shapeShift->ShapeshiftMask_0 & (1<<(form-1)) && !(spellInfo->AttributesExB & SPELL_ATTR_EX2_NOT_NEED_SHAPESHIFT));
}

uint32 GetSpellMechanicMask(SpellEntry const* spellInfo, uint32 effectMask)
{
    uint32 mask = 0;
    if (uint32 mech = spellInfo->GetMechanic())
    {
        mask |= 1 << (mech - 1);
    }

    for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        if (!(effectMask & (1 << i)))
        {
            continue;
        }

        SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(SpellEffectIndex(i));
        if (!effectEntry)
        {
            continue;
        }

        if (effectEntry->EffectMechanic)
        {
            mask |= 1 << (effectEntry->EffectMechanic - 1);
        }
    }

    return mask;
}

uint32 GetAllSpellMechanicMask(SpellEntry const* spellInfo)
{
    SpellCategoriesEntry const* spellCategory = spellInfo->GetSpellCategories();
    uint32 mask = 0;
    if (spellCategory && spellCategory->Mechanic)
    {
        mask |= 1 << (spellCategory->Mechanic - 1);
    }

    for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(SpellEffectIndex(i));
        if (effectEntry && effectEntry->EffectMechanic)
        {
            mask |= 1 << (effectEntry->EffectMechanic-1);
        }
    }

    return mask;
}

Mechanics GetEffectMechanic(SpellEntry const* spellInfo, SpellEffectIndex effect)
{
    SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(SpellEffectIndex(effect));
    if (effectEntry && effectEntry->EffectMechanic)
    {
        return Mechanics(effectEntry->EffectMechanic);
    }
    SpellCategoriesEntry const* spellCategory = spellInfo->GetSpellCategories();
    if (spellCategory && spellCategory->Mechanic)
    {
        return Mechanics(spellCategory->Mechanic);
    }
    return MECHANIC_NONE;
}

bool IsBleedingHit(SpellEntry const* spellInfo)
{
    for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        SpellEffectEntry const* effectEntry = spellInfo->GetSpellEffect(SpellEffectIndex(i));
        if (effectEntry && effectEntry->Effect == SPELL_EFFECT_SCHOOL_DAMAGE &&
            GetEffectMechanic(spellInfo, SpellEffectIndex(i)) == MECHANIC_BLEED)
        {
            return true;
        }
    }
    return false;
}

uint32 GetDispellMask(DispelType dispel)
{
    // If dispell all
    if (dispel == DISPEL_ALL)
    {
        return DISPEL_ALL_MASK;
    }
    else
    {
        return (1 << dispel);
    }
}
