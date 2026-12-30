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

#ifndef MANGOSSERVER_SPELLS_SPELLSCRIPTQUERIES_H
#define MANGOSSERVER_SPELLS_SPELLSCRIPTQUERIES_H

#include "Platform/Define.h"
#include "Utilities/ObjectGuid.h"
#include "data/dbc/DBCEnums.h"
#include "data/dbc/SharedDefines.h"
#include "entities/unit/UnitDefines.h"

#include <cstddef>
#include <vector>

class Aura;
class Unit;
struct SpellEntry;

/**
 * @file SpellScriptQueries.h
 * @brief What a spell script reads of the auras on a unit, and copies between units, without the aura headers, and
 * what it reads of a player's specialization without the player headers.
 *
 * The bodies sit in spells/auras/SpellScriptQueries.cpp, beside the aura holders they read;
 * Spells::ActiveSpecialization's sits in spells/pipeline/SpellEffectObjectCombat.cpp, beside the glyph effect.
 */

/// One periodic damage effect of a holder on a unit, as a script reads it.
struct PeriodicDamageView
{
    uint32 spellId;                                 ///< the holder's spell
    SpellEffectIndex effIndex;                      ///< the periodic damage effect
    int32 amount;                                   ///< the damage of one tick, as the aura holds it
    uint32 periodMs;                                ///< the time between ticks, as the aura holds it
    int32 remainingMs;                              ///< the holder's time left; -1 when it does not run out
    uint32 remainingTicks;                          ///< the ticks left
    int32 amountBeforeDone;                         ///< the damage of one tick before its caster's bonus, as the aura holds it
    uint32 stacks;                                  ///< the holder's stack
    uint32 basePeriodMs;                            ///< the time between ticks the spell's effect gives, before haste
};

/// Fills `out`, cleared first, with every periodic damage effect (SPELL_AURA_PERIODIC_DAMAGE) that `caster` has on
/// `target` among the `count` spells of `spellIds`, in that order, and for each spell in the order of its holders and
/// effects; answers how many were found.
size_t FindPeriodicDamage(Unit const& target, ObjectGuid const& caster, uint32 const* spellIds, size_t count,
                          std::vector<PeriodicDamageView>& out);

/// Puts on `to` a copy of the holder of `spellId` that `caster` has on `from`: the same caster, stack and charges, each
/// aura made from the source aura's base points with the source's period and time to its next tick, and the time the
/// source has left as both the copy's duration and its full duration, so the copy's tick count is the ticks the source
/// has left. A periodic aura of the copy starts from the source aura's amount before its caster's bonus (a rolled-over
/// bank included), so a later re-application carries what the source would. The copy is added as a new holder
/// (UnitAuras::AddSpellAuraHolder), so the stacking and target limit rules apply; then each periodic aura of it takes the
/// source aura's amount, which already holds the caster's bonus, so the apply's own bonus is not taken twice. False,
/// and nothing done, when `from` holds none, when its caster cannot be found, when `to` already holds that caster's, or
/// when `to` refuses it.
bool CopyAuraHolder(Unit& from, Unit& to, uint32 spellId, ObjectGuid const& caster);

namespace Spells
{
    /**
     * @brief The multiplier the caster's class-script auras that depend on the victim's health give `spell` right now.
     *
     * For each OVERRIDE_CLASS_SCRIPTS aura of the caster's owner (or of the caster, when he has no owner) that affects
     * the spell and whose script is Molten Fury's (4919, 4920, 12368), the factor (100 + amount) / 100, while the
     * victim is under 35% health (AURA_STATE_HEALTHLESS_35_PERCENT); 1.0 otherwise. Read at a direct hit and at every
     * tick of a periodic damage effect. Death's Embrace's scripts (6917, 6926, 6928) are not in it: the warlock's
     * DamageDone rows of affliction/DeathsEmbrace.cpp read them.
     */
    float LowHealthDamageMultiplier(Unit const& caster, Unit const& victim, SpellEntry const& spell);

    /**
     * @brief The multiplier the victim's damage-taken effects put on a hit of `spell` from `caster`, as
     * UnitCombat::SpellDamageBonusTaken applies it: for a spell of damage class NONE or MAGIC. A melee or ranged spell
     * takes the multiplier of UnitCombat::MeleeDamageBonusTaken, which this does not mirror.
     *
     * The percent damage-taken auras for the spell's school, the dummy-aura bodies of the damage-taken site, the
     * caster-bound damage-taken auras, the caster's auras against an aura state the victim is in (DamageToAuraState),
     * then the mechanic, area-of-effect and pet-area multipliers
     * (Combat::SpellDamageTakenPercent); 1.0 for a victim with none. UnitCombat::SpellDamageBonusTaken takes its
     * percent part from this. The flat damage-taken bonus (SPELL_AURA_MOD_DAMAGE_TAKEN) is not in it, and neither is
     * the victim's resilience.
     */
    float DamageTakenMultiplier(Unit& victim, Unit const& caster, SpellEntry const& spell);

    /// The product of `caster`'s auras 303 whose aura state (the misc value) `victim` is in; 1 with none. Both
    /// damage-taken steps take it, so that every swing, hit and tick has it.
    float DamageToAuraState(Unit const& caster, Unit const& victim);

    /// The product of the auras 343 that `attacker` himself put on `victim`; 1 with none. White melee swings only.
    float MeleeDamageFromCaster(Unit const& victim, Unit const& attacker);

    /// What `victim`'s damage-taken percents (aura 87) make of damage of `schoolMask`, as a factor. Of the magic
    /// vulnerabilities (IsMagicVulnerability, MagicVulnerabilityWithoutAura) only the highest counts. `magicOnly`
    /// leaves out every aura that covers physical damage too.
    float DamagePercentTaken(Unit const& victim, uint32 schoolMask, bool magicOnly = false);

    /// What `unit`'s damage-done percents (aura 79) of `schoolMask` make of a hit, as a factor with its fraction,
    /// leaving out every aura that covers physical damage too (a weapon hit has already taken those).
    float NonPhysicalDamageDone(Unit const& unit, uint32 schoolMask);

    /**
     * @brief The sum of the amounts of the unit's timed stat auras for one stat.
     *
     * The unit's SPELL_AURA_MOD_STAT auras whose misc value is `stat` (or -1 or -2, every stat) and whose holder has a
     * maximum duration above 0: any buff that runs out, a weapon enchant's own aura and a raid buff included; a passive
     * or a permanent aura is not counted. Mana Tide Totem takes this out of the shaman's Spirit.
     */
    int32 TimedStatBonus(Unit const& unit, Stats stat);

    /// The sum of the amounts of the unit's SPELL_AURA_MOD_STAT auras of the spell `spellId` for one stat (misc the
    /// stat, -1 or -2), from every caster and whether the holder runs out or not.
    int32 StatAuraAmounts(Unit const& unit, Stats stat, uint32 spellId);

    /**
     * @brief Whether `unit` holds a class script of the id `scriptId` that takes `spell`.
     *
     * True when one of the unit's SPELL_AURA_OVERRIDE_CLASS_SCRIPTS auras has that script id as its misc value and its
     * class mask fits the spell's family (the aura's own affect test). Warbringer's script (6953) is asked this at the
     * charge check, to free the warrior of roots and snares before the rooted refusal.
     */
    bool ClassScriptTakesSpell(Unit const& unit, int32 scriptId, SpellEntry const& spell);

    /**
     * @brief Whether the spell's own rows deal damage.
     *
     * A SCHOOL_DAMAGE, WEAPON_DAMAGE, WEAPON_DAMAGE_NOSCHOOL, WEAPON_PERCENT_DAMAGE, NORMALIZED_WEAPON_DMG, HEALTH_LEECH
     * or ENVIRONMENTAL_DAMAGE effect, or a PERIODIC_DAMAGE, PERIODIC_DAMAGE_PERCENT or PERIODIC_LEECH aura. A spell that
     * only triggers another is not counted by what it triggers.
     */
    bool DealsDamage(SpellEntry const& spell);

    /**
     * @brief Whether an aura of the spell is taken off its holder by damage the holder takes.
     *
     * True for a spell with an aura effect when its aura interrupt flags hold AURA_INTERRUPT_FLAG_DAMAGE, for one
     * that procs on such a hit and holds AURA_INTERRUPT_FLAG_DAMAGE2, and for one
     * that procs on a hit that deals damage (spell_proc_event's proc flags when its row names some, else the spell's
     * own) with an aura the damage proc removes (UnitAuras::HandleRemoveByDamageProc): a confuse, a fear, a root, a
     * pacify-silence, or a stun that has charges or that CountsPreventedDamage selects. A fear, a root, a
     * pacify-silence and such a stun break by a chance that grows with the damage; a holder with charges loses one a
     * hit.
     */
    bool BreaksOnDamage(SpellEntry const& spell);

    /// The caster of each harmful aura on `unit` that can still be found, once per aura.
    std::vector<Unit*> HarmfulAuraCasters(Unit& unit);

    /// Whether another aura of `aura`'s raid group (Spells::RaidEffectGroup) and type on its target counts in its
    /// place: a stronger one, or an equal one listed before it. For the sums that read the aura list itself.
    bool RaidEffectOutdone(Aura const& aura);

    /// What the whole amounts of `unit`'s auras of `type` leave out of their total: the fractions a mastery holds
    /// (Aura::ExactAmount). Added to GetTotalAuraModifier for a total with its fraction.
    float MasteryFractions(Unit const& unit, uint32 type);

    /**
     * @brief Whether a harmful spell of an owner that lands on a unit counts as the owner's attack on it for the
     * owner's Assist pet: it does unless the spell deals no damage (DealsDamage) and breaks on damage (BreaksOnDamage).
     */
    bool CountsAsOwnerAttack(SpellEntry const& spell);

    /**
     * @brief Whether a pet's spell starts with its autocast on when no saved state names one: a harmful spell whose own
     * rows deal damage and that has neither a cooldown nor a category cooldown.
     */
    bool AutocastsByDefault(bool harmful, bool dealsDamage, uint32 recoveryMs, uint32 categoryRecoveryMs);

    /**
     * @brief Whether a pet's or a charmed creature's spell may be on autocast at all: not when it carries
     * SPELL_ATTR_EX_NO_PET_AUTOCAST (Devour Magic, Axe Toss, Felstorm, Singe Magic, Flee, Freeze, Huddle, Consume
     * Shadows). A spell the store does not hold may.
     */
    bool PetMayAutocast(uint32 spellId);

    /**
     * @brief The state a pet's spell that is not passive starts in when no saved state names one: ACT_ENABLED when
     * AutocastsByDefault answers true for the spell's rows (IsPositiveSpell, DealsDamage, its cooldown and its category
     * cooldown), ACT_DISABLED otherwise. A spell with SPELL_ATTR_EX_NO_PET_AUTOCAST starts off whatever else holds.
     */
    ActiveStates PetSpellAutocastDefault(SpellEntry const& spell);

    /**
     * @brief Whether `unit` is held by a crowd control that any damage breaks at once: a harmful holder's confuse or
     * stun aura that BreaksOnAnyDamage accepts by its spell's aura interrupt flags (Polymorph, Dragon's Breath, Sap,
     * Blind, Wyvern Sting), or that BreaksOnFirstDamageByCharge accepts by the holder's charges and the proc flags the
     * proc loop reads for its spell (Gouge, Repentance), and whose spell BreaksOnDamage: the engine takes the aura
     * off for damage at all. Any other stun, a fear, a root or a pacify does not count, nor does a confuse no damage
     * breaks (a creature's Vile Gas, with neither the damage interrupt flag nor damage proc flags).
     */
    bool HeldByControlDamageBreaks(Unit const& unit);

    /**
     * @brief Whether `unit` is held by a crowd control that damage breaks, at once or by a chance: a harmful holder's
     * stun, fear, charm, confuse, possess or root aura whose spell BreaksOnDamage accepts (Polymorph, Sap, Gouge, a
     * fear, a root). A control that damage does not break (Hammer of Justice, Kidney Shot) does not count.
     * HeldByControlDamageBreaks is the narrower test of a break at once.
     */
    bool HeldByControlDamageMayBreak(Unit const& unit);

    /// The unit whose cast-end procs a cast starts: `originalCaster` when it is another unit and `caster` is owned by
    /// it (a summon casting for its summoner), `caster` otherwise. A cast with no original caster, or one whose
    /// original caster does not own the caster (a target casting on itself for the aura's caster), keeps the caster.
    Unit& CastEndProcOwner(Unit& caster, Unit* originalCaster);

    /// What a spell script reads of a player's active specialization.
    struct SpecializationView
    {
        uint32 primaryTree = 0;                     ///< the primary talent tree (TalentTab.dbc); 0 for none chosen
        uint32 glyphs[MAX_GLYPH_SLOT_INDEX] = {};   ///< the glyph of each slot (GlyphProperties.dbc); 0 for none
    };

    /// The primary talent tree and the glyph slots of `unit`'s active specialization when `unit` is a player; all 0 for
    /// any other unit.
    SpecializationView ActiveSpecialization(Unit const& unit);

    /// The points of combat rating `rating` (a CombatRating) a player holds, gear and auras together; 0 for any other
    /// unit.
    uint32 RatingOf(Unit const& unit, uint32 rating);

    /// The combo points `unit` holds when it is a player; 0 for any other unit.
    uint32 ComboPointsOf(Unit const& unit);

    /// Whether the combo points `unit` holds stand on `target`; false for a unit that is no player or holds none.
    bool ComboPointsOn(Unit const& unit, Unit const& target);

    /// What a player's cast at a unit flagged for PvP does to him, for an effect a unit of his works on its own: the
    /// player who owns `attacker` (or is it) is flagged when the player who owns `victim` (or is it) is flagged and the
    /// two are not duelling, and loses what entering PvP combat ends. Nothing for any other pair.
    void FlagForPvPAttack(Unit const& attacker, Unit const& victim);

    /// The unit the combo points of `unit` stand on; NULL for a unit that is no player or has none.
    Unit* ComboTargetOf(Unit const& unit);

    /// `count` combo points on `target` for `unit` when it is a player; nothing for any other unit.
    void GiveComboPoints(Unit& unit, Unit& target, int8 count);

    /// The stacks of the holder of `spellId` that `caster` has on `unit`; 0 when `unit` holds none of his.
    uint32 AuraStacksOf(Unit const& unit, uint32 spellId, ObjectGuid const& caster);

    /// The heal of the bloom a dispel casts for `caster`'s `spellId`, whose stacks taken hold `held`: Lifebloom's
    /// takes the druid's bonuses of now (Lifebloom.cpp); `held` for any other spell.
    int32 BloomAmount(Unit& caster, uint32 spellId, int32 held);
}

/// Whether a dispel of Magic would find an effect on `unit`: a harmful one on a friend of the caster (`friendly`),
/// a helpful one on any other, as Spell::EffectDispel picks them.
bool HoldsDispellableMagic(Unit const& unit, bool friendly);

/// The spells of the harmful auras of `type` on `unit` whose spell level is `maxLevel` or less.
std::vector<uint32> HarmfulAurasUpToLevel(Unit const& unit, DispelType type, uint32 maxLevel);

/// Whether the player who is or who controls `owner` may start to fly where `at` stands (a flying mount's zones, with
/// the licence its map asks for).
bool MayStartFlying(Unit const& owner, Unit const& at);

/// The script word of effect `eff` of the first holder of `spellId` on `unit` that is not deleted, whoever cast it;
/// NULL when `unit` holds none. The word is the holder's own: zero when the holder is made, never saved or sent.
int32* ScriptWordOf(Unit& unit, uint32 spellId, SpellEffectIndex eff);

#endif
