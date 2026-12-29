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

#ifndef MANGOS_SPELLAURAS_H
#define MANGOS_SPELLAURAS_H

#include "spells/data/SpellAuraDefines.h"
#include "data/dbc/DBCEnums.h"
#include "Utilities/ObjectGuid.h"
#include "entities/object/Object.h"
#include "entities/item/Item.h"
#include "entities/unit/Unit.h"
#include <memory>

/**
 * Used to modify what an Aura does to a player/npc.
 * Accessible through Aura::m_modifier.
 * \see CreateAura
 * \see Aura
 * \see AreaAura
 * \see AuraType
 */
struct Modifier
{
    /**
     * Decides what the aura does, ie, it may have the
     * value AuraType::SPELL_AURA_MOD_BASE_RESISTANCE_PCT which
     * would change the base armor of a player.
     */
    AuraType m_auraname;
    /**
     * By how much the aura should change the affected
     * value. Ie, -27 would make the value decided by Modifier::m_miscvalue
     * be reduced by 27% if the earlier mentioned AuraType
     * would have been used. And 27 would increase the value by 27%
     */
    int32 m_amount;
    /**
     * A miscvalue that is dependent on what the aura will do, this
     * is usually decided by the AuraType, ie:
     * with AuraType::SPELL_AURA_MOD_BASE_RESISTANCE_PCT this value
     * could be SpellSchoolMask::SPELL_SCHOOL_MASK_NORMAL which would
     * tell the aura that it should change armor.
     * If Modifier::m_auraname would have been AuraType::SPELL_AURA_MOUNTED
     * then m_miscvalue would have decided which model the mount should have
     */
    int32 m_miscvalue;
    /**
     * Decides how often the aura should be applied, if it is
     * set to 0 it's only applied once and then removed when
     * the Aura is removed
     */
    uint32 periodictime;
};

class Unit;
namespace Combat { class DamageWindow; }
struct SpellEntry;
struct ProcTriggerSpell;

// forward decl
class Aura;

// internal helper
struct ReapplyAffectedPassiveAurasHelper;

enum SpellAuraHolderState
{
    SPELLAURAHOLDER_STATE_CREATED       = 0,                // just created, initialization steps
    SPELLAURAHOLDER_STATE_READY         = 1,                // all initialization steps are done
    SPELLAURAHOLDER_STATE_REMOVING      = 2                 // removing steps
};

class  SpellAuraHolder
{
    public:
        SpellAuraHolder(SpellEntry const* spellproto, Unit* target, WorldObject* caster, Item* castItem, SpellEntry const* triggeredBy);
        Aura* m_auras[MAX_EFFECT_INDEX];

        void AddAura(Aura* aura, SpellEffectIndex index);
        void RemoveAura(SpellEffectIndex index);
        void ApplyAuraModifiers(bool apply, bool real = false);
        void _AddSpellAuraHolder();
        void _RemoveSpellAuraHolder();
        void SendAuraUpdate(bool remove) const;
        /// The units around the target are told the points of its effect `index`, a damage absorb, ran out, when the
        /// holder sits in a visible slot of a target in the world.
        void SendAuraPointsDepleted(SpellEffectIndex index) const;
        void HandleSpellSpecificBoosts(bool apply);
        void CleanupTriggeredSpells();

        void setDiminishGroup(DiminishingGroup group) { m_AuraDRGroup = group; }
        DiminishingGroup getDiminishGroup() const { return m_AuraDRGroup; }

        uint32 GetStackAmount() const { return m_stackAmount; }
        void SetStackAmount(uint32 stackAmount);
        bool ModStackAmount(int32 num); // return true if last charge dropped
        /// The stack limit ModStackAmount holds the holder to in place of its spell's; 0 for the spell's.
        uint32 GetStackCap() const { return m_stackCap; }
        void SetStackCap(uint32 cap) { m_stackCap = cap; }

        Aura* GetAuraByEffectIndex(SpellEffectIndex index) const { return m_auras[index]; }
        SpellEntry const* GetTriggeredBy() const { return m_triggeredBy; }

        uint32 GetId() const { return m_spellProto->ID; }
        SpellEntry const* GetSpellProto() const { return m_spellProto; }
        SpellAuraHolderState GetState() const { return m_spellAuraHolderState; }
        void SetState(SpellAuraHolderState state) { m_spellAuraHolderState = state; }

        ObjectGuid const& GetCasterGuid() const { return m_casterGuid; }
        void SetCasterGuid(ObjectGuid guid) { m_casterGuid = guid; }
        ObjectGuid const& GetCastItemGuid() const { return m_castItemGuid; }
        Unit* GetCaster() const;
        Unit* GetTarget() const { return m_target; }
        void SetTarget(Unit* target) { m_target = target; }

        bool IsPermanent() const { return m_permanent; }
        void SetPermanent(bool permanent) { m_permanent = permanent; }
        bool IsPassive() const { return m_isPassive; }
        bool IsDeathPersistent() const { return m_isDeathPersist; }
        bool IsPersistent() const;
        bool IsPositive() const;
        bool IsAreaAura() const;                            // if one from auras of holder applied as area aura
        bool IsWeaponBuffCoexistableWith(SpellAuraHolder const* ref) const;
        bool IsNeedVisibleSlot(Unit const* caster) const;
        bool IsRemovedOnShapeLost() const { return m_isRemovedOnShapeLost; }
        bool IsInUse() const { return m_in_use;}
        bool IsDeleted() const { return m_deleted;}
        bool IsEmptyHolder() const;

        void SetDeleted() { m_deleted = true; }

        /// The holder is a copy a spell steal made: an apply step owed to the cast is not owed again.
        void SetStolen() { m_stolen = true; }
        bool IsStolen() const { return m_stolen; }

        /// While Unit::AddSpellAuraHolder runs the holder's apply steps: a removal of it from inside one of them
        /// defers its delete, and the add sees IsDeleted() instead of a freed holder.
        void SetBeingAdded(bool state) { m_beingAdded = state; }
        bool IsBeingAdded() const { return m_beingAdded; }

        void SetInUse(bool state)
        {
            if (state)
            {
                ++m_in_use;
            }
            else
            {
                if (m_in_use)
                {
                    --m_in_use;
                }
            }
        }

        void UpdateHolder(uint32 diff) { SetInUse(true); Update(diff); SetInUse(false); }
        void Update(uint32 diff);
        void RefreshHolder();
        /// Each periodic aura's ticks counted again from now (Aura::RebaseTicks), for a holder just refreshed or
        /// lengthened.
        void RebaseTicks();
        /// The part of the maximum duration that is the time to the due tick of the aura it was renewed over; a new
        /// renewal does not add to it (AuraHandle::ResetDuration). SetAuraMaxDuration clears it.
        int32 GetCarriedDuration() const { return m_carriedDuration; }
        void SetCarriedDuration(int32 ms) { m_carriedDuration = ms; }

        TrackedAuraType GetTrackedAuraType() const { return m_trackedAuraType; }
        void SetTrackedAuraType(TrackedAuraType val) { m_trackedAuraType = val; }
        void UnregisterAndCleanupTrackedAuras();

        int32 GetAuraMaxDuration() const { return m_maxDuration; }
        void SetAuraMaxDuration(int32 duration);
        int32 GetAuraDuration() const { return m_duration; }
        void SetAuraDuration(int32 duration) { m_duration = duration; }
        /// How long the holder has stood: what has run of its duration, with what had run of the durations a script's
        /// shortening or lengthening replaced (KeepAge). 0 again after RefreshHolder.
        int32 GetAuraAge() const { return m_ageKeptMs + m_maxDuration - m_duration; }
        /// Keeps the run time of the present duration before it is replaced.
        void KeepAge() { m_ageKeptMs += m_maxDuration - m_duration; }

        uint8 GetAuraSlot() const { return m_auraSlot; }
        void SetAuraSlot(uint8 slot) { m_auraSlot = slot; }
        uint8 GetAuraFlags() const { return m_auraFlags; }
        void SetAuraFlags(uint8 flags) { m_auraFlags = flags; }
        uint8 GetAuraLevel() const { return m_auraLevel; }
        void SetAuraLevel(uint8 level) { m_auraLevel = level; }
        uint32 GetAuraCharges() const { return m_procCharges; }
        void SetAuraCharges(uint32 charges, bool update = true)
        {
            if (m_procCharges == charges)
            {
                return;
            }
            m_procCharges = charges;

            if (update)
            {
                SendAuraUpdate(false);
            }
        }
        bool DropAuraCharge()                               // return true if last charge dropped
        {
            if (m_procCharges == 0)
            {
                return false;
            }

            --m_procCharges;
            SendAuraUpdate(false);
            return m_procCharges == 0;
        }

        time_t GetAuraApplyTime() const { return m_applyTime; }

        void SetVisibleAura(bool remove);
        void SetRemoveMode(AuraRemoveMode mode) { m_removeMode = mode; }
        AuraRemoveMode GetRemoveMode() const { return m_removeMode; }
        void SetLoadedState(ObjectGuid const& casterGUID, ObjectGuid const& itemGUID, uint32 stackAmount, uint32 charges, int32 maxduration, int32 duration)
        {
            m_casterGuid   = casterGUID;
            m_castItemGuid = itemGUID;
            m_procCharges  = charges;
            m_stackAmount  = stackAmount;
            SetAuraMaxDuration(maxduration);
            SetAuraDuration(duration);
        }

        bool HasMechanic(uint32 mechanic) const;
        bool HasMechanicMask(uint32 mechanicMask) const;

        /// A spell script's word for the effect at `index`: zero when the holder is made, never saved or sent.
        int32& ScriptWord(SpellEffectIndex index) { return m_scriptWord[index]; }

        ~SpellAuraHolder();
    private:
        SpellEntry const* m_spellProto;

        Unit* m_target;
        ObjectGuid m_casterGuid;
        ObjectGuid m_castItemGuid;                          // it is NOT safe to keep a pointer to the item because it may get deleted
        time_t m_applyTime;
        SpellEntry const* m_triggeredBy;                    // Spell responsible for this holder
        SpellAuraHolderState m_spellAuraHolderState;        // State used to be sure init part is finished (ex there is still some aura to add or effect to process)


        uint8 m_auraSlot;                                   // Aura slot on unit (for show in client)
        uint8 m_auraFlags;                                  // Aura info flag (for send data to client)
        uint8 m_auraLevel;                                  // Aura level (store caster level for correct show level dep amount)
        uint32 m_procCharges;                               // Aura charges (0 for infinite)
        uint32 m_stackAmount;                               // Aura stack amount
        uint32 m_stackCap;                                  // Stack limit in place of the spell's; 0 for the spell's
        int32 m_maxDuration;                                // Max aura duration
        int32 m_duration;                                   // Current time
        int32 m_timeCla;                                    // Timer for power per sec calculation
        int32 m_carriedDuration = 0;                        // GetCarriedDuration
        int32 m_ageKeptMs = 0;                              // run time of the durations replaced (GetAuraAge)

        AuraRemoveMode m_removeMode: 8;                     // Store info for know remove aura reason
        DiminishingGroup m_AuraDRGroup: 8;                  // Diminishing
        TrackedAuraType m_trackedAuraType: 8;               // store if the caster tracks the aura - can change at spell steal for example

        bool m_permanent: 1;
        bool m_isPassive: 1;
        bool m_isDeathPersist: 1;
        bool m_isRemovedOnShapeLost: 1;
        bool m_deleted: 1;
        bool m_beingAdded: 1;
        bool m_stolen: 1;

        uint32 m_in_use;                                    // > 0 while in SpellAuraHolder::ApplyModifiers call/SpellAuraHolder::Update/etc

        int32 m_scriptWord[MAX_EFFECT_INDEX];               // a spell script's state per effect
        std::shared_ptr<Combat::DamageWindow> m_damageWindow;   // damage taken, for a script; null until asked
        friend class AuraHandle;
};

typedef void(Aura::*pAuraHandler)(bool Apply, bool Real);
// Real == true at aura add/remove
// Real == false at aura mod unapply/reapply; when adding/removing dependent aura/item/stat mods
//
// Code in aura handler can be guarded by if (Real) check if it should execution only at real add/remove of aura
//
// MAIN RULE: Code MUST NOT be guarded by if (Real) check if it modifies any stats
//      (percent auras, stats mods, etc)
// Second rule: Code must be guarded by if (Real) check if it modifies object state (start/stop attack, send packets to client, etc)
//
// Other case choice: each code line moved under if (Real) check is mangos speedup,
//      each setting object update field code line moved under if (Real) check is significant mangos speedup, and less server->client data sends
//      each packet sending code moved under if (Real) check is _large_ mangos speedup, and lot less server->client data sends

class  Aura
{
        friend struct ReapplyAffectedPassiveAurasHelper;
        friend Aura* CreateAura(SpellEntry const* spellproto, SpellEffectIndex eff, int32* currentBasePoints, SpellAuraHolder* holder, Unit* target, Unit* caster, Item* castItem);

    public:
        // aura handlers
        void HandleNULL(bool, bool)
        {
            // NOT IMPLEMENTED
        }
        void HandleUnused(bool, bool)
        {
            // NOT USED BY ANY SPELL OR USELESS
        }
        void HandleNoImmediateEffect(bool, bool)
        {
            // aura not have immediate effect at add/remove and handled by ID in other code place
        }
        void HandleBindSight(bool Apply, bool Real);
        void HandleModPossess(bool Apply, bool Real);
        void HandlePeriodicDamage(bool Apply, bool Real);
        void HandleAuraDummy(bool Apply, bool Real);
        void HandleAuraPeriodicDummy(bool apply, bool Real);
        void HandleModConfuse(bool Apply, bool Real);
        void HandleModCharm(bool Apply, bool Real);
        void HandleModFear(bool Apply, bool Real);
        void HandlePeriodicHeal(bool Apply, bool Real);
        void HandleModAttackSpeed(bool Apply, bool Real);
        void HandleModMeleeRangedSpeedPct(bool apply, bool Real);
        void HandleModCombatSpeedPct(bool apply, bool Real);
        void HandleModThreat(bool Apply, bool Real);
        void HandleModTaunt(bool Apply, bool Real);
        void HandleFeignDeath(bool Apply, bool Real);
        void HandleAuraDisableAttacking(bool Apply, bool Real);
        void HandleAuraModDisarm(bool Apply, bool Real);
        void HandleAuraModStalked(bool Apply, bool Real);
        void HandleAuraWaterWalk(bool Apply, bool Real);
        void HandleAuraFeatherFall(bool Apply, bool Real);
        void HandleAuraHover(bool Apply, bool Real);
        void HandleAddModifier(bool Apply, bool Real);
        void HandleAuraModStun(bool Apply, bool Real);
        void HandleModDamageDone(bool Apply, bool Real);
        void HandleAuraUntrackable(bool Apply, bool Real);
        void HandleAuraEmpathy(bool Apply, bool Real);
        void HandleModOffhandDamagePercent(bool apply, bool Real);
        void HandleAuraModRangedAttackPower(bool Apply, bool Real);
        void HandleAuraModIncreaseEnergyPercent(bool Apply, bool Real);
        void HandleAuraModIncreaseHealthPercent(bool Apply, bool Real);
        void HandleAuraModRegenInterrupt(bool Apply, bool Real);
        void HandleModMeleeSpeedPct(bool Apply, bool Real);
        void HandlePeriodicTriggerSpell(bool Apply, bool Real);
        void HandlePeriodicTriggerSpellWithValue(bool apply, bool Real);
        void HandlePeriodicEnergize(bool Apply, bool Real);
        void HandleAuraModResistanceExclusive(bool Apply, bool Real);
        void HandleAuraSafeFall(bool Apply, bool Real);
        void HandleAuraModPetTalentsPoints(bool Apply, bool Real);
        void HandleModStealth(bool Apply, bool Real);
        void HandleInvisibility(bool Apply, bool Real);
        void HandleInvisibilityDetect(bool Apply, bool Real);
        void HandleAuraModTotalHealthPercentRegen(bool Apply, bool Real);
        void HandleAuraModTotalManaPercentRegen(bool Apply, bool Real);
        void HandleAuraModResistance(bool Apply, bool Real);
        void HandleAuraModRoot(bool Apply, bool Real);
        void HandleAuraModSilence(bool Apply, bool Real);
        void HandleAuraModStat(bool Apply, bool Real);
        void HandleDetectAmore(bool Apply, bool Real);
        void HandleAuraFakeInebriation(bool Apply, bool Real);
        void HandleAuraModIncreaseSpeed(bool Apply, bool Real);
        void HandleAuraModIncreaseMountedSpeed(bool Apply, bool Real);
        void HandleAuraModIncreaseFlightSpeed(bool Apply, bool Real);
        void HandleAuraModDecreaseSpeed(bool Apply, bool Real);
        void HandleAuraModUseNormalSpeed(bool Apply, bool Real);
        void HandleAuraModIncreaseHealth(bool Apply, bool Real);
        void HandleAuraModIncreaseEnergy(bool Apply, bool Real);
        void HandleAuraModShapeshift(bool Apply, bool Real);
        void HandleAuraModEffectImmunity(bool Apply, bool Real);
        void HandleAuraModStateImmunity(bool Apply, bool Real);
        void HandleAuraModSchoolImmunity(bool Apply, bool Real);
        void HandleAuraModDmgImmunity(bool Apply, bool Real);
        void HandleAuraModDispelImmunity(bool Apply, bool Real);
        void HandleAuraProcTriggerSpell(bool Apply, bool Real);
        void HandleAuraTrackCreatures(bool Apply, bool Real);
        void HandleAuraTrackResources(bool Apply, bool Real);
        void HandleAuraModParryPercent(bool Apply, bool Real);
        void HandleAuraModDodgePercent(bool Apply, bool Real);
        void HandleAuraModBlockChancePercent(bool Apply, bool Real);
        void HandleAuraModCritPercent(bool Apply, bool Real);
        void HandlePeriodicLeech(bool Apply, bool Real);
        void HandleModHitChance(bool Apply, bool Real);
        void HandleModSpellHitChance(bool Apply, bool Real);
        void HandleAuraModScale(bool Apply, bool Real);
        void HandlePeriodicManaLeech(bool Apply, bool Real);
        void HandlePeriodicHealthFunnel(bool apply, bool Real);
        void HandleModCastingSpeed(bool Apply, bool Real);
        void HandleAuraMounted(bool Apply, bool Real);
        void HandleWaterBreathing(bool Apply, bool Real);
        void HandleModBaseResistance(bool Apply, bool Real);
        void HandleModRegen(bool Apply, bool Real);
        void HandleModPowerRegen(bool Apply, bool Real);
        void HandleModPowerRegenPCT(bool Apply, bool Real);
        void HandleChannelDeathItem(bool Apply, bool Real);
        void HandleDamagePercentTaken(bool Apply, bool Real);
        void HandlePeriodicDamagePCT(bool Apply, bool Real);
        void HandleAuraModAttackPower(bool Apply, bool Real);
        void HandleAuraTransform(bool Apply, bool Real);
        void HandleModSpellCritChance(bool Apply, bool Real);
        void HandleAuraModIncreaseSwimSpeed(bool Apply, bool Real);
        void HandleModPowerCostPCT(bool Apply, bool Real);
        void HandleModPowerCost(bool Apply, bool Real);
        void HandleFarSight(bool Apply, bool Real);
        void HandleModPossessPet(bool Apply, bool Real);
        void HandleModMechanicImmunity(bool Apply, bool Real);
        void HandleModMechanicImmunityMask(bool Apply, bool Real);
        void HandleAuraModSkill(bool Apply, bool Real);
        void HandleModDamagePercentDone(bool Apply, bool Real);
        void HandleModPercentStat(bool Apply, bool Real);
        void HandleModResistancePercent(bool Apply, bool Real);
        void HandleAuraModBaseResistancePCT(bool Apply, bool Real);
        void HandleAuraTrackStealthed(bool Apply, bool Real);
        void HandleForceReaction(bool Apply, bool Real);
        void HandleAuraModRangedHaste(bool Apply, bool Real);
        void HandleRangedAmmoHaste(bool Apply, bool Real);
        void HandleModHealingDone(bool Apply, bool Real);
        void HandleModTotalPercentStat(bool Apply, bool Real);
        void HandleAuraModTotalThreat(bool Apply, bool Real);
        void HandleModUnattackable(bool Apply, bool Real);
        void HandleAuraModPacify(bool Apply, bool Real);
        void HandleAuraGhost(bool Apply, bool Real);
        void HandleAuraAllowFlight(bool Apply, bool Real);
        void HandleModRating(bool apply, bool Real);
        void HandleModRatingFromStat(bool apply, bool Real);
        void HandleModTargetResistance(bool apply, bool Real);
        void HandleAuraModAttackPowerPercent(bool apply, bool Real);
        void HandleAuraModRangedAttackPowerPercent(bool apply, bool Real);
        void HandleAuraModAttackPowerOfArmor(bool apply, bool Real);
        void HandleSpiritOfRedemption(bool apply, bool Real);
        void HandleModManaRegen(bool apply, bool Real);
        void HandleComprehendLanguage(bool apply, bool Real);
        void HandleModShieldBlockDamage(bool apply, bool Real);
        void HandleModSpellCritChanceShool(bool apply, bool Real);
        void HandleAuraRetainComboPoints(bool apply, bool Real);
        void HandleModSpellDamagePercentFromStat(bool apply, bool Real);
        void HandleModSpellHealingPercentFromStat(bool apply, bool Real);
        void HandleAuraModDispelResist(bool apply, bool Real);
        void HandleAuraControlVehicle(bool apply, bool Real);
        void HandleModSpellDamagePercentFromAttackPower(bool apply, bool Real);
        void HandleModSpellHealingPercentFromAttackPower(bool apply, bool Real);
        void HandleAuraModPacifyAndSilence(bool Apply, bool Real);
        void HandleAuraModIncreaseMaxHealth(bool apply, bool Real);
        void HandleAuraModExpertise(bool apply, bool Real);
        void HandleForceMoveForward(bool apply, bool Real);
        void HandleAuraModResistenceOfStatPercent(bool apply, bool Real);
        void HandleAuraPowerBurn(bool apply, bool Real);
        void HandleSchoolAbsorb(bool apply, bool Real);
        void HandlePreventFleeing(bool apply, bool Real);
        void HandleManaShield(bool apply, bool Real);
        void HandleArenaPreparation(bool apply, bool Real);
        void HandleAuraMirrorImage(bool apply, bool Real);
        void HandleAuraConvertRune(bool apply, bool Real);
        void HandleAuraIncreaseBaseHealthPercent(bool Apply, bool Real);
        void HandleNoReagentUseAura(bool Apply, bool Real);
        void HandlePhase(bool Apply, bool Real);
        void HandleAuraModAllCritChance(bool Apply, bool Real);
        void HandleAuraOpenStable(bool apply, bool Real);
        void HandleAuraAddMechanicAbilities(bool apply, bool Real);
        void HandleAuraStopNaturalManaRegen(bool apply, bool Real);
        void HandleAuraSetVehicleId(bool apply, bool Real);
        void HandleAuraMastery(bool apply, bool Real);
        void HandleAuraModBlockCritChance(bool apply, bool Real);
        void HandleModIncreaseSpellPowerPct(bool apply, bool Real);
        void HandleOverrideSpellPowerByAp(bool apply, bool Real);
        void HandleMirrorName(bool apply, bool Real);
        void HandlePreventResurrection(bool apply, bool Real);
        void HandleFactionOverride(bool apply, bool Real);
        void HandleTriggerLinkedAura(bool apply, bool Real);

        virtual ~Aura();

        void SetModifier(AuraType t, int32 a, uint32 pt, int32 miscValue);
        Modifier*       GetModifier()       { return &m_modifier; }
        Modifier const* GetModifier() const { return &m_modifier; }
        /// The amount a spell modifier of this aura adds, or a mastery's damage percent (ExactAmount), with its
        /// fraction: a mastery effect's value, else the amount.
        float const& ModifierValue() const { return m_modifierValue; }
        /// Writes the amount a spell modifier of this aura adds, and the integer amount the aura shows.
        void SetModifierValue(float value)
        {
            m_modifierValue = value;
            m_modifier.m_amount = int32(value);
        }
        /// SetModifierValue for an aura that may be listed already: a listed one is listed again, so that the sums
        /// and the client's packet carry the value.
        void RelistModifierValue(float value);
        /// The aura types a mastery writes with their fraction: a damage percent (79), a damage percent by the spell's
        /// mechanic (276), by the caster's mana (356), the critical block chance (253) and a dummy (4) that a script
        /// reads.
        static bool KeepsMasteryFraction(AuraType type)
        {
            return type == SPELL_AURA_MOD_DAMAGE_PERCENT_DONE || type == SPELL_AURA_MOD_DAMAGE_DONE_BY_MECHANIC ||
                   type == SPELL_AURA_MOD_DAMAGE_DONE_FROM_PCT_POWER || type == SPELL_AURA_MOD_BLOCK_CRIT_CHANCE ||
                   type == SPELL_AURA_DUMMY;
        }
        /// What those types (KeepsMasteryFraction) are read with: `modifierValue`, the mastery's value with its
        /// fraction, while it still stands for `amount`; else `amount`, which a script may have written since. Other
        /// types: `amount`.
        static float ExactAmountOf(AuraType type, int32 amount, float modifierValue)
        {
            if (KeepsMasteryFraction(type) && int32(modifierValue) == amount)
            {
                return modifierValue;
            }
            return float(amount);
        }
        /// The amount of this aura with the fraction a mastery's damage percent holds (ExactAmountOf).
        float ExactAmount() const { return ExactAmountOf(m_modifier.m_auraname, m_modifier.m_amount, m_modifierValue); }
        int32 GetMiscValue() const { return m_spellEffect ? m_spellEffect->EffectMiscValue_0 : 0; }
        int32 GetMiscBValue() const { return m_spellEffect ? m_spellEffect->EffectMiscValue_1 : 0; }

        SpellEntry const* GetSpellProto() const { return GetHolder()->GetSpellProto(); }
        SpellEffectEntry const* GetSpellEffect() const { return m_spellEffect; }
        uint32 GetId() const{ return GetHolder()->GetSpellProto()->ID; }
        ObjectGuid const& GetCastItemGuid() const { return GetHolder()->GetCastItemGuid(); }
        ObjectGuid const& GetCasterGuid() const { return GetHolder()->GetCasterGuid(); }
        Unit* GetCaster() const { return GetHolder()->GetCaster(); }
        Unit* GetTarget() const { return GetHolder()->GetTarget(); }

        SpellEffectIndex GetEffIndex() const { return m_effIndex; }
        int32 GetBasePoints() const { return m_currentBasePoints; }

        int32 GetAuraMaxDuration() const { return GetHolder()->GetAuraMaxDuration(); }
        int32 GetAuraDuration() const { return GetHolder()->GetAuraDuration(); }
        time_t GetAuraApplyTime() const { return m_applyTime; }
        uint32 GetAuraTicks() const { return m_periodicTick; }
        /// A periodic damage aura's tick amount before its caster's done-side step at the apply, or as a script last wrote
        /// it (SetTickAmountBeforeDone); the amount itself for an aura not applied yet, or loaded with none saved.
        int32 GetTickAmountBeforeDone() const { return m_tickAmountBeforeDone; }
        /// Writes the tick amount before the done-side step; the aura's amount is not changed.
        void SetTickAmountBeforeDone(int32 amount) { m_tickAmountBeforeDone = amount; }
        /// How many ticks the aura deals over the holder's maximum duration, its first tick m_firstTickDelay after the
        /// apply, its last at m_lastTick when the aura holds one (Spells::HeldTickCount).
        uint32 GetAuraMaxTicks() const;
        /// The time to the next tick, in milliseconds.
        int32 GetPeriodicTimer() const { return m_periodicTimer; }
        /// A refreshed aura's first tick comes `timeToNextTick` after its apply, the time the aura it replaces had left
        /// to its next tick; the tick count counts from it, and every tick comes one period after the one before.
        /// `ticksAtApply`: the new aura also deals its own tick at its apply (SPELL_ATTR_EX5_START_PERIODIC_AT_APPLY),
        /// before the carried one; that tick is not of the count, which starts at the carried tick.
        void CarryTickTimer(int32 timeToNextTick, bool ticksAtApply = false)
        {
            m_periodicTimer = ticksAtApply ? 0 : timeToNextTick;
            m_tickBeforeCarried = ticksAtApply;
            m_firstTickDelay = timeToNextTick;
            m_heldTicks = 0;
        }
        uint32 GetStackAmount() const { return GetHolder()->GetStackAmount(); }

        /// An aura loaded from the database takes the amount and the period it was saved with; its first tick comes
        /// where the time it has left puts it in its period (Spells::LoadedTickDelay), every later tick one saved period
        /// after the one before, and its tick number counts on so that its last tick is its tick count.
        /// `beforeBonus`: the tick amount before the bonuses as saved (GetTickAmountBeforeDone), -1 when none was.
        void SetLoadedState(int32 damage, uint32 periodicTime, int32 beforeBonus = -1);
        /// The ticks counted again over the holder's maximum duration with the running timer as the next one: the ticks
        /// dealt are those the maximum holds beyond the time left. A timer outside its period is left as it is.
        void RebaseTicks();

        /// Whether the aura's amount is on its target now: false before its apply and once it is being removed.
        bool IsApplied() const { return m_applied; }
        bool IsPositive() { return m_positive; }
        bool IsPersistent() const { return m_isPersistent; }
        bool IsAreaAura() const { return m_isAreaAura; }
        bool IsPeriodic() const { return m_isPeriodic; }
        void SetPeriodic(bool periodic) { m_isPeriodic = periodic; }
        bool IsInUse() const { return m_in_use; }

        void SetInUse(bool state)
        {
            if (state)
            {
                ++m_in_use;
            }
            else
            {
                if (m_in_use)
                {
                    --m_in_use;
                }
            }
        }
        void ApplyModifier(bool apply, bool Real = false);
        void ChangeAmount(int32 amount, bool update = true)
        {
            m_modifier.m_amount = amount;
            if (update)
            {
                GetHolder()->SendAuraUpdate(false);
            }
        }

        void UpdateAura(uint32 diff) { SetInUse(true); Update(diff); SetInUse(false); }

        void SetRemoveMode(AuraRemoveMode mode) { m_removeMode = mode; }
        AuraRemoveMode GetRemoveMode() const { return m_removeMode; }

        virtual Unit* GetTriggerTarget() const { return m_spellAuraHolder->GetTarget(); }

        // add/remove SPELL_AURA_MOD_SHAPESHIFT (36) linked auras
        void HandleShapeshiftBoosts(bool apply);

        void TriggerSpell();
        void TriggerSpellWithValue();

        ClassFamilyMask const& GetAuraSpellClassMask() const { return  m_spellAuraHolder->GetSpellProto()->GetEffectSpellClassMask(m_effIndex); }
        bool isAffectedOnSpell(SpellEntry const* spell) const;
        bool CanProcFrom(SpellEntry const* spell, uint32 procFlag, uint32 EventProcEx, uint32 procEx, bool active, bool useClassMask) const;

        SpellAuraHolder* GetHolder() { return m_spellAuraHolder; }
        SpellAuraHolder const* GetHolder() const { return m_spellAuraHolder; }

        bool IsLastAuraOnHolder();

        bool HasMechanic(uint32 mechanic) const;
    protected:
        Aura(SpellEntry const* spellproto, SpellEffectIndex eff, int32* currentBasePoints, SpellAuraHolder* holder, Unit* target, Unit* caster = NULL, Item* castItem = NULL);

        // must be called only from Aura::UpdateAura
        virtual void Update(uint32 diff);

        // must be called only from Aura*::Update
        void PeriodicTick();
        void PeriodicDummyTick();

        bool IsCritFromAbilityAura(Unit* caster, uint32& damage);
        void ReapplyAffectedPassiveAuras();

        Modifier m_modifier;
        float m_modifierValue;                              // the amount with its fraction (ModifierValue)
        int32 m_tickAmountBeforeDone;                       // the tick amount before the done-side step (GetTickAmountBeforeDone)
        float m_exactAmount;                                // the amount with the fraction its spell modifiers gave
                                                            // it, for a percent-of-maximum-mana tick; else the amount

        SpellEffectEntry const* m_spellEffect;
        time_t m_applyTime;

        int32 m_currentBasePoints;                          // cache SpellEntry::CalculateSimpleValue and use for set custom base points
        int32 m_periodicTimer;                              // Timer for periodic auras
        int32 m_firstTickDelay;                             // the time from the apply to the first tick, for the tick count
        uint32 m_periodicTick;                              // Tick count pass (including current if use in tick code) from aura apply, used for some tick count dependent aura effects
        uint32 m_heldTicks = 0;                             // the tick count of an aura whose last tick comes at m_lastTick (Spells::HastedPeriodAndDuration); 0 for any other
        int32 m_lastTick = 0;                               // the time from the apply to that last tick
        bool m_tickBeforeCarried = false;                   // the tick at the apply of a carried timer is still due

        AuraRemoveMode m_removeMode: 8;                     // Store info for know remove aura reason

        SpellEffectIndex m_effIndex : 8;                    // Aura effect index in spell

        bool m_positive: 1;
        bool m_isPeriodic: 1;
        bool m_isAreaAura: 1;
        bool m_isPersistent: 1;

        uint32 m_in_use;                                    // > 0 while in Aura::ApplyModifier call/Aura::Update/etc
        bool m_applied = false;                             // IsApplied

        SpellAuraHolder* const m_spellAuraHolder;
    private:
        void ReapplyAffectedPassiveAuras(Unit* target, bool owner_mode);
};

class  AreaAura : public Aura
{
    public:
        AreaAura(SpellEntry const* spellproto, SpellEffectIndex eff, int32* currentBasePoints, SpellAuraHolder* holder, Unit* target, Unit* caster = NULL, Item* castItem = NULL, uint32 originalRankSpellId = 0);
        ~AreaAura();
    protected:
        void Update(uint32 diff) override;
    private:
        float m_radius;
        AreaAuraType m_areaAuraType;
        uint32       m_originalRankSpellId;
};

class  PersistentAreaAura : public Aura
{
    public:
        PersistentAreaAura(SpellEntry const* spellproto, SpellEffectIndex eff, int32* currentBasePoints, SpellAuraHolder* holder, Unit* target, Unit* caster = NULL, Item* castItem = NULL);
        ~PersistentAreaAura();
    protected:
        void Update(uint32 diff) override;
};

class  SingleEnemyTargetAura : public Aura
{
        friend Aura* CreateAura(SpellEntry const* spellproto, SpellEffectIndex eff, int32* currentBasePoints, SpellAuraHolder* holder, Unit* target, Unit* caster, Item* castItem);

    public:
        ~SingleEnemyTargetAura();
        Unit* GetTriggerTarget() const override;
        /// The unit `caster`'s channel of `channelSpellId` started on, which a trigger of implicit target 77 aims at:
        /// his channel object while that channel is his and the object is a unit, else the unit target of that channel
        /// while he casts it; an empty guid when neither names a unit. Never his selection.
        static ObjectGuid ChannelTargetOf(Unit const& caster, uint32 channelSpellId);

    protected:
        SingleEnemyTargetAura(SpellEntry const* spellproto, SpellEffectIndex eff, int32* currentBasePoints, SpellAuraHolder* holder, Unit* target, Unit* caster  = NULL, Item* castItem = NULL);
        ObjectGuid m_channelTargetGuid;
};

/**
 * Creates an aura instance for the specified spell effect and target context.
 */
Aura* CreateAura(SpellEntry const* spellproto, SpellEffectIndex eff, int32* currentBasePoints, SpellAuraHolder* holder, Unit* target, Unit* caster = NULL, Item* castItem = NULL);

/**
 * Creates the aura holder that owns aura effects for a spell application.
 */
SpellAuraHolder* CreateSpellAuraHolder(SpellEntry const* spellproto, Unit* target, WorldObject* caster, Item* castItem = NULL, SpellEntry const* triggeredBy = NULL);

/**
 * Takes `holder`, a damage shield its target holds whose points ran out, off that target, and no other holder: the
 * clients around the target hear the points of each of its damage absorbs (SPELL_AURA_SCHOOL_ABSORB,
 * SPELL_AURA_MANA_SHIELD) at 0 or below depleted, then it is removed as broken (AURA_REMOVE_BY_SHIELD_BREAK). A holder
 * of the same spell from another caster stays.
 */
void RemoveDepletedShield(SpellAuraHolder* holder);
#endif
