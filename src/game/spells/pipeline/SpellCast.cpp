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
 * @file Spell.cpp
 * @brief Spell casting and effect implementation
 *
 * This file implements the Spell class which handles spell casting:
 * - Spell validation and casting requirements
 * - Spell effect execution (damage, healing, summon, etc.)
 * - Spell targeting and area effects
 * - Spell cooldowns and resource costs
 * - Spell interruption and pushback
 * - Spell aura application
 * - Spell hit/miss calculations
 *
 * Spells are the primary combat mechanic in WoW, encompassing
 * abilities, talents, and item effects.
 *
 * @see Spell for the spell class
 * @see SpellAura for spell auras
 * @see SpellMgr for spell management
 */

#include "ResearchCast.h"
#include "spells/pipeline/Spell.h"
#include "spells/pipeline/TargetingRules.h"
#include "spells/pipeline/SpellEvent.h"
#include "spells/pipeline/AutoShotRules.h"
#include "spells/pipeline/MovementRules.h"
#include "spells/data/tables/DamageTables.h"
#include "spells/data/tables/ProcTables.h"
#include "spells/auras/SpellAuras.h"
#include "Database/DatabaseEnv.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "Log/Log.h"
#include "data/world/ObjectMgr.h"
#include "maps/MapPersistentStateMgr.h"
#include "spells/data/SpellMgr.h"
#include "entities/player/achievements/AchievementMgr.h"
#include "entities/player/Player.h"
#include "entities/creature/Vehicle.h"
#include "entities/unit/Unit.h"
#include "entities/object/ObjectLookup.h"
#include "Utilities/Singleton.h"
#include "data/dbc/SharedDefines.h"
#include "Utilities/Util.h"
#include "data/dbc/DB2Stores.h"
#include "data/world/DisableMgr.h"
#include "spells/pipeline/SpellRules.h"
#include "spells/ActionBarOverride.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CastStartHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/SpellScriptQueries.h"
#include "entities/unit/UnitDisableSubject.h"
#include "maps/Map.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "entities/unit/UnitCombat.h"
#include "entities/unit/UnitCasting.h"

#include <utility>
#include <vector>

namespace
{
    /// The script of a cast as it goes off, when its spell has a row at the launch hook. `castTime` is the cast's
    /// Spell::GetCastTime; the context takes the time its timer started at, as Spell::ReSetTimer sets it: 0 when that
    /// is not above 0. `target` is the cast's unit target: the caster for a client's cast sent with no target, NULL for
    /// one at the ground or an object; it may be dead.
    void DispatchLaunch(Unit& caster, SpellEntry const& spell, int32 castTime, Unit* target)
    {
        if (SpellHandlerRegistry::Game().Find<LaunchHook>(spell.ID))
        {
            LaunchContext launch(caster, spell, castTime > 0 ? uint32(castTime) : 0, target);
            SpellHandlerRegistry::Game().Dispatch<LaunchHook>(spell.ID, launch);
        }
    }
}

/**
 * @brief Prepares the spell cast, validates conditions, and starts cast processing.
 *
 * @param triggeredByAura The triggering aura, if this spell was aura-triggered.
 * @return The resulting cast status.
 */
SpellCastResult Spell::PreCastCheck(Aura* triggeredByAura /*= NULL*/)
{
    // Prevent casting at cast another spell (ServerSide check)
    if (m_caster->Casting().IsNonMeleeSpellCasted(false, true, true) && m_cast_count && !m_spellInfo->HasAttribute(SPELL_ATTR_EX4_CAN_CAST_WHILE_CASTING))
    {
        return SPELL_FAILED_SPELL_IN_PROGRESS;
    }

    // the lock an interrupt put on a creature's school holds for a script's cast, not only for its AI's and its pet's
    Creature const* casterCreature = m_caster->ToCreature();
    if (!m_IsTriggeredSpell && casterCreature && casterCreature->IsSpellSchoolLocked(GetSpellSchoolMask(m_spellInfo)))
    {
        return SPELL_FAILED_NOT_READY;
    }

    SpellCastResult result = CheckCast(true);
    if (result == SPELL_CAST_OK)
    {
        result = ResearchCast::Check(*m_caster, *m_spellInfo, m_targets.m_research);
    }
    if (result != SPELL_CAST_OK && !IsAutoRepeat())         // always cast autorepeat dummy for triggering
    {
        if (triggeredByAura)
        {
            SendChannelUpdate(0);
            triggeredByAura->GetHolder()->SetAuraDuration(0);
        }
        return result;
    }

    return SPELL_CAST_OK;
}

SpellCastResult Spell::SpellStart(SpellCastTargets const* targets, Aura* triggeredByAura)
{
    DebugAssertSpellSeamOwner(*m_caster);
    m_spellState = SPELL_STATE_STARTING;
    m_targets = *targets;

    if (m_CastItem)
    {
        m_CastItemGuid = m_CastItem->GetObjectGuid();
        m_castItemEntry = m_CastItem->GetEntry();
    }

    m_castPositionX = m_caster->Where().X();
    m_castPositionY = m_caster->Where().Y();
    m_castPositionZ = m_caster->Where().Z();
    m_castOrientation = m_caster->Where().Facing();

    if (triggeredByAura)
    {
        m_triggeredByAuraSpell = triggeredByAura->GetSpellProto();
    }

    // create and add update event for this spell
    SpellEvent* Event = new SpellEvent(this);
    m_caster->m_Events.AddEvent(Event, m_caster->m_Events.CalculateTime(1));

    // Prevent casting at cast another spell (ServerSide check)
    if (m_caster->Casting().IsNonMeleeSpellCasted(false, true, true) && m_cast_count)
    {
        SendCastResult(SPELL_FAILED_SPELL_IN_PROGRESS);
        finish(false);
        return SPELL_FAILED_SPELL_IN_PROGRESS;
    }

    if (DisableMgr::IsSpellDisabledFor(m_spellInfo->ID, UnitDisableSubject(*m_caster)))
    {
        SendCastResult(SPELL_FAILED_SPELL_UNAVAILABLE);
        finish(false);
        return SPELL_FAILED_SPELL_UNAVAILABLE;
    }

    // Fill cost data
    m_powerCost = m_IsTriggeredSpell ? 0 : CalculatePowerCost(m_spellInfo, m_caster, this, m_CastItem);

    SpellCastResult result = PreCastCheck();
    if (result != SPELL_CAST_OK)
    {
        SendCastResult(result);
        finish(false);
        return result;
    }
    else
    {
        Prepare();
    }
    return SPELL_CAST_OK;
}

void Spell::Prepare()
{
    m_spellState = SPELL_STATE_PREPARING;

    // Prepare data for triggers
    prepareDataForTriggerSystem();

    // a cast-time buff that lands while the cast runs is not spent by it (SpellModMgr::CameDuringTheCast)
    if (SpellModMgr const* mods = Spells::CastEndProcOwner(*m_caster, GetAffectiveCaster()).GetSpellMods())
    {
        mods->NoteCastStart(m_keptSpellMods);
    }

    // calculate cast time (calculated after first CheckCast check to prevent charge counting for first CheckCast fail)
    // a copied spell goes off at once; a channel keeps its own timing
    m_casttime = m_freeAndInstant && !IsChanneledSpell(m_spellInfo) ? 0 : GetSpellCastTime(m_spellInfo, this);
    m_duration = CalculateSpellDuration(m_spellInfo, m_caster);

    // set timer base at cast time
    ReSetTimer();

    if (!m_IsTriggeredSpell)
    {
        m_caster->Auras().RemoveAurasOnCast(m_spellInfo);
    }

    // add non-triggered (with cast time and without)
    if (!m_IsTriggeredSpell)
    {
        // add to cast type slot
        m_caster->Casting().SetCurrentCastedSpell(this);

        // will show cast bar
        SendSpellStart();

        TriggerGlobalCooldown();

        // the cast's script as it begins, when its spell has one: its cast time and global cooldown are set
        if (SpellHandlerRegistry::Game().Find<CastStartHook>(m_spellInfo->ID))
        {
            CastStartContext start(*m_caster, *m_spellInfo, m_targets.getUnitTarget(), m_casttime);
            SpellHandlerRegistry::Game().Dispatch<CastStartHook>(m_spellInfo->ID, start);
        }

        // Execute instant spells immediate
        if (m_timer == 0 && !IsNextMeleeSwingSpell() && !IsAutoRepeat() && !IsChanneledSpell(m_spellInfo))
        {
            cast();
        }
    }
    // execute triggered without cast time explicitly in call point
    else if (m_timer == 0)
    {
        cast(true);
    }
    // else triggered with cast time will execute execute at next tick or later
    // without adding to cast type slot
    // will not show cast bar but will show effects at casting time etc
}

/**
 * @brief Cancels the spell and sends the appropriate interruption notifications.
 */
void Spell::cancel()
{
    if (m_spellState == SPELL_STATE_FINISHED)
    {
        return;
    }

    // a cast still preparing has placed nothing: the areas and objects of this spell that stand are an earlier cast's
    bool const prepared = m_spellState != SPELL_STATE_PREPARING;

    // channeled spells don't display interrupted message even if they are interrupted, possible other cases with no "Interrupted" message
    bool sendInterrupt = IsChanneledSpell(m_spellInfo) ? false : true;

    m_autoRepeat = false;
    switch (m_spellState)
    {
        case SPELL_STATE_PREPARING:
            CancelGlobalCooldown();

            [[fallthrough]];
        case SPELL_STATE_DELAYED:
        {
            SendInterrupted(0);

            if (sendInterrupt)
            {
                SendCastResult(SPELL_FAILED_INTERRUPTED);
            }
        } break;

        case SPELL_STATE_CASTING:
        {
            for (TargetList::iterator ihit = m_UniqueTargetInfo.begin(); ihit != m_UniqueTargetInfo.end(); ++ihit)
            {
                if (ihit->missCondition == SPELL_MISS_NONE)
                {
                    Unit* unit = m_caster->GetObjectGuid() == (*ihit).targetGUID ? m_caster : ObjectLookup::GetUnit(*m_caster, ihit->targetGUID);
                    if (unit && unit->IsAlive())
                    {
                        unit->Auras().RemoveAurasByCasterSpell(m_spellInfo->ID, m_caster->GetObjectGuid());
                    }

                    // prevent other effects applying if spell is already interrupted
                    // i.e. if effects have different targets and it was interrupted on one of them when
                    // haven't yet applied to another
                    ihit->processed = true;
                }
            }

            SendChannelUpdate(0);
            SendInterrupted(0);

            if (sendInterrupt)
            {
                SendCastResult(SPELL_FAILED_INTERRUPTED);
            }
        } break;

        default:
        {
        } break;
    }

    finish(false);
    if (prepared)
    {
        m_caster->Casting().RemoveDynObject(m_spellInfo->ID);
        m_caster->Casting().RemoveGameObject(m_spellInfo->ID, true);
    }
}

namespace
{
    /// Removes from the caster the action-bar override buffs the cast uses up (Spells::UsedUpOverrides over his auras
    /// of type SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS and SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS_2), each holder after the
    /// walk: the buff that made this spell castable is used up by casting it. An aura without a duration stays.
    void ConsumeActionBarOverrides(Unit& caster, SpellEntry const& cast)
    {
        AuraType const overrideTypes[] = { SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS, SPELL_AURA_OVERRIDE_ACTIONBAR_SPELLS_2 };
        std::vector<Spells::OverrideAuraView> views;
        for (AuraType type : overrideTypes)
        {
            UnitAuras::AuraList const& overrides = caster.Auras().GetAurasByType(type);
            for (UnitAuras::AuraList::const_iterator itr = overrides.begin(); itr != overrides.end(); ++itr)
            {
                Aura const* aura = *itr;
                Spells::OverrideAuraView const view = { uint32(type), aura->GetId(), aura->GetModifier()->m_amount,
                                                        aura->GetAuraMaxDuration() };
                views.push_back(view);
            }
        }
        for (uint32 spellId : Spells::UsedUpOverrides(views, cast.ID))
        {
            caster.Auras().RemoveAurasDueToSpell(spellId);
        }
    }
}

/**
 * @brief Executes the spell cast after preparation has completed.
 *
 * @param skipCheck True to skip the second cast-condition validation.
 */
void Spell::cast(bool skipCheck)
{
    DebugAssertSpellSeamOwner(*m_caster);
    SetExecutedCurrently(true);

    if (!m_caster->Casting().CheckAndIncreaseCastCounter())
    {
        if (m_triggeredByAuraSpell)
        {
            sLog.outError("Spell %u triggered by aura spell %u too deep in cast chain for cast. Cast not allowed for prevent overflow stack crash.", m_spellInfo->ID, m_triggeredByAuraSpell->ID);
        }
        else
        {
            sLog.outError("Spell %u too deep in cast chain for cast. Cast not allowed for prevent overflow stack crash.", m_spellInfo->ID);
        }

        SendCastResult(SPELL_FAILED_ERROR);
        finish(false);
        SetExecutedCurrently(false);
        return;
    }

    // update pointers base at GUIDs to prevent access to already nonexistent object
    UpdatePointers();

    // cancel at lost main target unit
    if (!m_targets.getUnitTarget() && m_targets.getUnitTargetGuid() && m_targets.getUnitTargetGuid() != m_caster->GetObjectGuid())
    {
        cancel();
        m_caster->Casting().DecreaseCastCounter();
        SetExecutedCurrently(false);
        return;
    }

    if (m_caster->GetTypeId() != TYPEID_PLAYER && m_targets.getUnitTarget() && m_targets.getUnitTarget() != m_caster)
    {
        m_caster->SetInFront(m_targets.getUnitTarget());
    }

    SpellCastResult castResult = CheckPower();
    if (castResult != SPELL_CAST_OK)
    {
        SendCastResult(castResult);
        finish(false);
        m_caster->Casting().DecreaseCastCounter();
        SetExecutedCurrently(false);
        return;
    }

    // triggered cast called from Spell::prepare where it was already checked
    if (!skipCheck)
    {
        castResult = CheckCast(false);
        if (castResult == SPELL_CAST_OK)
        {
            castResult = ResearchCast::Check(*m_caster, *m_spellInfo, m_targets.m_research);
        }
        if (castResult != SPELL_CAST_OK)
        {
            SendCastResult(castResult);
            finish(false);
            m_caster->Casting().DecreaseCastCounter();
            SetExecutedCurrently(false);
            return;
        }
    }

    // different triggered (for caster) and precast (casted before apply effect to target) cases
    switch(m_spellInfo->GetSpellFamilyName())
    {
        case SPELLFAMILY_GENERIC:
        {
            // Bandages
            if (m_spellInfo->GetMechanic() == MECHANIC_BANDAGE)
            {
                AddPrecastSpell(SPELL_ID_RECENTLY_BANDAGED); // Recently Bandaged
            }
            // Stoneskin
            else if (m_spellInfo->ID == 20594)
                AddTriggeredSpell(65116);                   // Stoneskin - armor 10% for 8 sec
            else if (m_spellInfo->ID == 68992)              // Darkflight
            {
                if (m_caster->HasWorgenForm())
                {
                    AddPrecastSpell(97709);                 // Altered Form
                }
            }
            else if (m_spellInfo->ID == 68996)              // Two Forms
            {
                if (m_caster->IsInWorgenForm())
                {
                    m_caster->Auras().RemoveSpellsCausingAura(SPELL_AURA_WORGEN_TRANSFORM);
                }
                else if (m_caster->HasWorgenForm())
                {
                    AddPrecastSpell(97709);                 // Altered Form
                }
            }
            // Chaos Bane strength buff
            else if (m_spellInfo->ID == 71904)
            {
                AddTriggeredSpell(73422);
            }
            // Weak Alcohol
            else if (m_spellInfo->SpellIconID == 1306 && m_spellInfo->SpellVisualID[0] == 11359)
            {
                AddTriggeredSpell(51655);                   // BOTM - Create Empty Brew Bottle
            }
            break;
        }
        default:
            break;
    }

    // traded items have trade slot instead of guid in m_itemTargetGUID
    // set to real guid to be sent later to the client
    m_targets.updateTradeSlotItem();

    if (Player* casterPlayer = m_caster->ToPlayer())
    {
        if (!m_IsTriggeredSpell && m_CastItem)
        {
            casterPlayer->GetAchievementMgr().UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_USE_ITEM, m_CastItem->GetEntry());
        }

        casterPlayer->GetAchievementMgr().UpdateAchievementCriteria(ACHIEVEMENT_CRITERIA_TYPE_CAST_SPELL, m_spellInfo->ID);
    }

    FillTargetMap();

    if (m_spellState == SPELL_STATE_FINISHED)               // stop cast if spell marked as finish somewhere in FillTargetMap
    {
        m_caster->Casting().DecreaseCastCounter();
        SetExecutedCurrently(false);
        return;
    }

    // CAST SPELL
    SendSpellCooldown();

    TakePower();
    // noted before the hits: a target the cast kills takes the combo points with it before the cast is over
    m_usedComboPoints = NeedsComboPoints(m_spellInfo) ? Spells::ComboPointsOf(*m_caster) : 0;
    ConsumeActionBarOverrides(*m_caster, *m_spellInfo);
    ResearchCast::Pay(*m_caster, *m_spellInfo, m_targets.m_research);  // an Archaeology solve's fragments and keystones
    TakeReagents();                                         // we must remove reagents before HandleEffects to allow place crafted item in same slot
    TakeAmmo();

    SendCastResult(castResult);
    // a triggered cast the client draws nothing for starts as it goes: it was given no start as it was prepared
    if (m_IsTriggeredSpell &&
        Spells::CastNoticeOf(*m_spellInfo, true) == Spells::CastNotice::HiddenStartAndGo)
    {
        SendSpellStart();
    }
    SendSpellGo();                                          // we must send smsg_spell_go packet before m_castItem delete in TakeCastItem()...

    // with the GO, not when the arrow lands: a cast or a repeated shot at a unit not friendly that draws into combat
    // ends its caster's camouflage
    Unit const* aimed = m_targets.getUnitTarget();
    if ((!m_IsTriggeredSpell || IsAutoRepeat()) && aimed && !m_caster->IsFriendlyTo(aimed) &&
        Spells::DrawsIntoCombat(*m_spellInfo))
    {
        m_caster->Auras().RemoveSpellsCausingAura(SPELL_AURA_CAMOUFLAGE);
    }

    // with the GO as well: the new swing of a held Auto Shot, and the spells that turn it off. Only a player's swing
    // timer is counted down, so only his is started anew
    if (!m_IsTriggeredSpell && m_caster->GetTypeId() == TYPEID_PLAYER &&
        Spells::HoldsAutoShot(*m_spellInfo, Spells::ClientCastTime(*m_spellInfo)))
    {
        m_caster->Combat().resetAttackTimer(RANGED_ATTACK);
    }
    if (Spells::TurnsAutoShotOff(*m_spellInfo, m_IsTriggeredSpell))
    {
        m_caster->Casting().InterruptSpell(CURRENT_AUTOREPEAT_SPELL);
    }

    InitializeDamageMultipliers();

    Unit* procTarget = m_targets.getUnitTarget();
    if (!procTarget)
    {
        procTarget = m_caster;
    }
    // a cast an aura triggered, or one the table names, that starts no procs at its hits starts none as it ends, but
    // spends its modifiers' charges
    bool const silent = !m_canTrigger && (m_triggeredByAuraSpell || Spells::CastStartsNoProcs(m_spellInfo->ID));
    // the cast-end procs are the caster's, or his owner's when he casts for that owner
    Unit& procOwner = Spells::CastEndProcOwner(*m_caster, GetAffectiveCaster());

    // a held aura that keeps the swing timers for this spell is asked before the cast-end proc, which drops its charge
    m_keepsSwingTimers = m_caster->Auras().HasAffectedAura(SPELL_AURA_MAELSTROM_WEAPON, m_spellInfo);

    // Okay, everything is prepared. Now we need to distinguish between immediate and evented delayed spells
    float speed = Spells::FlightSpeed(*m_spellInfo, m_triggeredBySpellInfo);
    if (speed > 0.0f)
    {
        // Remove used for cast item if need (it can be already NULL after TakeReagents call
        // in case delayed spell remove item at cast delay start
        TakeCastItem();

        // fill initial spell damage from caster for delayed casted spells
        for (TargetList::iterator ihit = m_UniqueTargetInfo.begin(); ihit != m_UniqueTargetInfo.end(); ++ihit)
        {
            HandleDelayedSpellLaunch(&(*ihit));
        }

        // Okay, maps created, now prepare flags
        m_immediateHandled = false;
        m_spellState = SPELL_STATE_DELAYED;
        SetDelayStart(0);
        RecordLaunch();
        StartCasterJumps();

        DispatchLaunch(*m_caster, *m_spellInfo, m_casttime, m_targets.getUnitTarget());

        // on spell cast end proc,
        // critical hit related part is currently done on hit so proc there,
        // 0 damage since any damage based procs should be on hit
        // 0 victim proc since there is no victim proc dependent on successfull cast for caster
        // the modifiers it takes off the proc owner stay with this spell for its hits
        SpellModMgr::KeepScope keep(procOwner.GetSpellMods(), m_spellInfo->ID, m_keptSpellMods);
        procOwner.Auras().ProcDamageAndSpell(procTarget, m_procAttacker, 0, PROC_EX_CAST_END, 0, m_attackType, m_spellInfo,
                                                0, 0, silent);
    }
    else
    {
        DispatchLaunch(*m_caster, *m_spellInfo, m_casttime, m_targets.getUnitTarget());

        {
            SpellModMgr::KeepScope keep(procOwner.GetSpellMods(), m_spellInfo->ID, m_keptSpellMods);
            procOwner.Auras().ProcDamageAndSpell(procTarget, m_procAttacker, 0, PROC_EX_CAST_END, 0, m_attackType, m_spellInfo,
                                                    0, 0, silent);
        }

        // Immediate spell, no big deal
        handle_immediate();
    }

    m_caster->Casting().DecreaseCastCounter();
    SetExecutedCurrently(false);
}

/**
 * @brief Starts the caster's jumps of a cast that flies.
 *
 * A jump of the caster's that shares him with another effect (Heroic Leap: beside the summon and the missile) has one
 * delay with it, the flight of the spell's speed. The leap starts at the cast, as retail 4.3.4 sends it; the other
 * effects wait, so that what the missile lands falls after him. A jump alone on him is delayed one update instead
 * (Spells::JumpsAtTheCast).
 */
void Spell::StartCasterJumps()
{
    uint32 jumps = 0;
    for (TargetInfo const& hit : m_UniqueTargetInfo)
    {
        if (hit.targetGUID != m_caster->GetObjectGuid() || hit.missCondition != SPELL_MISS_NONE || hit.timeDelay <= 1)
        {
            continue;
        }
        for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            SpellEffectEntry const* effect = m_spellInfo->GetSpellEffect(SpellEffectIndex(i));
            if (effect && (hit.effectMask & (1 << i)) &&
                (effect->Effect == SPELL_EFFECT_JUMP || effect->Effect == SPELL_EFFECT_JUMP2))
            {
                jumps |= 1 << i;
                HandleEffects(m_caster, NULL, NULL, SpellEffectIndex(i));
            }
        }
    }
    // a jump moves the caster whoever else the effect took: none of them starts it again
    for (TargetInfo& hit : m_UniqueTargetInfo)
    {
        hit.effectMask &= ~jumps;
    }
}

void Spell::TakeAmmo()
{
    Player* const casterPlayer = m_caster->ToPlayer();

    // take ammo
    if (m_attackType == RANGED_ATTACK && casterPlayer)
    {
        Item* pItem = casterPlayer->GetWeaponForAttack(RANGED_ATTACK, true, false);

        // wands don't have ammo
        if (!pItem || pItem->GetProto()->SubClass == ITEM_SUBCLASS_WEAPON_WAND)
        {
            return;
        }

        if (pItem->GetProto()->InventoryType == INVTYPE_THROWN)
        {
            if (pItem->GetMaxStackCount() == 1)
            {
                // decrease durability for non-stackable throw weapon
                casterPlayer->DurabilityPointLossForEquipSlot(EQUIPMENT_SLOT_RANGED);
            }
            else
            {
                // decrease items amount for stackable throw weapon
                uint32 count = 1;
                casterPlayer->DestroyItemCount(pItem, count, true);
            }
        }
    }
}

/**
 * @brief Handles the full execution path for an immediate spell.
 */
void Spell::handle_immediate()
{
    {
        // the modifiers its cast end took off the proc owner's list apply to its hits
        SpellModMgr::KeptScope kept(Spells::CastEndProcOwner(*m_caster, GetAffectiveCaster()).GetSpellMods(),
                                    m_spellInfo->ID, m_keptSpellMods);

        // process immediate effects (items, ground, etc.) also initialize some variables
        _handle_immediate_phase();

        // start channeling if applicable (after _handle_immediate_phase for get persistent effect dynamic object for channel target
        if (IsChanneledSpell(m_spellInfo) && m_duration)
        {
            m_spellState = SPELL_STATE_CASTING;
            SendChannelStart(m_duration);
            // a triggered channel with an end is its caster's channel too
            if (m_IsTriggeredSpell && m_duration > 0)
            {
                m_caster->Casting().SetCurrentCastedSpell(this, true);
            }
        }

        for (TargetList::iterator ihit = m_UniqueTargetInfo.begin(); ihit != m_UniqueTargetInfo.end(); ++ihit)
        {
            DoAllEffectOnTarget(&(*ihit));
        }

        for (GOTargetList::iterator ihit = m_UniqueGOTargetInfo.begin(); ihit != m_UniqueGOTargetInfo.end(); ++ihit)
        {
            DoAllEffectOnTarget(&(*ihit));
        }
    }

    // spell is finished, perform some last features of the spell here
    _handle_finish_phase();

    // Remove used for cast item if need (it can be already NULL after TakeReagents call
    TakeCastItem();

    if (m_spellState != SPELL_STATE_CASTING)
    {
        finish(true);                                        // successfully finish spell cast (not last in case autorepeat or channel spell)
    }
}

/**
 * @brief Processes delayed spell impacts that are due at the current offset.
 *
 * @param t_offset The elapsed delay offset in milliseconds.
 * @return The next pending delay time, or zero when finished.
 */
uint64 Spell::handle_delayed(uint64 t_offset)
{
    uint64 next_time = 0;

    {
        // the modifiers its cast end took off the proc owner's list apply to its hits
        SpellModMgr::KeptScope kept(Spells::CastEndProcOwner(*m_caster, GetAffectiveCaster()).GetSpellMods(),
                                    m_spellInfo->ID, m_keptSpellMods);

        if (!m_immediateHandled)
        {
            _handle_immediate_phase();
            m_immediateHandled = true;
        }

        // now recheck units targeting correctness (need before any effects apply to prevent adding immunity at first effect not allow apply second spell effect and similar cases)
        for (TargetList::iterator ihit = m_UniqueTargetInfo.begin(); ihit != m_UniqueTargetInfo.end(); ++ihit)
        {
            if (!ihit->processed)
            {
                if (ihit->timeDelay <= t_offset)
                {
                    DoAllEffectOnTarget(&(*ihit));
                }
                else if (next_time == 0 || ihit->timeDelay < next_time)
                {
                    next_time = ihit->timeDelay;
                }
            }
        }

        // now recheck gameobject targeting correctness
        for (GOTargetList::iterator ighit = m_UniqueGOTargetInfo.begin(); ighit != m_UniqueGOTargetInfo.end(); ++ighit)
        {
            if (!ighit->processed)
            {
                if (ighit->timeDelay <= t_offset)
                {
                    DoAllEffectOnTarget(&(*ighit));
                }
                else if (next_time == 0 || ighit->timeDelay < next_time)
                {
                    next_time = ighit->timeDelay;
                }
            }
        }
    }
    // All targets passed - need finish phase
    if (next_time == 0)
    {
        // spell is finished, perform some last features of the spell here
        _handle_finish_phase();

        finish(true);                                       // successfully finish spell cast

        // return zero, spell is finished now
        return 0;
    }
    else
    {
        // spell is unfinished, return next execution time
        return next_time;
    }
}

/**
 * @brief Performs the immediate pre-impact phase shared by instant and delayed spells.
 */
void Spell::_handle_immediate_phase()
{
    // handle some immediate features of the spell here
    HandleThreatSpells();

    // a cast the client draws nothing for carries no effect log, as before it was announced
    m_needSpellLog = Spells::CastNoticeOf(*m_spellInfo, m_IsTriggeredSpell || m_triggeredByAuraSpell) == Spells::CastNotice::Shown;
    for (int j = 0; j < MAX_EFFECT_INDEX; ++j)
    {
        SpellEffectEntry const* spellEffect = m_spellInfo->GetSpellEffect(SpellEffectIndex(j));
        if (!spellEffect || spellEffect->Effect == 0)
        {
            continue;
        }

        // apply Send Event and Revive Pet effects to ground in case empty target lists: a dead pet out of line of
        // sight is dropped from the unit targets (a triggered cast is not refused for that), and the revive works on
        // the caster's pet, which it brings to him
        if ((spellEffect->Effect == SPELL_EFFECT_SEND_EVENT || spellEffect->Effect == SPELL_EFFECT_SUMMON_DEAD_PET) &&
            !HaveTargetsForEffect(SpellEffectIndex(j)))
        {
            HandleEffects(NULL, NULL, NULL, SpellEffectIndex(j));
            continue;
        }

        // Don't do spell log, if is school damage spell
        if (spellEffect->Effect == SPELL_EFFECT_SCHOOL_DAMAGE || spellEffect->Effect == 0)
        {
            m_needSpellLog = false;
        }
    }

    // initialize Diminishing Returns Data
    m_diminishLevel = DIMINISHING_LEVEL_1;
    m_diminishGroup = DIMINISHING_NONE;

    // process items
    for (ItemTargetList::iterator ihit = m_UniqueItemInfo.begin(); ihit != m_UniqueItemInfo.end(); ++ihit)
    {
        DoAllEffectOnTarget(&(*ihit));
    }

    // process ground
    for (int j = 0; j < MAX_EFFECT_INDEX; ++j)
    {
        SpellEffectEntry const* spellEffect = m_spellInfo->GetSpellEffect(SpellEffectIndex(j));
        if (!spellEffect)
        {
            continue;
        }
        // persistent area auras target only the ground
        if (spellEffect->Effect == SPELL_EFFECT_PERSISTENT_AREA_AURA ||
                //summon a gameobject at the spell's destination xyz
                (spellEffect->Effect == SPELL_EFFECT_TRANS_DOOR && spellEffect->ImplicitTarget_0 == TARGET_AREAEFFECT_GO_AROUND_DEST) ||
                // raid world markers carry no implicit target at all, so they
                // reach no unit and would otherwise never be handled
                spellEffect->Effect == SPELL_EFFECT_SUMMON_RAID_MARKER)
            HandleEffects(NULL, NULL, NULL, SpellEffectIndex(j));
    }
}

/**
 * @brief Performs post-impact finishing logic before the spell completes.
 */
void Spell::_handle_finish_phase()
{
    // spell log
    if (m_needSpellLog)
    {
        SendLogExecute();
    }
}

/**
 * @brief Applies and sends cooldown data for player casts when appropriate.
 */
void Spell::SendSpellCooldown()
{
    Player* _player = m_caster->ToPlayer();
    if (!_player)
    {
        return;
    }

    // mana/health/etc potions, disabled by client (until combat out as declarate)
    if (m_CastItem && m_CastItem->IsPotion())
    {
        // need in some way provided data for Spell::finish SendCooldownEvent
        _player->Casting().SetLastPotionId(m_CastItem->GetEntry());
        return;
    }

    // (1) have infinity cooldown but set at aura apply, (2) passive cooldown at triggering
    if (m_spellInfo->HasAttribute(SPELL_ATTR_DISABLED_WHILE_ACTIVE) || m_spellInfo->HasAttribute(SPELL_ATTR_PASSIVE))
    {
        return;
    }

    _player->Casting().AddSpellAndCategoryCooldowns(m_spellInfo, m_CastItem ? m_CastItem->GetEntry() : 0, this);
}

SpellCastResult Spell::ForbiddenOnTheMove(Player const& caster) const
{
    if (m_IsTriggeredSpell || IsNextMeleeSwingSpell() || IsAutoRepeat())
    {
        return SPELL_CAST_OK;
    }

    // what moves then is the vehicle he sits on or the unit he controls, and his own movement word is an old one
    if (caster.GetMover() != &caster || (caster.IsBoarded() && caster.GetTransportInfo()->IsOnVehicle()))
    {
        return SPELL_CAST_OK;
    }

    // Stuck (7355) is for one who falls without an end
    if (m_spellInfo->GetSpellEffectIdByIndex(EFFECT_INDEX_0) == SPELL_EFFECT_STUCK &&
        caster.ClientStatus().HasMovementFlag(MOVEFLAG_FALLINGFAR))
    {
        return SPELL_CAST_OK;
    }

    // the cast time Spell::Prepare gives it
    uint32 const castTime = m_freeAndInstant && !IsChanneledSpell(m_spellInfo) ? 0 : GetSpellCastTime(m_spellInfo, this);
    bool const flyingMount = caster.IsMounted() && (caster.WireFlags() & MOVEFLAG_FLYING);
    SpellCastResult const refused = Spells::MovementCastRefusal(*m_spellInfo, m_spellInfo->GetSpellInterrupts(), castTime,
                                                                caster.WireFlags(), flyingMount);
    // an aura that lets the spell be cast on the move answers moving and falling, not standing
    return refused != SPELL_CAST_OK && refused != SPELL_FAILED_BY_NOT_MOVING &&
                   caster.Auras().HasAffectedAura(SPELL_AURA_ALLOW_CAST_WHILE_MOVING, m_spellInfo)
               ? SPELL_CAST_OK : refused;
}

bool Spell::EndedByMovement() const
{
    SpellInterruptsEntry const* interrupts = m_spellInfo->GetSpellInterrupts();
    bool const channels = m_spellState == SPELL_STATE_CASTING;
    // melee, autorepeat and triggered spells keep their cast time
    bool const castCounts = !IsNextMeleeSwingSpell() && !IsAutoRepeat() && !m_IsTriggeredSpell;

    if (m_caster->GetTypeId() == TYPEID_PLAYER)
    {
        return channels ? Spells::MovementEndsChannel(interrupts)
                        : castCounts && Spells::MovementEndsCast(*m_spellInfo, interrupts, m_casttime);
    }

    // a creature's channel ends by its attribute, whatever its flags say
    return (channels && !m_spellInfo->HasAttribute(SPELL_ATTR_EX5_CAN_CHANNEL_WHEN_MOVING)) ||
           (castCounts && interrupts && (interrupts->InterruptFlags & SPELL_INTERRUPT_FLAG_MOVEMENT) != 0);
}

/**
 * @brief Updates the spell state machine during preparation or channeling.
 *
 * @param difftime The elapsed update time in milliseconds.
 */
void Spell::update(uint32 difftime)
{
    // update pointers based at it's GUIDs
    UpdatePointers();

    if (!m_targets.getUnitTargetGuid().IsEmpty() && !m_targets.getUnitTarget())
    {
        cancel();
        return;
    }

    SpellEffectEntry const* spellEffect = m_spellInfo->GetSpellEffect(EFFECT_INDEX_0);
    SpellInterruptsEntry const* spellInterrupts = m_spellInfo->GetSpellInterrupts();

    if (m_CastItemGuid && !m_CastItem)
    {
        cancel();
        return;
    }

    // check if the player or unit caster has moved before the spell finished (exclude casting on vehicles)
    if (((m_caster->GetTypeId() == TYPEID_PLAYER || m_caster->GetTypeId() == TYPEID_UNIT) && m_timer != 0) &&
        !(m_caster->IsBoarded() && m_caster->GetTransportInfo()->IsOnVehicle()) &&     // carried, not moving
        (m_castPositionX != m_caster->Where().X() || m_castPositionY != m_caster->Where().Y() || m_castPositionZ != m_caster->Where().Z()) &&
        ((spellEffect && spellEffect->Effect != SPELL_EFFECT_STUCK) || !m_caster->ClientStatus().HasMovementFlag(MOVEFLAG_FALLINGFAR)) &&
        !m_caster->Auras().HasAffectedAura(SPELL_AURA_ALLOW_CAST_WHILE_MOVING, m_spellInfo) && EndedByMovement())
    {
        cancel();
    }

    switch (m_spellState)
    {
        case SPELL_STATE_PREPARING:
        {
            if (m_timer)
            {
                if (difftime >= m_timer)
                {
                    m_timer = 0;
                }
                else
                {
                    m_timer -= difftime;
                }
            }

            if (m_timer == 0 && !IsNextMeleeSwingSpell() && !IsAutoRepeat())
            {
                cast();
            }
        } break;
        case SPELL_STATE_CASTING:
        {
            if (m_timer > 0)
            {
                if (m_caster->GetTypeId() == TYPEID_PLAYER || m_caster->GetTypeId() == TYPEID_UNIT)
                {
                    // check if player has jumped before the channeling finished
                    if (m_caster->ClientStatus().HasMovementFlag(MOVEFLAG_FALLING) &&
                        (m_caster->GetTypeId() != TYPEID_PLAYER || EndedByMovement()) &&
                        !m_caster->Auras().HasAffectedAura(SPELL_AURA_ALLOW_CAST_WHILE_MOVING, m_spellInfo))
                    {
                        cancel();
                    }

                    // check for incapacitating player states
                    if (m_caster->CannotReact())
                    {
                        // certain channel spells are not interrupted
                        if (!m_spellInfo->HasAttribute(SPELL_ATTR_EX_CHANNELED_1) && !m_spellInfo->HasAttribute(SPELL_ATTR_EX3_UNK28))
                        {
                            cancel();
                        }
                    }

                    // check if player has turned if flag is set
                    if ( spellInterrupts && (spellInterrupts->ChannelInterruptFlags_0 & CHANNEL_FLAG_TURNING) && m_castOrientation != m_caster->Where().Facing() )
                    {
                        cancel();
                    }
                }

                // check if there are alive targets left
                if (!IsAliveUnitPresentInTargetList())
                {
                    SendChannelUpdate(0);
                    finish();
                }

                if (difftime >= m_timer)
                {
                    m_timer = 0;
                }
                else
                {
                    m_timer -= difftime;
                }
            }

            if (m_timer == 0)
            {
                SendChannelUpdate(0);

                // channeled spell processed independently for quest targeting
                // cast at creature (or GO) quest objectives update at successful cast channel finished
                // ignore autorepeat/melee casts for speed (not exist quest for spells (hm... )
                if (!IsAutoRepeat() && !IsNextMeleeSwingSpell())
                {
                    if (Player* p = m_caster->GetCharmerOrOwnerPlayerOrPlayerItself())
                    {
                        for (TargetList::const_iterator ihit = m_UniqueTargetInfo.begin(); ihit != m_UniqueTargetInfo.end(); ++ihit)
                        {
                            TargetInfo const& target = *ihit;
                            if (!target.targetGUID.IsCreatureOrVehicle())
                            {
                                continue;
                            }

                            Unit* unit = m_caster->GetObjectGuid() == target.targetGUID ? m_caster : ObjectLookup::GetUnit(*m_caster, target.targetGUID);
                            if (unit == NULL)
                            {
                                continue;
                            }

                            p->RewardPlayerAndGroupAtCast(unit, m_spellInfo->ID);
                        }

                        for (GOTargetList::const_iterator ihit = m_UniqueGOTargetInfo.begin(); ihit != m_UniqueGOTargetInfo.end(); ++ihit)
                        {
                            GOTargetInfo const& target = *ihit;

                            GameObject* go = m_caster->GetMap()->GetGameObject(target.targetGUID);
                            if (!go)
                            {
                                continue;
                            }

                            p->RewardPlayerAndGroupAtCast(go, m_spellInfo->ID);
                        }
                    }
                }

                finish();
            }
        } break;
        default:
        {
        } break;
    }
}

void Spell::CastAfterFinish(uint32 spellId, ObjectGuid const& target)
{
    m_castAfterFinish.push_back(std::make_pair(spellId, target));
}

bool Spell::WaitsForFinish(uint32 spellId) const
{
    for (std::pair<uint32, ObjectGuid> const& cast : m_castAfterFinish)
    {
        if (cast.first == spellId)
        {
            return true;
        }
    }
    return false;
}

void Spell::KeepComboPoints()
{
    m_keepsComboPoints = true;
}

/**
 * @brief Finalizes the spell and performs successful-completion side effects.
 *
 * @param ok True when the spell completed successfully; false otherwise.
 */
void Spell::finish(bool ok)
{
    if (!m_caster)
    {
        return;
    }
    DebugAssertSpellSeamOwner(*m_caster);

    if (m_spellState == SPELL_STATE_FINISHED)
    {
        return;
    }

    m_spellState = SPELL_STATE_FINISHED;

    // other code related only to successfully finished spells
    if (!ok)
    {
        return;
    }

    // the cast's script once it is over, when the spell has one: the units it hit that the caster is not friendly to,
    // the point it was aimed at and the item it was cast from
    if (SpellHandlerRegistry::Game().Find<AfterCastHook>(m_spellInfo->ID))
    {
        uint32 enemiesHit = 0;
        for (TargetList::const_iterator ihit = m_UniqueTargetInfo.begin(); ihit != m_UniqueTargetInfo.end(); ++ihit)
        {
            if (ihit->missCondition != SPELL_MISS_NONE || ihit->targetGUID == m_caster->GetObjectGuid())
            {
                continue;
            }
            Unit* hit = ObjectLookup::GetUnit(*m_caster, ihit->targetGUID);
            if (hit && !m_caster->IsFriendlyTo(hit))
            {
                ++enemiesHit;
            }
        }
        Unit* explicitTarget = m_targets.getUnitTargetGuid().IsEmpty()
                                   ? NULL
                                   : ObjectLookup::GetUnit(*m_caster, m_targets.getUnitTargetGuid());
        bool const hasDestination = (m_targets.m_targetMask & TARGET_FLAG_DEST_LOCATION) != 0;
        Unit const* aimedAt = explicitTarget ? explicitTarget : m_caster;
        float destX = aimedAt->Where().X(), destY = aimedAt->Where().Y(), destZ = aimedAt->Where().Z();
        if (hasDestination)
        {
            m_targets.getDestination(destX, destY, destZ);
        }
        AfterCastContext afterCast(*m_caster, *m_spellInfo, enemiesHit, explicitTarget, hasDestination, destX, destY,
                                   destZ, m_castItemEntry, this, m_IsTriggeredSpell, &m_scriptWord);
        SpellHandlerRegistry::Game().Dispatch<AfterCastHook>(m_spellInfo->ID, afterCast);
    }

    // handle SPELL_AURA_ADD_TARGET_TRIGGER auras
    UnitAuras::AuraList const& targetTriggers = m_caster->Auras().GetAurasByType(SPELL_AURA_ADD_TARGET_TRIGGER);
    for (UnitAuras::AuraList::const_iterator i = targetTriggers.begin(); i != targetTriggers.end(); ++i)
    {
        if (!(*i)->isAffectedOnSpell(m_spellInfo))
        {
            continue;
        }
        for (TargetList::const_iterator ihit = m_UniqueTargetInfo.begin(); ihit != m_UniqueTargetInfo.end(); ++ihit)
        {
            if (ihit->missCondition == SPELL_MISS_NONE)
            {
                // check m_caster->GetGUID() let load auras at login and speedup most often case
                Unit* unit = m_caster->GetObjectGuid() == ihit->targetGUID ? m_caster : ObjectLookup::GetUnit(*m_caster, ihit->targetGUID);
                if (unit && unit->IsAlive())
                {
                    SpellEntry const* auraSpellInfo = (*i)->GetSpellProto();
                    SpellEffectIndex auraSpellIdx = (*i)->GetEffIndex();
                    // Calculate chance at that moment (can be depend for example from combo points)
                    int32 auraBasePoints = (*i)->GetBasePoints();
                    int32 chance = m_caster->Combat().CalculateSpellDamage(unit, auraSpellInfo, auraSpellIdx, &auraBasePoints);
                    if (roll_chance_i(chance))
                        if (SpellEffectEntry const* spellEffect = auraSpellInfo->GetSpellEffect(auraSpellIdx))
                        {
                            m_caster->CastSpell(unit, spellEffect->EffectTriggerSpell, true, NULL, (*i));
                        }
                }
            }
        }
    }

    // Heal caster for all health leech from all targets
    if (m_healthLeech)
    {
        uint32 absorb = 0;
        m_caster->Combat().CalculateHealAbsorb(uint32(m_healthLeech), &absorb);
        m_caster->Combat().DealHeal(m_caster, uint32(m_healthLeech) - absorb, m_spellInfo, false, absorb);
    }

    if (IsMeleeAttackResetSpell() && !m_keepsSwingTimers)
    {
        m_caster->Combat().resetAttackTimer(BASE_ATTACK);
        if (m_caster->Combat().haveOffhandWeapon())
        {
            m_caster->Combat().resetAttackTimer(OFF_ATTACK);
        }
    }

    // Clear combo at finish state
    Player* casterPlayer = m_caster->ToPlayer();
    if (casterPlayer && NeedsComboPoints(m_spellInfo))
    {
        // Not drop combopoints if negative spell and if any miss on enemy exist
        bool needDrop = true;
        if (!IsPositiveSpell(m_spellInfo->ID))
        {
            for (TargetList::const_iterator ihit = m_UniqueTargetInfo.begin(); ihit != m_UniqueTargetInfo.end(); ++ihit)
            {
                if (ihit->missCondition != SPELL_MISS_NONE && ihit->targetGUID != m_caster->GetObjectGuid())
                {
                    needDrop = false;
                    break;
                }
            }
        }
        if (needDrop && !m_keepsComboPoints)
        {
            casterPlayer->ClearComboPoints();
        }
    }

    // potions disabled by client, send event "not in combat" if need
    if (m_caster->GetTypeId() == TYPEID_PLAYER)
    {
        m_caster->Casting().UpdatePotionCooldown(this);
    }

    // call triggered spell only at successful cast (after clear combo points -> for add some if need)
    if (!m_TriggerSpells.empty())
    {
        CastTriggerSpells();
    }

    // taken over first: nothing the casts below proc may grow the list being walked
    std::vector<std::pair<uint32, ObjectGuid> > later;
    later.swap(m_castAfterFinish);
    for (std::pair<uint32, ObjectGuid> const& cast : later)
    {
        Unit* target = cast.second == m_caster->GetObjectGuid() ? m_caster
                                                                 : ObjectLookup::GetUnit(*m_caster, cast.second);
        if (target)
        {
            m_caster->CastSpell(target, cast.first, true);
        }
    }

    // Stop Attack for some spells
    if (m_spellInfo->HasAttribute(SPELL_ATTR_STOP_ATTACK_TARGET))
    {
        m_caster->Combat().AttackStop();
    }

    // update encounter state if needed
    // Caster may have left the world during the cast pipeline (e.g. a
    // DB-script-triggered cast targeting a unit that despawned mid-step);
    // without this guard GetMap() would assert on a NULL m_currMap.
    if (m_caster->IsInWorld())
    {
        Map* map = m_caster->GetMap();
        if (map->IsDungeon())
        {
            ((DungeonMap*)map)->GetPersistanceState()->UpdateEncounterState(ENCOUNTER_CREDIT_CAST_SPELL, m_spellInfo->ID);
        }
    }
}
