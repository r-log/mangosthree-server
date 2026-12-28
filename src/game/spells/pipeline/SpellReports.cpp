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
 * @file SpellReports.cpp
 * @brief What a spell's cast reports to the spell notices: its result, its start and its go, its
 * effect log, its interruption, its channel and a resurrection offer.
 */

#include "spells/pipeline/Spell.h"
#include "Database/DatabaseEnv.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "spells/pipeline/SpellNotices.h"
#include "spells/pipeline/SpellRules.h"
#include "Log/Log.h"
#include "data/world/ObjectMgr.h"
#include "spells/data/SpellMgr.h"
#include "entities/player/Player.h"
#include "entities/unit/Unit.h"
#include "entities/object/ObjectLookup.h"
#include "Utilities/Singleton.h"
#include "data/dbc/SharedDefines.h"
#include "Utilities/Util.h"
#include "data/dbc/DB2Stores.h"
#include "data/world/DisableMgr.h"
#include "entities/motion/MotionMaster.h"
#include "maps/Map.h"
#include "entities/unit/UnitCombat.h"
#include "entities/unit/UnitCasting.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/tables/HealTables.h"

/**
 * @brief Sends the cast result for this spell to the appropriate receiver.
 *
 * @param result The cast result code.
 */
void Spell::SendCastResult(SpellCastResult result)
{
    if (result == SPELL_CAST_OK)
    {
        return;
    }

    Player* casterPlayer = m_caster->ToPlayer();
    if (!casterPlayer)
    {
        return;
    }

    if (m_caster->IsLoading()) // don't send cast results at loading time
    {
        return;
    }

    SendCastResult(casterPlayer, m_spellInfo, m_cast_count, result);
}

/**
 * @brief Sends a cast result packet for a specific player and spell.
 *
 * @param caster The player receiving the result.
 * @param spellInfo The spell being reported.
 * @param result The cast result code.
 */
void Spell::SendCastResult(Player* caster, SpellEntry const* spellInfo, uint8 cast_count, SpellCastResult result, bool isPetCastResult /*=false*/)
{
    if (result == SPELL_CAST_OK)
    {
        return;
    }

    sSpellNotices.CastResult(*caster, spellInfo, cast_count, result, isPetCastResult);
}

namespace
{
    /// The unit `caster` has Beacon of Light on: the target of his tracked single-target aura of that spell; empty when
    /// he has none out.
    ObjectGuid BeaconHolderOf(Unit const& caster)
    {
        UnitAuras::TrackedAuraTargetMap const& tracked = caster.Auras().GetTrackedAuraTargets(TRACK_AURA_TYPE_SINGLE_TARGET);
        for (UnitAuras::TrackedAuraTargetMap::const_iterator i = tracked.begin(); i != tracked.end(); ++i)
        {
            if (i->first && i->first->ID == Spells::BeaconAura())
            {
                return i->second;
            }
        }
        return ObjectGuid();
    }
}

/**
 * @brief Sends the spell start packet for visible casts.
 */
void Spell::SendSpellStart()
{
    Spells::CastNotice const notice = Spells::CastNoticeOf(*m_spellInfo, m_IsTriggeredSpell || m_triggeredByAuraSpell);
    if (notice == Spells::CastNotice::Unannounced || notice == Spells::CastNotice::HiddenGo)
    {
        return;
    }

    DEBUG_FILTER_LOG(LOG_FILTER_SPELL_CAST, "Sending SMSG_SPELL_START id=%u", m_spellInfo->ID);

    // the flags retail 4.3.4 sends for such a cast; with the first the client starts no cast bar and no animation for it.
    // A cooldown the spell has still starts there, with the GO
    if (notice == Spells::CastNotice::HiddenStartAndGo)
    {
        sSpellNotices.SpellStart(*this, CAST_FLAG_HIDDEN_COMBATLOG | CAST_FLAG_HAS_TRAJECTORY | CAST_FLAG_UNKNOWN4,
                                 SpellHealPrediction());
        return;
    }

    uint32 castFlags = CAST_FLAG_HAS_TRAJECTORY;
    if (m_spellInfo->RuneCostID)
    {
        castFlags |= CAST_FLAG_UNKNOWN19;
    }

    if ((m_caster->GetTypeId() == TYPEID_PLAYER || m_caster->IsPet()) &&
        m_spellInfo->PowerType != POWER_HEALTH)
        castFlags |= CAST_FLAG_PREDICTED_POWER;

    if ((m_casttime && (IsSpellHaveEffect(m_spellInfo, SPELL_EFFECT_HEAL) || IsSpellHaveEffect(m_spellInfo, SPELL_EFFECT_HEAL_PCT))) ||
        IsSpellHaveAura(m_spellInfo, SPELL_AURA_PERIODIC_HEAL))
        {
            castFlags |= CAST_FLAG_HEAL_PREDICTION;
        }

    SpellHealPrediction prediction;
    if (castFlags & CAST_FLAG_HEAL_PREDICTION)
    {
        prediction.type = DOT;
        prediction.beacon = m_caster->GetObjectGuid();      // a periodic heal names its caster
        for (int i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            if (m_spellInfo->GetSpellEffectIdByIndex(SpellEffectIndex(i)) == SPELL_EFFECT_HEAL || m_spellInfo->GetSpellEffectIdByIndex(SpellEffectIndex(i)) == SPELL_EFFECT_HEAL_PCT)
            {
                prediction.type = 0;
                prediction.beacon = ObjectGuid();
                Unit* target = m_targets.getUnitTarget() ? m_targets.getUnitTarget() : m_caster;
                int32 amt = CalculateDamage(SpellEffectIndex(i), target);
                amt = m_caster->Combat().SpellHealingBonusDone(target, m_spellInfo, amt, HEAL);
                prediction.amount = uint32(amt);
                // a heal with a cast time that the Beacon copies, cast while the caster has a Beacon out, is shown on the
                // holder too: type 2 with the holder's guid, empty when the heal's own target is the holder. The retail
                // evidence covers heals with a cast time only, so an instant heal that has a heal effect and a periodic
                // part (Word of Glory) keeps the bytes of its start.
                if (m_casttime && Spells::BeaconShares(m_spellInfo->ID) != 0)
                {
                    ObjectGuid const holder = BeaconHolderOf(*m_caster);
                    if (!holder.IsEmpty())
                    {
                        prediction.type = DOT;
                        prediction.beacon = holder == target->GetObjectGuid() ? ObjectGuid() : holder;
                    }
                }
                break;
            }
        }
    }

    sSpellNotices.SpellStart(*this, castFlags, prediction);
}

/**
 * @brief Sends the spell go packet for visible casts.
 */
void Spell::SendSpellGo()
{
    // not send invisible spell casting
    if (!IsNeedSendToClient())
    {
        return;
    }

    DEBUG_FILTER_LOG(LOG_FILTER_SPELL_CAST, "Sending SMSG_SPELL_GO id=%u", m_spellInfo->ID);

    uint32 castFlags = CAST_FLAG_UNKNOWN9;

    Spells::CastNotice const notice = Spells::CastNoticeOf(*m_spellInfo, m_IsTriggeredSpell || m_triggeredByAuraSpell);
    if (notice != Spells::CastNotice::Shown)
    {
        // as at its start (SendSpellStart): hidden, with no predicted power and no runes
        castFlags |= CAST_FLAG_HIDDEN_COMBATLOG | CAST_FLAG_UNKNOWN4;
    }
    else if ((m_caster->GetTypeId() == TYPEID_PLAYER || m_caster->IsPet()) &&
        m_spellInfo->PowerType != POWER_HEALTH)
        castFlags |= CAST_FLAG_PREDICTED_POWER;

    if (notice == Spells::CastNotice::Shown && m_caster->GetTypeId() == TYPEID_PLAYER &&
        m_caster->getClass() == CLASS_DEATH_KNIGHT && m_spellInfo->RuneCostID)
    {
        castFlags |= CAST_FLAG_UNKNOWN19;                   // same as in SMSG_SPELL_START
        if (m_spellInfo->PowerType == POWER_RUNE)           // a rune cost beside another cost carries no runes
        {
            castFlags |= CAST_FLAG_PREDICTED_RUNES;         // rune cooldowns list
        }
    }

    SpellGoTargets targets;
    ClassifyGoTargets(targets);
    sSpellNotices.SpellGo(*this, castFlags, targets);
}


void Spell::ClassifyGoTargets(SpellGoTargets& targets)
{
    // This function also fill data for channeled spells:
    // m_needAliveTargetMask req for stop channeling if one target die
    for (TargetList::iterator ihit = m_UniqueTargetInfo.begin(); ihit != m_UniqueTargetInfo.end(); ++ihit)
    {
        if (ihit->effectMask == 0)                          // No effect apply - all immuned add state
        {
            // possibly SPELL_MISS_IMMUNE2 for this??
            ihit->missCondition = SPELL_MISS_IMMUNE2;
        }
        else if (ihit->missCondition == SPELL_MISS_NONE)    // Add only hits
        {
            m_needAliveTargetMask |= ihit->effectMask;
        }
    }

    for (TargetList::const_iterator ihit = m_UniqueTargetInfo.begin(); ihit != m_UniqueTargetInfo.end(); ++ihit)
    {
        if (ihit->missCondition == SPELL_MISS_NONE)
        {
            targets.hits.push_back(ihit->targetGUID);
        }
        else
        {
            SpellGoTargets::Miss miss;
            miss.guid = ihit->targetGUID;
            miss.condition = uint8(ihit->missCondition);
            miss.reflectResult = uint8(ihit->reflectResult);
            targets.misses.push_back(miss);
        }
    }

    for (GOTargetList::const_iterator ighit = m_UniqueGOTargetInfo.begin(); ighit != m_UniqueGOTargetInfo.end(); ++ighit)
    {
        targets.hits.push_back(ighit->targetGUID);          // Always hits
    }

    // Reset m_needAliveTargetMask for non channeled spell
    if (!IsChanneledSpell(m_spellInfo))
    {
        m_needAliveTargetMask = 0;
    }
}

/**
 * @brief Sends the spell log execute packet for special client-side effect logging.
 */
void Spell::SendLogExecute()
{
    sSpellNotices.LogExecute(*this);
}

/**
 * @brief Sends interruption packets for the current spell cast.
 *
 * @param result The interruption result code.
 */
void Spell::SendInterrupted(uint8 result)
{
    sSpellNotices.Interrupted(*this, result);
}

/**
 * @brief Sends channel progress updates and clears channel state when ending.
 *
 * @param time The remaining channel time.
 */
void Spell::SendChannelUpdate(uint32 time)
{
    Player* const casterPlayer = m_caster->ToPlayer();

    if (time == 0)
    {
        // Reset farsight for some possessing auras of possessed summoned (as they might work with different aura types)
        if (m_spellInfo->HasAttribute(SPELL_ATTR_EX_FARSIGHT) && casterPlayer && m_caster->GetCharmGuid()
            && !IsSpellHaveAura(m_spellInfo, SPELL_AURA_MOD_POSSESS) && !IsSpellHaveAura(m_spellInfo, SPELL_AURA_MOD_POSSESS_PET))
        {
            // These Auras are applied to self, so get the possessed first
            Unit* possessed = casterPlayer->GetCharm();

            casterPlayer->SetCharm(NULL);
            if (possessed)
            {
                casterPlayer->SetClientControl(possessed, 0);
            }
            casterPlayer->GetCamera().ResetView();
            casterPlayer->SetClientControl(casterPlayer, 1);
            casterPlayer->RemovePetActionBar();

            if (possessed)
            {
                possessed->RemoveFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_PLAYER_CONTROLLED);
                possessed->SetCharmerGuid(ObjectGuid());
                // After the charmer is gone: the block's client-root projection reads it.
                possessed->GetMotionMaster()->Uninhibit(Motion::Inhibition::Possessed, Motion::InhibitSource(Motion::SourceDomain::Possession, casterPlayer->GetObjectGuid().GetCounter()));
                // TODO - Requires more specials for target?

                // Some possessed might want to despawn?
                Creature* possessedCreature = possessed->ToCreature();
                if (possessed->GetUInt32Value(UNIT_CREATED_BY_SPELL) == m_spellInfo->ID && possessedCreature)
                {
                    possessedCreature->ForcedDespawn();
                }
            }
        }

        m_caster->Auras().RemoveAurasByCasterSpell(m_spellInfo->ID, m_caster->GetObjectGuid());

        ObjectGuid target_guid = m_caster->GetChannelObjectGuid();
        if (target_guid != m_caster->GetObjectGuid() && target_guid.IsUnit())
            if (Unit* target = ObjectLookup::GetUnit(*m_caster, target_guid))
            {
                target->Auras().RemoveAurasByCasterSpell(m_spellInfo->ID, m_caster->GetObjectGuid());
            }

        // Only finish channeling when latest channeled spell finishes
        if (m_caster->GetUInt32Value(UNIT_CHANNEL_SPELL) != m_spellInfo->ID)
        {
            return;
        }

        m_caster->SetChannelObjectGuid(ObjectGuid());
        m_caster->SetUInt32Value(UNIT_CHANNEL_SPELL, 0);
    }

    sSpellNotices.ChannelUpdate(*this, time);
}

/**
 * @brief Starts channeling visuals and channel state for the spell.
 *
 * The caster's channel object becomes the dynamic object of a channel whose effect 0 is a persistent area aura; else
 * the caster himself when the cast lands on him alone, no other unit and no game object; else the first unit other
 * than the caster that effect 0 lands on, skipping one whose reflection of the spell missed the caster; else, when the
 * cast lands on no unit, the first game object effect 0 lands on. With none of them the channel object is left as it
 * is.
 *
 * @param duration The channel duration in milliseconds.
 */
void Spell::SendChannelStart(uint32 duration)
{
    WorldObject* target = NULL;

    // select dynobject created by first effect if any
    if (m_spellInfo->GetSpellEffectIdByIndex(EFFECT_INDEX_0) == SPELL_EFFECT_PERSISTENT_AREA_AURA)
    {
        target = m_caster->Casting().GetDynObject(m_spellInfo->ID, EFFECT_INDEX_0);
    }
    // a channel that lands on its caster alone shows the caster
    else if (m_UniqueTargetInfo.size() == 1 && m_UniqueGOTargetInfo.empty() &&
             m_UniqueTargetInfo.front().targetGUID == m_caster->GetObjectGuid())
    {
        target = m_caster;
    }
    // select first not resisted target from target list for _0_ effect
    else if (!m_UniqueTargetInfo.empty())
    {
        for (TargetList::const_iterator itr = m_UniqueTargetInfo.begin(); itr != m_UniqueTargetInfo.end(); ++itr)
        {
            if ((itr->effectMask & (1 << EFFECT_INDEX_0)) && itr->reflectResult == SPELL_MISS_NONE &&
                itr->targetGUID != m_caster->GetObjectGuid())
            {
                target = ObjectLookup::GetUnit(*m_caster, itr->targetGUID);
                break;
            }
        }
    }
    else if (!m_UniqueGOTargetInfo.empty())
    {
        for (GOTargetList::const_iterator itr = m_UniqueGOTargetInfo.begin(); itr != m_UniqueGOTargetInfo.end(); ++itr)
        {
            if (itr->effectMask & (1 << EFFECT_INDEX_0))
            {
                target = m_caster->GetMap()->GetGameObject(itr->targetGUID);
                break;
            }
        }
    }

    sSpellNotices.ChannelStart(*this, duration);

    m_timer = duration;

    if (target)
    {
        m_caster->SetChannelObjectGuid(target->GetObjectGuid());
    }

    m_caster->SetUInt32Value(UNIT_CHANNEL_SPELL, m_spellInfo->ID);
}

/**
 * @brief Sends a resurrection request to the target player.
 *
 * @param target The player being offered resurrection.
 */
void Spell::SendResurrectRequest(Player* target)
{
    // Both players and NPCs can resurrect using spells - have a look at creature 28487 for example
    // However, the packet structure differs slightly
    sSpellNotices.ResurrectRequest(*this, *target);
}
