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

#include "spells/SpellScriptQueries.h"
#include "data/dbc/DBCStores.h"
#include "spells/auras/SpellAuras.h"
#include "combat/SpellBonus.h"
#include "combat/WeaponDamage.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/DamageTables.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/data/tables/SummonPetTables.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/handlers/UnitSpellBonusHandlers.h"
#include "entities/unit/UnitAuras.h"

#include <algorithm>
#include <cmath>

size_t FindPeriodicDamage(Unit const& target, ObjectGuid const& caster, uint32 const* spellIds, size_t count,
                          std::vector<PeriodicDamageView>& out)
{
    out.clear();
    for (size_t i = 0; i < count; ++i)
    {
        UnitAuras::SpellAuraHolderConstBounds const bounds = target.Auras().GetSpellAuraHolderBounds(spellIds[i]);
        for (UnitAuras::SpellAuraHolderMap::const_iterator itr = bounds.first; itr != bounds.second; ++itr)
        {
            SpellAuraHolder const* holder = itr->second;
            if (holder->IsDeleted() || holder->GetCasterGuid() != caster)
            {
                continue;
            }
            for (int32 eff = 0; eff < MAX_EFFECT_INDEX; ++eff)
            {
                Aura const* aura = holder->GetAuraByEffectIndex(SpellEffectIndex(eff));
                if (!aura || aura->GetModifier()->m_auraname != SPELL_AURA_PERIODIC_DAMAGE)
                {
                    continue;
                }
                uint32 const maxTicks = aura->GetAuraMaxTicks();
                uint32 const ticksDone = aura->GetAuraTicks();

                PeriodicDamageView view;
                view.spellId = spellIds[i];
                view.effIndex = SpellEffectIndex(eff);
                view.amount = aura->GetModifier()->m_amount;
                view.periodMs = aura->GetModifier()->periodictime;
                view.remainingMs = holder->GetAuraDuration();
                view.remainingTicks = maxTicks > ticksDone ? maxTicks - ticksDone : 0;
                view.amountBeforeDone = aura->GetTickAmountBeforeDone();
                view.stacks = holder->GetStackAmount();
                SpellEffectEntry const* effect = aura->GetSpellEffect();
                view.basePeriodMs = effect ? effect->EffectAuraPeriod : 0;
                out.push_back(view);
            }
        }
    }
    return out.size();
}

bool CopyAuraHolder(Unit& from, Unit& to, uint32 spellId, ObjectGuid const& caster)
{
    SpellAuraHolder const* source = from.Auras().GetSpellAuraHolder(spellId, caster);
    if (!source || source->IsDeleted() || to.Auras().GetSpellAuraHolder(spellId, caster))
    {
        return false;
    }
    Unit* casterUnit = source->GetCaster();
    if (!casterUnit)
    {
        return false;
    }

    // everything the copy takes from the source is read before the add, which may remove the source (a target limit)
    SpellEntry const* spellProto = source->GetSpellProto();
    int32 const left = source->GetAuraDuration();
    bool periodic[MAX_EFFECT_INDEX] = { false, false, false };
    int32 amounts[MAX_EFFECT_INDEX] = { 0, 0, 0 };

    // the source's caster, item, stack and charges, and the time it has left as the copy's duration and full duration
    SpellAuraHolder* copy = CreateSpellAuraHolder(spellProto, &to, casterUnit);
    copy->SetLoadedState(caster, source->GetCastItemGuid(), source->GetStackAmount(), source->GetAuraCharges(), left,
                         left);
    for (int32 eff = 0; eff < MAX_EFFECT_INDEX; ++eff)
    {
        Aura const* aura = source->GetAuraByEffectIndex(SpellEffectIndex(eff));
        if (!aura)
        {
            continue;
        }
        int32 basePoints = aura->GetBasePoints();
        Aura* made = CreateAura(spellProto, SpellEffectIndex(eff), &basePoints, copy, &to, casterUnit);
        periodic[eff] = aura->IsPeriodic() && aura->GetModifier()->periodictime != 0;
        if (periodic[eff])
        {
            // the source's period as it ticks, not the one the caster's haste gives now
            made->GetModifier()->periodictime = aura->GetModifier()->periodictime;
            made->CarryTickTimer(aura->GetPeriodicTimer());
            made->GetModifier()->m_amount = aura->GetTickAmountBeforeDone();
        }
        amounts[eff] = aura->GetModifier()->m_amount;
        copy->AddAura(made, SpellEffectIndex(eff));
    }

    if (!to.Auras().AddSpellAuraHolder(copy))
    {
        return false;
    }

    // a periodic aura's apply adds its caster's bonus to the amount; the source's amount holds that bonus already
    if (SpellAuraHolder* added = to.Auras().GetSpellAuraHolder(spellId, caster))
    {
        // a copy is no spell's hit, so it procs from the add on
        added->SetState(SPELLAURAHOLDER_STATE_READY);
        for (int32 eff = 0; eff < MAX_EFFECT_INDEX; ++eff)
        {
            Aura* aura = added->GetAuraByEffectIndex(SpellEffectIndex(eff));
            if (aura && periodic[eff] && aura->GetModifier()->m_amount != amounts[eff])
            {
                aura->ChangeAmount(amounts[eff]);
            }
        }
    }
    return true;
}

namespace
{
    /// The class-script ids whose bonus holds while the victim is under 35% health: Molten Fury's three ranks (31679,
    /// 31680, 86880). Death's Embrace's three (47198, 47199, 47200) are not here: they read the victim's health at or
    /// below 25% when the spell is cast or the damage over time is applied (warlock/affliction/DeathsEmbrace.cpp).
    int32 const LOW_HEALTH_SCRIPTS[] = { 4919, 4920, 12368 };

    bool IsLowHealthScript(int32 script)
    {
        for (int32 id : LOW_HEALTH_SCRIPTS)
        {
            if (id == script)
            {
                return true;
            }
        }
        return false;
    }

    /// The proc flags the proc loop reads for `spell` (UnitAuras::IsTriggeredAtSpellProcEvent): its spell_proc_event row's
    /// when that row names any, else the spell's own.
    uint32 ProcFlagsOf(SpellEntry const& spell)
    {
        SpellProcEventEntry const* event = sSpellMgr.GetSpellProcEvent(spell.ID);
        return event && event->procFlags ? event->procFlags : spell.GetProcFlags();
    }
}

float Spells::LowHealthDamageMultiplier(Unit const& caster, Unit const& victim, SpellEntry const& spell)
{
    if (!victim.Auras().HasAuraState(AURA_STATE_HEALTHLESS_35_PERCENT))
    {
        return 1.0f;
    }

    // the talents of a pet's or a totem's owner count for its spells
    Unit const* owner = caster.GetOwner();
    if (!owner)
    {
        owner = &caster;
    }

    float multiplier = 1.0f;
    UnitAuras::AuraList const& scripts = owner->Auras().GetAurasByType(SPELL_AURA_OVERRIDE_CLASS_SCRIPTS);
    for (UnitAuras::AuraList::const_iterator i = scripts.begin(); i != scripts.end(); ++i)
    {
        Modifier const* mod = (*i)->GetModifier();
        if (IsLowHealthScript(mod->m_miscvalue) && (*i)->isAffectedOnSpell(&spell))
        {
            multiplier *= (100.0f + mod->m_amount) / 100.0f;
        }
    }
    return multiplier;
}

bool Spells::ClassScriptTakesSpell(Unit const& unit, int32 scriptId, SpellEntry const& spell)
{
    UnitAuras::AuraList const& scripts = unit.Auras().GetAurasByType(SPELL_AURA_OVERRIDE_CLASS_SCRIPTS);
    for (UnitAuras::AuraList::const_iterator i = scripts.begin(); i != scripts.end(); ++i)
    {
        if ((*i)->GetModifier()->m_miscvalue == scriptId && (*i)->isAffectedOnSpell(&spell))
        {
            return true;
        }
    }
    return false;
}

float Spells::DamagePercentTaken(Unit const& victim, uint32 schoolMask, bool magicOnly)
{
    float multiplier = 1.0f;
    float highest = 0.0f;                           // of the magic vulnerabilities, which do not add up
    float once = 0.0f;                              // of the auras whose percent counts once
    UnitAuras::AuraList const& takenAuras = victim.Auras().GetAurasByType(SPELL_AURA_MOD_DAMAGE_PERCENT_TAKEN);
    for (UnitAuras::AuraList::const_iterator i = takenAuras.begin(); i != takenAuras.end(); ++i)
    {
        uint32 const misc = uint32((*i)->GetModifier()->m_miscvalue);
        if (!(misc & schoolMask) || (magicOnly && (misc & SPELL_SCHOOL_MASK_NORMAL)))
        {
            continue;
        }
        if (IsMagicVulnerability((*i)->GetId()))
        {
            highest = std::max(highest, (*i)->ExactAmount());
        }
        else if (TakenPercentCountsOnce((*i)->GetId()))
        {
            once = std::max(once, (*i)->ExactAmount());
        }
        else
        {
            multiplier *= (100.0f + (*i)->ExactAmount()) / 100.0f;
        }
    }

    if (schoolMask & SPELL_SCHOOL_MASK_MAGIC)
    {
        UnitAuras::AuraList const& fromCaster = victim.Auras().GetAurasByType(SPELL_AURA_MOD_DAMAGE_FROM_CASTER);
        for (UnitAuras::AuraList::const_iterator i = fromCaster.begin(); i != fromCaster.end(); ++i)
        {
            highest = std::max(highest, float(MagicVulnerabilityWithoutAura(*(*i)->GetSpellProto())));
        }
    }
    return multiplier * ((100.0f + once) / 100.0f) * ((100.0f + highest) / 100.0f);
}

float Spells::NonPhysicalDamageDone(Unit const& unit, uint32 schoolMask)
{
    float multiplier = 1.0f;
    UnitAuras::AuraList const& doneAuras = unit.Auras().GetAurasByType(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE);
    for (UnitAuras::AuraList::const_iterator i = doneAuras.begin(); i != doneAuras.end(); ++i)
    {
        uint32 const misc = uint32((*i)->GetModifier()->m_miscvalue);
        if ((misc & schoolMask) && !(misc & SPELL_SCHOOL_MASK_NORMAL))
        {
            multiplier *= (100.0f + (*i)->ExactAmount()) / 100.0f;
        }
    }
    return multiplier;
}

float Spells::DamageToAuraState(Unit const& caster, Unit const& victim)
{
    float multiplier = 1.0f;
    uint32 const states = victim.GetUInt32Value(UNIT_FIELD_AURASTATE);
    UnitAuras::AuraList const& versus = caster.Auras().GetAurasByType(SPELL_AURA_MOD_DAMAGE_DONE_VERSUS_AURASTATE);
    for (UnitAuras::AuraList::const_iterator i = versus.begin(); i != versus.end(); ++i)
    {
        if (Combat::InAuraState(states, uint32((*i)->GetModifier()->m_miscvalue)))
        {
            multiplier *= (100.0f + (*i)->ExactAmount()) / 100.0f;
        }
    }
    return multiplier;
}

float Spells::MeleeDamageFromCaster(Unit const& victim, Unit const& attacker)
{
    float multiplier = 1.0f;
    UnitAuras::AuraList const& marks = victim.Auras().GetAurasByType(SPELL_AURA_MOD_MELEE_DAMAGE_FROM_CASTER);
    for (UnitAuras::AuraList::const_iterator i = marks.begin(); i != marks.end(); ++i)
    {
        if ((*i)->GetCasterGuid() == attacker.GetObjectGuid())
        {
            multiplier *= (100.0f + (*i)->ExactAmount()) / 100.0f;
        }
    }
    return multiplier;
}

float Spells::DamageTakenMultiplier(Unit& victim, Unit const& caster, SpellEntry const& spell)
{
    SpellEntry const* spellProto = &spell;
    uint32 const schoolMask = spell.SchoolMask;

    float takenTotalMod = DamagePercentTaken(victim, schoolMask);

    UnitAuras::AuraList const& dummyAuras = victim.Auras().GetAurasByType(SPELL_AURA_DUMMY);
    for (UnitAuras::AuraList::const_iterator i = dummyAuras.begin(); i != dummyAuras.end(); ++i)
    {
        SpellDamageTakenContext ctx(&victim, spellProto, takenTotalMod, i);
        if (SpellHandlerRegistry::Game().Dispatch<SpellDamageTakenSite>((*i)->GetId(), ctx).IsLoopContinue())
        {
            continue;
        }
    }

    UnitAuras::AuraList const& ownerTaken = victim.Auras().GetAurasByType(SPELL_AURA_MOD_DAMAGE_FROM_CASTER);
    for (UnitAuras::AuraList::const_iterator i = ownerTaken.begin(); i != ownerTaken.end(); ++i)
    {
        if ((*i)->GetCasterGuid() == caster.GetObjectGuid() && (*i)->isAffectedOnSpell(spellProto))
        {
            takenTotalMod *= ((*i)->GetModifier()->m_amount + 100.0f) / 100.0f;
        }
    }

    takenTotalMod *= DamageToAuraState(caster, victim);

    float const mechanicDamageTakenMultiplier = victim.Auras().GetTotalAuraMultiplierByMiscValueForMask(
        SPELL_AURA_MOD_MECHANIC_DAMAGE_TAKEN_PERCENT, GetAllSpellMechanicMask(spellProto));

    bool const isAreaOfEffectSpell = IsAreaOfEffectSpell(spellProto);
    float aoeDamageAvoidanceMultiplier = 1.0f;
    bool isPet = false;
    float petAoeDamageAvoidanceMultiplier = 1.0f;
    if (isAreaOfEffectSpell)
    {
        aoeDamageAvoidanceMultiplier = victim.Auras().GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_AOE_DAMAGE_AVOIDANCE, schoolMask);
        // a pet's avoidance is against creatures' area attacks, not a player's or his summons'
        isPet = victim.IsPet() && !caster.IsCharmerOrOwnerPlayerOrPlayerItself();
        if (isPet)
        {
            petAoeDamageAvoidanceMultiplier = victim.Auras().GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_PET_AOE_DAMAGE_AVOIDANCE, schoolMask);
        }
    }

    return Combat::SpellDamageTakenPercent(takenTotalMod, mechanicDamageTakenMultiplier, isAreaOfEffectSpell,
                                           aoeDamageAvoidanceMultiplier, isPet, petAoeDamageAvoidanceMultiplier);
}

int32 Spells::StatAuraAmounts(Unit const& unit, Stats stat, uint32 spellId)
{
    int32 total = 0;
    UnitAuras::AuraList const& statAuras = unit.Auras().GetAurasByType(SPELL_AURA_MOD_STAT);
    for (UnitAuras::AuraList::const_iterator i = statAuras.begin(); i != statAuras.end(); ++i)
    {
        int32 const misc = (*i)->GetModifier()->m_miscvalue;
        if ((*i)->GetId() == spellId && (misc == -1 || misc == -2 || misc == int32(stat)))
        {
            total += (*i)->GetModifier()->m_amount;
        }
    }
    return total;
}

int32 Spells::TimedStatBonus(Unit const& unit, Stats stat)
{
    int32 total = 0;
    UnitAuras::AuraList const& statAuras = unit.Auras().GetAurasByType(SPELL_AURA_MOD_STAT);
    for (UnitAuras::AuraList::const_iterator i = statAuras.begin(); i != statAuras.end(); ++i)
    {
        int32 const misc = (*i)->GetModifier()->m_miscvalue;
        if ((misc == -1 || misc == -2 || misc == int32(stat)) && (*i)->GetAuraMaxDuration() > 0)
        {
            total += (*i)->GetModifier()->m_amount;
        }
    }
    return total;
}

bool Spells::DealsDamage(SpellEntry const& spell)
{
    for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        SpellEffectEntry const* const effect = spell.GetSpellEffect(SpellEffectIndex(i));
        if (!effect)
        {
            continue;
        }
        switch (effect->Effect)
        {
            case SPELL_EFFECT_SCHOOL_DAMAGE:
            case SPELL_EFFECT_ENVIRONMENTAL_DAMAGE:
            case SPELL_EFFECT_HEALTH_LEECH:
            case SPELL_EFFECT_WEAPON_DAMAGE_NOSCHOOL:
            case SPELL_EFFECT_WEAPON_PERCENT_DAMAGE:
            case SPELL_EFFECT_WEAPON_DAMAGE:
            case SPELL_EFFECT_NORMALIZED_WEAPON_DMG:
                return true;
            default:
                break;
        }
        if (effect->EffectAura == SPELL_AURA_PERIODIC_DAMAGE || effect->EffectAura == SPELL_AURA_PERIODIC_DAMAGE_PERCENT ||
            effect->EffectAura == SPELL_AURA_PERIODIC_LEECH)
        {
            return true;
        }
    }
    return false;
}

bool Spells::BreaksOnDamage(SpellEntry const& spell)
{
    uint32 const damageTakenProcFlags = PROC_FLAG_TAKEN_MELEE_HIT | PROC_FLAG_TAKEN_MELEE_SPELL_HIT |
                                        PROC_FLAG_TAKEN_RANGED_HIT | PROC_FLAG_TAKEN_RANGED_SPELL_HIT |
                                        PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT | PROC_FLAG_ON_TAKE_PERIODIC |
                                        PROC_FLAG_TAKEN_ANY_DAMAGE;
    SpellProcEventEntry const* const procEvent = sSpellMgr.GetSpellProcEvent(spell.ID);
    uint32 const procFlags = procEvent && procEvent->procFlags ? procEvent->procFlags : spell.GetProcFlags();
    bool const procsOnDamage = (procFlags & damageTakenProcFlags) != 0;
    uint32 const interruptFlags = spell.GetAuraInterruptFlags();
    uint32 const charges = spell.GetProcCharges();

    for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        SpellEffectEntry const* const effect = spell.GetSpellEffect(SpellEffectIndex(i));
        if (!effect || effect->EffectAura == SPELL_AURA_NONE)
        {
            continue;
        }
        if (interruptFlags & AURA_INTERRUPT_FLAG_DAMAGE)
        {
            return true;
        }
        if (!procsOnDamage)
        {
            continue;
        }
        if (interruptFlags & AURA_INTERRUPT_FLAG_DAMAGE2)
        {
            return true;
        }
        switch (effect->EffectAura)
        {
            case SPELL_AURA_MOD_CONFUSE:
            case SPELL_AURA_MOD_FEAR:
            case SPELL_AURA_MOD_ROOT:
            case SPELL_AURA_MOD_PACIFY_SILENCE:
                return true;
            case SPELL_AURA_MOD_STUN:
                if (charges || CountsPreventedDamage(SPELL_AURA_MOD_STUN, interruptFlags, charges))
                {
                    return true;
                }
                break;
            default:
                break;
        }
    }
    return false;
}

bool Spells::CountsAsOwnerAttack(SpellEntry const& spell)
{
    return DealsDamage(spell) || !BreaksOnDamage(spell);
}

bool Spells::AutocastsByDefault(bool harmful, bool dealsDamage, uint32 recoveryMs, uint32 categoryRecoveryMs)
{
    return harmful && dealsDamage && recoveryMs == 0 && categoryRecoveryMs == 0;
}

bool Spells::PetMayAutocast(uint32 spellId)
{
    SpellEntry const* const spell = sSpellStore.LookupEntry(spellId);
    return !spell || !spell->HasAttribute(SPELL_ATTR_EX_NO_PET_AUTOCAST);
}

ActiveStates Spells::PetSpellAutocastDefault(SpellEntry const& spell)
{
    if (spell.HasAttribute(SPELL_ATTR_EX_NO_PET_AUTOCAST))
    {
        return ACT_DISABLED;
    }
    // the pet spells the table names start on whatever their cooldowns and damage say
    if (PetSpellStartsOnAutocast(spell.ID))
    {
        return ACT_ENABLED;
    }
    return AutocastsByDefault(!IsPositiveSpell(&spell), DealsDamage(spell), spell.GetRecoveryTime(),
                              spell.GetCategoryRecoveryTime()) ? ACT_ENABLED : ACT_DISABLED;
}

bool Spells::HeldByControlDamageBreaks(Unit const& unit)
{
    for (AuraType const type : { SPELL_AURA_MOD_CONFUSE, SPELL_AURA_MOD_STUN })
    {
        UnitAuras::AuraList const& auras = unit.Auras().GetAurasByType(type);
        for (UnitAuras::AuraList::const_iterator i = auras.begin(); i != auras.end(); ++i)
        {
            SpellAuraHolder const* holder = (*i)->GetHolder();
            SpellEntry const* spell = (*i)->GetSpellProto();
            // the spell's own rule too: a confuse whose spell no damage reaches (no damage interrupt flag, no damage
            // proc flags: the creatures' Vile Gas, Conflagration, Radiance) is held, but damage does not break it
            if (holder && !holder->IsPositive() && BreaksOnDamage(*spell) &&
                (BreaksOnAnyDamage(spell->GetAuraInterruptFlags(), uint32(type)) ||
                 BreaksOnFirstDamageByCharge(holder->GetAuraCharges(), ProcFlagsOf(*spell), uint32(type))))
            {
                return true;
            }
        }
    }
    return false;
}

bool Spells::HeldByControlDamageMayBreak(Unit const& unit)
{
    for (AuraType const type : { SPELL_AURA_MOD_STUN, SPELL_AURA_MOD_FEAR, SPELL_AURA_MOD_CHARM, SPELL_AURA_MOD_CONFUSE,
                                 SPELL_AURA_MOD_POSSESS, SPELL_AURA_MOD_ROOT })
    {
        UnitAuras::AuraList const& auras = unit.Auras().GetAurasByType(type);
        for (UnitAuras::AuraList::const_iterator i = auras.begin(); i != auras.end(); ++i)
        {
            SpellAuraHolder const* holder = (*i)->GetHolder();
            if (holder && !holder->IsPositive() && BreaksOnDamage(*(*i)->GetSpellProto()))
            {
                return true;
            }
        }
    }
    return false;
}

Unit& Spells::CastEndProcOwner(Unit& caster, Unit* originalCaster)
{
    ObjectGuid const& owner = caster.GetOwnerGuid();
    if (originalCaster && originalCaster != &caster && !owner.IsEmpty() && owner == originalCaster->GetObjectGuid())
    {
        return *originalCaster;
    }
    return caster;
}

uint32 Spells::RatingOf(Unit const& unit, uint32 rating)
{
    return unit.GetTypeId() == TYPEID_PLAYER && rating < MAX_COMBAT_RATING
               ? unit.GetUInt32Value(PLAYER_FIELD_COMBAT_RATING_1 + rating)
               : 0;
}

uint32 Spells::AuraStacksOf(Unit const& unit, uint32 spellId, ObjectGuid const& caster)
{
    SpellAuraHolder const* holder = unit.Auras().GetSpellAuraHolder(spellId, caster);
    return holder && !holder->IsDeleted() ? holder->GetStackAmount() : 0;
}

int32* ScriptWordOf(Unit& unit, uint32 spellId, SpellEffectIndex eff)
{
    UnitAuras::SpellAuraHolderBounds const bounds = unit.Auras().GetSpellAuraHolderBounds(spellId);
    for (UnitAuras::SpellAuraHolderMap::iterator itr = bounds.first; itr != bounds.second; ++itr)
    {
        if (!itr->second->IsDeleted())
        {
            return &itr->second->ScriptWord(eff);
        }
    }
    return NULL;
}

std::vector<Unit*> Spells::HarmfulAuraCasters(Unit& unit)
{
    std::vector<Unit*> casters;
    for (auto const& held : unit.Auras().GetSpellAuraHolderMap())
    {
        SpellAuraHolder* holder = held.second;
        if (Unit* caster = holder->IsPositive() ? NULL : holder->GetCaster())
        {
            casters.push_back(caster);
        }
    }
    return casters;
}

float Spells::MasteryFractions(Unit const& unit, uint32 type)
{
    float fractions = 0.0f;
    for (Aura const* aura : unit.Auras().GetAurasByType(AuraType(type)))
    {
        fractions += aura->ExactAmount() - float(aura->GetModifier()->m_amount);
    }
    return fractions;
}

bool Spells::RaidEffectOutdone(Aura const& aura)
{
    uint32 const group = Spells::RaidEffectGroup(aura.GetId());
    if (!group)
    {
        return false;
    }

    float const own = std::fabs(aura.ExactAmount());
    bool before = true;
    for (Aura* listed : aura.GetTarget()->Auras().GetAurasByType(aura.GetModifier()->m_auraname))
    {
        if (listed == &aura)
        {
            before = false;
        }
        else if (Spells::RaidEffectGroup(listed->GetId()) == group)
        {
            float const strength = std::fabs(listed->ExactAmount());
            if (strength > own || (before && strength == own))
            {
                return true;
            }
        }
    }
    return false;
}

bool HoldsDispellableMagic(Unit const& unit, bool friendly)
{
    UnitAuras::SpellAuraHolderMap const& holders = unit.Auras().GetSpellAuraHolderMap();
    for (UnitAuras::SpellAuraHolderMap::const_iterator itr = holders.begin(); itr != holders.end(); ++itr)
    {
        SpellAuraHolder* holder = itr->second;
        if (holder->GetSpellProto()->GetDispel() == DISPEL_MAGIC)
        {
            bool const positive = holder->IsPositive() && !holder->GetSpellProto()->HasAttribute(SPELL_ATTR_NEGATIVE);
            if (positive != friendly)
            {
                return true;
            }
        }
    }
    return false;
}

std::vector<uint32> HarmfulAurasUpToLevel(Unit const& unit, DispelType type, uint32 maxLevel)
{
    std::vector<uint32> spells;
    for (auto const& held : unit.Auras().GetSpellAuraHolderMap())
    {
        SpellEntry const* spell = held.second->GetSpellProto();
        if (spell->GetDispel() == type && !held.second->IsPositive() && spell->GetSpellLevel() <= maxLevel)
        {
            spells.push_back(spell->ID);
        }
    }
    return spells;
}
