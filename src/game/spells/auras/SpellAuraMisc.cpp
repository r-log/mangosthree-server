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
 * @file SpellAuras.cpp
 * @brief Spell aura implementation
 *
 * This file implements the SpellAura class which handles spell auras:
 * - Aura application and removal
 * - Aura effect processing (stat modifiers, DoTs, HoTs, etc.)
 * - Aura stacking rules
 * - Aura dispelling mechanics
 * - Aura periodic effects
 * - Aura duration management
 * - Aura visual effects
 *
 * Auras are persistent effects applied by spells that modify
 * unit stats, deal damage over time, or provide other benefits.
 *
 * @see SpellAura for the aura class
 * @see Spell for spell casting
 */

#include "Platform/Define.h"
#include "Database/DatabaseEnv.h"
#include "Log/Log.h"
#include "data/world/ObjectMgr.h"
#include "spells/data/SpellMgr.h"
#include "entities/player/Player.h"
#include "entities/unit/Unit.h"
#include "spells/pipeline/Spell.h"
#include "spells/auras/SpellAuras.h"
#include "spells/hooks/AuraAmountHook.h"
#include "entities/object/ObjectLookup.h"
#include "Utilities/Singleton.h"
#include "entities/creature/Creature.h"
#include "Utilities/Util.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "data/records/Language.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "entities/unit/UnitCombat.h"
#include "entities/unit/UnitCasting.h"

#define NULL_AURA_SLOT 0xFF

void Aura::HandleShapeshiftBoosts(bool apply)
{
    uint32 spellId1 = 0;
    uint32 spellId2 = 0;
    uint32 HotWSpellId = 0;
    uint32 MasterShaperSpellId = 0;

    ShapeshiftForm form = ShapeshiftForm(GetModifier()->m_miscvalue);

    Unit* target = GetTarget();

    switch (form)
    {
        case FORM_CAT:
            spellId1 = 3025;
            HotWSpellId = 24900;
            MasterShaperSpellId = 48420;
            break;
        case FORM_TREE:
            spellId1 = 5420;
            spellId2 = 34123;
            MasterShaperSpellId = 48422;
            break;
        case FORM_TRAVEL:
            spellId1 = 5419;
            break;
        case FORM_AQUA:
            spellId1 = 5421;
            break;
        case FORM_BEAR:
            spellId1 = 1178;
            spellId2 = 21178;
            HotWSpellId = 24899;
            MasterShaperSpellId = 48418;
            break;
        case FORM_BATTLESTANCE:
            spellId1 = 21156;
            break;
        case FORM_DEFENSIVESTANCE:
            spellId1 = 7376;
            break;
        case FORM_BERSERKERSTANCE:
            spellId1 = 7381;
            break;
        case FORM_MOONKIN:
            spellId1 = 24905;
            spellId2 = 69366;
            MasterShaperSpellId = 48421;
            break;
        case FORM_FLIGHT:
            spellId1 = 33948;
            spellId2 = 34764;
            break;
        case FORM_FLIGHT_EPIC:
            spellId1 = 40122;
            spellId2 = 40121;
            break;
        case FORM_METAMORPHOSIS:
            spellId1 = 54817;
            spellId2 = 54879;
            break;
        case FORM_SPIRITOFREDEMPTION:
            spellId1 = 27792;
            spellId2 = 27795;                               // must be second, this important at aura remove to prevent to early iterator invalidation.
            break;
        case FORM_SHADOW:
            spellId1 = 49868;

            if (target->GetTypeId() == TYPEID_PLAYER)     // Spell 49868 have same category as main form spell and share cooldown
            {
                target->Casting().RemoveSpellCooldown(49868);
            }
            break;
        case FORM_GHOSTWOLF:
            spellId1 = 67116;
            break;
        case FORM_AMBIENT:
        case FORM_GHOUL:
        case FORM_STEALTH:
        case FORM_CREATURECAT:
        case FORM_CREATUREBEAR:
        case FORM_STEVES_GHOUL:
        case FORM_THARONJA_SKELETON:
        case FORM_TEST_OF_STRENGTH:
        case FORM_BLB_PLAYER:
        case FORM_SHADOW_DANCE:
        case FORM_TEST:
        case FORM_ZOMBIE:
        case FORM_UNDEAD:
        case FORM_FRENZY:
        case FORM_NONE:
            break;
    }

    if (apply)
    {
        if (spellId1)
        {
            target->CastSpell(target, spellId1, true, NULL, this);
        }
        if (spellId2)
        {
            target->CastSpell(target, spellId2, true, NULL, this);
        }

        if (Player* targetPlayer = target->ToPlayer())
        {
            const PlayerSpellMap& sp_list = targetPlayer->GetSpellMap();
            for (PlayerSpellMap::const_iterator itr = sp_list.begin(); itr != sp_list.end(); ++itr)
            {
                if (itr->second.state == PLAYERSPELL_REMOVED)
                {
                    continue;
                }
                if (itr->first == spellId1 || itr->first == spellId2)
                {
                    continue;
                }
                SpellEntry const* spellInfo = sSpellStore.LookupEntry(itr->first);
                if (!spellInfo || !IsNeedCastSpellAtFormApply(spellInfo, form))
                {
                    continue;
                }
                target->CastSpell(target, itr->first, true, NULL, this);
            }
            // remove auras that do not require shapeshift, but are not active in this specific form (like Improved Barkskin)
            UnitAuras::SpellAuraHolderMap& tAuras = target->Auras().GetSpellAuraHolderMap();
            for (UnitAuras::SpellAuraHolderMap::iterator itr = tAuras.begin(); itr != tAuras.end();)
            {
                SpellEntry const *spellInfo = itr->second->GetSpellProto();
                if (itr->second->IsPassive() && (spellInfo->AttributesExB & SPELL_ATTR_EX2_NOT_NEED_SHAPESHIFT)
                    && (spellInfo->GetStancesNot() & (1<<(form-1))))
                {
                    target->Auras().RemoveAurasDueToSpell(itr->second->GetId());
                    itr = tAuras.begin();
                }
                else
                {
                    ++itr;
                }
            }

            // Master Shapeshifter
            if (MasterShaperSpellId)
            {
                UnitAuras::AuraList const& ShapeShifterAuras = target->Auras().GetAurasByType(SPELL_AURA_DUMMY);
                for (UnitAuras::AuraList::const_iterator i = ShapeShifterAuras.begin(); i != ShapeShifterAuras.end(); ++i)
                {
                    if ((*i)->GetSpellProto()->SpellIconID == 2851)
                    {
                        int32 ShiftMod = (*i)->GetModifier()->m_amount;
                        target->CastCustomSpell(target, MasterShaperSpellId, &ShiftMod, NULL, NULL, true);
                        break;
                    }
                }
            }

            // Leader of the Pack
            if (target->HasSpell(17007))
            {
                SpellEntry const* spellInfo = sSpellStore.LookupEntry(24932);
                if (spellInfo && spellInfo->GetStances() & (1<<(form-1)))
                {
                    target->CastSpell(target, 24932, true, NULL, this);
                }
            }

            // Savage Roar
            if (form == FORM_CAT && target->Auras().HasAura(52610))
            {
                target->CastSpell(target, 62071, true);
            }

            // Survival of the Fittest (Armor part)
            if (form == FORM_BEAR)
            {
                UnitAuras::AuraList const& modAuras = target->Auras().GetAurasByType(SPELL_AURA_MOD_TOTAL_STAT_PERCENTAGE);
                for (UnitAuras::AuraList::const_iterator i = modAuras.begin(); i != modAuras.end(); ++i)
                {
                    if ((*i)->GetSpellProto()->GetSpellFamilyName() == SPELLFAMILY_DRUID &&
                        (*i)->GetSpellProto()->SpellIconID == 961)
                    {
                        int32 bp = (*i)->GetSpellProto()->CalculateSimpleValue(EFFECT_INDEX_2);
                        if (bp)
                        {
                            target->CastCustomSpell(target, 62069, &bp, NULL, NULL, true, NULL, this);
                        }
                        break;
                    }
                }
            }

            // Heart of the Wild
            if (HotWSpellId)
            {
                UnitAuras::AuraList const& mModTotalStatPct = target->Auras().GetAurasByType(SPELL_AURA_MOD_TOTAL_STAT_PERCENTAGE);
                for (UnitAuras::AuraList::const_iterator i = mModTotalStatPct.begin(); i != mModTotalStatPct.end(); ++i)
                {
                    if ((*i)->GetSpellProto()->SpellIconID == 240 && (*i)->GetModifier()->m_miscvalue == 3)
                    {
                        int32 HotWMod = (*i)->GetModifier()->m_amount;
                        if (GetModifier()->m_miscvalue == FORM_CAT)
                        {
                            HotWMod /= 2;
                        }

                        target->CastCustomSpell(target, HotWSpellId, &HotWMod, NULL, NULL, true, NULL, this);
                        break;
                    }
                }
            }
        }
    }
    else
    {
        if (spellId1)
        {
            target->Auras().RemoveAurasDueToSpell(spellId1);
        }
        if (spellId2)
        {
            target->Auras().RemoveAurasDueToSpell(spellId2);
        }
        if (MasterShaperSpellId)
        {
            target->Auras().RemoveAurasDueToSpell(MasterShaperSpellId);
        }

        if (Player* targetPlayer = target->ToPlayer())
        {
            // re-apply passive spells that don't need shapeshift but were inactive in current form:
            const PlayerSpellMap& sp_list = targetPlayer->GetSpellMap();
            for (PlayerSpellMap::const_iterator itr = sp_list.begin(); itr != sp_list.end(); ++itr)
            {
                if (itr->second.state == PLAYERSPELL_REMOVED) continue;
                {
                    if (itr->first == spellId1 || itr->first == spellId2) continue;
                }
                SpellEntry const* spellInfo = sSpellStore.LookupEntry(itr->first);
                if (!spellInfo || !IsPassiveSpell(spellInfo))
                {
                    continue;
                }
                if (spellInfo->HasAttribute(SPELL_ATTR_EX2_NOT_NEED_SHAPESHIFT) && (spellInfo->GetStancesNot() & (1 << (form - 1))))
                {
                    target->CastSpell(target, itr->first, true, NULL, this);
                }
            }
        }

        UnitAuras::SpellAuraHolderMap& tAuras = target->Auras().GetSpellAuraHolderMap();
        for (UnitAuras::SpellAuraHolderMap::iterator itr = tAuras.begin(); itr != tAuras.end();)
        {
            if (itr->second->IsRemovedOnShapeLost())
            {
                target->Auras().RemoveAurasDueToSpell(itr->second->GetId());
                itr = tAuras.begin();
            }
            else
            {
                ++itr;
            }
        }
    }
}

/**
 * @brief Applies or removes the empathy special-info flag for supported targets.
 *
 * @param apply True to apply the flag; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleAuraEmpathy(bool apply, bool /*Real*/)
{
    if (GetTarget()->GetTypeId() != TYPEID_UNIT)
    {
        return;
    }

    CreatureInfo const* ci = ObjectMgr::GetCreatureTemplate(GetTarget()->GetEntry());
    if (ci && ci->CreatureType == CREATURE_TYPE_BEAST)
    {
        GetTarget()->ApplyModUInt32Value(UNIT_DYNAMIC_FLAGS, UNIT_DYNFLAG_SPECIALINFO, apply);
    }
}

/**
 * @brief Applies or removes the untrackable unit byte flag.
 *
 * @param apply True to apply the flag; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleAuraUntrackable(bool apply, bool /*Real*/)
{
    if (apply)
    {
        GetTarget()->SetByteFlag(UNIT_FIELD_BYTES_1, 3, UNIT_BYTE1_FLAG_UNTRACKABLE);
    }
    else
    {
        GetTarget()->RemoveByteFlag(UNIT_FIELD_BYTES_1, 3, UNIT_BYTE1_FLAG_UNTRACKABLE);
    }
}

/**
 * @brief Applies or removes the pacified unit flag.
 *
 * @param apply True to pacify; false to remove pacify.
 * @param Real Unused.
 */
void Aura::HandleAuraModPacify(bool apply, bool /*Real*/)
{
    if (apply)
    {
        GetTarget()->SetFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED);
    }
    else
    {
        GetTarget()->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PACIFIED);
    }
}

/**
 * @brief Applies or removes both pacify and silence effects together.
 *
 * @param apply True to apply the effects; false to remove them.
 * @param Real True when processing the real aura state change.
 */
void Aura::HandleAuraModPacifyAndSilence(bool apply, bool Real)
{
    HandleAuraModPacify(apply, Real);
    HandleAuraModSilence(apply, Real);
}

/**
 * @brief Applies or removes the ghost player flag.
 *
 * @param apply True to apply the flag; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleAuraGhost(bool apply, bool /*Real*/)
{
    if (GetTarget()->GetTypeId() != TYPEID_PLAYER)
    {
        return;
    }

    if (apply)
    {
        GetTarget()->SetFlag(PLAYER_FLAGS, PLAYER_FLAGS_GHOST);
    }
    else
    {
        GetTarget()->RemoveFlag(PLAYER_FLAGS, PLAYER_FLAGS_GHOST);
    }
}

void Aura::HandleAuraAllowFlight(bool apply, bool Real)
{
    // all applied/removed only at real aura add/remove
    if (!Real)
    {
        return;
    }

    GetTarget()->SetCanFly(apply);
}

void Aura::HandleModRating(bool apply, bool Real)
{
    // spells required only Real aura add/remove
    if (!Real)
    {
        return;
    }

    Player* targetPlayer = GetTarget()->ToPlayer();
    if (!targetPlayer)
    {
        return;
    }

    for (uint32 rating = 0; rating < MAX_COMBAT_RATING; ++rating)
        if (m_modifier.m_miscvalue & (1 << rating))
        {
            targetPlayer->ApplyRatingMod(CombatRating(rating), m_modifier.m_amount, apply);
        }
}

void Aura::HandleModRatingFromStat(bool apply, bool Real)
{
    // spells required only Real aura add/remove
    if (!Real)
    {
        return;
    }

    Player* targetPlayer = GetTarget()->ToPlayer();
    if (!targetPlayer)
    {
        return;
    }
    // Just recalculate ratings
    for (uint32 rating = 0; rating < MAX_COMBAT_RATING; ++rating)
        if (m_modifier.m_miscvalue & (1 << rating))
        {
            targetPlayer->ApplyRatingMod(CombatRating(rating), 0, apply);
        }
}

void Aura::HandleForceMoveForward(bool apply, bool Real)
{
    if (!Real)
    {
        return;
    }

    if (apply)
    {
        GetTarget()->SetFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FORCE_MOVE);
    }
    else
    {
        GetTarget()->RemoveFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_FORCE_MOVE);
    }
}

void Aura::HandleAuraModExpertise(bool /*apply*/, bool /*Real*/)
{
    Player* targetPlayer = GetTarget()->ToPlayer();
    if (!targetPlayer)
    {
        return;
    }

    targetPlayer->UpdateExpertise(BASE_ATTACK);
    targetPlayer->UpdateExpertise(OFF_ATTACK);
}

void Aura::HandleModTargetResistance(bool apply, bool Real)
{
    // spells required only Real aura add/remove
    if (!Real)
    {
        return;
    }
    Unit* target = GetTarget();
    // applied to damage as HandleNoImmediateEffect in Unit::CalculateAbsorbAndResist and
    // UnitCombat::CalcArmorReducedDamage show armor penetration
    if (target->GetTypeId() == TYPEID_PLAYER && (m_modifier.m_miscvalue & SPELL_SCHOOL_MASK_NORMAL))
    {
        target->ApplyModInt32Value(PLAYER_FIELD_MOD_TARGET_PHYSICAL_RESISTANCE, m_modifier.m_amount, apply);
    }

    // show as spell penetration only full spell penetration bonuses (all resistances except armor and holy
    if (target->GetTypeId() == TYPEID_PLAYER && (m_modifier.m_miscvalue & SPELL_SCHOOL_MASK_SPELL) == SPELL_SCHOOL_MASK_SPELL)
    {
        target->ApplyModInt32Value(PLAYER_FIELD_MOD_TARGET_RESISTANCE, m_modifier.m_amount, apply);
    }
}

/**
 * @brief Applies or removes shield block value modifiers.
 *
 * @param apply True to apply the modifier; false to remove it.
 * @param Real Unused.
 */
void Aura::HandleModShieldBlockDamage(bool apply, bool /*Real*/)
{
    if (Player* targetPlayer = GetTarget()->ToPlayer())
    {
        targetPlayer->HandleBaseModValue(SHIELD_BLOCK_DAMAGE_VALUE, FLAT_MOD, float(m_modifier.m_amount), apply);
    }
}

/**
 * @brief Preserves or removes combo points retained by the aura.
 *
 * @param apply True to apply the retention aura; false to remove it.
 * @param Real True when processing the real aura state change.
 */
void Aura::HandleAuraRetainComboPoints(bool apply, bool Real)
{
    // spells required only Real aura add/remove
    if (!Real)
    {
        return;
    }

    Player* target = GetTarget()->ToPlayer();
    if (!target)
    {
        return;
    }

    // combo points was added in SPELL_EFFECT_ADD_COMBO_POINTS handler
    // remove only if aura expire by time (in case combo points amount change aura removed without combo points lost)
    if (!apply && m_removeMode == AURA_REMOVE_BY_EXPIRE && target->GetComboTargetGuid())
        if (Unit* unit = ObjectLookup::GetUnit(*GetTarget(), target->GetComboTargetGuid()))
        {
            target->AddComboPoints(unit, -m_modifier.m_amount);
        }
}

/**
 * @brief Applies or removes the non-attackable state.
 *
 * @param Apply True to make the target unattackable; false to remove the state.
 * @param Real True when processing the real aura state change.
 */
void Aura::HandleModUnattackable(bool Apply, bool Real)
{
    if (Real && Apply)
    {
        GetTarget()->Combat().CombatStop();
        GetTarget()->Auras().RemoveAurasWithInterruptFlags(AURA_INTERRUPT_FLAG_IMMUNE_OR_LOST_SELECTION);
    }
    GetTarget()->ApplyModFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_NON_ATTACKABLE, Apply);
}

/**
 * @brief Handles Spirit of Redemption setup and forced death on expiration.
 *
 * @param apply True to enter the spirit state; false to end it.
 * @param Real True when processing the real aura state change.
 */
void Aura::HandleSpiritOfRedemption(bool apply, bool Real)
{
    // spells required only Real aura add/remove
    if (!Real)
    {
        return;
    }

    Unit* target = GetTarget();

    // prepare spirit state
    if (apply)
    {
        if (Player* targetPlayer = target->ToPlayer())
        {
            // disable breath/etc timers
            targetPlayer->StopMirrorTimers();

            // set stand state (expected in this form)
            if (!target->IsStandState())
            {
                target->SetStandState(UNIT_STAND_STATE_STAND);
            }
        }

        target->SetHealth(1);
    }
    // die at aura end
    else
    {
        target->Combat().DealDamage(target, target->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, GetSpellProto(), false);
    }
}

/**
 * @brief Adds the caster's bonus to a school absorb's amount at its real apply; its removal changes nothing.
 *
 * @param apply True to apply the absorb aura; false to remove it.
 * @param Real True when processing the real aura state change.
 */
void Aura::HandleSchoolAbsorb(bool apply, bool Real)
{
    if (!Real)
    {
        return;
    }

    Unit* caster = GetCaster();
    if (!caster)
    {
        return;
    }

    Unit* target = GetTarget();
    SpellEntry const* spellProto = GetSpellProto();

    if (apply)
    {
        // prevent double apply bonuses
        if (!target->IsLoading())
        {
            float DoneActualBenefit = 0.0f;
            // Stoicism
            if (spellProto->ID == 70845)
            {
                DoneActualBenefit = caster->GetMaxHealth() * 0.20f;
            }
            // A shield with a spell_bonus_data row: the caster's spell power of the shield's school and attack power,
            // each times the coefficient the absorb kind takes; a shield whose aura-amount script reckoned its whole
            // amount when the aura was made takes nothing more
            else if (sSpellMgr.GetSpellBonusData(spellProto->ID) &&
                     !SpellHandlerRegistry::Game().Find<AuraAmountHook>(spellProto->ID))
            {
                int32 const spellPower = caster->Combat().SpellBaseDamageBonusDone(GetSpellSchoolMask(spellProto));
                DoneActualBenefit = float(caster->Combat().SpellBonusWithCoeffs(spellProto, 0, spellPower, 0, SPELL_DIRECT_DAMAGE, true, SPELL_BONUS_KIND_ABSORB));
            }

            m_modifier.m_amount += (int32)DoneActualBenefit;
        }
    }
}
