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

#include "spells/hooks/AuraHandle.h"
#include "combat/DamageWindow.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/auras/SpellAuras.h"
#include "spells/auras/StackRenewal.h"
#include "spells/PeriodicTiming.h"
#include "spells/pipeline/SpellRules.h"

#include <memory>

namespace
{
    /// Whether `target`'s holder map holds `holder`.
    bool HeldBy(Unit const& target, SpellAuraHolder const& holder)
    {
        UnitAuras::SpellAuraHolderConstBounds bounds = target.Auras().GetSpellAuraHolderBounds(holder.GetId());
        for (UnitAuras::SpellAuraHolderMap::const_iterator itr = bounds.first; itr != bounds.second; ++itr)
        {
            if (itr->second == &holder)
            {
                return true;
            }
        }
        return false;
    }

    /// Makes `holder`'s time left and maximum the whole duration a new holder of its spell gets for its caster now,
    /// plus the time to the due tick, which stays. True when the clients are still to be told; false for a holder that
    /// does not run out, and for one with no caster or no such duration, which is refreshed to its maximum and sent.
    bool SetWholeDuration(SpellAuraHolder& holder)
    {
        int32 const left = holder.GetAuraDuration();
        int32 const kept = holder.GetAuraMaxDuration();
        if (left < 0 || kept < 0 || holder.IsPermanent())
        {
            return false;
        }

        // the whole duration a new holder of the spell gets for its caster now, as the holder's constructor makes it
        Unit* const caster = holder.GetCaster();
        int32 const whole = caster ? CalculateSpellDuration(holder.GetSpellProto(), caster) : 0;
        if (!caster || !holder.GetTarget() || whole <= 0)
        {
            holder.RefreshHolder();
            return false;
        }

        // the time to the next tick of each periodic aura, and the first of them as the time the whole duration is
        // lengthened by (CarryPeriodicTimers: only a due tick within the aura's own period is carried)
        int32 carry = 0;
        for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            Aura* aura = holder.GetAuraByEffectIndex(SpellEffectIndex(i));
            if (!aura || !aura->GetModifier()->periodictime || !aura->IsPeriodic())
            {
                continue;
            }
            int32 const timeToNextTick = aura->GetPeriodicTimer();
            if (timeToNextTick <= 0 || timeToNextTick > int32(aura->GetModifier()->periodictime))
            {
                continue;
            }
            aura->CarryTickTimer(timeToNextTick);
            if (!carry)
            {
                carry = timeToNextTick;
            }
        }
        holder.SetAuraMaxDuration(whole + carry);
        holder.SetCarriedDuration(carry);
        holder.SetAuraDuration(whole + carry);
        return true;
    }
}

void Spells::SetRenewedMaxDuration(SpellAuraHolder& holder, Unit const& caster)
{
    SpellEntry const* const spell = holder.GetSpellProto();
    if (!spell->GetStackAmount() || holder.IsPermanent() || holder.GetAuraMaxDuration() <= 0)
    {
        return;
    }

    uint32 effectMask = 0;
    Aura const* periodic = NULL;
    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        Aura const* aura = holder.GetAuraByEffectIndex(SpellEffectIndex(i));
        if (!aura)
        {
            continue;
        }
        effectMask |= 1 << i;
        if (!periodic && aura->IsPeriodic() && aura->GetModifier()->periodictime)
        {
            periodic = aura;
        }
    }
    if (!periodic)
    {
        return;
    }

    int32 const whole = holder.GetTarget()->Auras().CalculateAuraDuration(
        spell, effectMask, CalculateSpellDuration(spell, &caster), &caster);
    if (whole > 0)
    {
        // a tick still due from a longer period, left running by a renewal under more haste, is kept too
        int32 const timer = periodic->GetPeriodicTimer();
        int32 const period = int32(periodic->GetModifier()->periodictime);
        int32 const renewed = Spells::RenewedDuration(whole, timer > period ? timer + 1 : period, timer);
        holder.SetAuraMaxDuration(renewed);
        holder.SetCarriedDuration(renewed - whole);
    }
}

bool AuraHandle::Stolen() const
{
    return m_holder.IsStolen();
}

uint32 AuraHandle::Charges() const
{
    return m_holder.GetAuraCharges();
}

void AuraHandle::SetCharges(uint32 charges)
{
    if (charges)
    {
        m_holder.SetAuraCharges(charges);
    }
}

bool AuraHandle::DropCharge()
{
    return m_holder.DropAuraCharge();
}

int32 AuraHandle::Amount(SpellEffectIndex eff) const
{
    Aura const* aura = m_holder.GetAuraByEffectIndex(eff);
    return aura ? aura->GetModifier()->m_amount : 0;
}

float AuraHandle::ExactAmount(SpellEffectIndex eff) const
{
    Aura const* aura = m_holder.GetAuraByEffectIndex(eff);
    return aura ? aura->ExactAmount() : 0.0f;
}

Aura* AuraHandle::Effect(SpellEffectIndex eff) const
{
    return m_holder.GetAuraByEffectIndex(eff);
}

bool AuraHandle::HasEffect(SpellEffectIndex eff) const
{
    return m_holder.GetAuraByEffectIndex(eff) != NULL;
}

void AuraHandle::SetAmount(SpellEffectIndex eff, int32 amount)
{
    Aura* aura = m_holder.GetAuraByEffectIndex(eff);
    if (!aura || aura->GetModifier()->m_amount == amount)
    {
        return;
    }
    aura->GetModifier()->m_amount = amount;
    if (m_holder.GetAuraFlags() & AFLAG_EFFECT_AMOUNT_SEND)
    {
        m_holder.SendAuraUpdate(false);
    }
}

void AuraHandle::SetExactAmount(SpellEffectIndex eff, float amount)
{
    if (Aura* aura = m_holder.GetAuraByEffectIndex(eff))
    {
        aura->RelistModifierValue(amount);
    }
}

void AuraHandle::ChangeAmount(SpellEffectIndex eff, int32 amount)
{
    Aura* aura = m_holder.GetAuraByEffectIndex(eff);
    if (!aura || aura->GetModifier()->m_amount == amount)
    {
        return;
    }

    Unit* const target = m_holder.GetTarget();
    if (!target || m_holder.GetState() != SPELLAURAHOLDER_STATE_READY)
    {
        // a holder that is not applied yet takes the amount when it is
        aura->GetModifier()->m_amount = amount;
        return;
    }

    // an aura that changes a maximum clamps the current value while it is off: the unit's health and powers, as they
    // were, are put back after it is on again (up to the new maximum)
    uint32 const health = target->GetHealth();
    uint32 powers[MAX_POWERS];
    for (uint32 power = 0; power < MAX_POWERS; ++power)
    {
        powers[power] = target->GetPower(Powers(power));
    }

    aura->ApplyModifier(false, false);
    aura->GetModifier()->m_amount = amount;
    aura->ApplyModifier(true, false);

    if (target->IsAlive() && target->GetHealth() < health)
    {
        target->SetHealth(health);
    }
    for (uint32 power = 0; power < MAX_POWERS; ++power)
    {
        if (target->GetPower(Powers(power)) < powers[power])
        {
            target->SetPower(Powers(power), int32(powers[power]));
        }
    }

    if (m_holder.GetAuraFlags() & AFLAG_EFFECT_AMOUNT_SEND)
    {
        m_holder.SendAuraUpdate(false);
    }
}

void AuraHandle::SetAmountBeforeDone(SpellEffectIndex eff, int32 amount)
{
    if (Aura* aura = m_holder.GetAuraByEffectIndex(eff))
    {
        aura->SetTickAmountBeforeDone(amount);
    }
}

void AuraHandle::Remove(AuraRemoveMode mode)
{
    if (Unit* target = m_holder.GetTarget())
    {
        target->Auras().RemoveSpellAuraHolder(&m_holder, mode);
    }
}

Combat::DamageWindow& AuraHandle::DamageRecord(uint32 keepMs)
{
    if (!m_holder.m_damageWindow)
    {
        m_holder.m_damageWindow = std::make_shared<Combat::DamageWindow>(keepMs);
    }
    return *m_holder.m_damageWindow;
}

uint32 AuraHandle::Stacks() const
{
    return m_holder.GetStackAmount();
}

void AuraHandle::SetStacks(uint32 stacks)
{
    if (stacks)
    {
        m_holder.SetStackAmount(stacks);
    }
}

void AuraHandle::CarryTickTimersOf(uint32 spellId)
{
    Unit* target = m_holder.GetTarget();
    SpellAuraHolder* previous = target ? target->Auras().GetSpellAuraHolder(spellId, m_holder.GetCasterGuid()) : NULL;
    if (!previous)
    {
        return;
    }
    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        Aura* aura = m_holder.GetAuraByEffectIndex(SpellEffectIndex(i));
        Aura* old = previous->GetAuraByEffectIndex(SpellEffectIndex(i));
        if (!aura || !old || !aura->GetModifier()->periodictime || !old->IsPeriodic())
        {
            continue;
        }
        int32 const left = old->GetPeriodicTimer();
        if (left > 0 && left <= int32(old->GetModifier()->periodictime))
        {
            aura->CarryTickTimer(left);
        }
    }
}

void AuraHandle::RemoveEffect(SpellEffectIndex eff)
{
    Aura* aura = m_holder.GetAuraByEffectIndex(eff);
    Unit* target = m_holder.GetTarget();
    if (!aura || !target || aura->IsLastAuraOnHolder())
    {
        return;
    }
    if (!HeldBy(*target, m_holder))
    {
        m_holder.RemoveAura(eff);
        delete aura;
        return;
    }
    target->Auras().RemoveSingleAuraFromSpellAuraHolder(&m_holder, eff);
    m_holder.SendAuraUpdate(false);
}

void AuraHandle::CapStacks(uint32 stacks)
{
    m_holder.SetStackCap(stacks);
}

void AuraHandle::Expire()
{
    m_holder.SetAuraDuration(0);
}

int32& AuraHandle::ScriptWord(SpellEffectIndex eff)
{
    return m_holder.ScriptWord(eff);
}

AuraRemoveMode AuraHandle::RemoveMode() const
{
    return m_holder.GetRemoveMode();
}

ObjectGuid AuraHandle::CasterGuid() const
{
    return m_holder.GetCasterGuid();
}

Unit* AuraHandle::Caster() const
{
    return m_holder.GetCaster();
}

int32 AuraHandle::Duration() const
{
    return m_holder.GetAuraDuration();
}

int32 AuraHandle::MaxDuration() const
{
    return m_holder.GetAuraMaxDuration();
}

int32 AuraHandle::Period(SpellEffectIndex eff) const
{
    Aura const* aura = m_holder.GetAuraByEffectIndex(eff);
    return aura ? int32(aura->GetModifier()->periodictime) : 0;
}

uint32 AuraHandle::Ticks(SpellEffectIndex eff) const
{
    Aura const* aura = m_holder.GetAuraByEffectIndex(eff);
    return aura ? aura->GetAuraTicks() : 0;
}

void AuraHandle::Prolong(int32 ms)
{
    int32 const left = m_holder.GetAuraDuration();
    int32 const kept = m_holder.GetAuraMaxDuration();
    if (ms <= 0 || left < 0 || kept < 0 || m_holder.IsPermanent())
    {
        return;
    }

    // the whole duration a new holder of the spell gets for its caster now, as Refresh reckons it; a holder whose caster
    // is gone (or that has no target yet), or whose spell has no duration for him, is lengthened up to its own maximum
    // and takes no carry
    SpellEntry const* const spell = m_holder.GetSpellProto();
    Unit* const caster = m_holder.GetTarget() ? m_holder.GetCaster() : NULL;
    int32 whole = caster ? CalculateSpellDuration(spell, caster) : 0;
    bool const fromCaster = whole > 0;
    if (!fromCaster)
    {
        whole = kept;
    }

    // the time to the next tick of the first periodic aura (as Refresh's carry: only a tick due within the aura's own
    // period counts), so the last tick, which would fall past the whole duration, is not lost
    int32 timeToNextTick = 0;
    for (int32 i = 0; fromCaster && i < MAX_EFFECT_INDEX; ++i)
    {
        Aura const* aura = m_holder.GetAuraByEffectIndex(SpellEffectIndex(i));
        if (!aura || !aura->GetModifier()->periodictime || !aura->IsPeriodic())
        {
            continue;
        }
        int32 const timer = aura->GetPeriodicTimer();
        if (timer > 0 && timer <= int32(aura->GetModifier()->periodictime))
        {
            timeToNextTick = timer;
            break;
        }
    }

    int32 const room = whole + timeToNextTick > left ? whole + timeToNextTick - left : 0;
    int32 const added = ms < room ? ms : room;
    if (added <= 0)
    {
        return;
    }
    m_holder.SetAuraDuration(left + added);
    if (left + added > kept)
    {
        m_holder.SetAuraMaxDuration(left + added);
    }
    m_holder.RebaseTicks();
    m_holder.SendAuraUpdate(false);
}

void AuraHandle::Lengthen(int32 ms)
{
    int32 const left = m_holder.GetAuraDuration();
    int32 const whole = m_holder.GetAuraMaxDuration();
    if (ms <= 0 || left < 0 || whole < 0 || m_holder.IsPermanent())
    {
        return;
    }
    int32 const carried = m_holder.GetCarriedDuration();
    m_holder.SetAuraMaxDuration(whole + ms);
    m_holder.SetCarriedDuration(carried);
    m_holder.SetAuraDuration(left + ms);
    Unit* const target = m_holder.GetTarget();
    if (target && HeldBy(*target, m_holder))
    {
        m_holder.SendAuraUpdate(false);
    }
}

void AuraHandle::ResetDuration()
{
    // the duration it has without the tick carried into it, and the tick due now on top of that. An aura in use is
    // dealing its own tick (or being applied): nothing of it is due
    int32 carry = 0;
    for (int32 i = 0; !carry && i < MAX_EFFECT_INDEX; ++i)
    {
        Aura const* aura = m_holder.GetAuraByEffectIndex(SpellEffectIndex(i));
        if (!aura || !aura->GetModifier()->periodictime || !aura->IsPeriodic() || aura->IsInUse())
        {
            continue;
        }
        int32 const timer = aura->GetPeriodicTimer();
        carry = Spells::RenewedDuration(0, int32(aura->GetModifier()->periodictime), timer);
    }

    int32 const kept = m_holder.GetAuraMaxDuration();
    if (kept > 0 && !m_holder.IsPermanent())
    {
        int32 const whole = kept - m_holder.GetCarriedDuration();
        m_holder.SetAuraMaxDuration(whole + carry);
        m_holder.SetCarriedDuration(carry);
    }
    m_holder.RefreshHolder();
    m_holder.RebaseTicks();
}

void AuraHandle::SetDuration(int32 ms)
{
    m_holder.SetAuraMaxDuration(ms);
    m_holder.RefreshHolder();
    m_holder.RebaseTicks();
}

void AuraHandle::RestartDuration()
{
    if (SetWholeDuration(m_holder))
    {
        m_holder.RebaseTicks();
        m_holder.SendAuraUpdate(false);
    }
}

void AuraHandle::Refresh()
{
    if (!SetWholeDuration(m_holder))
    {
        return;
    }

    SpellEntry const* const spell = m_holder.GetSpellProto();
    Unit* const caster = m_holder.GetCaster();
    Unit* const target = m_holder.GetTarget();

    // the holder a new one of the spell would be, never added to a unit: its auras are made as a re-application makes
    // them (the effect's value with the caster's modifiers, the aura amount hook, the caster's haste on the period)
    SpellAuraHolder* const made = CreateSpellAuraHolder(spell, target, caster);
    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        Aura* aura = m_holder.GetAuraByEffectIndex(SpellEffectIndex(i));
        if (!aura || !aura->GetModifier()->periodictime)
        {
            continue;
        }
        int32 basePoints = aura->GetBasePoints();
        Aura* fresh = CreateAura(spell, SpellEffectIndex(i), &basePoints, made, target, caster);
        made->AddAura(fresh, SpellEffectIndex(i));
        aura->GetModifier()->periodictime = fresh->GetModifier()->periodictime;

        // a periodic damage aura takes the caster's done-side step at its apply, once, on the amount its constructor made
        if (aura->GetModifier()->m_auraname != SPELL_AURA_PERIODIC_DAMAGE)
        {
            continue;
        }
        uint32 const stacks = m_holder.GetStackAmount();
        int32 const oneStack = fresh->GetModifier()->m_amount / int32(made->GetStackAmount() ? made->GetStackAmount() : 1);
        int32 const beforeDone = oneStack * int32(stacks);
        uint32 done;
        uint32 const dmgClass = spell->GetDmgClass();
        if (dmgClass == SPELL_DAMAGE_CLASS_NONE || dmgClass == SPELL_DAMAGE_CLASS_MAGIC)
        {
            done = caster->Combat().SpellDamageBonusDone(target, spell, uint32(beforeDone), DOT, stacks);
        }
        else
        {
            done = caster->Combat().MeleeDamageBonusDone(target, uint32(beforeDone), GetWeaponAttackType(spell), spell, DOT, stacks);
        }
        aura->SetTickAmountBeforeDone(beforeDone);
        aura->ChangeAmount(int32(done), false);
    }
    delete made;

    m_holder.RebaseTicks();
    m_holder.SendAuraUpdate(false);
}
