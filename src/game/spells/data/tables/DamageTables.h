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

#ifndef MANGOSSERVER_SPELLS_DATA_TABLES_DAMAGETABLES_H
#define MANGOSSERVER_SPELLS_DATA_TABLES_DAMAGETABLES_H

#include "Platform/Define.h"
#include "data/dbc/SharedDefines.h"

struct SpellEntry;

/**
 * @file DamageTables.h
 * @brief How damage lands: what breaks an aura, the damage a threshold effect counts, the split damage cap, the
 *        critical block, the shields a hit spends first, and the saves from death.
 */

/// Whether the damage of a spell whose Ex4 attributes are `attributesEx4` removes the victim's break-on-damage auras;
/// a reactive damage proc (SPELL_ATTR_EX4_REACTIVE_DAMAGE_PROC) does not.
bool DamageBreaksAuras(uint32 attributesEx4);

/// Whether a damage proc removes a confuse or a stun that breaks on any damage (Polymorph, Wyvern Sting). It does when
/// the hit is damage taken (`takenDamage`) of which `damage` gets through the absorbs, the holder has no charges (a
/// holder with charges spends them instead), and the hit is neither of the aura's own spell (`ownSpell`) nor a reactive
/// damage proc (DamageBreaksAuras of the hit's `procAttributesEx4`). A confuse then breaks; a stun breaks when its aura
/// interrupt flags hold AURA_INTERRUPT_FLAG_DAMAGE; an aura of any other type never breaks here.
bool BreaksOnDamageProc(uint32 damage, bool takenDamage, uint32 charges, bool ownSpell, uint32 procAttributesEx4,
                        uint32 auraInterruptFlags, uint32 auraType);

/// Whether an event that does not break a confuse or a stun (BreaksOnDamageProc false) still spends a charge of it: any
/// event but a hit its holder took (`procFlag`: a swing, a spell or a tick) that dealt 0 damage (`damage`), such as one
/// the absorbs took whole. A charged control that damage breaks (Gouge, Repentance) needs real damage to end.
bool SpendsBreakCharge(uint32 procFlag, uint32 damage);

/// Whether any damage that gets through removes an aura of `auraType` whose aura interrupt flags are
/// `auraInterruptFlags`, by the rule BreaksOnDamageProc applies to a hit of another spell on a holder with no charges:
/// a confuse (Polymorph, Dragon's Breath), and a stun whose flags hold AURA_INTERRUPT_FLAG_DAMAGE (Sap, Wyvern Sting).
/// A stun without that flag, a root, a fear or any other aura answers false.
bool BreaksOnAnyDamage(uint32 auraInterruptFlags, uint32 auraType);

/// Whether a confuse or a stun whose holder has `charges` charges left and whose proc flags are `procFlags` breaks on
/// the first damage it takes, through its charge: one charge left, and the flags hold every kind of damage taken
/// (melee and ranged swings, weapon spells, area and harmful spell hits, periodic damage), so the first damaging hit
/// spends it (Gouge, Repentance). Any other aura, or a holder with no charge or more than one, answers false.
bool BreaksOnFirstDamageByCharge(uint32 charges, uint32 procFlags, uint32 auraType);

/// Whether an aura of `auraType` whose aura interrupt flags are `auraInterruptFlags`, on a holder with `charges`
/// charges, breaks on damage by a chance past a threshold and counts the damage a hit's absorbs and the victim's
/// damage-reduction effects took (ThresholdDamage): a fear, a root or a pacify-silence, and a stun whose flags hold
/// AURA_INTERRUPT_FLAG_DAMAGE2 and not AURA_INTERRUPT_FLAG_DAMAGE on a holder with no charges (Ring of Frost's freeze).
bool CountsPreventedDamage(uint32 auraType, uint32 auraInterruptFlags, uint32 charges);

/// The damage a threshold effect counts for a hit: the `damage` that got through plus the `absorbed` part, taken back
/// to before the victim's damage-reduction effects, whose product is `reductionMultiplier`, rounded to the nearest
/// whole point. A multiplier of 1 or more, or of 0 or less, leaves the sum as it is.
uint32 ThresholdDamage(uint32 damage, uint32 absorbed, float reductionMultiplier);

/// The first half second after a threshold effect lands, in which no hit breaks it, and the share of the holder's
/// maximum health a hit must count to break it for certain.
int32 const kBreakWindowMs = 500;

float const kBreakHealthShare = 0.08f;

/// The percent chance a hit of `countedDamage` (ThresholdDamage) breaks a threshold effect on a holder whose maximum
/// health is `holderMaxHealth`, `msSinceApplied` milliseconds after the effect landed: the damage over 8% of the
/// maximum health, 100 at most, and 0 inside the first half second (kBreakWindowMs) or for a holder with no maximum
/// health. The retail 4.3.4 sniff (build 15595) shows no break in the first 500 ms and, after it, a chance of the
/// hit's damage over 0.080 of the holder's maximum health (95% interval 0.068 to 0.102).
float BreakOnDamageChance(uint32 countedDamage, uint32 holderMaxHealth, int32 msSinceApplied);

/// Whether what a shield of `spellId` absorbs counts toward Incanter's Absorption: Mage Ward (543) and Mana Shield
/// (1463) alone.
bool CountsForIncantersAbsorption(uint32 spellId);

/// How a death-prevention aura saves its bearer from a killing blow.
enum DeathPreventionShape
{
    DEATH_PREVENTION_FLOOR,             ///< the blow leaves the bearer at the floor, never heals (Cheat Death)
    DEATH_PREVENTION_FLOOR_AND_HEAL,    ///< the bearer ends at the floor: damaged down to it or healed up to it (Cauterize)
    DEATH_PREVENTION_HEAL_PERCENT       ///< the blow is absorbed whole and the bearer healed by the percent (Guardian Spirit)
};

/// A death-prevention aura: which effect holds its chance and its health percent, how it saves, what it casts after.
struct DeathPreventionRow
{
    uint32 spellId;
    int8 chanceEffect;              ///< the effect whose aura amount is the chance in percent; -1 for always
    int8 percentEffect;             ///< the effect whose aura amount is the health percent; -1 when `percent` holds it
    uint32 percent;                 ///< the health percent when no effect holds it
    DeathPreventionShape shape;
    uint32 followUpSpell;           ///< cast by the bearer on himself, triggered by the aura; 0 for none
    int8 healEffect;                ///< the follow-up's effect that takes the heal as base points; -1 when none
    uint32 lockoutSeconds;          ///< the follow-up spell's cooldown on the bearer after a save; 0 for none
    bool consumed;                  ///< whether the save removes the aura's holder
    uint32 casterHealCapPercent;    ///< the save's heal is at most this percent of the aura's caster's maximum health; 0 for no cap
};

/// The death-prevention row of `spellId`; NULL when the spell has none.
DeathPreventionRow const* DeathPreventionFor(uint32 spellId);

/// Whether a hit the event's absorbs took whole (`damage` 0, `absorb` above 0) counts as one that dealt damage for a
/// proc aura with no spell_proc_event row, on the side that took a spell's hit (`procFlag`), as a white swing counts for
/// it. Not for a periodic tick, and not for a control that damage breaks (`breaksOnDamage`: Gouge, Repentance), which
/// needs real damage.
bool AbsorbedSpellHitCounts(uint32 procFlag, uint32 damage, uint32 absorb, bool breaksOnDamage);

namespace Spells
{
    /// The share of its attack power a hit or tick of `spellId` adds when the creature `creatureEntry` casts it, 0 for
    /// every other creature and spell: a creature takes no share of its own, the two here are the placed creatures
    /// whose player's ability grows with attack power. Lord Melenas (2038) takes Rake's share (1822), 0.147 on the hit
    /// and on each tick; Warrior-Matic NX-01 (38518) takes on its Thunder Clap (69304) the share of a player's Thunder
    /// Clap (6343), 0.228. The attack power is the one of the creature's level (creature_template_classlevelstats), not
    /// its template's.
    float CreatureAttackPowerShare(uint32 creatureEntry, uint32 spellId);

    /// Where a hit spends a damage shield of `spellId` among the shields its target holds, lowest first: the shields
    /// the table names take their places in it (Ancestral Resolve 77829 and 77830, then Divine Aegis 47753), and every
    /// other shield the place after them, where those keep the order they were applied in.
    uint32 AbsorbSpendOrder(uint32 spellId);

    /// Whether a hit or tick of `spellId` takes none of its caster's damage-done bonus
    /// (UnitCombat::SpellDamageBonusDone): the amount it was cast with deals, before the target's taken side and a
    /// crit. Improved Devouring Plague's hit (63675), cast for a share of the plague's tick, which already holds the
    /// caster's done bonus, and Conflagrate's hit (17962), cast for a share of the Immolate tick its caster's script
    /// reads, which holds it as well.
    bool DamageTakesNoDoneBonus(uint32 spellId);

    /// Whether `spellId`, aimed at an enemy, starts no combat and shows no stealth all the same: the slow of a
    /// Fungal Growth (81281, 81288), the hidden aura a hunter's mark puts on its target (83676), Smoke Bomb's cloud
    /// (88611), Blackjack's Groggy at the end of a Sap (79124, 79126) and the combo point Honor Among Thieves puts on
    /// an enemy (51699).
    bool IsUnnoticed(uint32 spellId);

    /// Whether `spellId` lands and stays on a unit that is immune to its school: Smoke Bomb's cloud (88611), which
    /// only marks who stands in it, so that a paladin under Divine Shield shares the cloud with the others in it.
    bool PiercesSchoolImmunity(uint32 spellId);

    /// Whether a harmful hit of the spell draws its caster and its target into combat: not with the client's own
    /// attribute (SPELL_ATTR_EX3_NO_INITIAL_AGGRO), and not a spell that goes unnoticed (IsUnnoticed).
    bool DrawsIntoCombat(SpellEntry const& spell);

    /// Whether a harmful hit of the spell that the unit resists (or that misses it) draws the two into combat: whenever
    /// a hit would (DrawsIntoCombat), and for Mind Soothe (453), which pulls a creature that resists it although one that
    /// lands pulls nothing.
    bool ResistDrawsIntoCombat(SpellEntry const& spell);

    /// Whether the damage of `spellId` is a share of a hit that has already taken its target's damage-taken percents
    /// and resilience, and takes neither again; a melee-class one is not blocked either (UnitCombat::IsSpellBlocked).
    bool ShareTakesNoTakenStep(uint32 spellId);

    /// Whether the periodic damage of `spellId` holds its hit's damage-taken percents and resilience already: a share
    /// above, or the glyph's part of an Exorcism hit (879), whose direct hit takes both.
    bool TickTakesNoTakenStep(uint32 spellId);

    /// Whether the periodic damage of `spellId` was cut by resilience with the hit it is a share of: one above, Ignite
    /// (12654), or Frostfire Bolt's (44614) when the caster's glyph makes it (`glyphed`).
    bool TickMetResilience(uint32 spellId, bool glyphed);

    /// Whether a hit of `spellId` takes a player out of invisibility: Faerie Fire's debuff (91565).
    bool EndsInvisibility(uint32 spellId);

    /// Whether a melee-class hit of `spellId` rolls no miss, dodge or parry (UnitCombat::MeleeSpellHitResult answers a
    /// hit before any forced outcome is asked; block and crit roll as for any hit): the blow that casts it rolled them
    /// once for all of its hits. Raging Blow's two weapon hits, 96103 and 85384, whose blow 85288 is the cast that
    /// rolls, Hand of Light's hit (96172), which follows a hit of its parent that landed and is never dodged or
    /// parried, and Burning Blood (98957), which follows a landed attack.
    bool RollsNoAvoidance(uint32 spellId);

    /// Whether a critical strike of `spellId` does double damage though the spell is of the magic class, whose
    /// critical strikes otherwise do half as much again: Gargoyle Strike (51963).
    bool CriticalDoubles(uint32 spellId);

    /// Whether an aura of critical block chance (SPELL_AURA_MOD_BLOCK_CRIT_CHANCE) of `spellId` adds the excess of
    /// its holder's miss, dodge, parry and block chances above 100% to that chance (Combat::CriticalBlockChance):
    /// Shield Block (2565), whose effect 2 is the aura with base points 0 and whose text reads "if your total chance
    /// to block or avoid an attack exceeds 100%, your chance to critically block is increased by the excess" (patch
    /// 4.0.3a).
    bool ExcessToCriticalBlock(uint32 spellId);

    /// The spell at `index` of ExcessToCriticalBlock's table, by ascending id: 2565 at 0; 0 at any later index. A unit
    /// that holds any of them is found by asking the unit for each (UnitAuras::HasAura), without the aura headers.
    uint32 ExcessToCriticalBlockSpellAt(uint32 index);

    /// What SplitDamageCapEffect answers for a spell that has no cap.
    constexpr int32 NoSplitDamageCap = -1;

    /// The index of the effect of `spellId` whose base points are the share, in percent, of the aura's caster's maximum
    /// health that the spell's split-damage aura (SPELL_AURA_SPLIT_DAMAGE_PCT) may move to him before it ends:
    /// Hand of Sacrifice (6940) holds it at effect 1, an effect of no type, as its text reads "or until the caster has
    /// transferred $s2% of their maximum health". NoSplitDamageCap (-1) for every other spell, which has none.
    int32 SplitDamageCapEffect(uint32 spellId);

    /// Whether damage that the split-damage aura of `splitSpellId` moves to its caster takes off him an aura of dispel
    /// type `dispel` and mechanic `mechanic`: Hand of Sacrifice (6940) breaks a mage's Polymorph, in all its forms,
    /// magic where a shaman's Hex of the same mechanic is a curse.
    bool SplitDamageBreaks(uint32 splitSpellId, uint32 dispel, uint32 mechanic);

    /// The damage a split-damage holder has moved once `moved` more of it is moved to its caster: the word `word` plus
    /// `moved`, held to the most a word holds.
    int32 SplitDamageWord(int32 word, uint32 moved);

    /// Whether a split-damage holder that has moved `word` damage to its caster has reached its cap: the caster's
    /// maximum health `casterMaxHealth` times `percent` over 100 (the cap effect's base points). A word of 0 and a
    /// percent of 0 or less reach nothing.
    bool SplitDamageCapReached(int32 word, uint32 casterMaxHealth, int32 percent);

    /// Whether a unit hit of `hitId` takes off the stealth aura `stealthId`. Vanish's 3 s of better stealth (11327)
    /// outlast every hit but Faerie Fire's debuff (91565): in the retail 4.3.4 sniff (build 15595) damage and harmful
    /// effects do not break it. Every other stealth aura answers true.
    bool HitTakesStealth(uint32 stealthId, uint32 hitId);

    /// Whether two shapeshift forms stay on a unit together: Stealth and Shadow Dance, either way round. Every other
    /// pair answers false, so that a new form takes the old one off.
    bool FormsStandTogether(ShapeshiftForm one, ShapeshiftForm other);
}

#endif
