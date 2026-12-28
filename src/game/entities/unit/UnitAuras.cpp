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

#include "Utilities/Errors.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/SpecSwitchAuras.h"
#include "Log/Log.h"
#include "data/world/ObjectMgr.h"
#include "Utilities/ObjectGuid.h"
#include "spells/data/SpellMgr.h"
#include "data/world/QuestDef.h"
#include "spells/pipeline/Spell.h"
#include "spells/auras/SpellAuras.h"
#include "spells/auras/AuraNotices.h"
#include "spells/AuraTargetLimits.h"
#include "spells/GroundAuras.h"
#include "spells/PeriodicTiming.h"
#include "spells/SpellScriptQueries.h"
#include "Utilities/Util.h"
#include "entities/creature/Pet.h"
#include "entities/creature/Totem.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "movement/MoveSpline.h"
#include "data/world/CreatureLinkingMgr.h"
#include "Time/GameTime.h"

#include <algorithm>
#include <math.h>
#include <stdarg.h>
#include <utility>
#include <vector>
#include "spells/data/tables/AuraRuleTables.h"
#include "spells/data/tables/ClassSpellTables.h"
#include "spells/data/tables/DamageTables.h"
#include "spells/data/tables/StackingTables.h"
#include "spells/data/tables/TargetingTables.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/AuraExpireHook.h"
#include "maps/Map.h"
#include "maps/MapPhase.h"
#include "maps/Transports.h"
#include "social/groups/Group.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "entities/unit/UnitCasting.h"

namespace
{
    /// The dispel one call of UnitAuras::RemoveAuraHolderDueToSpellByDispel is making: the unit whose dispel it is, and the
    /// spell and the caster of the holder it takes (a caster guid of none names any caster, as the call's own argument
    /// does).
    struct DispelNote
    {
        Unit* dispeller;
        uint32 spellId;
        ObjectGuid casterGuid;
    };

    /// The innermost dispel call on this thread; NULL while none runs.
    thread_local DispelNote const* t_dispelNote = NULL;

    /// Puts a dispel's note up for the length of its call and puts the call's outer note back after it, so that a
    /// removal anywhere else reads none.
    class DispelScope
    {
        public:
            DispelScope(Unit* dispeller, uint32 spellId, ObjectGuid const& casterGuid)
                : m_note{ dispeller, spellId, casterGuid }, m_outer(t_dispelNote)
            {
                t_dispelNote = &m_note;
            }
            ~DispelScope() { t_dispelNote = m_outer; }
            DispelScope(DispelScope const&) = delete;
            DispelScope& operator=(DispelScope const&) = delete;

        private:
            DispelNote m_note;
            DispelNote const* m_outer;
    };

    /// The unit whose dispel takes `holder` when it is removed in `mode`: the dispeller of the dispel call under way
    /// when that call names the holder's spell and caster and the mode is a dispel; NULL for every other removal.
    Unit* DispellerOf(SpellAuraHolder const& holder, AuraRemoveMode mode)
    {
        DispelNote const* note = t_dispelNote;
        if (!note || mode != AURA_REMOVE_BY_DISPEL || note->spellId != holder.GetId() ||
            (note->casterGuid && note->casterGuid != holder.GetCasterGuid()))
        {
            return NULL;
        }
        return note->dispeller;
    }
}

UnitAuras::UnitAuras(Unit& owner) :
    m_owner(owner)
{
    m_updateIterator = m_holders.end();

    // m_Aura = NULL;
    // m_AurasCheck = 2000;
    // m_removeAuraTimer = 4;
    m_AuraFlags = 0;

    for (int i = 0; i < MAX_SPELL_IMMUNITY; ++i)
    {
        m_spellImmune[i].clear();
    }
}

UnitAuras::~UnitAuras()
{
}

/**
 * @brief Sums all aura modifiers of a given type.
 *
 * @param auratype The aura type to sum.
 * @return The total modifier amount.
 */
int32 UnitAuras::GetTotalAuraModifier(AuraType auratype) const
{
    int32 modifier = 0;

    AuraList const& mTotalAuraList = GetAurasByType(auratype);
    for (AuraList::const_iterator i = mTotalAuraList.begin(); i != mTotalAuraList.end(); ++i)
    {
        modifier += (*i)->GetModifier()->m_amount;
    }

    return modifier;
}

/**
 * @brief Multiplies all percentage aura modifiers of a given type.
 *
 * @param auratype The aura type to evaluate.
 * @return The combined multiplier.
 */
float UnitAuras::GetTotalAuraMultiplier(AuraType auratype) const
{
    float multiplier = 1.0f;

    AuraList const& mTotalAuraList = GetAurasByType(auratype);
    for (AuraList::const_iterator i = mTotalAuraList.begin(); i != mTotalAuraList.end(); ++i)
    {
        multiplier *= (100.0f + (*i)->GetModifier()->m_amount) / 100.0f;
    }

    return multiplier;
}

/**
 * @brief Gets the highest positive aura modifier of a given type.
 *
 * @param auratype The aura type to inspect.
 * @return The largest positive modifier.
 */
int32 UnitAuras::GetMaxPositiveAuraModifier(AuraType auratype) const
{
    int32 modifier = 0;

    AuraList const& mTotalAuraList = GetAurasByType(auratype);
    for (AuraList::const_iterator i = mTotalAuraList.begin(); i != mTotalAuraList.end(); ++i)
        if ((*i)->GetModifier()->m_amount > modifier)
        {
            modifier = (*i)->GetModifier()->m_amount;
        }

    return modifier;
}

/**
 * @brief Gets the lowest negative aura modifier of a given type.
 *
 * @param auratype The aura type to inspect.
 * @return The most negative modifier.
 */
int32 UnitAuras::GetMaxNegativeAuraModifier(AuraType auratype) const
{
    int32 modifier = 0;

    AuraList const& mTotalAuraList = GetAurasByType(auratype);
    for (AuraList::const_iterator i = mTotalAuraList.begin(); i != mTotalAuraList.end(); ++i)
        if ((*i)->GetModifier()->m_amount < modifier)
        {
            modifier = (*i)->GetModifier()->m_amount;
        }

    return modifier;
}

/**
 * @brief Sums aura modifiers of a type that match a misc-value mask.
 *
 * @param auratype The aura type to inspect.
 * @param misc_mask The misc-value bitmask to match.
 * @return The total modifier amount.
 */
int32 UnitAuras::GetTotalAuraModifierByMiscMask(AuraType auratype, uint32 misc_mask) const
{
    if (!misc_mask)
    {
        return 0;
    }

    int32 modifier = 0;

    AuraList const& mTotalAuraList = GetAurasByType(auratype);
    for (AuraList::const_iterator i = mTotalAuraList.begin(); i != mTotalAuraList.end(); ++i)
    {
        Modifier* mod = (*i)->GetModifier();
        if (mod->m_miscvalue & misc_mask)
        {
            modifier += mod->m_amount;
        }
    }
    return modifier;
}

/**
 * @brief Multiplies aura modifiers of a type that match a misc-value mask.
 *
 * @param auratype The aura type to inspect.
 * @param misc_mask The misc-value bitmask to match.
 * @return The combined multiplier.
 */
float UnitAuras::GetTotalAuraMultiplierByMiscMask(AuraType auratype, uint32 misc_mask) const
{
    if (!misc_mask)
    {
        return 1.0f;
    }

    float multiplier = 1.0f;

    AuraList const& mTotalAuraList = GetAurasByType(auratype);
    for (AuraList::const_iterator i = mTotalAuraList.begin(); i != mTotalAuraList.end(); ++i)
    {
        Modifier* mod = (*i)->GetModifier();
        if (mod->m_miscvalue & misc_mask)
        {
            multiplier *= (100.0f + (*i)->ExactAmount()) / 100.0f;
        }
    }
    return multiplier;
}

/**
 * @brief Gets the highest positive aura modifier matching a misc-value mask.
 *
 * @param auratype The aura type to inspect.
 * @param misc_mask The misc-value bitmask to match.
 * @return The largest positive modifier.
 */
int32 UnitAuras::GetMaxPositiveAuraModifierByMiscMask(AuraType auratype, uint32 misc_mask) const
{
    if (!misc_mask)
    {
        return 0;
    }

    int32 modifier = 0;

    AuraList const& mTotalAuraList = GetAurasByType(auratype);
    for (AuraList::const_iterator i = mTotalAuraList.begin(); i != mTotalAuraList.end(); ++i)
    {
        Modifier* mod = (*i)->GetModifier();
        if (mod->m_miscvalue & misc_mask && mod->m_amount > modifier)
        {
            modifier = mod->m_amount;
        }
    }

    return modifier;
}

/**
 * @brief Gets the lowest negative aura modifier matching a misc-value mask.
 *
 * @param auratype The aura type to inspect.
 * @param misc_mask The misc-value bitmask to match.
 * @return The most negative modifier.
 */
int32 UnitAuras::GetMaxNegativeAuraModifierByMiscMask(AuraType auratype, uint32 misc_mask) const
{
    if (!misc_mask)
    {
        return 0;
    }

    int32 modifier = 0;

    AuraList const& mTotalAuraList = GetAurasByType(auratype);
    for (AuraList::const_iterator i = mTotalAuraList.begin(); i != mTotalAuraList.end(); ++i)
    {
        Modifier* mod = (*i)->GetModifier();
        if (mod->m_miscvalue & misc_mask && mod->m_amount < modifier)
        {
            modifier = mod->m_amount;
        }
    }

    return modifier;
}

/**
 * @brief Sums aura modifiers of a type that match an exact misc value.
 *
 * @param auratype The aura type to inspect.
 * @param misc_value The exact misc value to match.
 * @return The total modifier amount.
 */
int32 UnitAuras::GetTotalAuraModifierByMiscValue(AuraType auratype, int32 misc_value) const
{
    int32 modifier = 0;

    AuraList const& mTotalAuraList = GetAurasByType(auratype);
    for (AuraList::const_iterator i = mTotalAuraList.begin(); i != mTotalAuraList.end(); ++i)
    {
        Modifier* mod = (*i)->GetModifier();
        if (mod->m_miscvalue == misc_value)
        {
            modifier += mod->m_amount;
        }
    }
    return modifier;
}

/**
 * @brief Multiplies aura modifiers of a type that match an exact misc value.
 *
 * @param auratype The aura type to inspect.
 * @param misc_value The exact misc value to match.
 * @return The combined multiplier.
 */
float UnitAuras::GetTotalAuraMultiplierByMiscValue(AuraType auratype, int32 misc_value) const
{
    float multiplier = 1.0f;

    AuraList const& mTotalAuraList = GetAurasByType(auratype);
    for (AuraList::const_iterator i = mTotalAuraList.begin(); i != mTotalAuraList.end(); ++i)
    {
        Modifier* mod = (*i)->GetModifier();
        if (mod->m_miscvalue == misc_value)
        {
            multiplier *= (100.0f + (*i)->ExactAmount()) / 100.0f;
        }
    }
    return multiplier;
}

/**
 * @brief Gets the highest positive aura modifier matching an exact misc value.
 *
 * @param auratype The aura type to inspect.
 * @param misc_value The exact misc value to match.
 * @return The largest positive modifier.
 */
int32 UnitAuras::GetMaxPositiveAuraModifierByMiscValue(AuraType auratype, int32 misc_value) const
{
    int32 modifier = 0;

    AuraList const& mTotalAuraList = GetAurasByType(auratype);
    for (AuraList::const_iterator i = mTotalAuraList.begin(); i != mTotalAuraList.end(); ++i)
    {
        Modifier* mod = (*i)->GetModifier();
        if (mod->m_miscvalue == misc_value && mod->m_amount > modifier)
        {
            modifier = mod->m_amount;
        }
    }

    return modifier;
}

/**
 * @brief Gets the lowest negative aura modifier matching an exact misc value.
 *
 * @param auratype The aura type to inspect.
 * @param misc_value The exact misc value to match.
 * @return The most negative modifier.
 */
int32 UnitAuras::GetMaxNegativeAuraModifierByMiscValue(AuraType auratype, int32 misc_value) const
{
    int32 modifier = 0;

    AuraList const& mTotalAuraList = GetAurasByType(auratype);
    for (AuraList::const_iterator i = mTotalAuraList.begin(); i != mTotalAuraList.end(); ++i)
    {
        Modifier* mod = (*i)->GetModifier();
        if (mod->m_miscvalue == misc_value && mod->m_amount < modifier)
        {
            modifier = mod->m_amount;
        }
    }

    return modifier;
}

float UnitAuras::GetTotalAuraMultiplierByMiscValueForMask(AuraType auratype, uint32 mask) const
{
    if (!mask)
    {
        return 1.0f;
    }

    float multiplier = 1.0f;

    AuraList const& mTotalAuraList = GetAurasByType(auratype);
    for (AuraList::const_iterator i = mTotalAuraList.begin(); i != mTotalAuraList.end(); ++i)
    {
        Modifier* mod = (*i)->GetModifier();
        if (mask & (1 << (mod->m_miscvalue - 1)))
        {
            multiplier *= (100.0f + (*i)->ExactAmount()) / 100.0f;
        }
    }
    return multiplier;
}

/**
 * @brief Carries the time to the next tick from a holder its caster applies again to the holder that replaces it.
 *
 * Each periodic aura of `holder` whose effect also ticks in `previous` takes the time `previous`'s aura had left to
 * its next tick as the time to its first tick. The first such time lengthens `holder`, so it lasts its full duration
 * after that tick. A holder without a positive duration is left as it is.
 *
 * A periodic damage aura of a spell with SPELL_ATTR_EX5_START_PERIODIC_AT_APPLY also deals its tick at the apply, so
 * the renewal keeps both. The retail 4.3.4 sniff (build 15595, 2012-05-28) shows it for Explosive Shot and Rend, the
 * damage over time it was read for; the other auras with the attribute are left as they are.
 *
 * @param holder The new holder, not yet on the unit.
 * @param previous The caster's holder of the same spell it replaces.
 */
static void CarryPeriodicTimers(SpellAuraHolder* holder, SpellAuraHolder* previous)
{
    if (holder->GetAuraMaxDuration() <= 0)
    {
        return;
    }

    bool lengthened = false;
    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        Aura* aur = holder->GetAuraByEffectIndex(SpellEffectIndex(i));
        Aura* old = previous->GetAuraByEffectIndex(SpellEffectIndex(i));
        if (!aur || !old || !aur->GetModifier()->periodictime || !old->IsPeriodic())
        {
            continue;
        }

        const int32 timeToNextTick = old->GetPeriodicTimer();
        if (timeToNextTick <= 0 || timeToNextTick > int32(old->GetModifier()->periodictime))
        {
            continue;
        }

        if (!lengthened)
        {
            holder->SetAuraMaxDuration(holder->GetAuraMaxDuration() + timeToNextTick);
            holder->SetAuraDuration(holder->GetAuraDuration() + timeToNextTick);
            holder->SetCarriedDuration(timeToNextTick);
            lengthened = true;
        }
        aur->CarryTickTimer(timeToNextTick, aur->GetModifier()->m_auraname == SPELL_AURA_PERIODIC_DAMAGE &&
            holder->GetSpellProto()->HasAttribute(SPELL_ATTR_EX5_START_PERIODIC_AT_APPLY));
    }
}

/**
 * @brief Whether another caster's holder of the incoming holder's spell stays on the unit beside it.
 *
 * It stays when the spell stands per caster (Spells::StandsPerCaster), or when every aura both holders have is of a
 * kind that does (Spells::AuraStandsPerCaster), as damage and healing over time are. Any other aura makes the later
 * caster's holder take the earlier one's place. A ground aura's holder gets its auras one by one, so every aura the
 * other holder has counts for it. A caster's new holder still takes the place of his own.
 *
 * @param holder The incoming aura holder.
 * @param other Another caster's holder of the same spell on the unit.
 * @return True if both stand on the unit; false if the incoming one replaces the other.
 */
static bool OtherCastersHolderStays(SpellAuraHolder const& holder, SpellAuraHolder const& other)
{
    SpellEntry const* spellInfo = holder.GetSpellProto();
    if (Spells::StandsPerCaster(*spellInfo))
    {
        return true;
    }

    bool const joinsOneByOne = holder.IsPersistent();
    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        // an aura that was not or will not be applied on this unit decides nothing
        if (!other.m_auras[i] || (!holder.m_auras[i] && !joinsOneByOne))
        {
            continue;
        }

        // the name an area aura holds can be SPELL_AURA_NONE: the spell's data names it
        SpellEffectEntry const* spellEffect = spellInfo->GetSpellEffect(SpellEffectIndex(i));
        if (!Spells::AuraStandsPerCaster(spellEffect ? spellEffect->EffectAura : uint32(SPELL_AURA_NONE)))
        {
            return false;
        }
    }
    return true;
}

/**
 * @brief Adds an aura holder to the unit after stacking and conflict checks.
 *
 * The spell's aura-apply hook runs twice: before the stacking checks, with the holder not yet added (`real` false),
 * where a script may take an effect off the holder or cap its stack, and after the holder's auras are applied.
 * A stack added to a caster's holder applies the spell's target limit again (RetakeTargetLimit).
 * A periodic effect its caster applies again, of a spell that does not stack, keeps the time its old aura had to the
 * next tick and lasts its full duration after it (CarryPeriodicTimers); a damage-over-time effect that carries its
 * remaining damage spreads the old and the new totals over the new tick count. A holder whose script capped its stack
 * (SpellAuraHolder::SetStackCap) and that is at its cap is refreshed by its caster's re-application. Another caster's
 * holder of the same spell stays or goes as OtherCastersHolderStays says.
 *
 * @param holder The aura holder to add.
 * @return True if the holder remained applied; otherwise, false.
 */
bool UnitAuras::AddSpellAuraHolder(SpellAuraHolder* holder)
{
    SpellEntry const* aurSpellInfo = holder->GetSpellProto();

    // ghost spell check, allow apply any auras at player loading in ghost mode (will be cleanup after load)
    if (!m_owner.IsAlive() && !IsDeathPersistentSpell(aurSpellInfo) &&
        !IsDeathOnlySpell(aurSpellInfo) &&
        (m_owner.GetTypeId() != TYPEID_PLAYER || !m_owner.IsLoading()))
    {
        delete holder;
        return false;
    }

    if (holder->GetTarget() != &m_owner)
    {
        sLog.outError("Holder (spell %u) add to spell aura holder list of %s (lowguid: %u) but spell aura holder target is %s (lowguid: %u)",
                      holder->GetId(), (m_owner.GetTypeId() == TYPEID_PLAYER ? "player" : "creature"), m_owner.GetGUIDLow(),
                      (holder->GetTarget()->GetTypeId() == TYPEID_PLAYER ? "player" : "creature"), holder->GetTarget()->GetGUIDLow());
        delete holder;
        return false;
    }

    // the holder's script shapes it before the stacking checks see it: the holder is not in the map and none of its
    // auras is applied; the outcome is not read
    AuraApplyContext shapeCtx(m_owner, holder->GetCaster(), *aurSpellInfo, AuraHandle(*holder), false);
    SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(holder->GetId(), shapeCtx);

    // passive and persistent auras can stack with themselves any number of times
    if ((!holder->IsPassive() && !holder->IsPersistent()) || holder->IsAreaAura())
    {
        SpellAuraHolderBounds spair = GetSpellAuraHolderBounds(aurSpellInfo->ID);

        // take out same spell
        for (SpellAuraHolderMap::iterator iter = spair.first; iter != spair.second; ++iter)
        {
            SpellAuraHolder* foundHolder = iter->second;
            if (foundHolder->GetCasterGuid() == holder->GetCasterGuid())
            {
                // Aura can stack on self -> Stack it;
                if (aurSpellInfo->GetStackAmount())
                {
                    Spells::RetakeTargetLimit(*foundHolder, m_owner);
                    // can be created with >1 stack by some spell mods
                    foundHolder->ModStackAmount(holder->GetStackAmount());
                    delete holder;
                    return false;
                }

                // Check for coexisting Weapon-proced Auras
                if (holder->IsWeaponBuffCoexistableWith(foundHolder))
                {
                    continue;
                }

                uint32 ticksBeforeCarry[MAX_EFFECT_INDEX] = { 0, 0, 0 };
                for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
                {
                    if (Aura* aur = holder->GetAuraByEffectIndex(SpellEffectIndex(i)))
                    {
                        ticksBeforeCarry[i] = aur->GetAuraMaxTicks();
                    }
                }
                CarryPeriodicTimers(holder, foundHolder);

                // Carry over removed Aura's remaining damage if Aura still has ticks remaining, as it was before the
                // removed aura's done-side step: the new aura takes that step at its apply, once for all of it
                if (foundHolder->GetSpellProto()->HasAttribute(SPELL_ATTR_EX4_STACK_DOT_MODIFIER) ||
                    Spells::RollsUnspentDamage(foundHolder->GetId()))
                {
                    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
                    {
                        if (Aura* aur = holder->GetAuraByEffectIndex(SpellEffectIndex(i)))
                        {
                            // m_auraname can be modified to SPELL_AURA_NONE for area auras, use original
                            SpellEffectEntry const* spellEffect = aurSpellInfo->GetSpellEffect(SpellEffectIndex(i));
                            AuraType aurNameReal = AuraType(spellEffect ? spellEffect->EffectAura : 0);

                            if (aurNameReal == SPELL_AURA_PERIODIC_DAMAGE && aur->GetAuraDuration() > 0)
                            {
                                if (Aura* existing = foundHolder->GetAuraByEffectIndex(SpellEffectIndex(i)))
                                {
                                    const uint32 existingTicks = existing->GetAuraMaxTicks();
                                    const uint32 remainingTicks = existingTicks > existing->GetAuraTicks() ? existingTicks - existing->GetAuraTicks() : 0;

                                    aur->GetModifier()->m_amount = Spells::RolledOverTick(aur->GetModifier()->m_amount, ticksBeforeCarry[i],
                                                                                          existing->GetTickAmountBeforeDone(), remainingTicks,
                                                                                          aur->GetAuraMaxTicks());
                                }
                                else
                                {
                                    DEBUG_LOG("Holder (spell %u) on target (lowguid: %u) doesn't have aura on effect index %u. skipping.", aurSpellInfo->ID, holder->GetTarget()->GetGUIDLow(), i);
                                }
                            }
                        }
                    }
                }

                // can be only single
                RemoveSpellAuraHolder(foundHolder, AURA_REMOVE_BY_STACK);
                break;
            }

            if (!OtherCastersHolderStays(*holder, *foundHolder))
            {
                // can be only single (this check done at _each_ aura add)
                RemoveSpellAuraHolder(foundHolder, AURA_REMOVE_BY_STACK);
                break;
            }
        }
    }

    // normal spell or passive auras not stackable with other ranks
    if (!IsPassiveSpell(aurSpellInfo) || !IsPassiveSpellStackableWithRanks(aurSpellInfo))
    {
        // Hack exceptions for Vehicle/Linked auras
        if (!IsSpellHaveAura(aurSpellInfo, SPELL_AURA_CONTROL_VEHICLE) && !IsSpellHaveAura(aurSpellInfo, SPELL_AURA_TRIGGER_LINKED_AURA) &&
                !RemoveNoStackAurasDueToAuraHolder(holder))
        {
            delete holder;
            return false;                                   // couldn't remove conflicting aura with higher rank
        }
    }

    // update tracked aura targets list (before aura add to aura list, to prevent unexpected remove recently added aura).
    // A caster keeps one target of a single-target spell, one controlled vehicle, and for a spell with a target limit at
    // most that many targets, the oldest giving way to the newest.
    if (TrackedAuraType trackedType = holder->GetTrackedAuraType())
    {
        Unit* caster = holder->GetCaster();                 // caster not in world
        // a counted aura may land on another map than its caster, whose list only his own thread reads and writes
        if (caster && (trackedType != TRACK_AURA_TYPE_COUNTED || !caster->IsInWorld() || caster->IsOwnedByThisThread()))
        {
            if (trackedType == TRACK_AURA_TYPE_TARGET_LIMIT)
            {
                Spells::RemoveTargetsOverLimit(*caster, m_owner, aurSpellInfo);
            }

            // Only compare TrackedAuras of same tracking type
            TrackedAuraTargetMap& scTargets = caster->Auras().GetTrackedAuraTargets(trackedType);
            for (TrackedAuraTargetMap::iterator itr = scTargets.begin(); itr != scTargets.end();)
            {
                SpellEntry const* itr_spellEntry = itr->first;
                ObjectGuid itr_targetGuid = itr->second;    // Target on whom the tracked aura is

                if (itr_targetGuid == m_owner.GetObjectGuid())      // Note: I don't understand this check (based on old aura concepts, kept when adding holders)
                {
                    ++itr;
                    continue;
                }

                bool removed = false;
                switch (trackedType)
                {
                    case TRACK_AURA_TYPE_SINGLE_TARGET:
                        if (IsSingleTargetSpells(itr_spellEntry, aurSpellInfo))
                        {
                            removed = true;
                            // remove from target if target found
                            if (Unit* itr_target = m_owner.GetMap()->GetUnit(itr_targetGuid))
                            {
                                // his own: another caster's holder of the spell stays on the unit
                                // TODO AURA_REMOVE_BY_TRACKING (might require additional work elsewhere)
                                itr_target->Auras().RemoveAurasByCasterSpell(itr_spellEntry->ID, caster->GetObjectGuid());
                            }
                            else                            // Normally the tracking will be removed by the AuraRemoval
                            {
                                scTargets.erase(itr);
                            }
                        }
                        break;
                    case TRACK_AURA_TYPE_CONTROL_VEHICLE:
                    {
                        // find minimal effect-index that applies an aura
                        uint8 i = EFFECT_INDEX_0;
                        for (; i < MAX_EFFECT_INDEX; ++i)
                            if (IsAuraApplyEffect(aurSpellInfo, SpellEffectIndex(i)))
                            {
                                break;
                            }

                        // Remove auras when first holder is applied
                        if ((1 << i) & holder->GetAuraFlags())
                        {
                            removed = true;                 // each caster can only control one vehicle

                            // remove from target if target found
                            if (Unit* itr_target = m_owner.GetMap()->GetUnit(itr_targetGuid))
                            {
                                itr_target->Auras().RemoveAurasByCasterSpell(itr_spellEntry->ID, caster->GetObjectGuid(), AURA_REMOVE_BY_TRACKING);
                            }
                            else                            // Normally the tracking will be removed by the AuraRemoval
                            {
                                scTargets.erase(itr);
                            }
                        }
                        break;
                    }
                    case TRACK_AURA_TYPE_COUNTED:           // no limit: nobody gives way
                    case TRACK_AURA_TYPE_TARGET_LIMIT:      // RemoveTargetsOverLimit made room above
                        break;
                    case TRACK_AURA_TYPE_NOT_TRACKED:       // These two can never happen
                    case MAX_TRACKED_AURA_TYPES:
                        MANGOS_ASSERT(false);
                        break;
                }

                if (removed)
                {
                    // the removal erases the entry; one it left (the unit holds no aura of his any more) goes here,
                    // or the loop would come to it for ever
                    auto const left = scTargets.equal_range(itr_spellEntry);
                    for (auto entry = left.first; entry != left.second; ++entry)
                    {
                        if (entry->second == itr_targetGuid)
                        {
                            scTargets.erase(entry);
                            break;
                        }
                    }
                    itr = scTargets.begin();                // list can be chnaged at remove aura
                    continue;
                }

                ++itr;
            }

            switch (trackedType)
            {
                case TRACK_AURA_TYPE_CONTROL_VEHICLE:       // Only track the controlled vehicle, no secondary effects
                    if (!IsSpellHaveAura(aurSpellInfo, SPELL_AURA_CONTROL_VEHICLE, holder->GetAuraFlags()))
                    {
                        break;
                    }
                    [[fallthrough]];
                case TRACK_AURA_TYPE_SINGLE_TARGET:         // Register spell holder single target
                    scTargets.erase(aurSpellInfo);
                    scTargets.insert(TrackedAuraTargetMap::value_type(aurSpellInfo, m_owner.GetObjectGuid()));
                    break;
                case TRACK_AURA_TYPE_COUNTED:               // an entry left by a removal on another map is replaced
                {
                    auto const listed = scTargets.equal_range(aurSpellInfo);
                    for (auto itr = listed.first; itr != listed.second; ++itr)
                    {
                        if (itr->second == m_owner.GetObjectGuid())
                        {
                            scTargets.erase(itr);
                            break;
                        }
                    }
                    [[fallthrough]];
                }
                case TRACK_AURA_TYPE_TARGET_LIMIT:          // Register the spell holder's target as the caster's newest
                    scTargets.insert(TrackedAuraTargetMap::value_type(aurSpellInfo, m_owner.GetObjectGuid()));
                    break;
                default:
                    break;
            }
        }
    }

    // add aura, register in lists and arrays
    holder->_AddSpellAuraHolder();
    AddHolder(holder->GetId(), holder);

    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
        if (Aura* aur = holder->GetAuraByEffectIndex(SpellEffectIndex(i)))
        {
            AddAuraToModList(aur);
        }

    // a cast from an apply step, the apply hook or a boost may take the holder off again (a spell it may not stand
    // with): its delete then waits for the next CleanupDeletedAuras
    holder->SetBeingAdded(true);
    holder->ApplyAuraModifiers(true, true);                 // This is the place where auras are actually applied onto the target
    DEBUG_FILTER_LOG(LOG_FILTER_SPELL_CAST, "Holder of spell %u now is in use", holder->GetId());

    // if aura deleted before boosts apply ignore
    // this can be possible it it removed indirectly by triggered spell effect at ApplyModifier
    if (!holder->IsDeleted())
    {
        AuraApplyContext applyCtx(m_owner, holder->GetCaster(), *holder->GetSpellProto(), AuraHandle(*holder), true);
        if (!SpellHandlerRegistry::Game().Dispatch<AuraApplyHook>(holder->GetId(), applyCtx).IsReturn() &&
            !holder->IsDeleted())
        {
            holder->HandleSpellSpecificBoosts(true);
        }
    }
    holder->SetBeingAdded(false);

    return !holder->IsDeleted();
}

/**
 * @brief Registers an aura in the unit's modifier lookup list.
 *
 * @param aura The aura to register.
 */
void UnitAuras::AddAuraToModList(Aura* aura)
{
    if (aura->GetModifier()->m_auraname < TOTAL_AURAS)
    {
        ByType(aura->GetModifier()->m_auraname).push_back(aura);
    }
}

/**
 * @brief Removes aura ranks that conflict with a spell being applied.
 *
 * @param spellId The spell identifier whose rank chain is checked.
 */
void UnitAuras::RemoveRankAurasDueToSpell(uint32 spellId)
{
    SpellEntry const* spellInfo = sSpellStore.LookupEntry(spellId);
    if (!spellInfo)
    {
        return;
    }
    SpellAuraHolderMap::const_iterator i, next;
    for (i = GetSpellAuraHolderMap().begin(); i != GetSpellAuraHolderMap().end(); i = next)
    {
        next = i;
        ++next;
        uint32 i_spellId = (*i).second->GetId();
        if ((*i).second && i_spellId && i_spellId != spellId)
        {
            if (sSpellMgr.IsRankSpellDueToSpell(spellInfo, i_spellId))
            {
                RemoveAurasDueToSpell(i_spellId);

                if (GetSpellAuraHolderMap().empty())
                {
                    break;
                }
                else
                {
                    next =  GetSpellAuraHolderMap().begin();
                }
            }
        }
    }
}

/**
 * @brief Removes non-stacking auras that conflict with an incoming aura holder.
 *
 * Another caster's holder of the incoming holder's own spell stays when OtherCastersHolderStays says so, unless the
 * spell is of a kind a unit holds once from any caster (IsSingleFromSpellSpecificPerTarget).
 *
 * @param holder The incoming aura holder.
 * @return True if conflicts were resolved and the holder may proceed; otherwise, false.
 */
bool UnitAuras::RemoveNoStackAurasDueToAuraHolder(SpellAuraHolder* holder)
{
    if (!holder)
    {
        return false;
    }

    SpellEntry const* spellProto = holder->GetSpellProto();
    if (!spellProto)
    {
        return false;
    }

    uint32 spellId = holder->GetId();

    // passive spell special case (only non stackable with ranks)
    if (IsPassiveSpell(spellProto))
    {
        if (IsPassiveSpellStackableWithRanks(spellProto))
        {
            return true;
        }
    }

    SpellSpecific spellId_spec = GetSpellSpecific(spellId);

    SpellAuraHolderMap::iterator i, next;
    for (i = GetSpellAuraHolderMap().begin(); i != GetSpellAuraHolderMap().end(); i = next)
    {
        next = i;
        ++next;
        if (!(*i).second)
        {
            continue;
        }

        SpellEntry const* i_spellProto = (*i).second->GetSpellProto();

        if (!i_spellProto)
        {
            continue;
        }

        uint32 i_spellId = i_spellProto->ID;

        // early checks that spellId is passive non stackable spell
        if (IsPassiveSpell(i_spellProto))
        {
            // passive non-stackable spells not stackable only for same caster
            if (holder->GetCasterGuid() != i->second->GetCasterGuid())
            {
                continue;
            }

            // passive non-stackable spells not stackable only with another rank of same spell
            if (!sSpellMgr.IsRankSpellDueToSpell(spellProto, i_spellId))
            {
                continue;
            }
        }

        // prevent triggering aura of removing aura that triggered it
        if (((*i).second->GetTriggeredBy() && (*i).second->GetTriggeredBy()->ID == spellId)
            || (holder->GetTriggeredBy() && holder->GetTriggeredBy()->ID == i_spellId))
        {
            continue;
        }

        // a ground effect's aura that gives way is replaced: its ground must not push the later one off in turn
        AuraRemoveMode const giveWay = i->second->IsPersistent() ? AURA_REMOVE_BY_STACK : AURA_REMOVE_BY_DEFAULT;

        SpellSpecific i_spellId_spec = GetSpellSpecific(i_spellId);

        // single allowed spell specific from same caster or from any caster at target
        bool is_spellSpecPerTargetPerCaster = IsSingleFromSpellSpecificPerTargetPerCaster(spellId_spec, i_spellId_spec);

        // (the single and the raid form of one raid buff are one a target too, whoever cast them)
        bool is_spellSpecPerTarget = Spells::SameRaidBuffForms(spellId, i_spellId) ||
                                     IsSingleFromSpellSpecificPerTarget(spellId_spec, i_spellId_spec);
        if (is_spellSpecPerTarget || (is_spellSpecPerTargetPerCaster && holder->GetCasterGuid() == (*i).second->GetCasterGuid()))
        {
            // can not remove higher rank
            if (sSpellMgr.IsRankSpellDueToSpell(spellProto, i_spellId))
                if (CompareAuraRanks(spellId, i_spellId) < 0)
                {
                    return false;
                }

            // Its a parent aura (create this aura in ApplyModifier)
            if ((*i).second->IsInUse())
            {
                sLog.outError("SpellAuraHolder (Spell %u) is in process but attempt removed at SpellAuraHolder (Spell %u) adding, need add stack rule for UnitAuras::RemoveNoStackAurasDueToAuraHolder", i->second->GetId(), holder->GetId());
                continue;
            }

            if (is_spellSpecPerTarget)
            {
                RemoveAurasDueToSpell(i_spellId, NULL, giveWay);
            }
            else                                            // one for each caster: another caster's stays
            {
                RemoveAurasByCasterSpell(i_spellId, holder->GetCasterGuid());
            }

            if (GetSpellAuraHolderMap().empty())
            {
                break;
            }
            else
            {
                next =  GetSpellAuraHolderMap().begin();
            }

            continue;
        }

        // two spells of one slot a caster: his own takes the other off, another caster's stays
        if (Spells::SharesCastersSlot(spellId, i_spellId))
        {
            if (holder->GetCasterGuid() != i->second->GetCasterGuid())
            {
                continue;
            }
            // Its a parent aura (create this aura in ApplyModifier)
            if ((*i).second->IsInUse())
            {
                sLog.outError("SpellAuraHolder (Spell %u) is in process but attempt removed at SpellAuraHolder (Spell %u) adding, need add stack rule for UnitAuras::RemoveNoStackAurasDueToAuraHolder", i->second->GetId(), holder->GetId());
                continue;
            }
            RemoveAurasByCasterSpell(i_spellId, holder->GetCasterGuid());
            if (GetSpellAuraHolderMap().empty())
            {
                break;
            }
            next = GetSpellAuraHolderMap().begin();
            continue;
        }

        // the rules below compare two spells: another caster's holder of the same spell is not theirs to remove
        if (i_spellId == spellId && holder->GetCasterGuid() != i->second->GetCasterGuid() &&
            OtherCastersHolderStays(*holder, *i->second))
        {
            continue;
        }

        // spell with spell specific that allow single ranks for spell from diff caster
        // same caster case processed or early or later
        bool is_spellPerTarget = IsSingleFromSpellSpecificSpellRanksPerTarget(spellId_spec, i_spellId_spec);
        if (is_spellPerTarget && holder->GetCasterGuid() != (*i).second->GetCasterGuid() && sSpellMgr.IsRankSpellDueToSpell(spellProto, i_spellId))
        {
            // can not remove higher rank
            if (CompareAuraRanks(spellId, i_spellId) < 0)
            {
                return false;
            }

            // Its a parent aura (create this aura in ApplyModifier)
            if ((*i).second->IsInUse())
            {
                sLog.outError("SpellAuraHolder (Spell %u) is in process but attempt removed at SpellAuraHolder (Spell %u) adding, need add stack rule for UnitAuras::RemoveNoStackAurasDueToAuraHolder", i->second->GetId(), holder->GetId());
                continue;
            }
            RemoveAurasDueToSpell(i_spellId, NULL, giveWay);

            if (GetSpellAuraHolderMap().empty())
            {
                break;
            }
            else
            {
                next =  GetSpellAuraHolderMap().begin();
            }

            continue;
        }

        // non single (per caster) per target spell specific (possible single spell per target at caster)
        if (!is_spellSpecPerTargetPerCaster && !is_spellSpecPerTarget)
        {
            // a talent that can trigger the standing spell keeps it, but not beside a second bleed debuff: the
            // class mask is read without its family
            int32 const bleed = Spells::BleedVulnerability(*spellProto);
            int32 const standing = bleed ? Spells::BleedVulnerability(*i_spellProto) : 0;
            SpellEntry const* triggeredBy = holder->GetTriggeredBy();
            if (!standing && triggeredBy && sSpellMgr.IsSpellCanAffectSpell(triggeredBy, i_spellProto))
            {
                continue;
            }

            if (sSpellMgr.IsNoStackSpellDueToSpell(spellProto->ID, i_spellProto->ID))
            {
                // a weaker bleed debuff is not put on over a stronger one
                if (standing && bleed < standing)
                {
                    return false;
                }

                // Its a parent aura (create this aura in ApplyModifier)
                if ((*i).second->IsInUse())
                {
                    sLog.outError("SpellAuraHolder (Spell %u) is in process but attempt removed at SpellAuraHolder (Spell %u) adding, need add stack rule for UnitAuras::RemoveNoStackAurasDueToAuraHolder", i->second->GetId(), holder->GetId());
                    continue;
                }
                RemoveAurasDueToSpell(i_spellId, NULL, giveWay);

                if (GetSpellAuraHolderMap().empty())
                {
                    break;
                }
                else
                {
                    next = GetSpellAuraHolderMap().begin();
                }
            }
            continue;
        }

        // Potions stack aura by aura (elixirs/flask already checked)
        if ( spellProto->GetSpellFamilyName() == SPELLFAMILY_POTION && i_spellProto->GetSpellFamilyName() == SPELLFAMILY_POTION )
        {
            if (IsNoStackAuraDueToAura(spellId, i_spellId))
            {
                if (CompareAuraRanks(spellId, i_spellId) < 0)
                {
                    return false;                        // can not remove higher rank
                }

                // Its a parent aura (create this aura in ApplyModifier)
                if ((*i).second->IsInUse())
                {
                    sLog.outError("SpellAuraHolder (Spell %u) is in process but attempt removed at SpellAuraHolder (Spell %u) adding, need add stack rule for UnitAuras::RemoveNoStackAurasDueToAuraHolder", i->second->GetId(), holder->GetId());
                    continue;
                }
                RemoveAurasDueToSpell(i_spellId, NULL, giveWay);

                if (GetSpellAuraHolderMap().empty())
                {
                    break;
                }
                else
                {
                    next =  GetSpellAuraHolderMap().begin();
                }
            }
        }
    }
    return true;
}

/**
 * @brief Removes one aura effect index from all holders of a spell except an optional aura.
 *
 * @param spellId The spell identifier.
 * @param effindex The effect index to remove.
 * @param except An aura instance to keep.
 */
void UnitAuras::RemoveAura(uint32 spellId, SpellEffectIndex effindex, Aura* except)
{
    SpellAuraHolderBounds spair = GetSpellAuraHolderBounds(spellId);
    for (SpellAuraHolderMap::iterator iter = spair.first; iter != spair.second;)
    {
        Aura* aur = iter->second->m_auras[effindex];
        if (aur && aur != except)
        {
            RemoveSingleAuraFromSpellAuraHolder(iter->second, effindex);
            // may remove holder
            spair = GetSpellAuraHolderBounds(spellId);
            iter = spair.first;
        }
        else
        {
            ++iter;
        }
    }
}

void UnitAuras::RemoveOwnClassBuffs(uint32 classFamily)
{
    std::vector<uint32> leaving;
    for (auto const& held : GetSpellAuraHolderMap())
    {
        SpellEntry const* spell = held.second->GetSpellProto();
        SpecSwitchAura const aura =
        {
            spell->ID,
            uint32(spell->GetSpellFamilyName()),
            held.second->GetCasterGuid() == m_owner.GetObjectGuid(),
            !held.second->GetCastItemGuid().IsEmpty(),
            IsPassiveSpell(spell),
            IsStanceSpell(*spell),
            IsPositiveSpell(spell->ID)
        };
        if (LeavesAtSpecSwitch(aura, classFamily))
        {
            leaving.push_back(spell->ID);
        }
    }

    for (uint32 spellId : leaving)
    {
        RemoveAurasByCasterSpell(spellId, m_owner.GetObjectGuid());
    }
}

/**
 * @brief Removes a specific spell's auras from a specific caster.
 *
 * @param spellId The spell identifier.
 * @param casterGuid The caster GUID to match.
 */
void UnitAuras::RemoveAurasByCasterSpell(uint32 spellId, ObjectGuid casterGuid, AuraRemoveMode mode /*=AURA_REMOVE_BY_DEFAULT*/)
{
    SpellAuraHolderBounds spair = GetSpellAuraHolderBounds(spellId);
    for (SpellAuraHolderMap::iterator iter = spair.first; iter != spair.second;)
    {
        if (iter->second->GetCasterGuid() == casterGuid)
        {
            RemoveSpellAuraHolder(iter->second, mode);
            spair = GetSpellAuraHolderBounds(spellId);
            iter = spair.first;
        }
        else
        {
            ++iter;
        }
    }
}

/**
 * @brief Removes one aura effect index from holders matching a spell and caster.
 *
 * @param spellId The spell identifier.
 * @param effindex The effect index to remove.
 * @param casterGuid The caster GUID to match.
 * @param mode The aura removal mode.
 */
void UnitAuras::RemoveSingleAuraFromSpellAuraHolder(uint32 spellId, SpellEffectIndex effindex, ObjectGuid casterGuid, AuraRemoveMode mode)
{
    SpellAuraHolderBounds spair = GetSpellAuraHolderBounds(spellId);
    for (SpellAuraHolderMap::iterator iter = spair.first; iter != spair.second;)
    {
        Aura* aur = iter->second->m_auras[effindex];
        if (aur && aur->GetCasterGuid() == casterGuid)
        {
            RemoveSingleAuraFromSpellAuraHolder(iter->second, effindex, mode);
            spair = GetSpellAuraHolderBounds(spellId);
            iter = spair.first;
        }
        else
        {
            ++iter;
        }
    }
}

/**
 * @brief Removes aura stacks from a dispelled spell.
 *
 * @param spellId The dispelled spell identifier.
 * @param stackAmount The number of stacks to remove.
 * @param casterGuid The caster GUID to match.
 * @param dispeller The unit whose dispel takes the stacks; the holder this call removes names it to the AuraRemove
 * hooks (AuraRemoveContext::dispeller), and a dispel with a backlash casts it at him.
 */
void UnitAuras::RemoveAuraHolderDueToSpellByDispel(uint32 spellId, uint32 stackAmount, ObjectGuid casterGuid, Unit* dispeller)
{
    DispelScope const dispelling(dispeller, spellId, casterGuid);
    // a spell that blooms when a dispel takes it (Spells::DispelBloomOf): the bloom of the stacks taken
    if (uint32 const bloom = Spells::DispelBloomOf(spellId))
    {
        SpellAuraHolder* holder = GetSpellAuraHolder(spellId, casterGuid);
        if (Aura* dummy = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_1) : NULL)
        {
            int32 amount = (dummy->GetModifier()->m_amount / dummy->GetStackAmount()) * stackAmount;
            if (Unit* caster = holder->GetCaster())
            {
                amount = Spells::BloomAmount(*caster, spellId, amount);
            }
            m_owner.CastCustomSpell(&m_owner, bloom, &amount, NULL, NULL, true, NULL, dummy, casterGuid);
        }
    }
    RemoveAuraHolderFromStack(spellId, stackAmount, casterGuid, AURA_REMOVE_BY_DISPEL);
}

void UnitAuras::RemoveAurasDueToSpellBySteal(uint32 spellId, ObjectGuid casterGuid, Unit* stealer)
{
    SpellAuraHolder* holder = GetSpellAuraHolder(spellId, casterGuid);
    SpellEntry const* spellProto = sSpellStore.LookupEntry(spellId);
    SpellAuraHolder* new_holder = CreateSpellAuraHolder(spellProto, stealer, &m_owner);

    // set its duration and maximum duration
    // max duration 2 minutes (in msecs)
    int32 dur = holder->GetAuraDuration();
    int32 max_dur = 2 * MINUTE * IN_MILLISECONDS;
    int32 new_max_dur = max_dur > dur ? dur : max_dur;
    new_holder->SetAuraMaxDuration(new_max_dur);
    new_holder->SetAuraDuration(new_max_dur);

    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        Aura* aur = holder->GetAuraByEffectIndex(SpellEffectIndex(i));

        if (!aur)
        {
            continue;
        }

        int32 basePoints = aur->GetBasePoints();
        // construct the new aura for the attacker - will never return NULL, it's just a wrapper for
        // some different constructors
        Aura* new_aur = CreateAura(spellProto, aur->GetEffIndex(), &basePoints, new_holder, stealer, &m_owner);

        // set periodic to do at least one tick (for case when original aura has been at last tick preparing)
        int32 periodic = aur->GetModifier()->periodictime;
        new_aur->GetModifier()->periodictime = periodic < new_max_dur ? periodic : new_max_dur;

        // add the new aura to stealer
        new_holder->AddAura(new_aur, new_aur->GetEffIndex());
    }

    if (holder->ModStackAmount(-1))
        // Remove aura as dispel
        RemoveSpellAuraHolder(holder, AURA_REMOVE_BY_DISPEL);

    // strange but intended behaviour: Stolen single target auras won't be treated as single targeted
    new_holder->SetTrackedAuraType(TRACK_AURA_TYPE_NOT_TRACKED);

    // the unit stolen from is never the caster: what it cast on itself is now the stealer's, what another cast on it
    // stays that one's (retail 4.3.4 captures, build 15595)
    ObjectGuid const newCaster = casterGuid == m_owner.GetObjectGuid() ? stealer->GetObjectGuid() : casterGuid;
    new_holder->SetLoadedState(newCaster, ObjectGuid(), new_holder->GetStackAmount(), new_holder->GetAuraCharges(),
                               new_max_dur, new_max_dur);
    new_holder->SetStolen();

    if (stealer->Auras().AddSpellAuraHolder(new_holder))
    {
        // a stolen aura is no spell's hit, so it procs from the add on
        new_holder->SetState(SPELLAURAHOLDER_STATE_READY);
    }
}

/**
 * @brief Cancels all aura holders for a specific spell.
 *
 * @param spellId The spell identifier.
 */
void UnitAuras::RemoveAurasDueToSpellByCancel(uint32 spellId)
{
    SpellAuraHolderBounds spair = GetSpellAuraHolderBounds(spellId);
    for (SpellAuraHolderMap::iterator iter = spair.first; iter != spair.second;)
    {
        RemoveSpellAuraHolder(iter->second, AURA_REMOVE_BY_CANCEL);
        spair = GetSpellAuraHolderBounds(spellId);
        iter = spair.first;
    }
}

/**
 * @brief Removes all auras matching a dispel type and optional caster.
 *
 * @param type The dispel type to match.
 * @param casterGuid An optional caster GUID filter.
 */
void UnitAuras::RemoveAurasWithDispelType(DispelType type, ObjectGuid casterGuid)
{
    // Create dispel mask by dispel type
    uint32 dispelMask = GetDispellMask(type);
    // Dispel all existing auras vs current dispel type
    SpellAuraHolderMap& auras = GetSpellAuraHolderMap();
    for (SpellAuraHolderMap::iterator itr = auras.begin(); itr != auras.end();)
    {
        SpellEntry const* spell = itr->second->GetSpellProto();
        if (((1<<spell->GetDispel()) & dispelMask) && (!casterGuid || casterGuid == itr->second->GetCasterGuid()))
        {
            // Dispel aura
            RemoveAurasDueToSpell(spell->ID);
            itr = auras.begin();
        }
        else
        {
            ++itr;
        }
    }
}

/**
 * @brief Reduces stacks on a spell aura holder and removes it if emptied.
 *
 * @param spellId The spell identifier.
 * @param stackAmount The number of stacks to remove.
 * @param casterGuid An optional caster GUID filter.
 * @param mode The aura removal mode if the holder is removed.
 */
void UnitAuras::RemoveAuraHolderFromStack(uint32 spellId, uint32 stackAmount, ObjectGuid casterGuid, AuraRemoveMode mode)
{
    SpellAuraHolderBounds spair = GetSpellAuraHolderBounds(spellId);
    for (SpellAuraHolderMap::iterator iter = spair.first; iter != spair.second; ++iter)
    {
        if (!casterGuid || iter->second->GetCasterGuid() == casterGuid)
        {
            if (iter->second->ModStackAmount(-int32(stackAmount)))
            {
                RemoveSpellAuraHolder(iter->second, mode);
                break;
            }
        }
    }
}

/**
 * @brief Removes all aura holders for a spell except an optional holder.
 *
 * @param spellId The spell identifier.
 * @param except A holder to keep.
 * @param mode The aura removal mode.
 */
void UnitAuras::RemoveAurasDueToSpell(uint32 spellId, SpellAuraHolder* except, AuraRemoveMode mode)
{
    SpellEntry const* spellEntry = sSpellStore.LookupEntry(spellId);
    if (spellEntry && spellEntry->Difficulty && m_owner.IsInWorld() && m_owner.GetMap()->IsDungeon())
    {
        if (SpellEntry const* spellDiffEntry = GetSpellEntryByDifficulty(spellEntry->Difficulty, m_owner.GetMap()->GetDifficulty(), m_owner.GetMap()->IsRaid()))
        {
            spellId = spellDiffEntry->ID;
        }
    }
    SpellAuraHolderBounds bounds = GetSpellAuraHolderBounds(spellId);
    for (SpellAuraHolderMap::iterator iter = bounds.first; iter != bounds.second;)
    {
        if (iter->second != except)
        {
            RemoveSpellAuraHolder(iter->second, mode);
            bounds = GetSpellAuraHolderBounds(spellId);
            iter = bounds.first;
        }
        else
        {
            ++iter;
        }
    }
}

/**
 * @brief Removes aura holders created by a specific item spell cast.
 *
 * @param castItem The casting item.
 * @param spellId The spell identifier.
 */
void UnitAuras::RemoveAurasDueToItemSpell(Item* castItem, uint32 spellId)
{
    SpellAuraHolderBounds bounds = GetSpellAuraHolderBounds(spellId);
    for (SpellAuraHolderMap::iterator iter = bounds.first; iter != bounds.second;)
    {
        if (iter->second->GetCastItemGuid() == castItem->GetObjectGuid())
        {
            RemoveSpellAuraHolder(iter->second);
            bounds = GetSpellAuraHolderBounds(spellId);
            iter = bounds.first;
        }
        else
        {
            ++iter;
        }
    }
}

/**
 * @brief Removes all aura holders whose interrupt flags match a mask.
 *
 * @param flags The interrupt flag mask.
 */
void UnitAuras::RemoveAurasWithInterruptFlags(uint32 flags)
{
    for (SpellAuraHolderMap::iterator iter = GetSpellAuraHolderMap().begin(); iter != GetSpellAuraHolderMap().end();)
    {
        if (iter->second->GetSpellProto()->GetAuraInterruptFlags() & flags)
        {
            RemoveSpellAuraHolder(iter->second);
            iter = GetSpellAuraHolderMap().begin();
        }
        else
        {
            ++iter;
        }
    }
}

/**
 * @brief Removes all aura holders whose spells have a specific attribute mask.
 *
 * @param flags The spell attribute mask.
 */
void UnitAuras::RemoveAurasWithAttribute(uint32 flags)
{
    for (SpellAuraHolderMap::iterator iter = GetSpellAuraHolderMap().begin(); iter != GetSpellAuraHolderMap().end();)
    {
        if (iter->second->GetSpellProto()->HasAttribute((SpellAttributes)flags))
        {
            RemoveSpellAuraHolder(iter->second);
            iter = GetSpellAuraHolderMap().begin();
        }
        else
        {
            ++iter;
        }
    }
}

void UnitAuras::RemoveAurasOnCast(SpellEntry const* castedSpellEntry)
{
    for (SpellAuraHolderMap::iterator iter = GetSpellAuraHolderMap().begin(); iter != GetSpellAuraHolderMap().end();)
    {
        SpellAuraHolder* holder = iter->second;
        SpellEntry const* spellEntry = holder->GetSpellProto();
        bool removeThisHolder = false;

        // a camouflaged unit stays so through its casts: an attack takes the hiding off when it goes off (Spell::cast)
        if (spellEntry->GetAuraInterruptFlags() & AURA_INTERRUPT_FLAG_UNK2 &&
            !IsSpellHaveAura(spellEntry, SPELL_AURA_CAMOUFLAGE))
        {
            if (castedSpellEntry->HasAttribute(SPELL_ATTR_EX_NOT_BREAK_STEALTH))
            {
                bool foundStealth = false;
                for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
                {
                    if (Aura* aura = holder->m_auras[i])
                    {
                        if (aura->GetModifier()->m_auraname == SPELL_AURA_MOD_STEALTH)
                        {
                            foundStealth = true;
                            break;
                        }
                    }
                }
                removeThisHolder = !foundStealth;
            }
            else
            {
                removeThisHolder = true;
            }
        }

        if (removeThisHolder)
        {
            RemoveSpellAuraHolder(iter->second);
            iter = GetSpellAuraHolderMap().begin();
        }
        else
        {
            ++iter;
        }
    }
}

/**
 * @brief Clears tracked target auras that no longer belong to this unit.
 */
void UnitAuras::RemoveNotOwnTrackedTargetAuras(uint32 newPhase)
{
    // tracked aura targets from other casters are removed if the phase does no more fit
    for (SpellAuraHolderMap::iterator iter = GetSpellAuraHolderMap().begin(); iter != GetSpellAuraHolderMap().end();)
    {
        TrackedAuraType trackedType = iter->second->GetTrackedAuraType();
        if (!trackedType || trackedType == TRACK_AURA_TYPE_COUNTED)
        {
            ++iter;
            continue;
        }

        if (trackedType == TRACK_AURA_TYPE_CONTROL_VEHICLE || iter->second->GetCasterGuid() != m_owner.GetObjectGuid())
        {
            if (!newPhase)
            {
                RemoveSpellAuraHolder(iter->second, Spells::EndsQuietlyOffMap(iter->second->GetId())
                    ? AURA_REMOVE_BY_LEAVING_MAP : AURA_REMOVE_BY_DEFAULT);
                iter = GetSpellAuraHolderMap().begin();
                continue;
            }
            else
            {
                Unit* caster = iter->second->GetCaster();
                if (!caster || !caster->InSamePhase(newPhase))
                {
                    RemoveSpellAuraHolder(iter->second);
                    iter = GetSpellAuraHolderMap().begin();
                    continue;
                }
            }
        }

        ++iter;
    }

    // tracked aura targets at other targets
    static_assert(TRACK_AURA_TYPE_COUNTED + 1 == MAX_TRACKED_AURA_TYPES,
                  "the loop stops before the counted type, which stays across a map change, so that type is the last");
    for (uint8 type = TRACK_AURA_TYPE_SINGLE_TARGET; type < TRACK_AURA_TYPE_COUNTED; ++type)
    {
        TrackedAuraTargetMap& scTargets = GetTrackedAuraTargets(TrackedAuraType(type));
        for (TrackedAuraTargetMap::iterator itr = scTargets.begin(); itr != scTargets.end();)
        {
            SpellEntry const* itr_spellEntry = itr->first;
            ObjectGuid itr_targetGuid = itr->second;

            if (itr_targetGuid != m_owner.GetObjectGuid())
            {
                if (!newPhase)
                {
                    scTargets.erase(itr);                   // remove for caster in any case

                    // remove from target if target found
                    if (Unit* itr_target = m_owner.GetMap()->GetUnit(itr_targetGuid))
                    {
                        uint32 const id = itr_spellEntry->ID;
                        SpellAuraHolder* const quiet = Spells::EndsQuietlyOffMap(id)
                            ? itr_target->Auras().GetSpellAuraHolder(id, m_owner.GetObjectGuid()) : NULL;
                        if (quiet)
                        {
                            itr_target->Auras().RemoveSpellAuraHolder(quiet, AURA_REMOVE_BY_LEAVING_MAP);
                        }
                        else
                        {
                            itr_target->Auras().RemoveAurasByCasterSpell(id, m_owner.GetObjectGuid());
                        }
                    }

                    itr = scTargets.begin();                // list can be changed at remove aura
                    continue;
                }
                else
                {
                    Unit* itr_target = m_owner.GetMap()->GetUnit(itr_targetGuid);
                    if (!itr_target || !itr_target->InSamePhase(newPhase))
                    {
                        scTargets.erase(itr);               // remove for caster in any case

                        // remove from target if target found
                        if (itr_target)
                        {
                            itr_target->Auras().RemoveAurasByCasterSpell(itr_spellEntry->ID, m_owner.GetObjectGuid());
                        }

                        itr = scTargets.begin();            // list can be changed at remove aura
                        continue;
                    }
                }
            }

            ++itr;
        }
    }
}

/**
 * @brief Removes an aura holder from the unit and cleans up its effects.
 *
 * @param holder The aura holder to remove.
 * @param mode The aura removal mode.
 */
void UnitAuras::RemoveSpellAuraHolder(SpellAuraHolder* holder, AuraRemoveMode mode)
{
    // Statue unsummoned at holder remove
    SpellEntry const* AurSpellInfo = holder->GetSpellProto();
    Totem* statue = NULL;
    Unit* caster = holder->GetCaster();
    if (IsChanneledSpell(AurSpellInfo) && caster)
        if (caster->GetTypeId() == TYPEID_UNIT && caster->IsTotem() && ((Totem*)caster)->GetTotemType() == TOTEM_STATUE)
        {
            statue = ((Totem*)caster);
        }

    SpellAuraHolderBounds bounds = GetSpellAuraHolderBounds(holder->GetId());
    for (SpellAuraHolderMap::iterator itr = bounds.first; itr != bounds.second; ++itr)
    {
        if (itr->second == holder)
        {
            EraseHolder(itr);                       // shifts the Unit::Update iterator off this entry first
            break;
        }
    }

    // asked while the holder still has its auras: the grounds they come from forget the unit, so that one that still
    // reaches it gives it the aura again. A caster on another map has no ground on this one
    if (caster && caster->FindMap() && caster->FindMap() == m_owner.FindMap() && holder->IsPersistent() &&
        Spells::GroundGivesAgain(mode))
    {
        caster->Casting().GetDynObject(holder->GetId(), &m_owner);
    }

    holder->SetRemoveMode(mode);
    holder->UnregisterAndCleanupTrackedAuras();

    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        if (Aura* aura = holder->m_auras[i])
        {
            RemoveAura(aura, mode);
        }
    }

    holder->_RemoveSpellAuraHolder();

    if (mode != AURA_REMOVE_BY_DELETE)
    {
        AuraRemoveContext removeCtx(m_owner, holder->GetCaster(), *holder->GetSpellProto(), AuraHandle(*holder), mode,
                                    DispellerOf(*holder, mode));
        if (!SpellHandlerRegistry::Game().Dispatch<AuraRemoveHook>(holder->GetId(), removeCtx).IsReturn())
        {
            holder->HandleSpellSpecificBoosts(false);
        }
    }

    if (statue)
    {
        statue->UnSummon();
    }

    // If holder in use (removed from code that plan access to it data after return)
    // store it in holder list with delayed deletion
    if (holder->IsInUse() || holder->IsBeingAdded())
    {
        holder->SetDeleted();
        DeferDelete(holder);
    }
    else
    {
        delete holder;
    }

    if (mode != AURA_REMOVE_BY_EXPIRE && IsChanneledSpell(AurSpellInfo) && !IsAreaOfEffectSpell(AurSpellInfo) &&
        caster && caster->GetObjectGuid() != m_owner.GetObjectGuid())
    {
        caster->Casting().InterruptSpell(CURRENT_CHANNELED_SPELL);
    }
}

/**
 * @brief Removes a single aura effect from a holder.
 *
 * @param holder The aura holder containing the effect.
 * @param index The effect index to remove.
 * @param mode The aura removal mode.
 */
void UnitAuras::RemoveSingleAuraFromSpellAuraHolder(SpellAuraHolder* holder, SpellEffectIndex index, AuraRemoveMode mode)
{
    Aura* aura = holder->GetAuraByEffectIndex(index);
    if (!aura)
    {
        return;
    }

    if (aura->IsLastAuraOnHolder())
    {
        RemoveSpellAuraHolder(holder, mode);
    }
    else
    {
        RemoveAura(aura, mode);
    }
}

/**
 * @brief Removes an aura instance and unapplies its modifiers.
 *
 * @param Aur The aura to remove.
 * @param mode The aura removal mode.
 */
void UnitAuras::RemoveAura(Aura* Aur, AuraRemoveMode mode)
{
    // remove from list before mods removing (prevent cyclic calls, mods added before including to aura list - use reverse order)
    if (Aur->GetModifier()->m_auraname < TOTAL_AURAS)
    {
        ByType(Aur->GetModifier()->m_auraname).remove(Aur);
    }

    // Set remove mode
    Aur->SetRemoveMode(mode);

    // some ShapeshiftBoosts at remove trigger removing other auras including parent Shapeshift aura
    // remove aura from list before to prevent deleting it before
    /// m_Auras.erase(i);

    DEBUG_FILTER_LOG(LOG_FILTER_SPELL_CAST, "Aura %u now is remove mode %d", Aur->GetModifier()->m_auraname, mode);

    // aura _MUST_ be remove from holder before unapply.
    // un-apply code expected that aura not find by diff searches
    // in another case it can be double removed for example, if target die/etc in un-apply process.
    Aur->GetHolder()->RemoveAura(Aur->GetEffIndex());

    // some auras also need to apply modifier (on caster) on remove
    if (mode == AURA_REMOVE_BY_DELETE)
    {
        switch (Aur->GetModifier()->m_auraname)
        {
                // need properly undo any auras with player-caster mover set (or will crash at next caster move packet)
            case SPELL_AURA_MOD_POSSESS:
            case SPELL_AURA_MOD_POSSESS_PET:
            case SPELL_AURA_CONTROL_VEHICLE:
                Aur->ApplyModifier(false, true);
                break;
            default: break;
        }
    }
    else
    {
        Aur->ApplyModifier(false, true);
    }

    // If aura in use (removed from code that plan access to it data after return)
    // store it in aura list with delayed deletion
    if (Aur->IsInUse())
    {
        DeferDelete(Aur);
    }
    else
    {
        delete Aur;
    }
}

/**
 * @brief Removes all aura holders from the unit.
 *
 * @param mode The aura removal mode.
 */
void UnitAuras::RemoveAllAuras(AuraRemoveMode mode /*= AURA_REMOVE_BY_DEFAULT*/)
{
    while (!GetSpellAuraHolderMap().empty())
    {
        SpellAuraHolderMap::iterator iter = GetSpellAuraHolderMap().begin();
        RemoveSpellAuraHolder(iter->second, mode);
    }
}

void UnitAuras::RemoveArenaAuras(bool onleave)
{
    // in join, remove positive buffs, on end, remove negative
    // used to remove positive visible auras in arenas
    for (SpellAuraHolderMap::iterator iter = GetSpellAuraHolderMap().begin(); iter != GetSpellAuraHolderMap().end();)
    {
        if (!iter->second->GetSpellProto()->HasAttribute(SPELL_ATTR_EX4_UNK21) &&
                !Spells::StandsWithItsPresence(iter->second->GetId()) &&  // a presence's hidden auras stay with it
                // don't remove stances, shadowform, pally/hunter auras
                !iter->second->IsPassive() &&               // don't remove passive auras
                (!iter->second->GetSpellProto()->HasAttribute(SPELL_ATTR_UNAFFECTED_BY_INVULNERABILITY) ||
                 !iter->second->GetSpellProto()->HasAttribute(SPELL_ATTR_UNK8)) &&
                // not unaffected by invulnerability auras or not having that unknown flag (that seemed the most probable)
                (iter->second->IsPositive() != onleave))    // remove positive buffs on enter, negative buffs on leave
        {
            RemoveSpellAuraHolder(iter->second);
            iter = GetSpellAuraHolderMap().begin();
        }
        else
        {
            ++iter;
        }
    }
}

/**
 * @brief Removes all non-persistent auras when the unit dies.
 */
void UnitAuras::RemoveAllAurasOnDeath()
{
    // used just after dieing to remove all visible auras
    // and disable the mods for the passive ones
    for (SpellAuraHolderMap::iterator iter = GetSpellAuraHolderMap().begin(); iter != GetSpellAuraHolderMap().end();)
    {
        if (!iter->second->IsPassive() && !iter->second->IsDeathPersistent())
        {
            RemoveSpellAuraHolder(iter->second, AURA_REMOVE_BY_DEATH);
            iter = GetSpellAuraHolderMap().begin();
        }
        else
        {
            ++iter;
        }
    }
}

/**
 * @brief Removes removable auras when the unit enters evade mode.
 */
void UnitAuras::RemoveAllAurasOnEvade()
{
    // used when evading to remove all auras except some special auras
    // Vehicle control auras / Fly should not be removed on evade - neither should linked auras
    for (SpellAuraHolderMap::iterator iter = GetSpellAuraHolderMap().begin(); iter != GetSpellAuraHolderMap().end();)
    {
        SpellEntry const* proto = iter->second->GetSpellProto();
        if (!IsSpellHaveAura(proto, SPELL_AURA_CONTROL_VEHICLE) && !IsSpellHaveAura(proto, SPELL_AURA_FLY))
        {
            RemoveSpellAuraHolder(iter->second, AURA_REMOVE_BY_DEFAULT);
            iter = GetSpellAuraHolderMap().begin();
        }
        else
        {
            ++iter;
        }
    }
}

/**
 * @brief Reduces the remaining duration of matching aura holders.
 *
 * @param spellId The spell identifier.
 * @param delaytime The delay amount in milliseconds.
 * @param casterGuid The caster GUID to match.
 */
void UnitAuras::DelaySpellAuraHolder(uint32 spellId, int32 delaytime, ObjectGuid casterGuid)
{
    SpellAuraHolderBounds bounds = GetSpellAuraHolderBounds(spellId);
    for (SpellAuraHolderMap::iterator iter = bounds.first; iter != bounds.second; ++iter)
    {
        SpellAuraHolder* holder = iter->second;

        if (casterGuid != holder->GetCasterGuid())
        {
            continue;
        }

        if (holder->GetAuraDuration() < delaytime)
        {
            holder->SetAuraDuration(0);
        }
        else
        {
            holder->SetAuraDuration(holder->GetAuraDuration() - delaytime);
        }

        holder->SendAuraUpdate(false);

        DEBUG_FILTER_LOG(LOG_FILTER_SPELL_CAST, "Spell %u partially interrupted on %s, new duration: %u ms", spellId, m_owner.GetGuidStr().c_str(), holder->GetAuraDuration());
    }
}

/**
 * @brief Unapplies all aura modifiers currently active on the unit.
 */
void UnitAuras::_RemoveAllAuraMods()
{
    for (SpellAuraHolderMap::const_iterator i = GetSpellAuraHolderMap().begin(); i != GetSpellAuraHolderMap().end(); ++i)
    {
        (*i).second->ApplyAuraModifiers(false);
    }
}

/**
 * @brief Reapplies all aura modifiers currently active on the unit.
 */
void UnitAuras::_ApplyAllAuraMods()
{
    for (SpellAuraHolderMap::const_iterator i = GetSpellAuraHolderMap().begin(); i != GetSpellAuraHolderMap().end(); ++i)
    {
        (*i).second->ApplyAuraModifiers(true);
    }
}

/**
 * @brief Checks whether the unit has an aura type that affects a specific spell.
 *
 * @param auraType The aura type to search.
 * @param spellProto The spell entry to test.
 * @return True if a matching aura affects the spell; otherwise, false.
 */
bool UnitAuras::HasAffectedAura(AuraType auraType, SpellEntry const* spellProto) const
{
    UnitAuras::AuraList const& auras = GetAurasByType(auraType);

    for (UnitAuras::AuraList::const_iterator itr = auras.begin(); itr != auras.end(); ++itr)
    {
        if ((*itr)->isAffectedOnSpell(spellProto))
        {
            return true;
        }
    }

    return false;
}

/**
 * @brief Gets an aura by spell id and effect index.
 *
 * @param spellId The spell identifier.
 * @param effindex The effect index.
 * @return The matching aura, or NULL if none exists.
 */
Aura* UnitAuras::GetAura(uint32 spellId, SpellEffectIndex effindex)
{
    SpellAuraHolderBounds bounds = GetSpellAuraHolderBounds(spellId);
    if (bounds.first != bounds.second)
    {
        return bounds.first->second->GetAuraByEffectIndex(effindex);
    }
    return NULL;
}

/**
 * @brief Gets an aura by spell id and effect index on a const unit.
 *
 * @param spellId The spell identifier.
 * @param effindex The effect index.
 * @return The matching aura, or NULL if none exists.
 */
Aura const* UnitAuras::GetAura(uint32 spellId, SpellEffectIndex effindex) const
{
    SpellAuraHolderConstBounds bounds = GetSpellAuraHolderBounds(spellId);
    if (bounds.first != bounds.second)
    {
        return bounds.first->second->GetAuraByEffectIndex(effindex);
    }
    return NULL;
}

/**
 * @brief Gets the first aura matching type, family, flags, and optional caster.
 *
 * @param type The aura type.
 * @param family The spell family.
 * @param familyFlag The required family flag mask.
 * @param casterGuid An optional caster GUID filter.
 * @return The matching aura, or NULL if none exists.
 */
Aura* UnitAuras::GetAura(AuraType type, SpellFamily family, uint64 familyFlag, uint32 familyFlag2, ObjectGuid casterGuid)
{
    AuraList const& auras = GetAurasByType(type);
    for (AuraList::const_iterator i = auras.begin(); i != auras.end(); ++i)
        if ((*i)->GetSpellProto()->IsFitToFamily(family, familyFlag, familyFlag2) &&
            (!casterGuid || (*i)->GetCasterGuid() == casterGuid))
        {
            return *i;
        }

    return NULL;
}

Aura* UnitAuras::GetTriggeredByClientAura(uint32 spellId) const
{
    MANGOS_ASSERT(spellId);

    AuraList const& auras = GetAurasByType(SPELL_AURA_PERIODIC_TRIGGER_BY_CLIENT);
    for (AuraList::const_iterator itr = auras.begin(); itr != auras.end(); ++itr)
    {
        SpellAuraHolder const* holder = (*itr)->GetHolder();
        if (!holder || holder->IsDeleted())
        {
            continue;
        }

        SpellEffectEntry const* spellEffect = holder->GetSpellProto()->GetSpellEffect(SpellEffectIndex((*itr)->GetEffIndex()));
        if (!spellEffect)
        {
            continue;
        }

        // NOTE for further development: If there are more spells of this aura type, it might be required to check that this is the effect that applies SPELL_AURA_PERIODIC_TRIGGER_BY_CLIENT
        if (holder->GetCasterGuid() == m_owner.GetObjectGuid() && spellEffect->EffectTriggerSpell == spellId)
        {
            return *itr;
        }
    }

    return NULL;
}

/**
 * @brief Checks whether the unit has a spell aura at a specific effect index.
 *
 * @param spellId The spell identifier.
 * @param effIndex The effect index.
 * @return True if a matching aura exists; otherwise, false.
 */
bool UnitAuras::HasAura(uint32 spellId, SpellEffectIndex effIndex) const
{
    //Find all auras with corresponding spellid, can be more than one
    SpellAuraHolderConstBounds spair = GetSpellAuraHolderBounds(spellId);
    for (SpellAuraHolderMap::const_iterator i_holder = spair.first; i_holder != spair.second; ++i_holder)
        if (i_holder->second->GetAuraByEffectIndex(effIndex))
        {
            return true;
        }

    return false;
}

bool UnitAuras::HasAuraOfDifficulty(uint32 spellId) const
{
    SpellEntry const* spellEntry = sSpellStore.LookupEntry(spellId);
    if (spellEntry && spellEntry->Difficulty && m_owner.IsInWorld() && m_owner.GetMap()->IsDungeon())
        if (SpellEntry const* spellDiffEntry = GetSpellEntryByDifficulty(spellEntry->Difficulty, m_owner.GetMap()->GetDifficulty(), m_owner.GetMap()->IsRaid()))
        {
            spellId = spellDiffEntry->ID;
        }

    return GetSpellAuraHolderMap().find(spellId) != GetSpellAuraHolderMap().end();
}

/**
 * @brief Removes all spells on the unit that apply a specific aura type.
 *
 * @param auraType The aura type to remove.
 */
void UnitAuras::RemoveSpellsCausingAura(AuraType auraType)
{
    for (AuraList::const_iterator iter = ByType(auraType).begin(); iter != ByType(auraType).end();)
    {
        RemoveAurasDueToSpell((*iter)->GetId());
        iter = ByType(auraType).begin();
    }
}

/**
 * @brief Removes spells applying an aura type except for one specific holder.
 *
 * @param auraType The aura type to remove.
 * @param except The aura holder to keep.
 */
void UnitAuras::RemoveSpellsCausingAura(AuraType auraType, SpellAuraHolder* except)
{
    for (AuraList::const_iterator iter = ByType(auraType).begin(); iter != ByType(auraType).end();)
    {
        // skip `except` aura
        if ((*iter)->GetHolder() == except)
        {
            ++iter;
            continue;
        }

        RemoveAurasDueToSpell((*iter)->GetId(), except);
        iter = ByType(auraType).begin();
    }
}

/**
 * @brief Removes stacked auras of a type from a specific caster.
 *
 * @param auraType The aura type to remove.
 * @param casterGuid The caster GUID whose auras should be removed.
 */
void UnitAuras::RemoveSpellsCausingAura(AuraType auraType, ObjectGuid casterGuid)
{
    for (AuraList::const_iterator iter = ByType(auraType).begin(); iter != ByType(auraType).end();)
    {
        if ((*iter)->GetCasterGuid() == casterGuid)
        {
            RemoveSpellAuraHolder((*iter)->GetHolder());
            iter = ByType(auraType).begin();
        }
        else
        {
            ++iter;
        }
    }
}

bool UnitAuras::HasAuraState(AuraState flag) const
{
    return m_owner.HasFlag(UNIT_FIELD_AURASTATE, 1 << (flag - 1));
}

bool UnitAuras::HasAuraStateForCaster(AuraState flag, ObjectGuid casterGuid) const
{
    if (!HasAuraState(flag))
    {
        return false;
    }

    // single per-caster aura state
    if (flag == AURA_STATE_CONFLAGRATE)
    {
        UnitAuras::AuraList const& dotList = GetAurasByType(SPELL_AURA_PERIODIC_DAMAGE);
        for (UnitAuras::AuraList::const_iterator i = dotList.begin(); i != dotList.end(); ++i)
        {
            // a periodic damage aura the caster put on the unit, of a spell the holder table gives this state (Immolate)
            if ((*i)->GetCasterGuid() == casterGuid && Spells::HolderAuraState((*i)->GetId()) == flag)
            {
                return true;
            }
        }

        return false;
    }

    return true;
}

bool HasHolderGivingAuraState(UnitAuras const& auras, AuraState flag)
{
    // the holders are keyed by their spell's id
    for (UnitAuras::SpellAuraHolderMap::value_type const& held : auras.GetSpellAuraHolderMap())
    {
        if (Spells::HolderAuraState(held.first) == flag)
        {
            return true;
        }
    }
    return false;
}

/**
 * @brief Applies or removes an aura state flag and updates dependent passive auras.
 *
 * @param flag The aura state flag.
 * @param apply True to apply the flag; false to remove it.
 */
void UnitAuras::ModifyAuraState(AuraState flag, bool apply)
{
    if (apply)
    {
        if (!m_owner.HasFlag(UNIT_FIELD_AURASTATE, 1 << (flag - 1)))
        {
            m_owner.SetFlag(UNIT_FIELD_AURASTATE, 1 << (flag - 1));
            m_owner.CastPassiveSpellsForAuraState(flag);    // nothing for a unit that knows no spells
        }
    }
    else
    {
        if (m_owner.HasFlag(UNIT_FIELD_AURASTATE, 1 << (flag - 1)))
        {
            m_owner.RemoveFlag(UNIT_FIELD_AURASTATE, 1 << (flag - 1));

            if (flag != AURA_STATE_ENRAGE)                  // enrage aura state triggering continues auras
            {
                UnitAuras::SpellAuraHolderMap& tAuras = GetSpellAuraHolderMap();
                for (UnitAuras::SpellAuraHolderMap::iterator itr = tAuras.begin(); itr != tAuras.end();)
                {
                    SpellEntry const* spellProto = (*itr).second->GetSpellProto();
                    // only what the unit cast itself: the state the spell asks for is its caster's
                    if (AuraState(spellProto->GetCasterAuraState()) == flag &&
                        itr->second->GetCasterGuid() == m_owner.GetObjectGuid())
                    {
                        RemoveSpellAuraHolder(itr->second);
                        itr = tAuras.begin();
                    }
                    else
                    {
                        ++itr;
                    }
                }
            }
        }
    }
}

/**
 * @brief Applies or removes a spell immunity entry.
 *
 * @param spellId The spell identifier granting the immunity.
 * @param op The immunity operation bucket.
 * @param type The immune type value.
 * @param apply True to apply the immunity; false to remove it.
 */
void UnitAuras::ApplySpellImmune(uint32 spellId, uint32 op, uint32 type, bool apply)
{
    if (apply)
    {
        for (SpellImmuneList::iterator itr = m_spellImmune[op].begin(), next; itr != m_spellImmune[op].end(); itr = next)
        {
            next = itr; ++next;
            if (itr->type == type)
            {
                m_spellImmune[op].erase(itr);
                next = m_spellImmune[op].begin();
            }
        }
        SpellImmune Immune;
        Immune.spellId = spellId;
        Immune.type = type;
        m_spellImmune[op].push_back(Immune);
    }
    else
    {
        for (SpellImmuneList::iterator itr = m_spellImmune[op].begin(); itr != m_spellImmune[op].end(); ++itr)
        {
            if (itr->spellId == spellId)
            {
                m_spellImmune[op].erase(itr);
                break;
            }
        }
    }
}

/**
 * @brief Applies or removes dispel immunity and optionally clears dispellable auras.
 *
 * @param spellProto The spell entry granting immunity.
 * @param type The dispel type.
 * @param apply True to apply immunity; false to remove it.
 */
void UnitAuras::ApplySpellDispelImmunity(const SpellEntry* spellProto, DispelType type, bool apply)
{
    ApplySpellImmune(spellProto->ID, IMMUNITY_DISPEL, type, apply);

    if (apply && spellProto->HasAttribute(SPELL_ATTR_EX_DISPEL_AURAS_ON_IMMUNITY))
    {
        RemoveAurasWithDispelType(type);
    }
}

int32 UnitAuras::CalculateAuraDuration(SpellEntry const* spellProto, uint32 effectMask, int32 duration, Unit const* caster, Spell const* spell /*=NULL*/)
{
    if (duration <= 0)
    {
        return duration;
    }

    int32 mechanicMod = 0;
    uint32 mechanicMask = GetSpellMechanicMask(spellProto, effectMask);

    for (int32 mechanic = FIRST_MECHANIC; mechanic < MAX_MECHANIC; ++mechanic)
    {
        if (!(mechanicMask & (1 << (mechanic - 1))))
        {
            continue;
        }

        int32 stackingMod = GetTotalAuraModifierByMiscValue(SPELL_AURA_MECHANIC_DURATION_MOD, mechanic);
        int32 nonStackingMod = GetMaxNegativeAuraModifierByMiscValue(SPELL_AURA_MECHANIC_DURATION_MOD_NOT_STACK, mechanic);

        mechanicMod = std::min(mechanicMod, std::min(stackingMod, nonStackingMod));
    }

    int32 dispelMod = 0;
    int32 dmgClassMod = 0;

    if (!IsPositiveSpell(spellProto))
    {
        dispelMod   = GetTotalAuraModifierByMiscValue(SPELL_AURA_MOD_DURATION_OF_EFFECTS_BY_DISPEL, spellProto->GetDispel());
        dmgClassMod = GetTotalAuraModifierByMiscValue(SPELL_AURA_MOD_DURATION_OF_MAGIC_EFFECTS, spellProto->GetDmgClass());
    }

    int32 durationMod = std::min(mechanicMod, std::min(dispelMod, dmgClassMod));

    if (durationMod != 0)
    {
        duration = int32(int64(duration) * (100 + durationMod) / 100);

        if (duration < 0)
        {
            duration = 0;
        }
    }

    if (caster == &m_owner)
    {
        // A spell that lasts its duration for each Holy Power its cast spent (Inquisition)
        if (spell && Spells::LastsPerHolyPower(spellProto->ID) &&
            m_owner.GetPowerIndex(POWER_HOLY_POWER) != INVALID_POWER_INDEX)
        {
            duration *= spell->GetUsedHolyPower();
        }
    }

    return duration;
}

/**
 * @brief Checks whether the unit currently has the frozen aura state.
 *
 * @return True if the unit is frozen; otherwise, false.
 */
bool UnitAuras::IsFrozen() const
{
    return HasAuraState(AURA_STATE_FROZEN);
}

/**
 * @brief Checks for a negative aura that uses a given interrupt flag.
 *
 * @param flag The interrupt flag to test.
 * @return True if a matching negative aura is active; otherwise, false.
 */
bool UnitAuras::hasNegativeAuraWithInterruptFlag(uint32 flag)
{
    for (SpellAuraHolderMap::const_iterator iter = GetSpellAuraHolderMap().begin(); iter != GetSpellAuraHolderMap().end(); ++iter)
    {
        if (!iter->second->IsPositive() && iter->second->GetSpellProto()->GetAuraInterruptFlags() & flag)
        {
            return true;
        }
    }
    return false;
}

/**
 * @brief Marks aura updates for group synchronization.
 *
 * @param slot The aura slot that changed.
 */
void UnitAuras::UpdateAuraForGroup(uint8 slot)
{
    if (m_owner.GetTypeId() == TYPEID_PLAYER)
    {
        ReportGroupFact(InstalledGroupCallbacks(m_owner.m_groupCallbacks).aura, GroupAuraFact{GROUP_UPDATE_FLAG_AURAS, slot});
    }
    else if (Pet* pet = ToPet(&m_owner))
    {
        if (pet->isControlled())
        {
            Unit* owner = m_owner.GetOwner();
            if (owner && (owner->GetTypeId() == TYPEID_PLAYER))
            {
                ReportGroupFact(InstalledGroupCallbacks(owner->m_groupCallbacks).petAura, PetGroupAuraFact{GROUP_UPDATE_FLAG_PET_AURAS, slot, pet});
            }
        }
    }
}

/**
 * @brief Finds a dummy aura with the specified spell identifier.
 *
 * @param spell_id The spell identifier to search for.
 * @return The matching aura, or null if not found.
 */
Aura* UnitAuras::GetDummyAura(uint32 spell_id) const
{
    UnitAuras::AuraList const& mDummy = GetAurasByType(SPELL_AURA_DUMMY);
    for (UnitAuras::AuraList::const_iterator itr = mDummy.begin(); itr != mDummy.end(); ++itr)
        if ((*itr)->GetId() == spell_id)
        {
            return *itr;
        }

    return NULL;
}

/**
 * @brief Registers a persistent pet aura for the unit.
 *
 * @param petSpell The pet aura definition.
 */
void UnitAuras::AddPetAura(PetAura const* petSpell)
{
    m_petAuras.insert(petSpell);
    if (Pet* pet = m_owner.GetPet())
    {
        pet->CastPetAura(petSpell);
    }
}

/**
 * @brief Unregisters a persistent pet aura from the unit.
 *
 * @param petSpell The pet aura definition.
 */
void UnitAuras::RemovePetAura(PetAura const* petSpell)
{
    m_petAuras.erase(petSpell);
    if (Pet* pet = m_owner.GetPet())
    {
        pet->Auras().RemoveAurasDueToSpell(petSpell->GetAura(pet->GetEntry()));
    }
}

/**
 * @brief Removes auras blocked by a granted mechanic immunity.
 *
 * @param mechMask The mechanic immunity mask.
 * @param exceptSpellId A spell to ignore during removal.
 * @param non_positive True to limit removal to non-positive auras.
 */
void UnitAuras::RemoveAurasAtMechanicImmunity(uint32 mechMask, uint32 exceptSpellId, bool non_positive /*= false*/)
{
    UnitAuras::SpellAuraHolderMap& auras = GetSpellAuraHolderMap();
    for (UnitAuras::SpellAuraHolderMap::iterator iter = auras.begin(); iter != auras.end();)
    {
        SpellEntry const* spell = iter->second->GetSpellProto();
        if (spell->ID == exceptSpellId)
        {
            ++iter;
        }
        else if (non_positive && iter->second->IsPositive())
        {
            ++iter;
        }
        else if (spell->HasAttribute(SPELL_ATTR_UNAFFECTED_BY_INVULNERABILITY))
        {
            ++iter;
        }
        else if (iter->second->HasMechanicMask(mechMask))
        {
            RemoveAurasDueToSpell(spell->ID);

            if (auras.empty())
            {
                break;
            }
            else
            {
                iter = auras.begin();
            }
        }
        else
        {
            ++iter;
        }
    }
}

/**
 * @brief Deletes aura holders and auras queued for deferred cleanup.
 */
void UnitAuras::CleanupDeletedAuras()
{
    // The lists are taken BEFORE the delete loops, so no destructor reached from here may queue a
    // deferred deletion: such a pointer would land in the emptied lists and survive to the next
    // call -- and, at the last call before the unit dies, trip ~Unit's DeferredEmpty() assert.
    // Nothing does today: Aura::~Aura and its three subclasses' destructors are empty, and
    // ~SpellAuraHolder only deletes its three m_auras[i], which are Auras.
    AuraList deletedAuras;
    SpellAuraHolderList deletedHolders;
    TakeDeferred(deletedAuras, deletedHolders);

    for (SpellAuraHolderList::const_iterator iter = deletedHolders.begin(); iter != deletedHolders.end(); ++iter)
    {
        delete *iter;
    }

    // really delete auras "deleted" while processing its ApplyModify code
    for (AuraList::const_iterator itr = deletedAuras.begin(); itr != deletedAuras.end(); ++itr)
    {
        delete *itr;
    }
}

/**
 * @brief Finds the first aura holder for a spell identifier.
 *
 * @param spellid The spell identifier to search for.
 * @return The matching aura holder, or null if none exists.
 */
SpellAuraHolder* UnitAuras::GetSpellAuraHolder(uint32 spellid) const
{
    SpellAuraHolderMap::const_iterator itr = GetSpellAuraHolderMap().find(spellid);
    return itr != GetSpellAuraHolderMap().end() ? itr->second : NULL;
}

int32 UnitAuras::GetAuraDuration(uint32 spellId) const
{
    SpellAuraHolder const* holder = GetSpellAuraHolder(spellId);
    return holder ? holder->GetAuraDuration() : 0;
}

/**
 * @brief Finds an aura holder for a spell cast by a specific caster.
 *
 * @param spellid The spell identifier to search for.
 * @param casterGuid The caster guid to match.
 * @return The matching aura holder, or null if none exists.
 */
SpellAuraHolder* UnitAuras::GetSpellAuraHolder(uint32 spellid, ObjectGuid casterGuid) const
{
    SpellAuraHolderConstBounds bounds = GetSpellAuraHolderBounds(spellid);
    for (SpellAuraHolderMap::const_iterator iter = bounds.first; iter != bounds.second; ++iter)
        if (iter->second->GetCasterGuid() == casterGuid)
        {
            return iter->second;
        }

    return NULL;
}

/**
 * @brief Registers or unregisters an aura in the proc-trigger-damage list.
 *
 * @param aura The aura to add or remove.
 * @param apply True to add the aura; false to remove it.
 */
void UnitAuras::ApplyAuraProcTriggerDamage(Aura* aura, bool apply)
{
    AuraList& tAuraProcTriggerDamage = ByType(SPELL_AURA_PROC_TRIGGER_DAMAGE);
    if (apply)
    {
        tAuraProcTriggerDamage.push_back(aura);
    }
    else
    {
        tAuraProcTriggerDamage.remove(aura);
    }
}

/**
 * @brief Tells a viewer every visible aura of this unit, when it has any.
 *
 * @param viewer The player whose client is told.
 */
void UnitAuras::SendVisibleAurasTo(Player& viewer) const
{
    if (m_visibleAuras.empty())
    {
        return;
    }

    sAuraNotices.VisibleAuras(viewer, m_owner);
}

/**
 * @brief Gets the current diminishing return level for a control group.
 *
 * @param group The diminishing return group.
 * @return The current diminishing level.
 */
DiminishingLevels UnitAuras::GetDiminishing(DiminishingGroup group)
{
    for (Diminishing::iterator i = m_Diminishing.begin(); i != m_Diminishing.end(); ++i)
    {
        if (i->DRGroup != group)
        {
            continue;
        }

        if (!i->hitCount)
        {
            return DIMINISHING_LEVEL_1;
        }

        if (!i->hitTime)
        {
            return DIMINISHING_LEVEL_1;
        }

        // If last spell was casted more than 15 seconds ago - reset the count.
        if (i->stack == 0 && getMSTimeDiff(i->hitTime, GameTime::GetGameTimeMS()) > 15 * IN_MILLISECONDS)
        {
            i->hitCount = DIMINISHING_LEVEL_1;
            return DIMINISHING_LEVEL_1;
        }
        // or else increase the count.
        else
        {
            return DiminishingLevels(i->hitCount);
        }
    }
    return DIMINISHING_LEVEL_1;
}

/**
 * @brief Increments the diminishing return counter for a control group.
 *
 * @param group The diminishing return group.
 */
void UnitAuras::IncrDiminishing(DiminishingGroup group)
{
    // Checking for existing in the table
    for (Diminishing::iterator i = m_Diminishing.begin(); i != m_Diminishing.end(); ++i)
    {
        if (i->DRGroup != group)
        {
            continue;
        }
        if (i->hitCount < DIMINISHING_LEVEL_IMMUNE)
        {
            i->hitCount += 1;
        }
        return;
    }
    m_Diminishing.push_back(DiminishingReturn(group, GameTime::GetGameTimeMS(), DIMINISHING_LEVEL_2));
}

/**
 * @brief Applies diminishing return rules to a control effect duration.
 *
 * @param group The diminishing return group.
 * @param duration The mutable duration in milliseconds.
 * @param caster The caster applying the effect.
 * @param Level The diminishing level being applied.
 * @param isReflected True when the effect was reflected.
 */
void UnitAuras::ApplyDiminishingToDuration(DiminishingGroup group, int32& duration, Unit* caster, DiminishingLevels Level, int32 limitduration, bool isReflected)
{
    if (duration == -1 || group == DIMINISHING_NONE || (!isReflected && caster->IsFriendlyTo(&m_owner)))
    {
        return;
    }

    // Duration of crowd control abilities on pvp target is limited by 10 sec. (2.2.0)
    if (limitduration > 0 && duration > limitduration)
    {
        // test pet/charm masters instead pets/charmeds
        Unit const* targetOwner = m_owner.GetCharmerOrOwner();
        Unit const* casterOwner = caster->GetCharmerOrOwner();

        Unit const* target = targetOwner ? targetOwner : &m_owner;
        Unit const* source = casterOwner ? casterOwner : caster;

        if (target->GetTypeId() == TYPEID_PLAYER && source->GetTypeId() == TYPEID_PLAYER)
        {
            duration = limitduration;
        }
    }

    float mod = 1.0f;

    // Some diminishings applies to mobs too (for example, Stun)
    if ((GetDiminishingReturnsGroupType(group) == DRTYPE_PLAYER && m_owner.GetTypeId() == TYPEID_PLAYER) || GetDiminishingReturnsGroupType(group) == DRTYPE_ALL)
    {
        DiminishingLevels diminish = Level;
        switch (diminish)
        {
            case DIMINISHING_LEVEL_1: break;
            case DIMINISHING_LEVEL_2: mod = 0.5f; break;
            case DIMINISHING_LEVEL_3: mod = 0.25f; break;
            case DIMINISHING_LEVEL_IMMUNE: mod = 0.0f; break;
            default: break;
        }
    }

    duration = int32(duration * mod);
}

/**
 * @brief Updates active stack tracking for a diminishing return group.
 *
 * @param group The diminishing return group.
 * @param apply True when an aura from the group is applied; false when it is removed.
 */
void UnitAuras::ApplyDiminishingAura(DiminishingGroup group, bool apply)
{
    // Checking for existing in the table
    for (Diminishing::iterator i = m_Diminishing.begin(); i != m_Diminishing.end(); ++i)
    {
        if (i->DRGroup != group)
        {
            continue;
        }

        if (apply)
        {
            i->stack += 1;
        }
        else if (i->stack)
        {
            i->stack -= 1;
            // Remember time after last aura from group removed
            if (i->stack == 0)
            {
                i->hitTime = GameTime::GetGameTimeMS();
            }
        }
        break;
    }
}

/**
 * @brief Checks whether the unit is currently polymorphed.
 *
 * @return True if the transform is a polymorph effect; otherwise, false.
 */
bool UnitAuras::IsPolymorphed() const
{
    return GetSpellSpecific(m_owner.getTransForm()) == SPELL_MAGE_POLYMORPH;
}

namespace
{
    /// The misc value of an ignore-unit-state aura (SPELL_AURA_IGNORE_UNIT_STATE) that stands for every state the
    /// client ignores by the aura's class mask alone: Sanctified Wrath's 57318 holds it (a client-data scan finds no
    /// other aura of that kind with it: the others hold 0, 1 and 126, the values of IgnoreUnitState).
    int32 const IGNORE_EVERY_UNIT_STATE = 127;
}

bool UnitAuras::IsIgnoreUnitState(SpellEntry const* spell, IgnoreUnitState ignoreState)
{
    UnitAuras::AuraList const& stateAuras = GetAurasByType(SPELL_AURA_IGNORE_UNIT_STATE);
    for (UnitAuras::AuraList::const_iterator itr = stateAuras.begin(); itr != stateAuras.end(); ++itr)
    {
        int32 const miscvalue = (*itr)->GetModifier()->m_miscvalue;
        if (miscvalue == ignoreState || miscvalue == IGNORE_EVERY_UNIT_STATE)
        {
            if ((*itr)->isAffectedOnSpell(spell))
            {
                return true;
            }
        }
    }

    return false;
}

/**
 * @brief Checks whether the unit is immune to a damage school mask.
 *
 * @param shoolMask The damage school mask.
 * @return True if the unit is immune; otherwise, false.
 */
bool UnitAuras::IsImmunedToDamage(SpellSchoolMask shoolMask)
{
    // If m_immuneToSchool type contain this school type, IMMUNE damage.
    SpellImmuneList const& schoolList = m_spellImmune[IMMUNITY_SCHOOL];
    for (SpellImmuneList::const_iterator itr = schoolList.begin(); itr != schoolList.end(); ++itr)
        if (itr->type & shoolMask)
        {
            return true;
        }

    // If m_immuneToDamage type contain magic, IMMUNE damage.
    SpellImmuneList const& damageList = m_spellImmune[IMMUNITY_DAMAGE];
    for (SpellImmuneList::const_iterator itr = damageList.begin(); itr != damageList.end(); ++itr)
        if (itr->type & shoolMask)
        {
            return true;
        }

    return false;
}

/**
 * @brief Checks whether the unit is immune to an entire spell.
 *
 * @param spellInfo The spell entry to test.
 * @param castOnSelf Unused self-cast flag placeholder.
 * @return True if the spell is immune; otherwise, false.
 */
bool UnitAuras::IsImmuneToSpell(SpellEntry const* spellInfo, bool /*castOnSelf*/)
{
    if (!spellInfo)
    {
        return false;
    }

    // TODO add spellEffect immunity checks!, player with flag in bg is immune to immunity buffs from other friendly players!
    // SpellImmuneList const& dispelList = m_spellImmune[IMMUNITY_EFFECT];

    SpellImmuneList const& dispelList = m_spellImmune[IMMUNITY_DISPEL];
    for (SpellImmuneList::const_iterator itr = dispelList.begin(); itr != dispelList.end(); ++itr)
        if (itr->type == spellInfo->GetDispel())
        {
            return true;
        }

    if (!spellInfo->HasAttribute(SPELL_ATTR_EX_UNAFFECTED_BY_SCHOOL_IMMUNE) &&          // unaffected by school immunity
        !Spells::PiercesSchoolImmunity(spellInfo->ID) &&
        !spellInfo->HasAttribute(SPELL_ATTR_EX_DISPEL_AURAS_ON_IMMUNITY))           // can remove immune (by dispell or immune it)
    {
        SpellImmuneList const& schoolList = m_spellImmune[IMMUNITY_SCHOOL];
        for (SpellImmuneList::const_iterator itr = schoolList.begin(); itr != schoolList.end(); ++itr)
            if (!(IsPositiveSpell(itr->spellId) && IsPositiveSpell(spellInfo->ID)) &&
                (itr->type & GetSpellSchoolMask(spellInfo)))
            {
                return true;
            }
    }

    if (uint32 mechanic = spellInfo->GetMechanic())
    {
        SpellImmuneList const& mechanicList = m_spellImmune[IMMUNITY_MECHANIC];
        for (SpellImmuneList::const_iterator itr = mechanicList.begin(); itr != mechanicList.end(); ++itr)
            if (itr->type == mechanic)
            {
                return true;
            }

        AuraList const& immuneAuraApply = GetAurasByType(SPELL_AURA_MECHANIC_IMMUNITY_MASK);
        for (AuraList::const_iterator iter = immuneAuraApply.begin(); iter != immuneAuraApply.end(); ++iter)
            if ((*iter)->GetModifier()->m_miscvalue & (1 << (mechanic - 1)))
            {
                return true;
            }
    }

    return false;
}

/**
 * @brief Checks whether the unit is immune to a specific spell effect.
 *
 * @param spellInfo The spell entry to test.
 * @param index The effect index.
 * @param castOnSelf Whether the unit casts its own spell at itself: an immunity to a forced move does not refuse it.
 * @return True if the effect is immune; otherwise, false.
 */
bool UnitAuras::IsImmuneToSpellEffect(SpellEntry const* spellInfo, SpellEffectIndex index, bool castOnSelf) const
{
    // If m_immuneToEffect type contain this effect type, IMMUNE effect.
    SpellEffectEntry const* spellEffect = spellInfo->GetSpellEffect(index);
    if (!spellEffect)
    {
        return false;
    }

    uint32 effect = spellEffect->Effect;
    SpellImmuneList const& effectList = m_spellImmune[IMMUNITY_EFFECT];
    // a forced move the unit casts at itself (its boots or launcher) is no movement from an external source; who the
    // original caster is, Spell::AddUnitTarget tells
    bool const ownMove = castOnSelf && Spells::IsForcedMove(effect);
    for (SpellImmuneList::const_iterator itr = effectList.begin(); itr != effectList.end(); ++itr)
        if (itr->type == effect && !ownMove)
        {
            return true;
        }

    if (uint32 mechanic = spellEffect->EffectMechanic)
    {
        SpellImmuneList const& mechanicList = m_spellImmune[IMMUNITY_MECHANIC];
        for (SpellImmuneList::const_iterator itr = mechanicList.begin(); itr != mechanicList.end(); ++itr)
            if (itr->type == mechanic)
            {
                return true;
            }

        AuraList const& immuneAuraApply = GetAurasByType(SPELL_AURA_MECHANIC_IMMUNITY_MASK);
        for (AuraList::const_iterator iter = immuneAuraApply.begin(); iter != immuneAuraApply.end(); ++iter)
            if ((*iter)->GetModifier()->m_miscvalue & (1 << (mechanic - 1)))
            {
                return true;
            }
    }

    if (uint32 aura = spellEffect->EffectAura)
    {
        SpellImmuneList const& list = m_spellImmune[IMMUNITY_STATE];
        for (SpellImmuneList::const_iterator itr = list.begin(); itr != list.end(); ++itr)
            if (itr->type == aura)
            {
                return true;
            }

        // Check for immune to application of harmful magical effects
        AuraList const& immuneAuraApply = GetAurasByType(SPELL_AURA_MOD_IMMUNE_AURA_APPLY_SCHOOL);
        if (!immuneAuraApply.empty() &&
            (spellInfo->GetDispel() == DISPEL_MAGIC || Spells::IsTrapGroundAura(spellInfo->ID)) &&  // Magic debuff
            !IsPositiveEffect(spellInfo, index))            // Harmful
        {
            // Check school
            SpellSchoolMask schoolMask = GetSpellSchoolMask(spellInfo);
            for (AuraList::const_iterator iter = immuneAuraApply.begin(); iter != immuneAuraApply.end(); ++iter)
                if ((*iter)->GetModifier()->m_miscvalue & schoolMask)
                {
                    return true;
                }
        }
    }
    return false;
}

namespace
{
    /// Posts the update of `holder` on `target` for the world thread, and says whether it did: when
    /// its caster is another player, in the world, whom this thread does not own.
    bool PostOffMapAuraUpdate(Unit const& target, SpellAuraHolder const& holder, uint32 diff)
    {
        ObjectGuid const casterGuid = holder.GetCasterGuid();
        if (!casterGuid.IsPlayer() || casterGuid == target.GetObjectGuid())
        {
            return false;
        }

        Unit const* caster = holder.GetCaster();
        if (!caster || !caster->IsInWorld())
        {
            return false;
        }

        Transport const* vessel = Transport::VesselOf(*caster);
        if (!OffMapAuraUpdates::Waits(caster->GetMap(), vessel ? vessel->FindMap() : NULL))
        {
            return false;
        }

        OffMapAuraUpdate update;
        update.mapId = target.GetMapId();
        update.instanceId = target.GetInstanceId();
        update.target = target.GetObjectGuid().GetRawValue();
        update.spellId = holder.GetId();
        update.caster = casterGuid.GetRawValue();
        update.diff = diff;
        OffMapAuraUpdates::Post(update);
        return true;
    }
}

/**
 * @brief Updates the holders: the update walk, then the sweep of the expired ones.
 *
 * @param time The elapsed update time in milliseconds.
 */
void UnitAuras::UpdateHolders(uint32 time)
{
    // update auras
    // the update iterator can be moved on by EraseHolder from indirectly
    // called code at aura remove, to skip an entry that was planned to update but has been removed
    for (SpellAuraHolder* i_holder = BeginUpdate(); i_holder; i_holder = NextUpdate())
    {
        if (PostOffMapAuraUpdate(m_owner, *i_holder, time))
        {
            continue;                                       // the world thread runs it after the map phase, expiry included
        }
        i_holder->UpdateHolder(time);                       // the walk already shifted to the next element, so a removal from in here is safe
    }

    // remove expired auras
    for (SpellAuraHolderMap::iterator iter = GetSpellAuraHolderMap().begin(); iter != GetSpellAuraHolderMap().end();)
    {
        SpellAuraHolder* holder = iter->second;

        if (!(holder->IsPermanent() || holder->IsPassive()) && holder->GetAuraDuration() == 0)
        {
            // a script may put another aura in the expired one's place before it goes, so that there is no gap
            if (SpellHandlerRegistry::Game().Find<AuraExpireHook>(holder->GetId()))
            {
                AuraExpireContext expireCtx(m_owner, holder->GetCaster(), *holder->GetSpellProto(),
                                            AuraHandle(*holder));
                holder->SetInUse(true);
                SpellHandlerRegistry::Game().Dispatch<AuraExpireHook>(holder->GetId(), expireCtx);
                holder->SetInUse(false);
            }
            if (!holder->IsDeleted())
            {
                RemoveSpellAuraHolder(holder, AURA_REMOVE_BY_EXPIRE);
            }
            iter = GetSpellAuraHolderMap().begin();
        }
        else
        {
            ++iter;
        }
    }
}
