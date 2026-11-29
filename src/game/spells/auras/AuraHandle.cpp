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

#include "spells/SpellScriptHooks.h"
#include "spells/auras/SpellAuras.h"

namespace
{
    /// Whether `target`'s holder map holds `holder`.
    bool HeldBy(Unit const& target, SpellAuraHolder const& holder)
    {
        Unit::SpellAuraHolderConstBounds bounds = target.GetSpellAuraHolderBounds(holder.GetId());
        for (Unit::SpellAuraHolderMap::const_iterator itr = bounds.first; itr != bounds.second; ++itr)
        {
            if (itr->second == &holder)
            {
                return true;
            }
        }
        return false;
    }
}

uint32 AuraHandle::Charges() const
{
    return m_holder.GetAuraCharges();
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

void AuraHandle::SetAmountBeforeDone(SpellEffectIndex eff, int32 amount)
{
    if (Aura* aura = m_holder.GetAuraByEffectIndex(eff))
    {
        aura->SetTickAmountBeforeDone(amount);
    }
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
    target->RemoveSingleAuraFromSpellAuraHolder(&m_holder, eff);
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
    int32 const whole = m_holder.GetAuraMaxDuration();
    if (ms <= 0 || left < 0 || whole < 0 || m_holder.IsPermanent())
    {
        return;
    }
    int32 const room = whole > left ? whole - left : 0;
    int32 const added = ms < room ? ms : room;
    if (added <= 0)
    {
        return;
    }
    m_holder.SetAuraDuration(left + added);
    m_holder.SendAuraUpdate(false);
}
