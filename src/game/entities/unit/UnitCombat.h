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

#ifndef MANGOSSERVER_ENTITIES_UNIT_UNITCOMBAT_H
#define MANGOSSERVER_ENTITIES_UNIT_UNITCOMBAT_H

#include "Platform/Define.h"
#include "data/dbc/DBCEnums.h"
#include "data/dbc/SharedDefines.h"
#include "entities/unit/UnitDefines.h"

#include <memory>
#include <set>

class Creature;
class HostileRefManager;
class HostileReference;
class Player;
class ThreatManager;
class Unit;
struct CalcDamageInfo;
struct CleanDamage;
struct SpellEntry;
struct SpellNonMeleeDamage;
struct SpellPeriodicAuraLogInfo;

/// How long a reactive window of a unit of `unitClass` lasts: REACTIVE_TIMER_START, but for the defense window, 5 s,
/// a death knight's, which Rune Strike's window spell (56817) gives 10 s, and Overpower's, 5 s.
uint32 ReactiveWindowMs(ReactiveType reactive, uint8 unitClass);

class UnitCombat
{
    public:
        explicit UnitCombat(Unit& owner);
        ~UnitCombat();

        void Update(uint32 update_diff);

        typedef std::set < uint32 /*playerGuidLow*/ > ComboPointHolderSet;

        /**
         * Updates the attack time for the given WeaponAttackType
         * @param type The type of weapon that we want to update the time for
         * @param time the remaining time until we can attack with the WeaponAttackType again
         */
        void setAttackTimer(WeaponAttackType type, uint32 time) { m_attackTimer[type] = time; }
        /**
         * Resets the attack timer to the base value decided by Unit::m_modAttackSpeedPct and
         * Unit::GetAttackTime
         * @param type The weapon attack type to reset the attack timer for.
         */
        void resetAttackTimer(WeaponAttackType type = BASE_ATTACK);
        /**
         * Get's the remaining time until we can do an attack
         * @param type The weapon type to check the remaining time for
         * @return The remaining time until we can attack with this weapon type.
         */
        uint32 getAttackTimer(WeaponAttackType type) const { return m_attackTimer[type]; }
        /**
         * Checks whether the unit can do an attack. Does this by checking the attacktimer for the
         * WeaponAttackType, can probably be thought of as a cooldown for each swing/shot
         * @param type What weapon should we check for
         * @return true if the UnitCombat::m_attackTimer is zero for the given WeaponAttackType
         */
        bool isAttackReady(WeaponAttackType type = BASE_ATTACK) const { return m_attackTimer[type] == 0; }
        /**
         * Checks if the current Unit has an offhand weapon
         * @return True if there is a offhand weapon.
         */
        bool haveOffhandWeapon() const;
        /**
         * Does an attack if any of the timers allow it and resets them, if the user
         * isn't in range or behind the target an error is sent to the client.
         * Also makes sure to not make and offhand and mainhand attack at the same
         * time. Only handles non-spells ie melee attacks.
         * @return True if an attack was made and no error happened, false otherwise
         */
        bool UpdateMeleeAttackingState();
        /**
         * Check is a given equipped weapon can be used, ie the mainhand, offhand etc.
         * @param attackType The attack type to check, ie: main/offhand/ranged
         * @return True if the weapon can be used, true except for shapeshifts and if disarmed.
         */
        bool CanUseEquippedWeapon(WeaponAttackType attackType) const;

        /**
         * Returns the combined combat reach of two mobs. Can be seen as a radius.
         * @param pVictim The other unit to add the range for
         * @param forMeleeRange Whether we should return the combined reach for melee or not
         * @param flat_mod Increases the returned reach by this value.
         * @return The combined values of UNIT_FIELD_COMBATREACH for both this unit and the pVictim.
         * \see EUnitFields
         * \see GetFloatValue
         */
        uint32 m_extraAttacks;

        /// A unit's spell hit this one with direct damage: kept for SPELL_ATTACKER_MS, for the owner's Defensive pet
        /// (Pets::OwnerAttacker), which a caster that neither swings nor leaves an aura would not wake.
        void NoteSpellAttacker(ObjectGuid attacker);
        /// The unit NoteSpellAttacker last named, empty once its time has passed.
        ObjectGuid GetSpellAttacker() const { return m_spellAttackerMs ? m_spellAttacker : ObjectGuid(); }

        /**
         * Tries to attack a Unit/Player, also makes sure to stop attacking the current target
         * if we're already attacking someone.
         * @param victim The Unit to attack
         * @param meleeAttack Whether we should attack with melee or ranged/magic
         * @return True if an attack was initiated, false otherwise
         */
        bool Attack(Unit* victim, bool meleeAttack);
        /**
         * Called when we are attack by someone in someway, might be when a fear runs out and
         * we want to notify AI to attack again or when a spell hits.
         * @param attacker Who's attacking us
         */
        void AttackedBy(Unit* attacker);

        /**
         * Stops attacking whatever we are attacking at the moment and tells the Unit we are attacking
         * that we are not doing that anymore, ie: removes it from the attacker list
         * @param targetSwitch if we are switching targets or not, defaults to false
         * @return false if we weren't attacking already, true otherwise
         * \see Unit::m_attacking
         */
        bool AttackStop(bool targetSwitch = false);
        /**
         * Removes all attackers from the Unit::m_attackers set and logs it if someone that
         * wasn't attacking it was in the list. Does this check by checking if UnitCombat::AttackStop()
         * returned false.
         * \see UnitCombat::AttackStop
         */
        void RemoveAllAttackers();

        /**
         * Checks if we are attacking a player, also, pets/minions etc attacking a player counts
         * towards you attacking a player.
         * @return true if you and/or your pets/minions etc are attacking a player.
         * \todo Rename to IsAttackingPlayer to follow naming conventions?
         */
        bool isAttackingPlayer() const;
        /**
         * Checks if a vehicle is allowed to attack other units by itself.
         * @return true if a vehicle can attack other units by itself (without any controller)
         */
        bool CanAttackByItself() const;

        /**
         * Stops a unit from combat, removes all attackers and stops attacking.
         * @param includingCast if we should stop the currently casting spell aswell
         */
        void CombatStop(bool includingCast = false);

        /**
         * Calls UnitCombat::CombatStop to stop combat, also calls UnitCombat::CombatStop for pets etc. by using
         * Unit::CallForAllControlledUnits
         * @param includingCast if we should stop the currently casting spell aswell
         * \see Unit::CallForAllControlledUnits
         * \see Unit::CheckForAllControlledUnits
         */
        void CombatStopWithPets(bool includingCast = false);
        /**
         * Stops attacking a certain faction. If we are attacking something and are a player we
         * are forcefully stopped from attacking the target aswell.
         * @param faction_id The faction to stop attacking
         * \see Unit::CallForAllControlledUnits
         * \see Unit::CheckForAllControlledUnits
         * \see Unit::getAttackers
         */
        void StopAttackFaction(uint32 faction_id);
        /**
         * Selects a random unfriendly target, takes care of LOS and such aswell
         * @param except select any target but this one, usually your current target
         * @param radius how big the radius for our search should be
         * @param sparesControlled leaves out a unit held by a control that any damage breaks
         * (Spells::HeldByControlDamageBreaks)
         * @return The random unfriendly target found, NULL if no targets were found
         * \see Cell::VisitAllObjects
         */
        Unit* SelectRandomUnfriendlyTarget(Unit* except = NULL, float radius = ATTACK_DISTANCE,
                                           bool sparesControlled = false) const;
        /**
         * Same as UnitCombat::SelectRandomUnfriendlyTarget except it selects a friendly target
         * @param except select any target but this one, usually your current target
         * @param radius how big the radius for our search should be
         * @return The random friendly target found, NULL if no targets were found
         * \see MaNGOS::AnyFriendlyUnitInObjectRangeCheck
         * \see Mangos::UnitListSearcher
         * \see Cell::VisitAllObjects
         */
        Unit* SelectRandomFriendlyTarget(Unit* except = NULL, float radius = ATTACK_DISTANCE) const;
        /**
         * Sends a packet to the client informing it that melee attacks are stopping
         * @param victim The unit we stopped attacking
         * \see OpcodesList
         */
        void SendMeleeAttackStop(Unit* victim);
        /**
         * Tells the client its melee and ranged attack is cancelled; CombatStop and StopAttackFaction
         * call it on a player.
         * A player reports the cancel to the callback its session installed, and the session sends
         * SMSG_CANCEL_COMBAT; a unit that is not a player has no client and is told nothing.
         */
        void SendAttackSwingCancelAttack();

        /**
         * Sends a packet to the client informing it that melee attacks are starting
         * @param pVictim the target that we attack with melee
         */
        void SendMeleeAttackStart(Unit* pVictim);

        /**
         * Deals damage mods to the given victim. If the victim is dead, flying or in evade
         * mode (for creatures) then the damage is absorbed into absorb and no damage
         * is done.
         * @param pVictim
         * @param damage how much damage we want to try to make, will be updated to how
         * much was actually made
         * @param absorb if this is != NULL it will be updated with how much more from
         * before of the damage that was absorbed. ie: absorb += damage not done
         * TODO: Does DamageDeal in the AI's do anything?
         * TODO: Fix this comment, doesn't really seem correct.
         */
        void DealDamageMods(Unit* pVictim, uint32& damage, uint32* absorb);
        /**
         * Generally deals damage to a Unit.
         * @param pVictim victim that will take damage
         * @param damage the damage to make
         * @param cleanDamage melee damage to make
         * @param damagetype the type of damage we'll be doing, ie: DOT, DIRECT_DAMAGE etc.
         * @param damageSchoolMask what school the damage has
         * @param spellProto prototype for the spell that was cast
         * @param durabilityLoss whether this damage should give a durability loss (10%) on death
         * or not
         * @return probably how much damage was actually dealt?
         * TODO: Cleanup this function and split into smaller functions for readability
         */
        uint32 DealDamage(Unit* pVictim, uint32 damage, CleanDamage const* cleanDamage, DamageEffectType damagetype, SpellSchoolMask damageSchoolMask, SpellEntry const* spellProto, bool durabilityLoss);
        /**
         * Generally heals a target for addhealth health
         * @param pVictim the victim to heal
         * @param addhealth how much health to add, modified by Unit::ModifyHealth
         * @param spellProto spell prototype for the spell that made this heal
         * @param critical whether or not this was a critical heal (true => crit)
         * @return how much the target actually gained in health
         */
        int32 DealHeal(Unit* pVictim, uint32 addhealth, SpellEntry const* spellProto, bool critical = false, uint32 absorb = 0);

        /**
         * Calls CallForAllControlledUnits with CONTROLLED_MINIPET and CONTROLLED_GUARDIAN
         * to make them do something if they should when their owner kills someone/thing
         * @param pVictim the target that was killed
         * \see CallForAllControlledUnits
         * \see ControlledUnitMask
         */
        void PetOwnerKilledUnit(Unit* pVictim);

        /**
         * Seems to do some damage to pVictim and also does extra attacks if the Unit
         * has any by recursively calling itself up to UnitCombat::m_extraAttacks times with
         * the extra parameter set to true instead of the default false.
         *
         * Also calculates melee damage using UnitCombat::CalculateMeleeDamage, deals damage and
         * such using UnitCombat::DealDamageMods and also procs any spell that might be interesting
         * (TODO: Is that actually what ProcDamageAndSpell does?) using UnitAuras::ProcDamageAndSpell
         *
         * @param pVictim the victim to hit
         * @param attType what hand (main/off) we were using
         * @param extra whether this was called recursively as an extra attack (true) or not (false)
         */
        void AttackerStateUpdate(Unit* pVictim, WeaponAttackType attType = BASE_ATTACK, bool extra = false);

        /**
         * Calculates the chance that a melee attack will miss the given victim.
         * The cap for miss chance is 0-60%, ie: you can't have a higher miss chance
         * than 60% and not lower than 0%.
         * @param pVictim the victim that will be attacked
         * @param attType type of attack
         * @return percentage between 0-60, ie: 57.0f = 57%
         */
        float MeleeMissChanceCalc(const Unit* pVictim, WeaponAttackType attType) const;

        /**
         * Fills the CalcDamageInfo structure with data about how much damage was done, in what way,
         * how much was absorbed etc. Also checks for different procs and inserts these flags into
         * the structure. Also calculates bonus damage with UnitCombat::MeleeDamageBonusDone and the damage
         * with UnitCombat::CalculateDamage
         * @param pVictim the victim that was hit with damage
         * @param damageInfo this is filled with data about what kind of damage that was done
         * @param attackType type of attack, base/off/ranged
         */
        void CalculateMeleeDamage(Unit* pVictim, CalcDamageInfo* damageInfo, WeaponAttackType attackType = BASE_ATTACK);
        /**
         * Deals melee damage, if the attack was parried we reduce the victims time until next hit
         * instead of the weapons normal time by 20 or 60%.
         * Also, if this is a NPC behind a (usually fleeing) player we have a chance to daze the
         * target. Will update the Judgement aura duration too, and check if the victim given from
         * CalcDamageInfo has any shields up and do damage to them in that case.
         * @param damageInfo used to deal the damage
         * @param durabilityLoss whether or not durability loss should happen
         */
        void DealMeleeDamage(CalcDamageInfo* damageInfo, bool durabilityLoss);

        bool IsAllowedDamageInArea(Unit* pVictim) const;

        /**
         * Calculates how much damage a spell should do, it will do some bonus damage according
         * to which SpellNonMeleeDamage::DmgClass it belongs to, ie: SPELL_DAMAGE_CLASS_RANGED
         * or SPELL_DAMAGE_CLASS_MELEE does bonus melee damage while the others make bonus spell
         * damage. Also reduces the damage done based on armor.
         * After returning this function will have filled the SpellNoneMeleeDamage::damage with
         * how much damage was actually done.
         * @param damageInfo info about attacker, target etc
         * @param damage how much damage to try to do
         * @param spellInfo info about the spell, needed by the helper functions
         * @param attackType what we were attacking with
         * \see UnitCombat::IsSpellCrit
         * \see UnitCombat::CalcArmorReducedDamage
         * \see SpellDmgClass
         */
        void CalculateSpellDamage(SpellNonMeleeDamage* damageInfo, int32 damage, SpellEntry const* spellInfo, WeaponAttackType attackType = BASE_ATTACK, int32* castWord = NULL);
        /**
         * Deals actual damage based on info given. Does some checking if the spell actually exists
         * and updates the Judgement aura duration if it's there. Then it calls the DealDamage with
         * a SPELL_DIRECT_DAMAGE instead of DIRECT_DAMAGE to indicate that it was caused by a spell
         * (might be more than just that though)
         * @param damageInfo contains info about what kind of damage we will do etc
         * @param durabilityLoss whether or not durability loss should happen
         */
        void DealSpellDamage(SpellNonMeleeDamage* damageInfo, bool durabilityLoss);

        // WotLK-era crit-specific resilience helper. Cata 4.0.1 collapsed
        // crit-damage resilience into the single damage-reduction path; this
        // method is retained for any legacy callers but should not be invoked
        // from new code on a 4.3.4 server.
        uint32 GetCritDamageReduction(uint32 damage) const { return GetCombatRatingDamageReduction(CR_RESILIENCE_DAMAGE_TAKEN, 2.2f, 33.0f, damage); }
        // Cata 4.0.1: linear rate of 1.0 against the DBC-driven rating bonus
        // (gtCombatRatings.dbc, ~95.79 rating per 1% at L85). The WotLK-era
        // 2.0f multiplier double-counted the conversion table.
        uint32 GetDamageReduction(uint32 damage) const { return GetCombatRatingDamageReduction(CR_RESILIENCE_DAMAGE_TAKEN, 1.0f, 100.0f, damage); }

        float  MeleeSpellMissChance(Unit* pVictim, WeaponAttackType attType, int32 skillDiff, SpellEntry const* spell);
        /**
         * Tells what happened with the spell that was cast, some spells can't miss and they
         * have the attribute SPELL_ATTR_EX3_CANT_MISS. Also, in PvP you can't dodge or parry
         * when the attacker is behind you, but this is possible in PvE.
         *
         * A victim whose kind does not let it parry (MayParry) can't parry an attack
         * @param pVictim the victim that was hit
         * @param spell the spell that was cast
         * @return Whether or not the spell hit/was resisted/blocked etc. A successfull cast would result in SPELL_MISS_NONE being returned
         * \see SpellEntry::HasAttribute for checking the SPELL_ATTR_EX3_CANT_MISS
         * \see Unit::MayParry
         */
        SpellMissInfo MeleeSpellHitResult(Unit* pVictim, SpellEntry const* spell);
        /**
         * This works pretty much like MeleeSpellHitResult but for magic spells instead.
         * For AOE spells there's a \ref Modifier called \ref AuraType::SPELL_AURA_MOD_AOE_AVOIDANCE
         * that reduces the spells hit chance.
         * @param pVictim the victim that was hit
         * @param spell the spell that was cast
         * @return Whether or not the spell was resisted/blocked etc. Seems the only 2
         * possible values are \ref SpellMissInfo::SPELL_MISS_RESIST or
         * \ref SpellMissInfo::SPELL_MISS_NONE
         * \todo Need use unit spell resistance in calculations (Old comment)
         */
        SpellMissInfo MagicSpellHitResult(Unit* pVictim, SpellEntry const* spell);
        /**
         * This combined \ref UnitCombat::MagicSpellHitResult and \ref UnitCombat::MeleeSpellHitResult and also
         * does checks for if the victim is immune or if it is in evade mode etc. If it's a positive
         * spell it can't miss either. Also takes care of reflects via PROC_EX_REFLECT and removes
         * possible charges that could have been present for reflecting spells. Lastly calls one
         * of the earlier mentioned functions depending on the SpellEntry::DmgClass. A spell the
         * cast puts on its own caster hits him without that roll, unless \p hitFor is
         * \ref SpellHitFor::Reflection.
         * Calculate spell hit result can be:
         * Every spell can: Evade/Immune/Reflect/Sucesful hit
         * For melee based spells:
         *   Miss
         *   Dodge
         *   Parry
         * For spells
         *   Resist
         * @param pVictim the victim that was hit
         * @param spell the spell that was cast
         * @param canReflect whether or not this spell can be reflected
         * @param hitFor what the result is resolved for: the cast's own target, or a reflection
         * @return Whether or not the spell was resisted/blocked etc.
         */
        SpellMissInfo SpellHitResult(Unit* pVictim, SpellEntry const* spell, bool canReflect, SpellHitFor hitFor);

        /**
         * Returns the units dodge chance
         * @return Units dodge chance in percent as value between 0.0f - 100.0f representing 0% - 100%
         */
        float GetUnitDodgeChance()    const;
        /**
         * Returns the units parry chance
         * @return Units parry chance in percent as value between 0.0f - 100.0f representing 0% - 100%
         */
        float GetUnitParryChance()    const;
        /**
         * Returns the units block chance
         * @return Units block chance in percent as value between 0.0f - 100.0f representing 0% - 100%
         */
        float GetUnitBlockChance()    const;
        /**
         * Returns the units critical hit chance against the given target as a value between
         * 0.0f - 100.0f representing 0% - 100%. Aura modifiers named
         * SPELL_AURA_MOD_ATTACKER_RANGED_CRIT_CHANCE and SPELL_AURA_MOD_ATTACKER_MELEE_CRIT_CHANCE
         * can increase the critical hit chance. Also the skill level in defense for the target
         * may increase it by formula: (Our max skill - target defense skill) * 0.04
         * @param attackType weapon we will attack with
         * @param pVictim the victim we want to calculate against
         * @return Units critical hit chance in percent as value between 0.0f - 100.0f representing 0% - 100%
         */
        float GetUnitCriticalChance(WeaponAttackType attackType, const Unit* pVictim) const;

        /**
         * This acts as a wrapper for \ref UnitCombat::RollMeleeOutcomeAgainst with more parameters,
         * these are initialised from the pVictim using
         *  - \ref UnitCombat::MeleeMissChanceCalc
         *  - \ref UnitCombat::GetUnitCriticalChance
         *  - \ref UnitCombat::GetUnitDodgeChance
         *  - \ref UnitCombat::GetUnitBlockChance
         *  - \ref UnitCombat::GetUnitParryChance
         * @param pVictim the victim to target
         * @param attType with what "hand" you want to attack
         * @return what the hit resulted in, miss/hit etc.
         */
        MeleeHitOutcome RollMeleeOutcomeAgainst(const Unit* pVictim, WeaponAttackType attType) const;
        /**
         * Calculates what off a few possible things that can happen when a victim is attacked
         * with melee weapons. For a list of the things that could happen see \ref MeleeHitOutcome.
         * There's a few formulas involved here, for more info on them check the cpp file. But as
         * usual, if you're behind your victim they can't parry/block and players can't dodge while
         * mobs can.
         * @param pVictim the victim of the attack
         * @param attType the had to attack with
         * @param crit_chance crit chance against victim
         * @param miss_chance miss chance against victim
         * @param dodge_chance victims dodge chance
         * @param parry_chance victims parry chance
         * @param block_chance victims block chance
         * @return what the hit resulted in, miss/hit etc
         */
        MeleeHitOutcome RollMeleeOutcomeAgainst(const Unit* pVictim, WeaponAttackType attType, int32 crit_chance, int32 miss_chance, int32 dodge_chance, int32 parry_chance, int32 block_chance) const;

        /**
         * Sets this \ref Unit into combat, if it already was this has no bigger meaning if the
         * PvP flag hasn't changed since last time it was applied.
         * @param PvP whether this was a PvP combat or not, this is important for how quick the combat flag will wear away and possibly more
         * @param enemy Our target that we are attacking, only does something if the attacked one is a creature it seems
         * \see ClearInCombat
         * \see SetInCombatWith
         */
        void SetInCombatState(bool PvP, Unit* enemy = NULL);
        /**
         * Sets us in combat with the given enemy, this in turn just does a few small checks for if
         * it's a duel or PvP and then calls \ref UnitCombat::SetInCombatState with the correct value for
         * PvP and enemy
         * @param enemy the enemy that we are attacking/engaging
         * \see ClearInCombat
         * \see SetInCombatState
         */
        void SetInCombatWith(Unit* enemy);
        /**
         * Clears the combat flag for this unit using \ref Object::RemoveFlag and clears
         * the Unit state \ref UnitState::UNIT_STAT_ATTACK_PLAYER. This is not where a
         * \ref Player s PvP flags are cleared, that is handled in \ref Player::UpdateContestedPvP
         * \see EUnitFields
         */
        void ClearInCombat();

        /**
         * Probably returns how long it is until this Unit should get out of PvP combat again,
         * although not used in that sense.
         * @return the time we have left from our start of PvP combat
         * \todo Find out what this actually does/means
         */
        uint32 GetCombatTimer() const { return m_CombatTimer; }

        /**
         * Sends a packet to the client with \ref OpcodesList::SMSG_SPELLHEALLOG which presumably
         * updates the combat log of this \ref Unit and shows some healing done and to who in it.
         *
         * For a description of the packets look see \ref OpcodesList::SMSG_SPELLHEALLOG
         * @param pVictim the victim of the healing spell
         * @param SpellID what spell id that was used
         * @param Damage how much "damage" we did (healing in this case)
         * @param critical whether it was a critical hit or not.
         * \see WorldPacket
         */
        void SendHealSpellLog(Unit* pVictim, uint32 SpellID, uint32 Damage, uint32 OverHeal, bool critical = false, uint32 absorb = 0);
        /**
         * Sends a packet to the client with \ref OpcodesList::SMSG_SPELLENERGIZELOG which presumably
         * updates the combat log of this \ref Unit and shows some enery regen and to who it was.
         *
         * For a description of the packets look see \ref OpcodesList::SMSG_SPELLENERGIZELOG
         * @param pVictim the victim of the regen
         * @param SpellID the spell id that caused it
         * @param Damage how much was regenerated
         * @param powertype the power that was regenerated
         */
        void SendEnergizeSpellLog(Unit* pVictim, uint32 SpellID, uint32 Damage, Powers powertype);
        /**
         * Regenerates/degenerates the given amount of "damage" for the given power and sends a
         * update to the combat log.
         * @param pVictim the victim to add/remove power from
         * @param SpellID the spell id that caused it
         * @param Damage how much was increased/decreased, negative values decrease, positive increase
         * @param powertype the power that was increased/decreased
         * \see Unit::ModifyPower
         */
        void EnergizeBySpell(Unit* pVictim, uint32 SpellID, int32 Damage, Powers powertype);
        /**
         * Will do damage to the victim calculating how much should be done with the help of
         * \ref SpellNonMeleeDamage, \ref UnitCombat::CalculateSpellDamage, \ref UnitCombat::DealDamageMods and
         * \ref UnitCombat::SendSpellNonMeleeDamageLog to update the combat log
         * @param pVictim the victim that should take damage
         * @param spellID id of the spell that will cause the damage
         * @param damage the initial damage to do
         * @return how much damage was actually done
         */
        uint32 SpellNonMeleeDamageLog(Unit* pVictim, uint32 spellID, uint32 damage);

        /**
         * This sends an AttackStateUpdate, some info about damage that you've done etc.
         * @param damageInfo the damage info used for knowing what to send
         * \see OpcodesList::SMSG_ATTACKERSTATEUPDATE
         * \todo Find out when and why this is sent
         */
        void SendAttackStateUpdate(CalcDamageInfo* damageInfo);
        /**
         * The same thing as \ref UnitCombat::SendAttackStateUpdate but you send along all the parameters
         * that are needed instead of giving them through \ref CalcDamageInfo
         * @param HitInfo hit information as in the \ref CalcDamageInfo::HitInfo
         * @param target the target of the attack
         * @param SwingType the swingtype, need to know what this is
         * @param damageSchoolMask the damageschoolmask as the one from:
         * \ref CalcDamageInfo::damageSchoolMask
         * @param Damage the damage that was done
         * @param AbsorbDamage how much of the damage that was absorbed
         * @param Resist how much of the damage that was resisted
         * @param TargetState the \ref VictimState of the target
         * @param BlockedAmount how much of the damage that was blocked
         * \todo What's the swingtype for?
         */
        void SendAttackStateUpdate(uint32 HitInfo, Unit* target, uint8 SwingType, SpellSchoolMask damageSchoolMask, uint32 Damage, uint32 AbsorbDamage, uint32 Resist, VictimState TargetState, uint32 BlockedAmount);
        void SendAttackStateUpdate(uint32 HitInfo, Unit* target, SpellSchoolMask damageSchoolMask, uint32 Damage, uint32 AbsorbDamage, uint32 Resist, VictimState TargetState, uint32 BlockedAmount);
        /**
         * Used to send a update to the combat log for all \ref Player/\ref Unit s in the vicinity.
         * @param log Info about who/what did damage to who and how etc, data needed for the packet
         * \see OpcodesList::SMSG_SPELLNONMELEEDAMAGELOG
         * \todo Is this actually for the combat log?
         */
        void SendSpellNonMeleeDamageLog(SpellNonMeleeDamage* log);
        /**
         * Same idea as for \ref UnitCombat::SendSpellNonMeleeDamageLog but without the helping
         * \ref SpellNonMeleeDamage. This will set the \ref SpellNonMeleeDamage::HitInfo member to
         * the following before sending the packet:
         * \code {.cpp}
         * \ref HitInfo::SPELL_HIT_TYPE_UNK1 | \ref HitInfo::SPELL_HIT_TYPE_UNK3 | \ref HitInfo::SPELL_HIT_TYPE_UNK6
         * \endcode
         *
         * And if the \a CriticalHit parameter is true then it will add the flag
         * \ref HitInfo::SPELL_HIT_TYPE_CRIT
         *
         * @param target the target of the spell
         * @param SpellID id of the spell that was used
         * @param Damage the damage done including the damage that was resisted/absorbed/blocked etc.
         * Ie: damage + absorbed + resisted. This will be subtracted to the bare damage when inserted
         * into the \ref SpellNonMeleeDamage struct
         * @param damageSchoolMask mask for which kind of damage this is, see \ref SpellSchools for
         * possible values, the first set bit out of this mask will be used a the \ref SpellSchools
         * @param AbsorbedDamage how much of the damage that was absorbed
         * @param Resist how much of the damage that was resisted
         * @param PhysicalDamage whether or not this was physical damage
         * @param Blocked how much of the damage that was blocked
         * @param CriticalHit whether it was a critical hit or not
         * \see HitInfo
         * \see OpcodesList::SMSG_SPELLNONMELEEDAMAGELOG
         * \todo Is this actually for the combat log?
         */
        void SendSpellNonMeleeDamageLog(Unit* target, uint32 SpellID, uint32 Damage, SpellSchoolMask damageSchoolMask, uint32 AbsorbedDamage, uint32 Resist, bool PhysicalDamage, uint32 Blocked, bool CriticalHit = false);
        /**
         * Sends some data to the combat log about the periodic effects of an \ref Aura, it might be
         * periodic healing/damage etc. Perhaps it increases the amount of power you have as a rogue
         * and such. For more info on what exactly is sent etc see
         * \ref OpcodesList::SMSG_PERIODICAURALOG.
         * @param pInfo Info about the periodic effect of the \ref Aura
         * \see OpcodesList::SMSG_PERIODICAURALOG
         * \todo Is this actually for the combat log?
         */
        void SendPeriodicAuraLog(SpellPeriodicAuraLogInfo* pInfo);
        /**
         * Sends some data to the combat log about a spell that missed someone else. For more info
         * on what's sent see \ref OpcodesList::SMSG_SPELLLOGMISS
         * @param target the target of the \ref Spell that missed
         * @param spellID id of the spell that missed
         * @param missInfo info about how the spell actually missed ie: resisted/blocked/reflected etc.
         */
        void SendSpellMiss(Unit* target, uint32 spellID, SpellMissInfo missInfo);
        void SendSpellDamageResist(Unit* target, uint32 spellID);

        void SendHighestThreatUpdate(HostileReference* pHostileReference);
        void SendThreatClear();
        void SendThreatRemove(HostileReference* pHostileReference);
        void SendThreatUpdate();

        /**
         * Tells the client a changed melee swing error and remembers it; UpdateMeleeAttackingState
         * calls it after each melee attack update.
         * @param swingError 0 for none, 1 out of reach, 2 facing the wrong way
         * A player, when the error differs from the last one it was told, reports it to the callback its
         * session installed, and the session sends SMSG_ATTACKSWING_NOTINRANGE for 1 or
         * SMSG_ATTACKSWING_BADFACING for 2; the error is remembered. A unit that is not a player is
         * told nothing and remembers nothing.
         */
        void ReportSwingError(uint8 swingError);

        float m_modMeleeHitChance;
        float m_modRangedHitChance;
        float m_modSpellHitChance;
        int32 m_baseSpellCritChance;

        float m_threatModifier[MAX_SPELL_SCHOOL];

        // Threat related methods
        bool CanHaveThreatList(bool ignoreAliveState = false) const;
        void AddThreat(Unit* pVictim, float threat = 0.0f, bool crit = false, SpellSchoolMask schoolMask = SPELL_SCHOOL_MASK_NONE, SpellEntry const* threatSpell = NULL);
        float ApplyTotalThreatModifier(float threat, SpellSchoolMask schoolMask = SPELL_SCHOOL_MASK_NORMAL);
        void DeleteThreatList();

        ThreatManager& GetThreatManager() { return *m_threatManager; }
        ThreatManager const& GetThreatManager() const { return *m_threatManager; }
        void addHatedBy(HostileReference* pHostileReference);
        HostileRefManager& GetHostileRefManager() { return *m_hostileRefManager; }

        uint32 CalculateDamage(WeaponAttackType attType, bool normalized);
        float GetAPMultiplier(WeaponAttackType attType, bool normalized);

        int32 SpellBonusWithCoeffs(SpellEntry const* spellProto, int32 total, int32 benefit, int32 ap_benefit, DamageEffectType damagetype, bool donePart, SpellBonusKind kind, uint32 stack = 1);
        int32 SpellBaseDamageBonusDone(SpellSchoolMask schoolMask);
        int32 SpellBaseDamageBonusTaken(SpellSchoolMask schoolMask);
        uint32 SpellDamageBonusDone(Unit* pVictim, SpellEntry const* spellProto, uint32 pdamage, DamageEffectType damagetype, uint32 stack = 1);
        uint32 SpellDamageBonusTaken(Unit* pCaster, SpellEntry const* spellProto, uint32 pdamage, DamageEffectType damagetype, uint32 stack = 1);
        int32 SpellBaseHealingBonusDone(SpellSchoolMask schoolMask);
        int32 SpellBaseHealingBonusTaken(SpellSchoolMask schoolMask);
        uint32 SpellHealingBonusDone(Unit* pVictim, SpellEntry const* spellProto, int32 healamount, DamageEffectType damagetype, uint32 stack = 1, int32* castWord = NULL, float* uncut = NULL);
        uint32 SpellHealingBonusTaken(Unit* pCaster, SpellEntry const* spellProto, float healamount, DamageEffectType damagetype, uint32 stack = 1);
        uint32 MeleeDamageBonusDone(Unit* pVictim, uint32 damage, WeaponAttackType attType, SpellEntry const* spellProto = NULL, DamageEffectType damagetype = DIRECT_DAMAGE, uint32 stack = 1, int32* castWord = NULL);
        uint32 MeleeDamageBonusTaken(Unit* pCaster, uint32 pdamage, WeaponAttackType attType, SpellEntry const* spellProto = NULL, DamageEffectType damagetype = DIRECT_DAMAGE, uint32 stack = 1);

        bool   IsSpellBlocked(Unit* pCaster, SpellEntry const* spellProto, WeaponAttackType attackType = BASE_ATTACK);
        bool   IsSpellCrit(Unit* pVictim, SpellEntry const* spellProto, SpellSchoolMask schoolMask,
                           WeaponAttackType attackType = BASE_ATTACK,
                           DamageEffectType damageType = SPELL_DIRECT_DAMAGE, bool periodicTick = false);
        uint32 SpellCriticalDamageBonus(SpellEntry const* spellProto, uint32 damage, Unit* pVictim,
                                        bool periodic = false);
        uint32 SpellCriticalHealingBonus(SpellEntry const* spellProto, uint32 damage, Unit* pVictim);

        uint32 CalcArmorReducedDamage(Unit* pVictim, const uint32 damage);
        void CalculateDamageAbsorbAndResist(Unit* pCaster, SpellSchoolMask schoolMask, DamageEffectType damagetype, const uint32 damage, uint32* absorb, uint32* resist, bool canReflect = false, bool canResist = true, float resistShare = 1.0f);
        void CalculateAbsorbResistBlock(Unit* pCaster, SpellNonMeleeDamage* damageInfo, SpellEntry const* spellProto, WeaponAttackType attType = BASE_ATTACK, bool periodic = false);
        void CalculateHealAbsorb(uint32 heal, uint32* absorb);

        /**
         * The value of an effect of a spell this unit casts at `target`: its base points, scaled, with the unit's
         * spell modifiers of the effect.
         * @param basePoints when given, a value that stands for the effect's base points: a die is still thrown on it
         * @param exactValue when given, receives the value with the fraction the integer value drops: the spell
         * modifiers applied to a float (Glyph of Mage Armor's +20% makes Mage Armor's 3 into 3.6, which returns 3)
         * @return the value, truncated toward zero
         */
        int32 CalculateSpellDamage(Unit const* target, SpellEntry const* spellProto, SpellEffectIndex effect_index,
                                   int32 const* basePoints = NULL, float* exactValue = NULL);

        uint32 CalcNotIgnoreAbsorbDamage(uint32 damage, SpellSchoolMask damageSchoolMask, SpellEntry const* spellInfo = NULL);
        uint32 CalcNotIgnoreDamageReduction(uint32 damage, SpellSchoolMask damageSchoolMask);

        void AddComboPointHolder(uint32 lowguid) { m_ComboPointHolders.insert(lowguid); }
        void RemoveComboPointHolder(uint32 lowguid) { m_ComboPointHolders.erase(lowguid); }
        /// Takes every player's combo points off this unit; with keepPoints only the record of who held them goes.
        void ClearComboPointHolders(bool keepPoints = false);

        // reactive attacks
        void ClearAllReactives();
        /// Opens the reactive window, for ReactiveWindowMs of the owner's class.
        void StartReactiveTimer(ReactiveType reactive);
        /// The milliseconds left of a reactive window; 0 when it is closed.
        uint32 GetReactiveTimer(ReactiveType reactive) const { return m_reactiveTimer[reactive]; }
        void UpdateReactives(uint32 p_time);

    private:
        uint32 m_reactiveTimer[MAX_REACTIVE];
        uint32 m_attackTimer[MAX_ATTACK];

        bool m_isSorted;

        // The melee swing error the player's client was last told, 0 for none
        uint8 m_lastSwingError;

        // player or player's pet
        float GetCombatRatingReduction(CombatRating cr) const;
        uint32 GetCombatRatingDamageReduction(CombatRating cr, float rate, float cap, uint32 damage) const;

        // Wrapper called by DealDamage when a creature is killed
        void JustKilledCreature(Creature* victim, Player* responsiblePlayer);

        Unit& m_owner;

        uint32 m_CombatTimer;

        /// How long a spell's direct damage keeps its caster an attacker; retail's own time is not known.
        static uint32 const SPELL_ATTACKER_MS = 5000;
        ObjectGuid m_spellAttacker;
        uint32 m_spellAttackerMs = 0;

        // Manage all Units threatening us
        std::unique_ptr<ThreatManager> m_threatManager;
        // Manage all Units that are threatened by us
        std::unique_ptr<HostileRefManager> m_hostileRefManager;

        ComboPointHolderSet m_ComboPointHolders;
};

#endif
