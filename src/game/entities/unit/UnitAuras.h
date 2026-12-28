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

#ifndef MANGOSSERVER_ENTITIES_UNIT_UNITAURAS_H
#define MANGOSSERVER_ENTITIES_UNIT_UNITAURAS_H

#include "Platform/Define.h"
#include "Utilities/ObjectGuid.h"
#include "data/dbc/DBCEnums.h"
#include "data/dbc/SharedDefines.h"
#include "entities/unit/UnitDefines.h"
#include "spells/data/SpellAuraDefines.h"

#include <list>
#include <map>
#include <set>
#include <utility>

class Aura;
class Item;
class Player;
class PetAura;
class Spell;
class SpellAuraHolder;
class Unit;
struct SpellEntry;
struct SpellProcEventEntry;

class UnitAuras
{
    public:
        explicit UnitAuras(Unit& owner);
        ~UnitAuras();

        /**
         * A multimap from spell ids to \ref SpellAuraHolder, multiple \ref SpellAuraHolder can have
         * the same id (ie: the same key).
         */
        typedef std::multimap < uint32 /*spellId*/, SpellAuraHolder* > SpellAuraHolderMap;
        /**
         * A pair of two iterators to a \ref SpellAuraHolderMap which is used in conjunction
         * with the std::multimap::equal_range which gives all \ref SpellAuraHolder that have the same
         * spellid in this case, the first member is the iterator to the beginning, and the
         * second member is the iterator to the end.
         */
        typedef std::pair<SpellAuraHolderMap::iterator, SpellAuraHolderMap::iterator> SpellAuraHolderBounds;
        /// Same thing as \ref SpellAuraHolderBounds but with const_iterator instead of iterator
        typedef std::pair<SpellAuraHolderMap::const_iterator, SpellAuraHolderMap::const_iterator>
            SpellAuraHolderConstBounds;
        typedef std::list<SpellAuraHolder*> SpellAuraHolderList;
        /**
         * List of \ref Aura used in \ref UnitAuras::GetAurasByType and more and also inside
         * \ref UnitAuras::m_modAuras, which holds the per-type lists and the deferred-deletion lists
         * \see Aura
         */
        typedef std::list<Aura*> AuraList;
        /**
         * List of \ref DiminishingReturn used for calculation of the same thing.
         * \see DiminishingReturn
         * \see DiminishingLevels
         * \see UnitAuras::GetDiminishing
         * \see UnitAuras::IncrDiminishing
         * \see UnitAuras::ApplyDiminishingToDuration
         */
        typedef std::list<DiminishingReturn> Diminishing;
        typedef std::map<uint8 /*slot*/, SpellAuraHolder* /*spellId*/> VisibleAuraMap;
        typedef std::multimap < SpellEntry const*, ObjectGuid /*targetGuid*/ > TrackedAuraTargetMap;

        /**
         * Gets the current DiminishingLevels for the given group
         * @param group The group that you would like to know the current diminishing return level for
         * @return The current diminishing level, up to DiminishingLevels::DIMINISHING_LEVEL_IMMUNE
         */
        DiminishingLevels GetDiminishing(DiminishingGroup  group);
        /**
         * Increases the level of the DiminishingGroup by one level up until
         * DIMINISHING_LEVEL_IMMUNE where the target becomes immune to spells of
         * that DiminishingGroup
         * @param group The group to increase the level for by one
         */
        void IncrDiminishing(DiminishingGroup group);
        /**
         * Calculates how long the duration of a spell should be considering
         * diminishing returns, ie, if the Level passed in is DIMINISHING_LEVEL_IMMUNE
         * then the duration will be zeroed out. If it is DIMINISHING_LEVEL_1 then a full
         * duration will be used
         * @param group The group to affect
         * @param duration The duration to be changed, will be updated with the new duration
         * @param caster Who's casting the spell, used to decide whether anything should be calculated
         * @param Level The current level of diminishing returns for the group, decides the new duration
         * @param limitduration
         * @param isReflected Whether the spell was reflected or not, used to determine if we should do any calculations at all.
         */
        void ApplyDiminishingToDuration(DiminishingGroup  group, int32& duration, Unit* caster, DiminishingLevels Level, int32 limitduration, bool isReflected);
        /**
         * Applies a diminishing return to the given group if apply is true,
         * otherwise lowers the level by one (?)
         * @param group The group to affect
         * @param apply whether this aura is being added/removed
         */
        void ApplyDiminishingAura(DiminishingGroup  group, bool apply);
        /**
         * Clears all the current diminishing returns for this Unit.
         */
        void ClearDiminishings() { m_Diminishing.clear(); }

        /**
         * Checks if we have a negative aura with the given interrupt flag/s
         * @param flag The interrupt flag/s to check for, see SpellAuraInterruptFlags
         * @return true if we have a negative aura with the given flag, false otherwise
         * \see SpellAuraInterruptFlags
         */
        bool hasNegativeAuraWithInterruptFlag(uint32 flag);

        /**
         * Hard to figure out what this does, TODO: Document this.
         * @param pVictim possible victim of the proc
         * @param procAttacker
         * @param procVictim
         * @param procEx
         * @param amount
         * @param attType
         * @param procSpell
         * @param absorb the part of the hit's damage the victim's absorbs took; only the victim's procs read it
         * @param healBeforeTaken a direct heal's points after crit, before the healed unit's taken modifiers; 0 for any other event
         * @param takenInHit the damage-taken multiplier a spell's direct damage took; 0 for any other event
         * \see ProcFlagsEx
         */
        void ProcDamageAndSpell(Unit* pVictim, uint32 procAttacker, uint32 procVictim, uint32 procEx, uint32 amount,
                                WeaponAttackType attType = BASE_ATTACK, SpellEntry const* procSpell = NULL,
                                uint32 absorb = 0, uint32 healBeforeTaken = 0, bool modifiersOnly = false,
                                float takenInHit = 0.0f);
        /**
         * Same as for UnitAuras::ProcDamageAndSpell
         * @param isVictim whether the target is considered the victim or not
         * @param pTarget
         * @param procFlag
         * @param procExtra
         * @param attType
         * @param procSpell
         * @param damage
         * @param absorb the part of the hit's damage the absorbs took
         * @param healBeforeTaken a direct heal's points after crit, before the healed unit's taken modifiers
         * @param takenInHit the damage-taken multiplier a spell's direct damage took; 0 for any other event
         * \see ProcFlagsEx
         */
        void ProcDamageAndSpellFor(bool isVictim, Unit* pTarget, uint32 procFlag, uint32 procExtra,
                                   WeaponAttackType attType, SpellEntry const* procSpell, uint32 damage, uint32 absorb,
                                   uint32 healBeforeTaken = 0, bool modifiersOnly = false,
                                   float takenInHit = 0.0f);

        /**
         * Returns the proc chance for one weapon, if the \ref BASE_ATTACK is ready then the
         * proc chance for that is returned, otherwise if the \ref OFF_ATTACK is ready and
         * there's a weapon equipped there that chance will be returned, otherwise 0.
         *
         * The formula used for calculation is rather interesting:
         * Mainhand: GetAttackTime(BASE_ATTACK) * 1.8f / 1000.0f
         * Offhand: GetAttackTime(OFF_ATTACK) * 1.6f / 1000.0f
         * @return first the main weapons proc chance, then the off weapons proc chance.
         * \see GetAttackTime
         * \see isAttackReady
         * \todo Add code tags to the formulas
         */
        float GetWeaponProcChance() const;
        /**
         * This returns the proc per minute chance as a percentage.
         * Comment from cpp file:
         * result is chance in percents (probability = Speed_in_sec * (PPM / 60))
         * @param WeaponSpeed the weapon speed, usually gotten with \ref GetAttackTime
         * @param PPM the proc per minute rate
         * @return the chance for a proc in percent (taken from cpp file)
         * \todo What does this actually do? How/Where is it used?
         */
        float GetPPMProcChance(uint32 WeaponSpeed, float PPM) const;

        /**
         * Gets all \ref SpellAuraHolder s that have the same given spell_id
         * @param spell_id the spell_id to search for
         * @return 2 iterators to the range of \ref SpellAuraHolder s that were found
         */
        SpellAuraHolderBounds GetSpellAuraHolderBounds(uint32 spell_id)
        {
            return m_holders.equal_range(spell_id);
        }
        /**
         * Same as \ref UnitAuras::GetSpellAuraHolderBounds
         */
        SpellAuraHolderConstBounds GetSpellAuraHolderBounds(uint32 spell_id) const
        {
            return m_holders.equal_range(spell_id);
        }

        /**
         * Checks if this \ref Unit has the given AuraType
         * @param auraType the type of aura to look for
         * @return true if this \ref Unit is affected by the given \ref AuraType, false otherwise
         */
        bool HasAuraType(AuraType auraType) const { return !GetAurasByType(auraType).empty(); }
        /**
         * Checks if the given \ref SpellEntry affects the \ref AuraType in some way, this is done
         * by calling \ref Aura::isAffectedOnSpell which in turn seems to check if the spellProto
         * and the \ref Aura s own \ref SpellEntry have the same \ref SpellEntry::SpellFamilyName.
         * (The \ref Aura get's it's \ref SpellEntry by calling \ref Aura::GetSpellProto)
         * @param auraType the type of aura we want to check
         * @param spellProto the spell we want to check for affecting the aura type
         * @return true if the spell affects the given aura type, false otherwise
         * \todo Is this actually correct, also, make it more clear what it actually checks
         */
        bool HasAffectedAura(AuraType auraType, SpellEntry const* spellProto) const;
        /**
         * Checks if we have at least one \ref Aura that is associated with the given spell id
         * and \ref SpellEffectIndex.
         * @param spellId the spell id to look for
         * @param effIndex the effect index the \ref Aura should have
         * @return true if there was at least one \ref Aura associated with the id that belonged to
         * the correct \ref SpellEffectIndex, false otherwise
         */
        bool HasAura(uint32 spellId, SpellEffectIndex effIndex) const;
        /**
         * Checks if we have at least one \ref Aura that is associated with the given spell id via
         * the holder multimap \ref m_holders. Generalized version of the other
         * \ref UnitAuras::HasAura
         * @param spellId the spell id to look for
         * @return true if there was at least one \ref Aura associated with the id, false otherwise
         */
        bool HasAura(uint32 spellId) const { return m_holders.find(spellId) != m_holders.end(); }
        bool HasAuraOfDifficulty(uint32 spellId) const;

        /**
         * Check is this \ref Unit has a stealth modified applied
         * @return true if this \ref Unit has the \ref AuraType \ref AuraType::SPELL_AURA_MOD_STEALTH
         * applied, false otherwise
         * \see Modifier
         * \see UnitAuras::HasAuraType
         * \see AuraType
         */
        bool HasStealthAura()      const { return HasAuraType(SPELL_AURA_MOD_STEALTH); }
        /**
         * Check if this \ref Unit has a invisibility \ref Aura modifier applied.
         * @return true if this \ref Unit has the \ref AuraType
         * \ref AuraType::SPELL_AURA_MOD_INVISIBILITY applied, false otherwise
         * \see Modifier
         * \see UnitAuras::HasAuraType
         * \see AuraType
         */
        bool HasInvisibilityAura() const { return HasAuraType(SPELL_AURA_MOD_INVISIBILITY); }
        /**
         * Check if this \ref Unit has a fear \ref Aura modifier applied. Ie, is it feared?
         * @return true if this \ref Unit has the \ref AuraType \ref AuraType::SPELL_AURA_MOD_FEAR
         * applied, false otherwise
         * \see Modifier
         * \see UnitAuras::HasAuraType
         * \see AuraType
         */
        bool isFeared()  const { return HasAuraType(SPELL_AURA_MOD_FEAR); }
        /**
         * Check if this \ref Unit has a rooting \ref Aura modifier applied. Ie, is it stuck in
         * some way?
         * @return true if this \ref Unit has the \ref AuraType \ref AuraType::SPELL_AURA_MOD_ROOT
         * applied, false otherwise
         * \see Modifier
         * \see UnitAuras::HasAuraType
         * \see AuraType
         */
        bool IsInRoots() const { return HasAuraType(SPELL_AURA_MOD_ROOT); }
        /**
         * Is this \ref Unit polymorphed?
         * @return true if this \ref Unit is polymorphed, false otherwise
         * \see GetSpellSpecific
         * \see Unit::GetTransform()
         * \todo Move the implementation to .h file exactly as the earlier ones?
         */
        bool IsPolymorphed() const;

        /**
         * Check if this \ref Unit has  freezing \ref Aura modifier applied. Ie, is it
         * frozen in ground?
         * @return true if this \ref Unit has the \ref AuraType \ref AuraType::AURA_STATE_FROZEN,
         * false otherwise
         * \see Modifier
         * \see UnitAuras::HasAuraType
         * \see AuraType
         * \todo Move the implementation to .h file exactly as the earlier ones?
         */
        bool IsFrozen() const;
        bool IsIgnoreUnitState(SpellEntry const* spell, IgnoreUnitState ignoreState);

        /**
         * Adds a \ref SpellAuraHolder
         * @param holder the holder to add
         * @return true if the holder was added, false otherwise
         */
        bool AddSpellAuraHolder(SpellAuraHolder* holder);
        /**
         * Adds a \ref Aura to its per-type list in \ref m_modAuras
         * @param aura the \ref Aura to add
         */
        void AddAuraToModList(Aura* aura);

        /**
         * Removes an \ref Aura and sets the reason for removal inside the \ref Aura.
         *
         * removing specific aura stack (From old comment)
         * @param aura the \ref Aura to remove
         * @param mode the reason why it is being removed
         * \see Aura::SetRemoveMode
         */
        void RemoveAura(Aura* aura, AuraRemoveMode mode = AURA_REMOVE_BY_DEFAULT);
        /**
         * Removes an \ref Aura by spell id and the effect index for that spell to find out
         * which \ref Aura to remove.
         * @param spellId id of the spell which has the sought \ref Aura somewhere
         * @param effindex the effect index for the spell to find the right \ref Aura
         * @param except if != NULL we will not remove this \ref Aura if found
         */
        void RemoveAura(uint32 spellId, SpellEffectIndex effindex, Aura* except = NULL);
        /**
         * Removes a \ref SpellAuraHolder from this \ref Unit. This will remove all the effects that
         * are currently stored in the \ref SpellAuraHolder.
         * @param holder holder to be removed
         * @param mode reason for removal
         */
        void RemoveSpellAuraHolder(SpellAuraHolder* holder, AuraRemoveMode mode = AURA_REMOVE_BY_DEFAULT);
        /**
         * Removes a single \ref Aura from a \ref SpellAuraHolder to cancel out just one effect of a
         * \ref Spell.
         * @param holder the holder to remove the \ref Aura from
         * @param index the effect index to tell which \ref Aura we want to remove
         * @param mode the reason for removing it
         */
        void RemoveSingleAuraFromSpellAuraHolder(SpellAuraHolder* holder, SpellEffectIndex index, AuraRemoveMode mode = AURA_REMOVE_BY_DEFAULT);
        /**
         * Does the same thing as \ref UnitAuras::RemoveSingleAuraFromSpellAuraHolder but with spell id
         * instead of a \ref SpellAuraHolder
         * @param id id of the spell to find the \ref Aura in
         * @param index the effect index to tell which \ref Aura we want to remove
         * @param casterGuid guid of the caster to filter it out to just one \ref Aura to remove
         * @param mode reason for removal
         */
        void RemoveSingleAuraFromSpellAuraHolder(uint32 id, SpellEffectIndex index, ObjectGuid casterGuid, AuraRemoveMode mode = AURA_REMOVE_BY_DEFAULT);

        /**
         * Removes all \ref Aura s that a certain spell would cause via it's effects (up to 3 of them
         * per \ref Aura).
         *
         * From old doc: removing specific aura stacka by diff reasons and selections
         * @param spellId id of the spell causing the \ref Aura s you would like to remove
         * @param except a spell that shouldn't be included in the removal
         * @param mode reason for removal
         * \see SpellEntry::Effect
         */
        void RemoveAurasDueToSpell(uint32 spellId, SpellAuraHolder* except = NULL, AuraRemoveMode mode = AURA_REMOVE_BY_DEFAULT);
        /**
         * Removes all \ref Aura s that a certain spell cast by a certain \ref Item would cause via
         * it's effects (up to 3 of them per \ref Aura).
         * @param castItem the \ref Item that cast the spell
         * @param spellId id of the spell causing the \ref Aura s you would like to remove
         */
        void RemoveAurasDueToItemSpell(Item* castItem, uint32 spellId);
        /**
         * Removes all \ref Aura s that a certain spell cast by a certain \ref Player / \ref Unit
         * would cause via it's effects (up to 3 of them per \ref Aura)
         * @param spellId id of the \ref Spell causing the \ref Aura s you would like to remove
         * @param casterGuid \ref ObjectGuid of the caster
         * @param mode reason for removal
         */
        void RemoveAurasByCasterSpell(uint32 spellId, ObjectGuid casterGuid, AuraRemoveMode mode = AURA_REMOVE_BY_DEFAULT);
        /**
         * Takes off the unit the buffs of the spell family \p classFamily it cast on itself, as a specialization switch
         * does (LeavesAtSpecSwitch, SpecSwitchAuras.h).
         * @param classFamily the spell family of the unit's class
         */
        void RemoveOwnClassBuffs(uint32 classFamily);
        void RemoveAurasDueToSpellBySteal(uint32 spellId, ObjectGuid casterGuid, Unit* stealer);
        /**
         * Removes all \ref Aura s caused by a certain spell because it was canceled.
         * @param spellId id of the \ref Spell causing the \ref Aura s you would like to remove
         */
        void RemoveAurasDueToSpellByCancel(uint32 spellId);

        // removing unknown aura stacks by diff reasons and selections
        /**
         * From old doc: removing unknown aura stacks by diff reasons and selections
         * \todo Document and find out what it does
         */
        void RemoveNotOwnTrackedTargetAuras(uint32 newPhase = 0x0);
        /**
         * Removes all \ref SpellAuraHolder s that have the given \ref Mechanics mask which is created
         * by doing something like the following if we want a mask for \ref Mechanics::MECHANIC_SAPPED:
         * \code{.cpp}
         * uint32 mask = 1 << (MECHANIC_SAPPED - 1);
         * \endcode
         * @param mechMask a mask of \ref Mechanics, see \ref MECHANIC_NOT_REMOVED_BY_SHAPESHIFT,
         * \ref IMMUNE_TO_ROOT_AND_SNARE_MASK for examples
         * @param exceptSpellId id of a \ref Spell that shouldn't be removed
         * @param non_positive if we should remove non positive \ref Aura s or not, defaults to false
         */
        void RemoveAurasAtMechanicImmunity(uint32 mechMask, uint32 exceptSpellId, bool non_positive = false);
        /**
         * Removes all \ref Spell s that cause the given \ref AuraType
         * @param auraType the type of auras we would like to remove spells for
         */
        void RemoveSpellsCausingAura(AuraType auraType);
        /**
         * Same as \ref UnitAuras::RemoveSpellsCausingAura but with an exception
         * for a \ref SpellAuraHolder that shouldn't be removed
         * @param auraType the type of auras we would like to remove spells for
         * @param except this will be excepted from removal
         */
        void RemoveSpellsCausingAura(AuraType auraType, SpellAuraHolder* except);
        /**
         * Same as \ref UnitAuras::RemoveSpellsCausingAura but for a matching caster aswell.
         * @param auraType the type of auras we would like to remove spells for
         * @param casterGuid remove the aura only if the caster is equal to this guid
         */
        void RemoveSpellsCausingAura(AuraType auraType, ObjectGuid casterGuid);
        /**
         * Removes all ranks of the given \ref Spell, ie: if the spellid of rank 1 inner fire is
         * given all the ranks of it will be removed.
         * @param spellId id of the spell we want to remove all ranks for
         */
        void RemoveRankAurasDueToSpell(uint32 spellId);
        /**
         *
         * @param holder
         * @return true if we could remove something (and did), false otherwise
         * \todo Document what this does and break into smaller functions!
         */
        bool RemoveNoStackAurasDueToAuraHolder(SpellAuraHolder* holder);
        /**
         * Removes all \ref Aura s that have the given interrupt flags
         * @param flags see \ref AuraInterruptFlags for possible flags
         */
        void RemoveAurasWithInterruptFlags(uint32 flags);
        /**
         * Removes all \ref Aura s that have the given attributes
         * @param flags see \ref SpellAttributes for possible values
         */
        void RemoveAurasWithAttribute(uint32 flags);
        /**
         * Removes all \ref Aura s which can be dispelled by the given \ref DispelType
         * @param type the given type that you want to remove all \ref Aura s for
         * @param casterGuid if this isn't 0 it will be checked that the caster of the \ref Spell is
         * the same as the given guid before removal.
         */
        void RemoveAurasWithDispelType(DispelType type, ObjectGuid casterGuid = ObjectGuid());
        /**
         * Removes all \ref Aura s.
         * @param mode the reason for removal
         */
        void RemoveAllAuras(AuraRemoveMode mode = AURA_REMOVE_BY_DEFAULT);
        void RemoveArenaAuras(bool onleave = false);
        /**
         * Removes all \ref Aura s on this \ref Unit s death. Removes all visible \ref Aura s and
         * disabled the mods for the passive ones (taken from old docs). The reason used is
         * \ref AuraRemoveMode::AURA_REMOVE_BY_DEATH
         * \todo Where does it remove the passive ones?
         */
        void RemoveAllAurasOnDeath();
        /**
         * used when evading to remove all auras except some special auras. Linked and flying
         * \ref Aura s shouldn't be removed on evade.
         * \todo Are linked and flying auras really not removed on evade?
         */
        void RemoveAllAurasOnEvade();

        // remove specific aura on cast
        void RemoveAurasOnCast(SpellEntry const* castedSpellEntry);

        // removing specific aura FROM stack by diff reasons and selections
        void RemoveAuraHolderFromStack(uint32 spellId, uint32 stackAmount = 1, ObjectGuid casterGuid = ObjectGuid(), AuraRemoveMode mode = AURA_REMOVE_BY_DEFAULT);
        void RemoveAuraHolderDueToSpellByDispel(uint32 spellId, uint32 stackAmount, ObjectGuid casterGuid, Unit* dispeller);

        void DelaySpellAuraHolder(uint32 spellId, int32 delaytime, ObjectGuid casterGuid);

        TrackedAuraTargetMap&       GetTrackedAuraTargets(TrackedAuraType type)       { return m_trackedAuraTargets[type]; }
        TrackedAuraTargetMap const& GetTrackedAuraTargets(TrackedAuraType type) const { return m_trackedAuraTargets[type]; }

        SpellAuraHolder* GetVisibleAura(uint8 slot) const
        {
            VisibleAuraMap::const_iterator itr = m_visibleAuras.find(slot);
            if (itr != m_visibleAuras.end())
            {
                return itr->second;
            }
            return NULL;
        }
        void SetVisibleAura(uint8 slot, SpellAuraHolder* holder)
        {
            if (!holder)
            {
                m_visibleAuras.erase(slot);
            }
            else
            {
                m_visibleAuras[slot] = holder;
            }
        }
        VisibleAuraMap const& GetVisibleAuras() const { return m_visibleAuras; }
        uint8 GetVisibleAurasCount() const { return m_visibleAuras.size(); }
        /// Tells `viewer` every visible aura of this unit, when it has any.
        void SendVisibleAurasTo(Player& viewer) const;

        Aura* GetAura(uint32 spellId, SpellEffectIndex effindex);
        Aura const* GetAura(uint32 spellId, SpellEffectIndex effindex) const;
        Aura* GetAura(AuraType type, SpellFamily family, uint64 familyFlag, uint32 familyFlag2 = 0, ObjectGuid casterGuid = ObjectGuid());
        Aura* GetTriggeredByClientAura(uint32 spellId) const;
        SpellAuraHolder* GetSpellAuraHolder(uint32 spellid) const;
        /// The remaining duration of the first aura holder of `spellId`, in milliseconds; 0 when there is none.
        int32 GetAuraDuration(uint32 spellId) const;
        SpellAuraHolder* GetSpellAuraHolder(uint32 spellid, ObjectGuid casterGUID) const;

        SpellAuraHolderMap&       GetSpellAuraHolderMap()       { return m_holders; }
        SpellAuraHolderMap const& GetSpellAuraHolderMap() const { return m_holders; }
        /**
         * Get's a list of all the \ref Aura s of the given \ref AuraType that are currently
         * affecting this \ref Unit.
         * @param type the aura type we want to find
         * @return A list of the auras currently applied to the \ref Unit with the given \ref AuraType
         * \see UnitAuras::ByType
         */
        AuraList const& GetAurasByType(AuraType type) const { return m_modAuras[type]; }
        void ApplyAuraProcTriggerDamage(Aura* aura, bool apply);

        int32 GetTotalAuraModifier(AuraType auratype) const;
        float GetTotalAuraMultiplier(AuraType auratype) const;
        int32 GetMaxPositiveAuraModifier(AuraType auratype) const;
        int32 GetMaxNegativeAuraModifier(AuraType auratype) const;

        int32 GetTotalAuraModifierByMiscMask(AuraType auratype, uint32 misc_mask) const;
        float GetTotalAuraMultiplierByMiscMask(AuraType auratype, uint32 misc_mask) const;
        int32 GetMaxPositiveAuraModifierByMiscMask(AuraType auratype, uint32 misc_mask) const;
        int32 GetMaxNegativeAuraModifierByMiscMask(AuraType auratype, uint32 misc_mask) const;

        int32 GetTotalAuraModifierByMiscValue(AuraType auratype, int32 misc_value) const;
        float GetTotalAuraMultiplierByMiscValue(AuraType auratype, int32 misc_value) const;
        int32 GetMaxPositiveAuraModifierByMiscValue(AuraType auratype, int32 misc_value) const;
        int32 GetMaxNegativeAuraModifierByMiscValue(AuraType auratype, int32 misc_value) const;

        // misc have plain value but we check it fit to provided values mask (mask & (1 << (misc-1)))
        float GetTotalAuraMultiplierByMiscValueForMask(AuraType auratype, uint32 mask) const;

        Aura* GetDummyAura(uint32 spell_id) const;

        uint32 m_AuraFlags;

        void ModifyAuraState(AuraState flag, bool apply);
        bool HasAuraState(AuraState flag) const;
        bool HasAuraStateForCaster(AuraState flag, ObjectGuid casterGuid) const;

        bool IsTriggeredAtSpellProcEvent(Unit* pVictim, SpellAuraHolder* holder, SpellEntry const* procSpell, uint32 procFlag, uint32 procExtra, WeaponAttackType attType, bool isVictim, SpellProcEventEntry const*& spellProcEvent);

        // Aura proc handlers
        SpellAuraProcResult HandleDummyAuraProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, uint32 cooldown);
        SpellAuraProcResult HandleSpellCritChanceAuraProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, uint32 cooldown);
        SpellAuraProcResult HandleProcTriggerSpellAuraProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, uint32 cooldown);
        SpellAuraProcResult HandleProcTriggerDamageAuraProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, uint32 cooldown);
        SpellAuraProcResult HandleOverrideClassScriptAuraProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, uint32 cooldown);
        SpellAuraProcResult HandleModCastingSpeedNotStackAuraProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, uint32 cooldown);
        SpellAuraProcResult HandleReflectSpellsSchoolAuraProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, uint32 cooldown);
        SpellAuraProcResult HandleModPowerCostSchoolAuraProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, uint32 cooldown);
        SpellAuraProcResult HandleMechanicImmuneResistanceAuraProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, uint32 cooldown);
        SpellAuraProcResult HandleModDamageFromCasterAuraProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, uint32 cooldown);
        SpellAuraProcResult HandleAddFlatModifierAuraProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, uint32 cooldown);
        SpellAuraProcResult HandleAddPctModifierAuraProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, uint32 cooldown);
        SpellAuraProcResult HandleModDamagePercentDoneAuraProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, uint32 cooldown);
        SpellAuraProcResult HandleModRating(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, uint32 cooldown);
        SpellAuraProcResult HandleSpellMagnetAuraProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, uint32 cooldown);
        SpellAuraProcResult HandleModResistanceAuraProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, uint32 cooldown);
        SpellAuraProcResult HandleRemoveByDamageProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura,
                                                     SpellEntry const* procSpell, uint32 procFlag, uint32 procEx,
                                                     uint32 cooldown);
        SpellAuraProcResult HandleInvisibilityAuraProc(Unit* pVictim, uint32 damage, Aura* triggeredByAura, SpellEntry const* procSpell, uint32 procFlag, uint32 procEx, uint32 cooldown);
        SpellAuraProcResult HandleNULLProc(Unit* /*pVictim*/, uint32 /*damage*/, Aura* /*triggeredByAura*/, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/)
        {
            // no proc handler for this aura type
            return SPELL_AURA_PROC_OK;
        }
        SpellAuraProcResult HandleCantTrigger(Unit* /*pVictim*/, uint32 /*damage*/, Aura* /*triggeredByAura*/, SpellEntry const* /*procSpell*/, uint32 /*procFlag*/, uint32 /*procEx*/, uint32 /*cooldown*/)
        {
            // this aura type can't proc
            return SPELL_AURA_PROC_CANT_TRIGGER;
        }

        SpellImmuneList m_spellImmune[MAX_SPELL_IMMUNITY];

        void ApplySpellImmune(uint32 spellId, uint32 op, uint32 type, bool apply);
        void ApplySpellDispelImmunity(const SpellEntry* spellProto, DispelType type, bool apply);

        bool IsImmunedToDamage(SpellSchoolMask meleeSchoolMask);
        bool IsImmuneToSpell(SpellEntry const* spellInfo, bool castOnSelf);
        bool IsImmuneToSpellEffect(SpellEntry const* spellInfo, SpellEffectIndex index, bool castOnSelf) const;

        void _RemoveAllAuraMods();
        void _ApplyAllAuraMods();

        int32 CalculateAuraDuration(SpellEntry const* spellProto, uint32 effectMask, int32 duration, Unit const* caster, Spell const* spell = NULL);

        // group updates
        void UpdateAuraForGroup(uint8 slot);

        // pet auras
        typedef std::set<PetAura const*> PetAuraSet;
        PetAuraSet m_petAuras;
        void AddPetAura(PetAura const* petSpell);
        void RemovePetAura(PetAura const* petSpell);

        void CleanupDeletedAuras();

        // ---- holders -------------------------------------------------------------

        /**
         * @brief Stores a holder under a spell id. Equal ids keep insertion order.
         */
        void AddHolder(uint32 spellId, SpellAuraHolder* holder)
        {
            m_holders.insert(SpellAuraHolderMap::value_type(spellId, holder));
        }

        /**
         * @brief Erases one holder entry, applying the update-iterator rule.
         *
         * If the update iterator points at the entry being erased it is shifted forward
         * first, so the walk in \ref BeginUpdate / \ref NextUpdate resumes at the entry
         * after the erased one instead of holding a dangling iterator.
         *
         * @param it The entry to erase; must be a valid entry of \ref m_holders.
         * @return The iterator following the erased entry.
         */
        SpellAuraHolderMap::iterator EraseHolder(SpellAuraHolderMap::iterator it)
        {
            if (it == m_updateIterator)
            {
                ++m_updateIterator;
            }
            return m_holders.erase(it);
        }

        // ---- the Unit::Update walk, erasure-safe ---------------------------------

        /**
         * @brief Starts the update walk at the first holder.
         * @return The first holder, or NULL when there is none.
         */
        SpellAuraHolder* BeginUpdate()
        {
            m_updateIterator = m_holders.begin();
            return NextUpdate();
        }

        /**
         * @brief Takes the holder under the update iterator and shifts the iterator past it.
         *
         * The shift happens before the caller does anything with the holder, so a removal
         * triggered from inside that work cannot leave the iterator on a dead entry.
         *
         * @return The next holder, or NULL when the walk is over.
         */
        SpellAuraHolder* NextUpdate()
        {
            if (m_updateIterator == m_holders.end())
            {
                return NULL;
            }
            SpellAuraHolder* holder = m_updateIterator->second;
            ++m_updateIterator;
            return holder;
        }

        void UpdateHolders(uint32 time);

        // ---- per-type lists -------------------------------------------------------

        AuraList&       ByType(AuraType type)       { return m_modAuras[type]; }

        // ---- deferred deletion ----------------------------------------------------

        /// Queues an aura that was removed while in use; CleanupDeletedAuras deletes it.
        void DeferDelete(Aura* aura)                { m_deletedAuras.push_back(aura); }
        /// Queues a holder that was removed while in use; CleanupDeletedAuras deletes it.
        void DeferDelete(SpellAuraHolder* holder)   { m_deletedHolders.push_back(holder); }

        bool DeferredEmpty() const
        {
            return m_deletedAuras.empty() && m_deletedHolders.empty();
        }

        /**
         * @brief Hands both deferred lists to the caller and empties them here.
         *
         * Call with two empty lists: whatever they held is dropped on the floor, not
         * deleted and not kept. Nothing is queued here when this returns, which is what
         * makes the deletion the caller's alone (CleanupDeletedAuras).
         */
        void TakeDeferred(AuraList& auras, SpellAuraHolderList& holders)
        {
            auras.swap(m_deletedAuras);
            holders.swap(m_deletedHolders);
            m_deletedAuras.clear();
            m_deletedHolders.clear();
        }

    private:
        Unit& m_owner;

        SpellAuraHolderMap m_holders;
        // != end() during the Unit::Update walk, points at the next element
        SpellAuraHolderMap::iterator m_updateIterator;
        AuraList m_deletedAuras;                // auras removed while in ApplyModifier and waiting deleted
        SpellAuraHolderList m_deletedHolders;
        AuraList m_modAuras[TOTAL_AURAS];

        // std::list< spellEffectPair > AuraSpells[TOTAL_AURAS];  // TODO: use this if ok for mem
        VisibleAuraMap m_visibleAuras;

        // Store Auras for which the target must be tracked
        TrackedAuraTargetMap m_trackedAuraTargets[MAX_TRACKED_AURA_TYPES];

        Diminishing m_Diminishing;
};

typedef SpellAuraProcResult(UnitAuras::*pAuraProcHandler)(Unit* pVictim, uint32 damage, Aura* triggeredByAura,
                                                          SpellEntry const* procSpell, uint32 procFlag, uint32 procEx,
                                                          uint32 cooldown);
extern pAuraProcHandler AuraProcHandler[TOTAL_AURAS];

/// Whether the unit of `auras` holds a spell that gives it `flag` for as long as it stands (Spells::HolderAuraState).
bool HasHolderGivingAuraState(UnitAuras const& auras, AuraState flag);

#endif
