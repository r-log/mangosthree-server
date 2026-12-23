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

#include "spells/classes/shaman/enhancement/FlametongueWeapon.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "entities/item/Item.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <cstdint>
#include <vector>

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Flametongue Weapon (8024): effect 0 enchants the weapon (enchantment 5), effect 1 holds the damage of a hit (a
    /// scaled value). The enchantment's equip spell is 10400, the proc holder, and Flametongue Attack (10444) is the
    /// school damage a hit casts.
    uint32 const FLAMETONGUE_WEAPON = 8024;
    uint32 const FLAMETONGUE_PASSIVE = 10400;
    uint32 const FLAMETONGUE_ATTACK = 10444;
    uint32 const FLAMETONGUE_ENCHANTMENT = 5;

    /// The page of the melee tree among a shaman's three talent trees (Elemental, Enhancement, Restoration).
    uint32 const MELEE_TREE_PAGE = 1;

    /// 0.1253 x speed / 4 of the power: see Shaman::FlametongueCoefficient.
    float const POWER_COEFFICIENT = 0.1253f;

    /// 10400 effect 0: the proc of the imbue (the holder's other effects are its damage and crit auras). The hit's
    /// weapon is the one of the swinging hand, which must hold the enchantment: a swing of the other hand deals nothing
    /// when only one hand is imbued, and each hand's own speed sets its own hit. Each imbued weapon holds its own copy
    /// of the equip spell (passive holders of two items stand side by side), so the swinging weapon must also be this
    /// holder's cast item. A player's proc only; it casts
    /// Flametongue Attack at the victim for the hit's amount and ends the proc.
    ProcOutcome FlametongueProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        if (ctx.caster.GetTypeId() != TYPEID_PLAYER || !ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        Item* weapon = ctx.caster.GetWeaponForAttack(Shaman::FlametongueHand(ctx.procFlag), true, true);
        if (!weapon || weapon != ctx.CastItem() ||
            weapon->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT) != FLAMETONGUE_ENCHANTMENT)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        SpellEntry const* imbue = sSpellStore.LookupEntry(FLAMETONGUE_WEAPON);
        SpellEffectEntry const* damageEffect = imbue ? imbue->GetSpellEffect(EFFECT_INDEX_1) : NULL;
        if (!damageEffect)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        // The effect's own points, as a cast passes them (the scaled value takes none).
        int32 points = damageEffect->EffectBasePoints;
        int32 const scaledBase = ctx.caster.Combat().CalculateSpellDamage(ctx.victim, imbue, EFFECT_INDEX_1, &points);
        int32 const power = Shaman::FlametongueUsesAttackPower(ctx.caster)
            ? int32(ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK))
            : ctx.caster.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE);
        int32 const hit = Shaman::FlametongueHit(weapon->GetProto()->Delay, scaledBase, power);
        if (hit <= 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { hit, 0, 0 };
        return ProcOutcome::Return(ctx.CastTriggered(*ctx.victim, FLAMETONGUE_ATTACK, basePoints) ? SPELL_AURA_PROC_OK
                                                                                                     : SPELL_AURA_PROC_FAILED);
    }

    /// 10400, at the call before the holder is added: when a holder of 10400 that stands on him still holds the damage
    /// percent (effect 1; the other imbued weapon's whole holder: an item's own holder is taken off when its enchantment
    /// goes, and the new holder is not on him yet), the new holder keeps the effects Shaman::FlametongueSecondHolderKeeps
    /// names and loses the others: the second imbue adds its weapon's hits only, and the damage percent and the crit are
    /// not added twice. A holder already stripped does not strip the next: a re-imbued weapon beside it takes them all.
    SpellHandlerOutcome<void> FlametongueSecondHolder(AuraApplyContext& ctx)
    {
        if (ctx.real || !ctx.target.Auras().HasAura(FLAMETONGUE_PASSIVE, EFFECT_INDEX_1))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            SpellEffectIndex const eff = SpellEffectIndex(i);
            if (!Shaman::FlametongueSecondHolderKeeps(eff) && ctx.aura.HasEffect(eff))
            {
                ctx.aura.RemoveEffect(eff);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterFlametongueWeapon(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<OnProcHook>(registry, FLAMETONGUE_PASSIVE, &FlametongueProc) ? 1 : 0;
    rows += RegisterScript<AuraApplyHook>(registry, FLAMETONGUE_PASSIVE, &FlametongueSecondHolder) ? 1 : 0;
    return rows;
}

bool Shaman::FlametongueSecondHolderKeeps(SpellEffectIndex eff)
{
    return eff == EFFECT_INDEX_0;
}

float Shaman::FlametongueCoefficient()
{
    return POWER_COEFFICIENT;
}

int32 Shaman::FlametongueHit(uint32 delayMs, int32 scaledBase, int32 power)
{
    double const seconds = double(delayMs) / 1000.0;
    double const hit = double(scaledBase) * seconds / 100.0 + double(POWER_COEFFICIENT) * (seconds / 4.0) * double(power);
    if (delayMs == 0 || hit < 1.0)
    {
        return 0;
    }
    return hit >= double(INT32_MAX) ? INT32_MAX : int32(hit);
}

WeaponAttackType Shaman::FlametongueHand(uint32 procFlag)
{
    return (procFlag & PROC_FLAG_SUCCESSFUL_OFFHAND_HIT) ? OFF_ATTACK : BASE_ATTACK;
}

bool Shaman::FlametongueUsesAttackPower(Unit const& owner)
{
    if (owner.getClass() != CLASS_SHAMAN)
    {
        return false;
    }
    std::vector<uint32> const* mastery = GetTalentTreeMasterySpells(GetTalentTabPages(CLASS_SHAMAN)[MELEE_TREE_PAGE]);
    if (!mastery)
    {
        return false;
    }
    for (uint32 spell : *mastery)
    {
        if (owner.Auras().HasAura(spell))
        {
            return true;
        }
    }
    return false;
}
