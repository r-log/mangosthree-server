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

#include "spells/classes/shaman/enhancement/WindfuryWeapon.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "entities/item/Item.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Windfury Weapon (8232): effect 0 enchants the weapon (enchantment 283), effect 1 holds the bonus attack power (a
    /// scaled value). The enchantment's equip spell is 33757, the proc holder; Windfury Attack is 25504 (main hand) and
    /// 33750 (off hand).
    uint32 const WINDFURY_WEAPON = 8232;
    uint32 const WINDFURY_PASSIVE = 33757;
    uint32 const WINDFURY_ATTACK_MAIN_HAND = 25504;
    uint32 const WINDFURY_ATTACK_OFF_HAND = 33750;
    uint32 const WINDFURY_ENCHANTMENT = 283;

    /// 8232's text: "triggering three extra attacks".
    uint32 const EXTRA_ATTACKS = 3;

    /// Totem of Splintering (60764): "increases the attack power bonus on Windfury Weapon attacks"; its effect 0 holds
    /// the amount.
    uint32 const TOTEM_OF_SPLINTERING = 60764;

    /// 33757 effect 0: the proc of the imbue. The swinging hand's weapon must hold the enchantment, so a swing of the
    /// other hand does not proc a main hand imbue; each imbued weapon holds its own copy of the equip spell (passive
    /// holders of two items stand side by side), so the swinging weapon must also be this holder's cast item. The
    /// proc's cooldown (3 seconds) is shared by the two hands, stored on the hand's attack spell by the last of the
    /// three attacks, and a proc that finds it running ends at once. A player's proc only. It casts the hand's Windfury
    /// Attack at the victim three times with the bonus damage, then ends the proc.
    ProcOutcome WindfuryProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        if (ctx.caster.GetTypeId() != TYPEID_PLAYER || !ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        WeaponAttackType const hand = Shaman::WindfuryHand(ctx.procFlag);
        Item* weapon = ctx.caster.GetWeaponForAttack(hand, true, true);
        if (!weapon || weapon != ctx.CastItem() ||
            weapon->GetEnchantmentId(TEMP_ENCHANTMENT_SLOT) != WINDFURY_ENCHANTMENT)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (ctx.cooldown && (ctx.OnCooldown(WINDFURY_ATTACK_MAIN_HAND) || ctx.OnCooldown(WINDFURY_ATTACK_OFF_HAND)))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        SpellEntry const* imbue = sSpellStore.LookupEntry(WINDFURY_WEAPON);
        SpellEffectEntry const* bonusEffect = imbue ? imbue->GetSpellEffect(EFFECT_INDEX_1) : NULL;
        if (!bonusEffect)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        // The effect's own points, as a cast passes them (the scaled value takes none).
        int32 points = bonusEffect->EffectBasePoints;
        int32 bonusAttackPower = ctx.caster.Combat().CalculateSpellDamage(ctx.victim, imbue, EFFECT_INDEX_1, &points);
        if (SpellAuraHolder* splintering = ctx.caster.Auras().GetSpellAuraHolder(TOTEM_OF_SPLINTERING))
        {
            bonusAttackPower += AuraHandle(*splintering).Amount(EFFECT_INDEX_0);
        }

        bool const offHand = hand == OFF_ATTACK;
        uint32 const attack = Shaman::WindfuryAttackSpell(offHand);
        int32 const bonus = Shaman::WindfuryBonusDamage(bonusAttackPower, ctx.caster.GetAttackTime(hand));
        int32 const basePoints[MAX_EFFECT_INDEX] = { bonus, 0, 0 };
        // The proc's cooldown is stored on the attack spell with the last attack: OnProcContext::CastTriggered refuses a
        // spell whose proc cooldown runs, so a cooldown stored by the first attack would refuse the other two.
        uint32 const procCooldown = ctx.cooldown;
        uint32 const attacks = Shaman::WindfuryAttackCount();
        uint32 cast = 0;
        for (uint32 i = 0; i < attacks; ++i)
        {
            ctx.cooldown = i + 1 == attacks ? procCooldown : 0;
            if (!ctx.CastTriggered(*ctx.victim, attack, basePoints))
            {
                break;
            }
            ++cast;
        }
        return ProcOutcome::Return(cast ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Shaman::RegisterWindfuryWeapon(SpellHandlerRegistry& registry)
{
    return RegisterScript<OnProcHook>(registry, WINDFURY_PASSIVE, &WindfuryProc) ? 1 : 0;
}

uint32 Shaman::WindfuryAttackCount()
{
    return EXTRA_ATTACKS;
}

int32 Shaman::WindfuryBonusDamage(int32 bonusAttackPower, uint32 attackTimeMs)
{
    return int32(float(bonusAttackPower) / 14.0f * float(attackTimeMs) / 1000.0f);
}

uint32 Shaman::WindfuryAttackSpell(bool offHand)
{
    return offHand ? WINDFURY_ATTACK_OFF_HAND : WINDFURY_ATTACK_MAIN_HAND;
}

WeaponAttackType Shaman::WindfuryHand(uint32 procFlag)
{
    return (procFlag & PROC_FLAG_SUCCESSFUL_OFFHAND_HIT) ? OFF_ATTACK : BASE_ATTACK;
}
