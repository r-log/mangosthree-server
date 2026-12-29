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
 * @file UnitCasting.cpp
 * @brief The casting part of Unit: the cast slots, the cooldown glue and the objects a cast leaves in the world.
 */

#include "Utilities/Errors.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCasting.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "entities/unit/DynamicObject.h"
#include "entities/gameobject/GameObject.h"
#include "data/hooks/GameConfig.h"
#include "data/dbc/DBCStores.h"
#include "data/world/ObjectMgr.h"
#include "Utilities/ObjectGuid.h"
#include "Utilities/Util.h"
#include "combat/SpellBonus.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/data/SpellMgr.h"
#include "spells/auras/SpellAuras.h"
#include "spells/pipeline/Spell.h"
#include "spells/pipeline/AutoShotRules.h"
#include "entities/player/ClientCallbacks.h"
#include "maps/Map.h"

#include <memory>
#include <time.h>

namespace
{
    /// The cooldown of `spellId` after the haste its owner's auras of type MOD_CD_FROM_HASTE give (Sanctity of Battle):
    /// each such aura whose misc value is the cooldown spell modifier and whose class mask holds the spell scales the
    /// cooldown by the owner's cast haste (UNIT_MOD_CAST_HASTE, below 1 for haste), to the aura's percent; a slow
    /// leaves the cooldown as it is (Combat::HasteScaledCooldown). The 15595 client reads the same field for the
    /// cooldown it shows, so haste that speeds his swings alone shortens nothing.
    void ApplyHasteToCooldown(Unit* unit, uint32 spellId, int32& cooldown)
    {
        UnitAuras::AuraList const& auras = unit->Auras().GetAurasByType(SPELL_AURA_MOD_CD_FROM_HASTE);
        if (auras.empty())
        {
            return;
        }

        SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
        if (!spell)
        {
            return;
        }

        float const multiplier = unit->GetFloatValue(UNIT_MOD_CAST_HASTE);
        for (UnitAuras::AuraList::const_iterator itr = auras.begin(); itr != auras.end(); ++itr)
        {
            Aura const* aura = *itr;
            if (aura->GetModifier()->m_miscvalue == SPELLMOD_COOLDOWN && aura->isAffectedOnSpell(spell))
            {
                cooldown = Combat::HasteScaledCooldown(cooldown, multiplier, aura->GetModifier()->m_amount);
            }
        }
    }

    /// What SpellCooldownMgr::AddSpellAndCategoryCooldowns needs from the player, read just
    /// before the call. The spell mods apply to the value the manager hands them, then the haste auras.
    SpellCooldownMgr::CastInputs ReadCastInputs(Unit* unit, SpellEntry const* spellInfo)
    {
        SpellCooldownMgr::CastInputs inputs;
        inputs.itemPrototype = ObjectMgr::GetItemPrototype;
        inputs.autoRepeatRanged = IsAutoRepeatRangedSpell(spellInfo);
        inputs.rangedAttackTime = unit->GetAttackTime(RANGED_ATTACK);
        inputs.applyCooldownMod = [unit](uint32 spellId, int32& cooldown)
        {
            unit->GetSpellMods()->ApplySpellMod(spellId, SPELLMOD_COOLDOWN, cooldown);
            ApplyHasteToCooldown(unit, spellId, cooldown);
        };
        inputs.categoryReduction = [unit](uint32 category)
        {
            int32 reduction = 0;
            for (Aura const* aura : unit->Auras().GetAurasByType(SPELL_AURA_MOD_SPELL_CATEGORY_COOLDOWN))
            {
                if (uint32(aura->GetModifier()->m_miscvalue) == category)
                {
                    reduction -= aura->GetModifier()->m_amount;     // the amounts are negative
                }
            }
            return reduction;
        };
        return inputs;
    }

    /// The one-spell clear SpellCooldownMgr::RemoveSpellCooldown reports: that spell's cooldown
    /// cleared, through the player's cleared-cooldowns callback.
    SpellCooldownMgr::ClearSink ClearCooldownSink(Unit* unit, CooldownSinks const* sinks)
    {
        return [unit, sinks](uint32 spellId)
        {
            CooldownsClearedFact fact;
            fact.owner = unit->GetObjectGuid();
            fact.spellIds.push_back(spellId);
            MANGOS_ASSERT(sinks->cleared);
            sinks->cleared(fact);
        };
    }
}

UnitCasting::UnitCasting(Unit& owner) :
    m_owner(owner),
    m_spellCooldownMgr(std::make_unique<SpellCooldownMgr>()),
    m_lastPotionId(0)
{
    for (uint32 i = 0; i < CURRENT_MAX_SPELL; ++i)
    {
        m_currentSpells[i] = NULL;
    }

    m_castCounter = 0;
}

UnitCasting::~UnitCasting()
{
}

/**
 * @brief Carries on the auto-repeat spell and lets go of the slots whose spell has finished.
 */
void UnitCasting::UpdateCurrentSpells()
{
    if (m_currentSpells[CURRENT_AUTOREPEAT_SPELL])
    {
        _UpdateAutoRepeatSpell();
    }

    // remove finished spells from current pointers
    for (uint32 i = 0; i < CURRENT_MAX_SPELL; ++i)
    {
        if (m_currentSpells[i] && m_currentSpells[i]->getState() == SPELL_STATE_FINISHED)
        {
            m_currentSpells[i]->SetReferencedFromCurrent(false);
            m_currentSpells[i] = NULL;                      // remove pointer
        }
    }
}

/**
 * @brief Lets every current spell be deleted and empties the slots.
 */
void UnitCasting::ReleaseCurrentSpells()
{
    for (uint32 i = 0; i < CURRENT_MAX_SPELL; ++i)
    {
        if (m_currentSpells[i])
        {
            m_currentSpells[i]->SetReferencedFromCurrent(false);
            m_currentSpells[i] = NULL;
        }
    }
}

/**
 * @brief Deletes the owned game objects that no longer stand in the world.
 */
void UnitCasting::UpdateSpellObjects()
{
    if (!m_gameObj.empty())
    {
        GameObjectList::iterator ite1, dnext1;
        for (ite1 = m_gameObj.begin(); ite1 != m_gameObj.end(); ite1 = dnext1)
        {
            dnext1 = ite1;
            //(*i)->Update( difftime );
            if (!(*ite1)->isSpawned())
            {
                (*ite1)->SetOwnerGuid(ObjectGuid());
                (*ite1)->SetRespawnTime(0);
                (*ite1)->Delete();
                dnext1 = m_gameObj.erase(ite1);
            }
            else
            {
                ++dnext1;
            }
        }
    }
}

/**
 * @brief Registers a dynamic object owned by the unit.
 *
 * @param dynObj The dynamic object to register.
 */
void UnitCasting::AddDynObject(DynamicObject* dynObj)
{
    m_dynObjGUIDs.push_back(dynObj->GetObjectGuid());
}

/**
 * @brief Removes owned dynamic objects for a spell or all of them.
 *
 * @param spellid The spell identifier to match, or 0 for all.
 */
void UnitCasting::RemoveDynObject(uint32 spellid)
{
    if (m_dynObjGUIDs.empty())
    {
        return;
    }
    for (GuidList::iterator i = m_dynObjGUIDs.begin(); i != m_dynObjGUIDs.end();)
    {
        DynamicObject* dynObj = m_owner.GetMap()->GetDynamicObject(*i);
        if (!dynObj)
        {
            i = m_dynObjGUIDs.erase(i);
        }
        else if (spellid == 0 || dynObj->GetSpellId() == spellid)
        {
            dynObj->Delete();
            i = m_dynObjGUIDs.erase(i);
        }
        else
        {
            ++i;
        }
    }
}

/**
 * @brief Removes all dynamic objects owned by the unit.
 */
void UnitCasting::RemoveAllDynObjects()
{
    while (!m_dynObjGUIDs.empty())
    {
        if (DynamicObject* dynObj = m_owner.GetMap()->GetDynamicObject(*m_dynObjGUIDs.begin()))
        {
            dynObj->Delete();
        }
        m_dynObjGUIDs.erase(m_dynObjGUIDs.begin());
    }
}

/**
 * @brief Gets an owned dynamic object by spell id and effect index.
 *
 * @param spellId The spell identifier.
 * @param effIndex The effect index.
 * @param holder A unit that holds the aura: only a dynamic object that reaches it matches, and every one of the spell
 *               effect that does not reach it forgets it.
 * @return Without `holder` the newest matching dynamic object, with it the first that reaches it; NULL if none does.
 */
DynamicObject* UnitCasting::GetDynObject(uint32 spellId, SpellEffectIndex effIndex, Unit* holder)
{
    DynamicObject* reaching = NULL;
    DynamicObject* newest = NULL;
    for (GuidList::iterator i = m_dynObjGUIDs.begin(); i != m_dynObjGUIDs.end();)
    {
        DynamicObject* dynObj = m_owner.GetMap()->GetDynamicObject(*i);
        if (!dynObj)
        {
            i = m_dynObjGUIDs.erase(i);
            continue;
        }

        if (dynObj->GetSpellId() == spellId && dynObj->GetEffIndex() == effIndex)
        {
            if (!holder)
            {
                // the list is in the order the grounds were made
                newest = dynObj;
            }
            else if (!InReach(*holder, *dynObj, dynObj->GetRadius()))
            {
                dynObj->RemoveAffected(holder);
            }
            else if (!reaching)
            {
                reaching = dynObj;
            }
        }
        ++i;
    }
    return holder ? reaching : newest;
}

/**
 * @brief Gets an owned dynamic object by spell id.
 *
 * @param spellId The spell identifier.
 * @param forgotten A unit that lost the spell's aura: every dynamic object of the spell forgets it, and one that still
 * reaches it asks it again at its next pulse.
 * @return The first matching dynamic object, or NULL if none exists.
 */
DynamicObject* UnitCasting::GetDynObject(uint32 spellId, Unit* forgotten)
{
    DynamicObject* first = NULL;
    for (GuidList::iterator i = m_dynObjGUIDs.begin(); i != m_dynObjGUIDs.end();)
    {
        DynamicObject* dynObj = m_owner.GetMap()->GetDynamicObject(*i);
        if (!dynObj)
        {
            i = m_dynObjGUIDs.erase(i);
            continue;
        }

        if (dynObj->GetSpellId() == spellId)
        {
            if (!forgotten)
            {
                return dynObj;
            }
            dynObj->ForgetAffected(forgotten);
            if (!first)
            {
                first = dynObj;
            }
        }
        ++i;
    }
    return first;
}

/**
 * @brief Gets an owned or tracked gameobject created by a spell.
 *
 * @param spellId The spell identifier.
 * @return The matching gameobject, or NULL if none exists.
 */
GameObject* UnitCasting::GetGameObject(uint32 spellId) const
{
    for (GameObjectList::const_iterator i = m_gameObj.begin(); i != m_gameObj.end(); ++i)
        if ((*i)->GetSpellId() == spellId)
        {
            return *i;
        }

    WildGameObjectMap::const_iterator find = m_wildGameObjs.find(spellId);
    if (find != m_wildGameObjs.end())
    {
        return m_owner.GetMap()->GetGameObject(find->second);        // Can be NULL
    }

    return NULL;
}

/**
 * @brief Registers an owned gameobject created by the unit.
 *
 * @param gameObj The gameobject to register.
 */
void UnitCasting::AddGameObject(GameObject* gameObj)
{
    MANGOS_ASSERT(gameObj && !gameObj->GetOwnerGuid());
    m_gameObj.push_back(gameObj);
    gameObj->SetOwnerGuid(m_owner.GetObjectGuid());

    if (m_owner.GetTypeId() == TYPEID_PLAYER && gameObj->GetSpellId())
    {
        SpellEntry const* createBySpell = sSpellStore.LookupEntry(gameObj->GetSpellId());
        // Need disable spell use for owner
        if (createBySpell && createBySpell->HasAttribute(SPELL_ATTR_DISABLED_WHILE_ACTIVE))
            // note: item based cooldowns and cooldown spell mods with charges ignored (unknown existing cases)
        {
            AddSpellAndCategoryCooldowns(createBySpell, 0, NULL, true);
        }
    }
}

/**
 * @brief Registers a wild summoned gameobject tracked by spell id.
 *
 * @param gameObj The wild gameobject to register.
 */
void UnitCasting::AddWildGameObject(GameObject* gameObj)
{
    MANGOS_ASSERT(gameObj && gameObj->GetOwnerGuid().IsEmpty());
    m_wildGameObjs[gameObj->GetSpellId()] = gameObj->GetObjectGuid();

    // As of 335 there are no wild-summon spells with SPELL_ATTR_DISABLED_WHILE_ACTIVE

    // Remove outdated wild summoned GOs
    for (WildGameObjectMap::iterator itr = m_wildGameObjs.begin(); itr != m_wildGameObjs.end();)
    {
        GameObject* pGo = m_owner.GetMap()->GetGameObject(itr->second);
        if (pGo)
        {
            ++itr;
        }
        else
        {
            m_wildGameObjs.erase(itr++);
        }
    }
}

/**
 * @brief Unregisters an owned gameobject and optionally deletes it.
 *
 * @param gameObj The gameobject to remove.
 * @param del True to delete the gameobject from the world.
 */
void UnitCasting::RemoveGameObject(GameObject* gameObj, bool del)
{
    MANGOS_ASSERT(gameObj && gameObj->GetOwnerGuid() == m_owner.GetObjectGuid());

    gameObj->SetOwnerGuid(ObjectGuid());

    // GO created by some spell
    if (uint32 spellid = gameObj->GetSpellId())
    {
        m_owner.Auras().RemoveAurasDueToSpell(spellid);

        if (m_owner.GetTypeId() == TYPEID_PLAYER)
        {
            SpellEntry const* createBySpell = sSpellStore.LookupEntry(spellid);
            // Need activate spell use for owner
            if (createBySpell && createBySpell->HasAttribute(SPELL_ATTR_DISABLED_WHILE_ACTIVE))
                // note: item based cooldowns and cooldown spell mods with charges ignored (unknown existing cases)
            {
                SendCooldownEvent(createBySpell);
            }
        }
    }

    m_gameObj.remove(gameObj);

    if (del)
    {
        gameObj->SetRespawnTime(0);
        gameObj->Delete();
    }
}

/**
 * @brief Removes owned gameobjects created by a spell or all of them.
 *
 * @param spellid The spell identifier to match, or 0 for all.
 * @param del True to delete matching gameobjects from the world.
 */
void UnitCasting::RemoveGameObject(uint32 spellid, bool del)
{
    if (m_gameObj.empty())
    {
        return;
    }

    GameObjectList::iterator i, next;
    for (i = m_gameObj.begin(); i != m_gameObj.end(); i = next)
    {
        next = i;
        if (spellid == 0 || (*i)->GetSpellId() == spellid)
        {
            (*i)->SetOwnerGuid(ObjectGuid());
            if (del)
            {
                (*i)->SetRespawnTime(0);
                (*i)->Delete();
            }

            next = m_gameObj.erase(i);
        }
        else
        {
            ++next;
        }
    }
}

/**
 * @brief Removes all owned gameobjects and clears wild summon tracking.
 */
void UnitCasting::RemoveAllGameObjects()
{
    // remove references to unit
    for (GameObjectList::iterator i = m_gameObj.begin(); i != m_gameObj.end();)
    {
        (*i)->SetOwnerGuid(ObjectGuid());
        (*i)->SetRespawnTime(0);
        (*i)->Delete();
        i = m_gameObj.erase(i);
    }

    // wild summoned GOs - only remove references, do not remove GOs
    m_wildGameObjs.clear();
}

/**
 * @brief Interrupts all current non-melee spells except an optional spell id.
 *
 * @param except_spellid A spell id to keep casting.
 */
void UnitCasting::CastStop(uint32 except_spellid)
{
    for (uint32 i = CURRENT_FIRST_NON_MELEE_SPELL; i < CURRENT_MAX_SPELL; ++i)
        if (m_currentSpells[i] && m_currentSpells[i]->m_spellInfo->ID != except_spellid)
        {
            InterruptSpell(CurrentSpellTypes(i), false);
        }
}

/**
 * @brief Updates the unit's auto-repeat spell casting state.
 */
void UnitCasting::_UpdateAutoRepeatSpell()
{
    bool isAutoShot = m_currentSpells[CURRENT_AUTOREPEAT_SPELL]->m_spellInfo->ID == SPELL_ID_AUTOSHOT;

    // check movement
    if (m_owner.GetTypeId() == TYPEID_PLAYER && m_owner.isMoving() &&
        !m_owner.Auras().HasAffectedAura(SPELL_AURA_ALLOW_CAST_WHILE_MOVING, m_currentSpells[CURRENT_AUTOREPEAT_SPELL]->m_spellInfo))
    {
        // cancel wand shoot
        if (!isAutoShot)
        {
            InterruptSpell(CURRENT_AUTOREPEAT_SPELL);
        }
        // auto shot just waits
        return;
    }

    // check spell casts
    if (IsNonMeleeSpellCasted(false, false, true))
    {
        // cancel wand shoot
        if (!isAutoShot)
        {
            InterruptSpell(CURRENT_AUTOREPEAT_SPELL);
            return;
        }
        // Auto Shot waits for every cast, but for a ranged generic spell that does not hold it
        Spell const* shot = m_currentSpells[CURRENT_GENERIC_SPELL];
        if (!(shot && shot->IsRangedSpell() &&
              !Spells::HoldsAutoShot(*shot->m_spellInfo, Spells::ClientCastTime(*shot->m_spellInfo))))
        {
            return;
        }
    }

    // castroutine
    if (m_owner.Combat().isAttackReady(RANGED_ATTACK))
    {
        // Check if able to cast
        if (m_currentSpells[CURRENT_AUTOREPEAT_SPELL]->CheckCast(true) != SPELL_CAST_OK)
        {
            InterruptSpell(CURRENT_AUTOREPEAT_SPELL);
            return;
        }

        // we want to shoot
        Spell* spell = new Spell(&m_owner, m_currentSpells[CURRENT_AUTOREPEAT_SPELL]->m_spellInfo, true);
        spell->SpellStart(&(m_currentSpells[CURRENT_AUTOREPEAT_SPELL]->m_targets));

        // all went good, reset attack
        m_owner.Combat().resetAttackTimer(RANGED_ATTACK);
    }
}

/**
 * @brief Registers a spell as the current spell for its casting slot.
 *
 * @param pSpell The spell to assign as current.
 */
void UnitCasting::SetCurrentCastedSpell(Spell* pSpell, bool triggeredChannel)
{
    // what asks for his channel finds a triggered one too (a ritual's helpers); a taken slot stays as it is
    if (triggeredChannel)
    {
        if (!m_currentSpells[CURRENT_CHANNELED_SPELL])
        {
            m_currentSpells[CURRENT_CHANNELED_SPELL] = pSpell;
            pSpell->SetReferencedFromCurrent(true);
            pSpell->SetSelfContainer(&m_currentSpells[CURRENT_CHANNELED_SPELL]);
        }
        return;
    }

    MANGOS_ASSERT(pSpell);                                  // NULL may be never passed here, use InterruptSpell or InterruptNonMeleeSpells

    CurrentSpellTypes CSpellType = pSpell->GetCurrentContainer();

    if (pSpell == m_currentSpells[CSpellType])
    {
        return;       // avoid breaking self
    }

    // break same type spell if it is not delayed
    InterruptSpell(CSpellType, false);

    // special breakage effects:
    switch (CSpellType)
    {
        case CURRENT_GENERIC_SPELL:
        {
            // generic spells always break channeled not delayed spells
            InterruptSpell(CURRENT_CHANNELED_SPELL, false);

            // autorepeat breaking
            if (m_currentSpells[CURRENT_AUTOREPEAT_SPELL])
            {
                // break autorepeat if not Auto Shot
                if (m_currentSpells[CURRENT_AUTOREPEAT_SPELL]->m_spellInfo->ID != SPELL_ID_AUTOSHOT)
                {
                    InterruptSpell(CURRENT_AUTOREPEAT_SPELL);
                }
            }
        } break;

        case CURRENT_CHANNELED_SPELL:
        {
            // channel spells always break generic non-delayed and any channeled spells
            InterruptSpell(CURRENT_GENERIC_SPELL, false);
            InterruptSpell(CURRENT_CHANNELED_SPELL);

            // it also does break autorepeat if not Auto Shot
            if (m_currentSpells[CURRENT_AUTOREPEAT_SPELL] &&
                    m_currentSpells[CURRENT_AUTOREPEAT_SPELL]->m_spellInfo->ID != SPELL_ID_AUTOSHOT)
                    {
                        InterruptSpell(CURRENT_AUTOREPEAT_SPELL);
                    }
        } break;

        case CURRENT_AUTOREPEAT_SPELL:
        {
            // only Auto Shoot does not break anything
            if (pSpell->m_spellInfo->ID != SPELL_ID_AUTOSHOT)
            {
                // generic autorepeats break generic non-delayed and channeled non-delayed spells
                InterruptSpell(CURRENT_GENERIC_SPELL, false);
                InterruptSpell(CURRENT_CHANNELED_SPELL, false);
                // special action: first cast delay
                if (m_owner.Combat().getAttackTimer(RANGED_ATTACK) < 500)
                {
                    m_owner.Combat().setAttackTimer(RANGED_ATTACK, 500);
                }
            }
        } break;

        default:
        {
            // other spell types don't break anything now
        } break;
    }

    // current spell (if it is still here) may be safely deleted now
    if (m_currentSpells[CSpellType])
    {
        m_currentSpells[CSpellType]->SetReferencedFromCurrent(false);
    }

    // set new current spell
    m_currentSpells[CSpellType] = pSpell;
    pSpell->SetReferencedFromCurrent(true);

    pSpell->SetSelfContainer(&(m_currentSpells[pSpell->GetCurrentContainer()]));
    // previous and faulty version of the following code. If the above proves to work, then delete this instruction
    //   pSpell->m_selfContainer = &(m_currentSpells[pSpell->GetCurrentContainer()]);
}

/**
 * @brief Interrupts a current spell in the specified spell slot.
 *
 * @param spellType The current spell slot to interrupt.
 * @param withDelayed True to also interrupt delayed spells.
 */
void UnitCasting::InterruptSpell(CurrentSpellTypes spellType, bool withDelayed, bool sendAutoRepeatCancelToClient)
{
    MANGOS_ASSERT(uint32(spellType) < CURRENT_MAX_SPELL);

    // a ritual's helper channels in his fields alone: what would break his channel clears them
    if (spellType == CURRENT_CHANNELED_SPELL && !m_currentSpells[spellType] && m_owner.GetTypeId() == TYPEID_PLAYER &&
        m_owner.GetChannelObjectGuid().IsGameObject())
    {
        m_owner.SetChannelObjectGuid(ObjectGuid());
        m_owner.SetUInt32Value(UNIT_CHANNEL_SPELL, 0);
    }

    if (m_currentSpells[spellType] && (withDelayed || m_currentSpells[spellType]->getState() != SPELL_STATE_DELAYED))
    {
        // send autorepeat cancel message for autorepeat spells
        if (spellType == CURRENT_AUTOREPEAT_SPELL && sendAutoRepeatCancelToClient)
        {
            if (m_owner.GetTypeId() == TYPEID_PLAYER)
            {
                m_owner.SendAutoRepeatCancel(&m_owner);
            }
        }

        if (m_currentSpells[spellType]->getState() != SPELL_STATE_FINISHED)
        {
            m_currentSpells[spellType]->cancel();
        }

        // cancel can interrupt spell already (caster cancel ->target aura remove -> caster iterrupt)
        if (m_currentSpells[spellType])
        {
            m_currentSpells[spellType]->SetReferencedFromCurrent(false);
            m_currentSpells[spellType] = NULL;
        }
    }
}

/**
 * @brief Finalizes a current spell in the specified spell slot.
 *
 * @param spellType The current spell slot to finish.
 * @param ok True when the spell completed successfully.
 */
void UnitCasting::FinishSpell(CurrentSpellTypes spellType, bool ok /*= true*/)
{
    Spell* spell = m_currentSpells[spellType];
    if (!spell)
    {
        return;
    }

    if (spellType == CURRENT_CHANNELED_SPELL)
    {
        spell->SendChannelUpdate(0);
    }

    spell->finish(ok);
}

/**
 * @brief Checks whether the unit is currently casting a non-melee spell.
 *
 * @param withDelayed True to treat delayed spells as active casts.
 * @param skipChanneled True to ignore channeled spells.
 * @param skipAutorepeat True to ignore auto-repeat spells.
 * @return True if a matching non-melee spell is being cast; otherwise, false.
 */
bool UnitCasting::IsNonMeleeSpellCasted(bool withDelayed, bool skipChanneled, bool skipAutorepeat) const
{
    // We don't do loop here to explicitly show that melee spell is excluded.
    // Maybe later some special spells will be excluded too.

    // generic spells are casted when they are not finished and not delayed
    if (m_currentSpells[CURRENT_GENERIC_SPELL] &&
        (m_currentSpells[CURRENT_GENERIC_SPELL]->getState() != SPELL_STATE_FINISHED) &&
        (withDelayed || m_currentSpells[CURRENT_GENERIC_SPELL]->getState() != SPELL_STATE_DELAYED))
    {
        return true;
    }

    // channeled spells may be delayed, but they are still considered casted
    else if (!skipChanneled && m_currentSpells[CURRENT_CHANNELED_SPELL] &&
             (m_currentSpells[CURRENT_CHANNELED_SPELL]->getState() != SPELL_STATE_FINISHED))
    {
        return true;
    }
    // autorepeat spells may be finished or delayed, but they are still considered casted
    else if (!skipAutorepeat && m_currentSpells[CURRENT_AUTOREPEAT_SPELL])
    {
        return true;
    }

    return false;
}

/**
 * @brief Interrupts current non-melee spells, optionally filtered by spell id.
 *
 * @param withDelayed True to also interrupt delayed spells.
 * @param spell_id An optional spell id filter.
 */
void UnitCasting::InterruptNonMeleeSpells(bool withDelayed, uint32 spell_id)
{
    // generic spells are interrupted if they are not finished or delayed
    if (m_currentSpells[CURRENT_GENERIC_SPELL] && (!spell_id || m_currentSpells[CURRENT_GENERIC_SPELL]->m_spellInfo->ID == spell_id))
    {
        InterruptSpell(CURRENT_GENERIC_SPELL, withDelayed);
    }

    // autorepeat spells are interrupted if they are not finished or delayed
    if (m_currentSpells[CURRENT_AUTOREPEAT_SPELL] && (!spell_id || m_currentSpells[CURRENT_AUTOREPEAT_SPELL]->m_spellInfo->ID == spell_id))
    {
        InterruptSpell(CURRENT_AUTOREPEAT_SPELL, withDelayed);
    }

    // channeled spells are interrupted if they are not finished, even if they are delayed
    if (m_currentSpells[CURRENT_CHANNELED_SPELL] && (!spell_id || m_currentSpells[CURRENT_CHANNELED_SPELL]->m_spellInfo->ID == spell_id))
    {
        InterruptSpell(CURRENT_CHANNELED_SPELL, true);
    }
}

/**
 * @brief Finds a current spell by spell identifier.
 *
 * @param spell_id The spell identifier to search for.
 * @return The matching current spell, or NULL if none exists.
 */
Spell* UnitCasting::FindCurrentSpellBySpellId(uint32 spell_id) const
{
    for (uint32 i = 0; i < CURRENT_MAX_SPELL; ++i)
        if (m_currentSpells[i] && m_currentSpells[i]->m_spellInfo->ID == spell_id)
        {
            return m_currentSpells[i];
        }
    return NULL;
}

/**
 * @brief Starts a player's spell cooldown and its category's.
 *
 * @param spellInfo The spell.
 * @param itemId The item that cast it, 0 for none.
 * @param infinityCooldown True to hold the cooldown until it is removed.
 */
void UnitCasting::AddSpellAndCategoryCooldowns(SpellEntry const* spellInfo, uint32 itemId, Spell* /*spell*/, bool infinityCooldown)
{
    if (!m_owner.m_cooldownCallbacks)
    {
        return;
    }

    time_t now = time(NULL);
    SpellCooldownMgr::CastInputs const inputs = ReadCastInputs(&m_owner, spellInfo);

    m_spellCooldownMgr->AddSpellAndCategoryCooldowns(spellInfo, itemId, now, inputs, infinityCooldown);
}

/**
 * @brief Starts a player's spell cooldown and its category's and reports the cooldown event.
 *
 * @param spellInfo The spell.
 * @param itemId The item that cast it, 0 for none.
 */
void UnitCasting::SendCooldownEvent(SpellEntry const* spellInfo, uint32 itemId, Spell* /*spell*/)
{
    if (!m_owner.m_cooldownCallbacks)
    {
        return;
    }

    time_t now = time(NULL);
    SpellCooldownMgr::CastInputs const inputs = ReadCastInputs(&m_owner, spellInfo);

    m_spellCooldownMgr->SendCooldownEvent(spellInfo, itemId, now, inputs, m_owner.GetObjectGuid(), m_owner.m_cooldownCallbacks->event);
}

/**
 * @brief Ends a player's spell cooldown.
 *
 * @param spell_id The spell.
 * @param update True to tell the player's client.
 */
void UnitCasting::RemoveSpellCooldown(uint32 spell_id, bool update)
{
    if (!m_owner.m_cooldownCallbacks)
    {
        return;
    }

    m_spellCooldownMgr->RemoveSpellCooldown(spell_id, update, ClearCooldownSink(&m_owner, m_owner.m_cooldownCallbacks));
}

/**
 * @brief Ends the cooldown of every spell of a category for a player.
 *
 * @param cat The spell category.
 * @param update True to tell the player's client.
 */
void UnitCasting::RemoveSpellCategoryCooldown(uint32 cat, bool update)
{
    if (!m_owner.m_cooldownCallbacks)
    {
        return;
    }

    m_spellCooldownMgr->RemoveSpellCategoryCooldown(cat, update, ClearCooldownSink(&m_owner, m_owner.m_cooldownCallbacks));
}

/**
 * @brief Starts the cooldown of the potion a player used in combat, once combat has ended.
 *
 * @param spell The potion's cast, NULL when combat ends.
 */
void UnitCasting::UpdatePotionCooldown(Spell* spell)
{
    if (!m_owner.m_cooldownCallbacks)
    {
        return;
    }

    // no potion used in combat or still in combat
    if (!m_lastPotionId || m_owner.IsInCombat())
    {
        return;
    }

    // Call not from spell cast, send cooldown event for item spells if no in combat
    if (!spell)
    {
        // spell/item pair let set proper cooldown (except nonexistent charged spell cooldown spellmods for potions)
        if (ItemPrototype const* proto = ObjectMgr::GetItemPrototype(m_lastPotionId))
            for (int idx = 0; idx < 5; ++idx)
                if (proto->Spells[idx].SpellId && proto->Spells[idx].SpellTrigger == ITEM_SPELLTRIGGER_ON_USE)
                    if (SpellEntry const* spellInfo = sSpellStore.LookupEntry(proto->Spells[idx].SpellId))
                    {
                        SendCooldownEvent(spellInfo, m_lastPotionId);
                    }
    }
    // from spell cases (m_lastPotionId set in Spell::SendSpellCooldown)
    else
    {
        SendCooldownEvent(spell->m_spellInfo, m_lastPotionId, spell);
    }

    m_lastPotionId = 0;
}

/**
 * @brief Redirects a spell target to an active spell magnet if applicable.
 *
 * @param victim The original victim.
 * @param spell The spell being cast.
 * @param eff The effect index being validated.
 * @return The redirected magnet target, or the original victim.
 */
Unit* UnitCasting::SelectMagnetTarget(Unit* victim, Spell* spell, SpellEffectIndex eff)
{
    if (!victim)
    {
        return NULL;
    }

    // Magic case
    if (spell && (spell->m_spellInfo->GetDmgClass() == SPELL_DAMAGE_CLASS_NONE || spell->m_spellInfo->GetDmgClass() == SPELL_DAMAGE_CLASS_MAGIC))
    {
        UnitAuras::AuraList const& magnetAuras = victim->Auras().GetAurasByType(SPELL_AURA_SPELL_MAGNET);
        for (UnitAuras::AuraList::const_iterator itr = magnetAuras.begin(); itr != magnetAuras.end(); ++itr)
        {
            if (Unit* magnet = (*itr)->GetCaster())
            {
                if (magnet->IsAlive() && HasLineOfSight(*magnet, m_owner) && spell->CheckTarget(magnet, eff))
                {
                    return magnet;
                }
            }
        }
    }
    // Melee && ranged case
    else
    {
        UnitAuras::AuraList const& hitTriggerAuras = victim->Auras().GetAurasByType(SPELL_AURA_ADD_CASTER_HIT_TRIGGER);
        for (UnitAuras::AuraList::const_iterator i = hitTriggerAuras.begin(); i != hitTriggerAuras.end(); ++i)
        {
            if (Unit* magnet = (*i)->GetCaster())
            {
                if (magnet->IsAlive() && HasLineOfSight(*magnet, m_owner) && (!spell || spell->CheckTarget(magnet, eff)))
                {
                    if (roll_chance_i((*i)->GetModifier()->m_amount))
                    {
                        return magnet;
                    }
                }
            }
        }
    }

    return victim;
}

/**
 * @brief Verifies chained cast limits and increments the cast counter.
 *
 * @return True if casting may continue; otherwise, false.
 */
bool UnitCasting::CheckAndIncreaseCastCounter()
{
    uint32 maxCasts = sGameConfig.getConfig(CONFIG_UINT32_MAX_SPELL_CASTS_IN_CHAIN);

    if (maxCasts && m_castCounter >= maxCasts)
    {
        return false;
    }

    ++m_castCounter;
    return true;
}
