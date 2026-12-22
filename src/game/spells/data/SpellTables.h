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

#ifndef MANGOSSERVER_SPELLS_DATA_SPELLTABLES_H
#define MANGOSSERVER_SPELLS_DATA_SPELLTABLES_H

#include "Platform/Define.h"
#include "data/dbc/SharedDefines.h"
#include "spells/data/SpellMgr.h"

#include <cstddef>
#include <vector>

/**
 * @file SpellTables.h
 * @brief What the spell pipeline looks up by spell id: one named lookup per table, each table sorted by spell id in
 *        SpellTables.cpp.
 */

/// The most targets a spell's effect hits when the spell fixes it: `lo` when `lo` == `hi`, else a draw in [lo, hi].
struct SpellMaxTargetsRange
{
    uint32 lo;
    uint32 hi;
};

/// The most-targets range a generic spell fixes; NULL when it fixes none.
SpellMaxTargetsRange const* FindSpellMaxTargets(uint32 spellId);

/// Whether a generic spell's effect reaches as far as the instance visibility distance, whatever its own radius.
bool HasInstanceVisibilityRadius(uint32 spellId);

/// Whether a druid spell's effect, which has no radius of its own, takes the contact distance.
bool HasContactRadius(uint32 spellId);

/// Whether a modifier aura gets exactly one charge when it applies.
bool IsOneChargeModifierAura(uint32 spellId);

/// Whether a max-health percent aura sets its target's health to the new maximum when it changes.
bool IsHealthToMaxAura(uint32 spellId);

/// Whether an aura holder starts at the spell's maximum stack.
bool IsMaxStackAtCreateAura(uint32 spellId);

/// Whether a triggered overload spell ignores the cast time it carries from the spell that triggered it, or a triggered
/// copy whose scaling row repeats the cast time of the spell it copies.
bool IsOverloadIgnoringCastTime(uint32 spellId);

/// Whether a spell may target a player on a taxi flight.
bool MayTargetTaxiFlyer(uint32 spellId);

/// Whether the control effect of a spell also counts in the one shared diminishing-returns group besides its own group:
/// Deep Freeze (44572) and Ring of Frost's freeze (82691).
bool SharesDiminishingReturns(uint32 spellId);

/// Whether a spell's summon effect summons while its caster still holds the spell's aura from an earlier cast: Ring of
/// Frost (82676), whose second ring ends the first. Any other spell's summon is cancelled then.
bool SummonsPastOwnAura(uint32 spellId);

/// Whether a creature a spell summons shows the viewers friendly to its summoner a display of its own
/// (ViewerDisplayId): Ring of Frost's ring (44199).
bool HasViewerDisplay(uint32 creatureEntry);

/// The display a viewer is sent for a creature whose display field holds `display`: for a creature of
/// HasViewerDisplay, its friendly display when the viewer is friendly to its summoner (`friendlyToSummoner`), else
/// `display`; Ring of Frost's ring shows 38203 (the friendly ring) to the mage's friends and its own display (34997,
/// the hostile ring) to the rest. `display` for any other creature.
uint32 ViewerDisplayId(uint32 creatureEntry, uint32 display, bool friendlyToSummoner);

/// How many targets may carry `spellId` from one caster at a time; 0 when the spell has no such limit.
uint32 AuraTargetLimit(uint32 spellId);

/// Whether a cast of `spellId` that an aura triggered still starts procs as a cast of the unit it is cast for does:
/// the procs of that unit and of the units it hits. Ice Shards' Chilled (12484, 12485), Molten Armor's hit (34913),
/// Living Bomb's explosion (44461), Divine Touch's heal (63544), Piercing Chill's chill (83154) and the shaman's
/// overload copies of Lightning Bolt (45284) and Chain Lightning (45297), and the warrior's Bladestorm whirlwind
/// (50622), which Bladestorm's aura casts each second.
bool TriggeredCastStartsProcs(uint32 spellId);

/// Whether a cast of `castSpellId` that an aura triggered starts the procs of an aura whose Ex3 attributes are
/// `auraAttributesEx3`. Every aura answers for a cast TriggeredCastStartsProcs admits, except that Molten Armor's hit,
/// Ice Shards' Chilled and Piercing Chill's chill start only the auras that can proc from procs
/// (SPELL_ATTR_EX3_CAN_PROC_FROM_PROCS), at their hits and at their cast ends alike.
bool TriggeredCastStartsProcsOf(uint32 castSpellId, uint32 auraAttributesEx3);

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

/// The spells a proc casts for the rank of the aura or of the spell that procs it; 0 for a spell the table does not hold.
uint32 GetArcanePotencyProcSpell(uint32 rankSpellId);
uint32 GetRapidRecuperationProcSpell(uint32 rankSpellId);
uint32 GetBlessedRecoveryProcSpell(uint32 rankSpellId);
/// The hidden Arcane Potency aura that carries a buff's crit to Arcane Missiles' missiles and Blizzard's ticks:
/// 33421 for 57529, 33713 for 57531; 0 for any other spell.
uint32 GetArcanePotencyHiddenAura(uint32 buffSpellId);
/// The off-hand strike Threat of Thassarian adds to a death knight strike; 0 for any other spell.
uint32 GetThreatOfThassarianOffHandSpell(uint32 strikeSpellId);
/// The Holy Shock a Holy Shock heal comes from; 0 for any other spell.
uint32 GetHolyShockOfHeal(uint32 healSpellId);

/// Whether a spell is a rank of Blazing Speed.
bool IsBlazingSpeedRank(uint32 spellId);

/// Whether what a shield of `spellId` absorbs counts toward Incanter's Absorption: Mage Ward (543) and Mana Shield
/// (1463) alone.
bool CountsForIncantersAbsorption(uint32 spellId);

namespace Spells
{
    /// Where a hit spends a damage shield of `spellId` among the shields its target holds, lowest first: the shields
    /// the table names take their places in it, Divine Aegis (47753) at 0, and every other shield the place after
    /// them, where those keep the order they were applied in.
    uint32 AbsorbSpendOrder(uint32 spellId);

    /// Whether a heal of `spellId` takes none of its caster's healing-done bonus (Unit::SpellHealingBonusDone): the
    /// amount it was cast with heals, before the target's taken side and a crit. Glyph of Power Word: Shield's heal
    /// (56160), whose retail heals are a fifth of the shield and twice that on a crit, and Divine Touch's heal (63544),
    /// cast for a share of a Renew tick that already holds the done bonus.
    bool HealTakesNoDoneBonus(uint32 spellId);

    /// Whether a dispel of `spellId` whose effect value is 0 takes nothing (Spell::EffectDispel reads a 0 as 1 for every
    /// other spell): Cleanse Spirit (51886), whose second effect, the Magic dispel, holds 0 until Improved Cleanse
    /// Spirit (77130) adds one, and Shamanistic Rage (30823), whose third effect holds 0 until Glyph of Shamanistic
    /// Rage (63280) adds 100.
    bool ZeroDispelTakesNone(uint32 spellId);

    /// One unit a jump of Chain Heal may go to, as the pick reads it.
    struct ChainHealCandidate
    {
        uint32 health;              ///< its health
        uint32 maxHealth;           ///< its maximum health
        bool inGroup;               ///< it may be picked by group: the first target is not in his group, or it is of that group
        bool withinJump;            ///< it is within the jump radius of the unit the jump leaves
        bool inSight;               ///< it is in line of sight of that unit
        float distance;             ///< its distance from that unit, in yards
    };

    /// The index in `candidates` of the unit the next jump of Chain Heal takes, -1 for none: among those in his group
    /// (when the first target is in it), within the jump radius, in sight and not at full health, the one missing the
    /// most health (its maximum less its health); the nearer wins a tie.
    int ChainHealNextJump(std::vector<ChainHealCandidate> const& candidates);

    /// The yards a jump of the chain spell `spellId` reaches from the unit before it: 12.5 for Chain Heal (1064),
    /// CHAIN_SPELL_JUMP_RADIUS (10) for every other spell.
    float ChainJumpRadius(uint32 spellId);

    /// Whether an interrupt stops a cast of the given prevention type and attribute Ex7 word. The 4.3.4 client's test
    /// (CGUnit_C::ProcessCastNotInterruptible) shows a cast as interruptible when its prevention type holds the silence
    /// bit (0x1; the data also holds 3 and 7) or it holds Ex7 0x2000 (a cast it never shows with the shield), and reads
    /// no interrupt flag of the spell: neither does this.
    bool InterruptStopsCast(uint32 preventionType, uint32 attributesEx7);

    /// Whether a hit or tick of `spellId` takes none of its caster's damage-done bonus (Unit::SpellDamageBonusDone):
    /// the amount it was cast with deals, before the target's taken side and a crit. Improved Devouring Plague's hit
    /// (63675), cast for a share of the plague's tick, which already holds the caster's done bonus, and Conflagrate's
    /// hit (17962), cast for a share of the Immolate tick its caster's script reads, which holds it as well.
    bool DamageTakesNoDoneBonus(uint32 spellId);

    /// Whether a recast of the periodic damage `spellId` by the same caster rolls what the old one had not dealt into
    /// the new one (Aura holder replacement, as SPELL_ATTR_EX4_STACK_DOT_MODIFIER spells do): Deep Wounds' bleed (12721),
    /// whose attribute the client data lacks.
    bool RollsUnspentDamage(uint32 spellId);

    /// Whether a melee-class hit of `spellId` rolls no miss, dodge or parry (Unit::MeleeSpellHitResult answers a hit
    /// before any forced outcome is asked; block and crit roll as for any hit): the blow that casts it rolled them once
    /// for all of its hits. Raging Blow's two weapon hits, 96103 and 85384, whose blow 85288 is the cast that rolls,
    /// and Hand of Light's hit (96172), which follows a hit of its parent that landed and is never dodged or parried.
    bool RollsNoAvoidance(uint32 spellId);

    /// Whether the weapon subclass `itemSubclass` (ITEM_SUBCLASS_WEAPON_*) is one of the item subclasses of the mask
    /// `mask` (bit n for subclass n, as a spell's equipped item subclass holds it).
    bool ItemSubclassInMask(int32 mask, uint32 itemSubclass);

    /// Whether Titan's Grip (46917) lets a two-handed weapon of the subclass `itemSubclass` into one hand: the
    /// subclasses of its own weapon mask in the client data, the one-handed and two-handed axes, maces and swords, the
    /// fist weapons and the daggers. A polearm and a staff are two-handed weapons it does not hold; they take both
    /// hands as without it (Player::CanEquipItem).
    bool TitanGripHolds(uint32 itemSubclass);

    /// What a unit takes no aura state as: the aura states start at 1, so 0 stands for none.
    constexpr AuraState NoAuraState = AuraState(0);

    /// The aura state a holder of `spellId` sets on the unit that holds it, while any such holder stands
    /// (SpellAuraHolder::_AddSpellAuraHolder sets it, _RemoveSpellAuraHolder clears it once no other holder of a spell
    /// the table gives that state is left): AURA_STATE_CONFLAGRATE for Immolate (348) alone, the state Conflagrate's
    /// cast check reads on its target for the warlock's own holder (Unit::HasAuraStateForCaster); NoAuraState for every
    /// other spell, the Shadowflame damage over time (47960) and the NPC ranks of Immolate included; and
    /// AURA_STATE_WARRIOR_VICTORY_RUSH for the two Victorious holders (32216, 82368), and AURA_STATE_JUDGEMENT for
    /// every seal (the spells PaladinSpellSpecific answers SPELL_SEAL for: Judgement's cast check asks for it). The
    /// state the other classes' holders set stays with their family cases.
    AuraState HolderAuraState(uint32 spellId);

    /// Whether a holder of `spellId` sets no Enrage aura state on its unit (AURA_STATE_ENRAGE, which a holder whose
    /// dispel type is Enrage sets and Enraged Regeneration's cast needs) though its dispel type is Enrage: Vengeance's
    /// buff (76691), whose text reads "can be disabled by abilities which dispel Enrage, but does not activate Enraged
    /// Regeneration". A dispel still takes it off; the state a holder of any other Enrage spell sets is unchanged.
    bool SetsNoEnrageState(uint32 spellId);

    /// Whether an aura of critical block chance (SPELL_AURA_MOD_BLOCK_CRIT_CHANCE) of `spellId` adds the excess of
    /// its holder's miss, dodge, parry and block chances above 100% to that chance (Combat::CriticalBlockChance):
    /// Shield Block (2565), whose effect 2 is the aura with base points 0 and whose text reads "if your total chance
    /// to block or avoid an attack exceeds 100%, your chance to critically block is increased by the excess" (patch
    /// 4.0.3a).
    bool ExcessToCriticalBlock(uint32 spellId);

    /// The spell at `index` of ExcessToCriticalBlock's table, by ascending id: 2565 at 0; 0 at any later index. A unit
    /// that holds any of them is found by asking the unit for each (Unit::HasAura), without the aura headers.
    uint32 ExcessToCriticalBlockSpellAt(uint32 index);

    /// Whether a heal of `spellId` whose damage class is none acts as a spell heal, as HealRuleDamageClass takes it:
    ///  - it takes its caster's healing-done bonus (Unit::SpellHealingBonusDone): its spell power at its coefficient,
    ///    his healing-done percent and his spell modifiers;
    ///  - it takes the healed unit's taken bonuses (Unit::SpellHealingBonusTaken): its taken spell power and the
    ///    healing-received auras its caster put on the unit (Grace);
    ///  - it rolls its crit as a magic heal (Unit::IsSpellCrit): its caster's crit, the unit's crit-from-caster auras.
    /// Divine Hymn's heal (64844, coefficient 0.429 in the client's data) and Lightwell's Renew (7001), whose
    /// DefenseType is 0 while Grace's class mask names both and Holy Word: Serenity's names 64844, and Unleash Life's
    /// heal (73685, coefficient 0.201 in the client's data, DefenseType 0 while Resurgence's text names its crits and
    /// Nature's Blessing's mask names it) and Cleansing Waters' two heals (86958 and 86961, coefficients 0.282 and 0.141
    /// in the client's data, a crit named by Ancestral Healing's mask) alone; every other heal of damage class none
    /// does none of these.
    bool HealActsAsSpellHeal(uint32 spellId);

    /// The damage class the heal rules take a spell of `spellId` whose client damage class is `damageClass` as:
    /// SPELL_DAMAGE_CLASS_MAGIC for a class-none heal HealActsAsSpellHeal names, `damageClass` for any other spell.
    /// Unit::SpellHealingBonusDone, Unit::SpellHealingBonusTaken and Unit::IsSpellCrit switch on it.
    uint32 HealRuleDamageClass(uint32 spellId, uint32 damageClass);

    /// Whether a heal of `spellId` ignores the healed unit's healing-taken percent (SPELL_AURA_MOD_HEALING_PCT, read
    /// by Unit::SpellHealingBonusTaken). Echo of Light's heal over time (77489) alone, whose retail ticks keep their
    /// amount while Guardian Spirit's +60% is on the unit they heal.
    bool HealIgnoresTakenPercent(uint32 spellId);

    /// The speed, in yards a second, at which a jump of `spellId` moves where the retail spline shows one that the
    /// client's data lacks or differs from; 0 for a spell the table does not hold. Spell::EffectJump moves a jump the
    /// table names at this speed and every other jump as before. Heroic Leap (6544) and Leap of Faith's jump (92832):
    /// 50.
    float JumpSpeed(uint32 spellId);

    /// Whether a jump the table names flies the arc of natural gravity (Leap of Faith's, 92832), not the heights the
    /// spell's own effect names (Heroic Leap's, 6544); false for a spell the table does not hold.
    bool JumpFliesNaturalArc(uint32 spellId);

    /// Whether a jump the table names flies a constant bow about its chord, the floor height of the spell's own effect
    /// (EffectMiscValue / 10 yd), whatever its length and slope (Heroic Leap's, 6544: 2.5 yd, retail 19 of 19); false
    /// for a spell the table does not hold.
    bool JumpFliesFloorBow(uint32 spellId);

    /// The speed, in yards a second, at which a charge of `spellId` moves (Spell::EffectCharge); 0 for a spell the
    /// table does not hold, which moves at 24. Charge (100), Intercept (20252) and Intervene (3411): 28.
    float ChargeSpeed(uint32 spellId);

    /// Whether the pet a summon spell of `spellId` makes for a player takes the Assist stance (REACT_ASSIST) in place of
    /// Defensive, and starts its attack on the cast's unit target at once (Spell::DoSummonPet), for a newly made pet
    /// and for one loaded from its saved row; and whether the guardian such a spell makes takes the Assist stance in
    /// place of Aggressive (Spell::DoSummonGuardian) and starts its attack on what its summoner attacks or has
    /// selected (Spell::EffectSummonType). The Shadowfiend's summon (34433), which the client's data gives a target
    /// to attack and patch 4.2.0 gives the Assist stance, and the Retribution form of Guardian of Ancient Kings
    /// (86698), whose guardian patch 4.2.0 sets to Assist as well; the pet or guardian of any other summon keeps its
    /// stance.
    bool SummonedPetAssists(uint32 spellId);

    /// Whether the summon a spell of `spellId` makes stands in front of its caster when the spell is cast at the caster
    /// himself, whatever he attacks or has selected: the three forms of Guardian of Ancient Kings (86659, 86669,
    /// 86698), which the dispatch of Guardian of Ancient Kings (86150) casts at the paladin, and which retail puts
    /// about two yards in front of the paladin even when he has a victim. Spell::SetTargetMap reads it at the
    /// spell's "in front of the victim" and the three other points around the victim (targets 64 to 67): the caster
    /// is the point when the cast's unit target is the caster, and every other spell of those targets keeps its
    /// victim first.
    bool SummonsBeforeCaster(uint32 spellId);

    /// Whether `formId` and `lookId` are Shadowform (15473) and one of the looks it shows beside it, 107903 and Glyph of
    /// Shadow's 107904, in that order. The pair share an icon, which the generic no-stack rule reads as one aura
    /// replacing the other, and stand together on the priest (SpellMgr::IsNoStackSpellDueToSpell).
    bool IsShadowformWithItsLook(uint32 formId, uint32 lookId);

    /// Whether `secondaryId` is one of Jinx's secondary curses (85547, 86105), which Curse of the Elements spreads, and
    /// `costId` one of the cost auras (85539 to 85542) that Curse of Weakness puts on its target under Jinx, in that
    /// order. All six share an icon, which the generic no-stack rule reads as one aura replacing the other, and they
    /// stand together on one unit (SpellMgr::IsNoStackSpellDueToSpell).
    bool IsJinxSecondaryWithACostAura(uint32 secondaryId, uint32 costId);

    /// Whether `spellId` is one of the six scaling passives the warlock's demons carry (Warlock Pet Scaling 01 to 06 in
    /// the client's data): 34947, 34956, 34957, 34958, 61013 and 89953. The client's data lists them in the skill lines
    /// of the six demon families (188, 189, 204, 205, 207 and 761) and nowhere else, but their attributes lack the
    /// ability bit the family passives hold, so a family learns them by this table.
    bool PetScalingPassive(uint32 spellId);

    /// Whether a spell of `spellId` whose attributes are `attributes`, listed in the skill line of a creature family,
    /// is a passive the family learns: it holds the ability, passive and two further bits (SPELL_ATTR_ABILITY,
    /// SPELL_ATTR_PASSIVE, SPELL_ATTR_UNK7 and SPELL_ATTR_UNK8) the family passives hold, or PetScalingPassive names it.
    bool LearnedAsFamilyPassive(uint32 attributes, uint32 spellId);

    /// Whether `spellId` is one of the five Tamed Pet Passives of the warlock's demons: 18727 (Voidwalker), 18728 (Imp),
    /// 18729 (Succubus), 18730 (Felhunter) and 30147 (Felguard). Each carries the class mask of the warlock's Mastery, so
    /// that the owner's Master Demonologist (a spell modifier) adds to its done percent, and the demon, which reckons the
    /// amount of each such passive again as its owner's mastery changes (Pet::UpdateOwnerScaling), follows it.
    bool DemonMasteryPassive(uint32 spellId);

    /// Whether `spellId` is one of the warlock's banes: Bane of Doom (603), Bane of Agony (980) and Bane of Havoc (80240).
    /// The client's data gives the banes and the curses one dispel type (curse) and one family, and the text of each
    /// tells the two apart ("Only one Bane per Warlock can be active on any one target", "Only one Curse per Warlock"):
    /// GetSpellSpecific answers SPELL_BANE for these and SPELL_CURSE for every other warlock spell of the curse type, so a
    /// warlock holds one of each on a target.
    bool IsWarlockBane(uint32 spellId);

    /// What GetSpellSpecific answers for a spell of the warlock's family: SPELL_BANE for a bane (IsWarlockBane),
    /// SPELL_CURSE for every other spell of the family whose dispel type is curse in the client's data (the five curses of
    /// players and the creatures' curses), SPELL_WARLOCK_ARMOR for the spells the old armor test caught (the family mask
    /// 0x2000002000000000 or the bit 0x10 of its third word: Demon Armor 687, Fel Armor 28176 and what else the data gives
    /// the mask) and SPELL_UA_IMMOLATE for those the old test of Unstable Affliction and Immolate caught (the family mask
    /// 0x0000010000000004); SPELL_NORMAL for any other spell, which the generic rules of GetSpellSpecific then classify.
    SpellSpecific WarlockSpellSpecific(uint32 spellId);

    /// What the warlock's stacking rules say of two spells held on one unit.
    enum WarlockStacking
    {
        WARLOCK_STACKING_NONE = 0,                      ///< no rule of the table names the pair: the generic rules decide
        WARLOCK_STACKING_STACK = 1,                     ///< the two auras stand together (IsNoStackSpellDueToSpell is false)
        WARLOCK_STACKING_NO_STACK = 2                   ///< the later aura replaces the earlier (IsNoStackSpellDueToSpell is true)
    };

    /// The answer of the warlock's stacking rules for `spellId_1` and `spellId_2`, in either order. Of the spells of the
    /// warlock's family that can be held (a spell with an aura effect, not passive) it names the kinds that share an
    /// icon in the client's data: a Corruption stands with an Unstable Affliction and with a bane, an Unstable Affliction
    /// with a bane, a Shadowflame with a bane, and the auras of Metamorphosis with each other, but a Corruption does not
    /// stand with a Seed of Corruption; the Siphon Life DoTs of creatures stand with Drain Life; and two pairs the generic
    /// rule of one icon would make one replace the other stand: Aftermath's daze (18118) with its stun (85387) and Bane of
    /// Havoc (80240) with its tracker (85466).
    WarlockStacking WarlockStackingAnswer(uint32 spellId_1, uint32 spellId_2);

    /// What GetSpellSpecific answers for a spell of the mage's family: SPELL_MAGE_ARMOR for the armors (Mage, Frost, Molten
    /// and Ice Armor and the creatures' copies) and SPELL_MAGE_POLYMORPH for the polymorphs (the sheep, the turtle, the
    /// pig, the black cat, the rabbit, the penguin, the serpent, the turkeys); SPELL_NORMAL for any other spell, which the
    /// generic rules of GetSpellSpecific then classify.
    SpellSpecific MageSpellSpecific(uint32 spellId);

    /// Whether two spells held on one unit stand together by the mage's stacking rules, in either order: a Blizzard with a
    /// Chilled or Cone of Cold, a Living Bomb with an Ignite, a Fireball with a Pyroblast and an Arcane Brilliance or
    /// Intellect with Insight (18820). False for every other pair, a spell beside itself and two of one kind included.
    bool MageSpellsStack(uint32 spellId_1, uint32 spellId_2);

    /// What GetSpellSpecific answers for a spell of the priest's family: SPELL_WELL_FED for the foods' buff (Blessed
    /// Sunfruit 18125, Blessed Sunfruit Juice 18141, Alterac Spring Water 23697); SPELL_NORMAL for any other spell, which
    /// the generic rules of GetSpellSpecific then classify.
    SpellSpecific PriestSpellSpecific(uint32 spellId);

    /// Whether two spells held on one unit stand together by the priest's stacking rules, in either order: a Devouring
    /// Plague with a Chakra, a Starshards or a Holy Word with a Shadow Word: Pain, and a Dispersion with its mana
    /// regeneration (60069). False for every other pair, a spell beside itself and two of one kind included.
    bool PriestSpellsStack(uint32 spellId_1, uint32 spellId_2);

    /// What GetSpellSpecific answers for a spell of the shaman's family: SPELL_ELEMENTAL_SHIELD for the shields (Lightning,
    /// Water and Earth Shield, their damage spells, the free shield of the Ten Storms bonus and the creatures' copies);
    /// SPELL_NORMAL for any other spell, which the generic rules of GetSpellSpecific then classify.
    SpellSpecific ShamanSpellSpecific(uint32 spellId);

    /// What GetSpellSpecific answers for a spell of the paladin's family: SPELL_SEAL for the seals (Righteousness,
    /// Justice, Insight and Truth, and the creatures' Seal of Command, Mark of Light, Seals of Blood and the Protector
    /// of the Innocent heals), SPELL_BLESSING for the blessings, SPELL_HAND for the hands, SPELL_JUDGEMENT for the
    /// judgements and SPELL_AURA for the auras; SPELL_NORMAL for any other spell, which the generic rules of
    /// GetSpellSpecific then classify. The rows are what the old tests of the family's case caught in the client's
    /// data, and Seal of Justice, which they missed (its family mask bit is outside the seals'): a paladin holds one
    /// seal, whichever it is.
    SpellSpecific PaladinSpellSpecific(uint32 spellId);

    /// Whether two spells held on one unit stand together by the shaman's stacking rules, in either order: two Ghost Wolf
    /// auras (the form, its speed floor, a creature's transform and its speed aura) and a Bloodlust (2825) beside a
    /// warrior's Bloodthirst aura (23885). False for every other pair, a spell beside itself included.
    bool ShamanSpellsStack(uint32 spellId_1, uint32 spellId_2);

    /// Whether two spells held on one unit stand together by the warrior's stacking rules, in either order: a Hamstring
    /// (1715, 24428) with Improved Hamstring's root (23694), a Rend (772, 84939, 94009, the Gushing Wounds 84124 and
    /// 84154) with a Deep Wounds (12721, 43104), and Defensive Stance (71) with an Armor scroll (8091, 8094, 8095,
    /// 9234, 12175, 33079, 43196, 58452, 58453, 89344). False for every other pair, a spell beside itself included.
    bool WarriorSpellsStack(uint32 spellId_1, uint32 spellId_2);

    /// Whether two spells held on one unit stand together by the paladin's stacking rules, in either order:
    /// Retribution Aura (7294) with Retribution Aura Overflow (63531), the placeholder another paladin's aura casts
    /// beside itself as a party area aura; both carry icon 555 in the 4.3.4 client data, so the generic rule of one
    /// icon would take the Retribution Aura off; and Avenging Wrath (31884) with Sanctified Wrath's aura (57318), which
    /// share icon 2168: the aura is cast at Avenging Wrath's apply, and the rule of one icon would take Avenging Wrath
    /// off while its own holder is being applied; and any pair that holds Divine Purpose's aura (90174), whose icon 502
    /// dozens of item and creature auras share: the generic rule of one icon skips a pair whose first effects hold a
    /// modifier, which 90174's does, so for those auras the pair is the rule written out where no data of the other
    /// aura can change it. It also changes one pair: the rule of equal effects within a family (the same effect, aura
    /// and misc value at each index) would take Saint's Vigor (105742, paladin, one aura 108 of misc 14 like 90174's)
    /// off 90174 or 90174 off it; the two are different buffs and stand together. False for every other pair, a spell
    /// beside itself included.
    bool PaladinSpellsStack(uint32 spellId_1, uint32 spellId_2);

    /// Whether two spells held on one unit exclude each other as warrior stances, in either order: true for two
    /// different ids of the nine stances (the players' Battle, Defensive and Berserker Stance 2457, 71 and 2458, the
    /// three of a Black Temple creature 41099, 41100 and 41101, and the three of Bjarngrim 53790, 53791 and 53792),
    /// false for a stance beside itself and for every other pair.
    bool WarriorStancesExclude(uint32 spellId_1, uint32 spellId_2);

    /// The mechanics a spell's mechanic immunity mask effect (SPELL_AURA_MECHANIC_IMMUNITY_MASK) makes its holder immune
    /// to, given the mask `dataMask` the effect holds in the client data: Bladestorm's (46924) 1733 without the disarm
    /// bit (mechanic 3), as its 4.3.4 text reads "cannot be stopped unless killed or disarmed"; the data's own mask for
    /// every other spell. The aura's modifier and the cast check of a caster holding the spell both read it.
    uint32 ImmunityMaskOf(uint32 spellId, uint32 dataMask);

    /// The diminishing-returns group the table names for a spell, DIMINISHING_NONE for any other: Dragon's Breath (31661,
    /// 35250, 37289) and Glyph of Dragon's Breath (56373), Shackle Undead (9484, 40135) and Glyph of Shackle Undead
    /// (57986) are the disorient group.
    DiminishingGroup DiminishingGroupOf(uint32 spellId);

    /// Whether a cast of `spellId` that an aura triggered, or that an item cast, starts procs as a cast of the unit does
    /// though its own flags say it cannot: Arcane Missiles' ticks and Blizzard's, Clearcasting's triggers and Replenish
    /// Mana from a mana gem, and the priest's Mind Flay (15407), Pain and Suffering (47581), Penance's bolts and Holy
    /// Word: Serenity, with the creatures' Mind Flays, Mind Sears and beams (not the player's Mind Sear tick, 49821).
    /// Not TriggeredCastStartsProcs, which is read only for casts that carry no item.
    bool TriggeredOrItemCastStartsProcs(uint32 spellId);

    /// Whether a demon's `spellId` starts with its autocast on when no saved state names one: Shadow Bite (54049), Spell
    /// Lock (19647), Torment (3716), Blood Pact (6307), Fel Intelligence (54424) and Legion Strike (30213). The rule the
    /// other pet spells follow (PetSpellAutocastDefault: harmful, damaging, no cooldown) leaves all six off, for Shadow
    /// Bite, Spell Lock, Torment and Legion Strike carry a cooldown and Blood Pact and Fel Intelligence are no damage;
    /// Legion Strike shares the Basic Attack subtext of Torment and Shadow Bite; the retail 4.3.4 sniff (build
    /// 15595, 2012-05-28) shows the demons casting Shadow Bite every 6.4 s and Blood Pact and Fel Intelligence on
    /// themselves, with Spell Lock's casts 24 s apart. Devour Magic (19505) stays off.
    bool DemonAutocastsByDefault(uint32 spellId);

    /// Whether the duration of `spellId` is a duration for each Holy Power the cast spent (Unit::CalculateAuraDuration
    /// multiplies it by Spell::GetUsedHolyPower): Inquisition (84963), 4 s for each of the 1 to 3 Holy Power spent. The
    /// duration of every other spell is its own.
    bool LastsPerHolyPower(uint32 spellId);

    /// What SplitDamageCapEffect answers for a spell that has no cap.
    constexpr int32 NoSplitDamageCap = -1;

    /// The index of the effect of `spellId` whose base points are the share, in percent, of the aura's caster's maximum
    /// health that the spell's split-damage aura (SPELL_AURA_SPLIT_DAMAGE_PCT) may move to him before it ends:
    /// Hand of Sacrifice (6940) holds it at effect 1, an effect of no type, as its text reads "or until the caster has
    /// transferred $s2% of their maximum health". NoSplitDamageCap (-1) for every other spell, which has none.
    int32 SplitDamageCapEffect(uint32 spellId);

    /// The damage a split-damage holder has moved once `moved` more of it is moved to its caster: the word `word` plus
    /// `moved`, held to the most a word holds.
    int32 SplitDamageWord(int32 word, uint32 moved);

    /// Whether a split-damage holder that has moved `word` damage to its caster has reached its cap: the caster's
    /// maximum health `casterMaxHealth` times `percent` over 100 (the cap effect's base points). A word of 0 and a
    /// percent of 0 or less reach nothing.
    bool SplitDamageCapReached(int32 word, uint32 casterMaxHealth, int32 percent);

    /// Whether the creature a charm spell (a mind control aura, Aura::HandleModCharm) puts under a player's control
    /// takes the pet's AI, the one that obeys the pet bar's stance and command buttons (CreatureAISelector), instead of
    /// its own: Enslave Demon (1098). Its demon is a creature of the world, whose own AI ignores the bar, so that the
    /// Passive button held it no more than the Stay one did. Any other charm (Mind Control 605, Charm Beast 21835)
    /// keeps the creature's own AI.
    bool CharmRunsPetAI(uint32 spellId);

    /// The charm spell at `index` of CharmRunsPetAI's table, by ascending id: 1098 at 0; 0 at any later index.
    uint32 PetBarCharmAt(uint32 index);

    /// The most a unit's exclusive resistance auras (aura 143, Aura::HandleAuraModResistanceExclusive) give it in one
    /// school: the highest of their `count` positive `amounts`, 0 when none is positive. Only the highest counts, so a
    /// racial resistance, Mark of the Wild and Shadow Protection never add up; a negative amount is no buff and holds
    /// no place in it.
    int32 HighestExclusive(int32 const* amounts, std::size_t count);

    /// What an exclusive resistance effect of `amount` changes in what a unit carries of its school when it is applied
    /// (`apply`) or taken off, beside `others`, the `count` amounts of the unit's other aura-143 effects on the school:
    /// the difference of HighestExclusive with and without it (the whole of `amount` while it is the highest, the
    /// part by which it passes the next one, 0 under another one), taken off the other way on removal. A negative or
    /// empty amount carries in full: +`amount` on apply, -`amount` on removal.
    int32 ExclusiveChange(int32 const* others, std::size_t count, int32 amount, bool apply);

    /// Whether two spells held on one unit are the one stat buff from two of its sources, in either order: a
    /// Blessing of Kings aura (79062 the single, 79063 the raid), a Mark of the Wild aura (79060, 79061) and Embrace
    /// of the Shale Spider (90363). The later replaces the earlier (SpellMgr::IsNoStackSpellDueToSpell). False for
    /// every other pair, two of one source and a spell beside itself included.
    bool SameStatRaidBuff(uint32 spellId_1, uint32 spellId_2);

    /// The auras of the one stat buff's other sources (SameStatRaidBuff's partners of `spellId`), written to
    /// `partners`; their count, 0 for a spell that is none of the three sources.
    uint32 StatRaidBuffPartners(uint32 spellId, uint32 (&partners)[4]);

    /// Whether `spellId` is the raid aura of a raid stat buff, the aura a raid buff's dummy effect makes the caster
    /// cast on himself (RaidBuffTable's raidSpellId): Power Word: Fortitude 79105, Shadow Protection 79107, Mark of the
    /// Wild 79061, Arcane Brilliance 79058, Dalaran Brilliance 79038, Blessing of Might 79102 and Blessing of Kings
    /// 79063. Its target fill (UNIT_CASTER_AREA_RAID) takes the raid's players and no pets.
    bool IsRaidStatBuffAura(uint32 spellId);

    /// The longest `spellId` holds a player, in milliseconds, in place of the 8 s limit a duration-limited diminishing
    /// returns group gives by default (GetDiminishingReturnsLimitDuration reads it first): Repentance (20066) 6000, as
    /// the retail 4.3.4 sniff (build 15595, 2012-05-28) shows it on players, 9 of 9 casts at 6,000 ms. 0 for every
    /// other spell, which has no limit of its own in this table.
    int32 PvpDurationLimitMs(uint32 spellId);
}

/// The lockout a haste spell puts on each unit it hastes: Temporal Displacement 80354 for Time Warp 80353, Sated 57724
/// for Bloodlust 2825, Exhaustion 57723 for Heroism 32182, Insanity 95809 for Ancient Hysteria 90355; 0 otherwise.
uint32 LustLockoutOf(uint32 spellId);

/// The haste spell at `index` of LustLockoutOf's table, by ascending id: 2825, 32182, 80353 and 90355 at 0 to 3; 0 at
/// any later index.
uint32 LustSpellAt(uint32 index);

/// Whether `spellId` is the lockout of a haste spell of LustLockoutOf's table: 57724, 57723, 80354 or 95809.
bool IsLustLockout(uint32 spellId);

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
};

/// The death-prevention row of `spellId`; NULL when the spell has none.
DeathPreventionRow const* DeathPreventionFor(uint32 spellId);

/// The damage and the heal a spell casts on an enemy or a friend in its place.
struct SpellHurtHeal
{
    uint32 hurt;
    uint32 heal;
};

/// Penance's and Holy Shock's damage and heal spells; NULL for any other spell.
SpellHurtHeal const* FindPenanceSpells(uint32 spellId);
SpellHurtHeal const* FindHolyShockSpells(uint32 spellId);

/// The spell a spell casts for its effect; 0 for a spell the table does not hold.
uint32 GetStarfallStarSpell(uint32 spellId);
uint32 GetDisengageSpell(uint32 spellId);
uint32 GetWyvernStingDotSpell(uint32 spellId);
/// The area a spell's SPELL_FAILED_REQUIRES_AREA names; 0 for a spell the table does not hold.
uint32 GetSpellRequiredAreaId(uint32 spellId);

/// Whether a spell's dummy effect, script effect or aura of the named kind is positive, or negative, whatever its
/// targets and attributes say; false for a spell the table does not hold.
bool HasPositiveDummyEffect(uint32 spellId);
bool HasNegativeDummyEffect(uint32 spellId);
bool HasPositiveScriptEffect(uint32 spellId);
bool HasPositiveDummyAura(uint32 spellId);
bool HasNegativeDummyAura(uint32 spellId);
bool HasPositivePacifySilenceAura(uint32 spellId);
bool HasNegativeTransformAura(uint32 spellId);
bool HasPositiveScaleAura(uint32 spellId);
bool HasNegativeScaleAura(uint32 spellId);
bool HasPositiveMeleeHasteAura(uint32 spellId);
bool HasNegativeForceReactionAura(uint32 spellId);
bool HasNegativePhaseAura(uint32 spellId);

struct SpellEntry;

/// The marker a speed buff puts on its holder for as long as it lasts, which the client names as the aura that
/// excludes the caster from such a buff: Run Speed Marker 96223.
uint32 SpeedBuffMarker();

/// Whether `spell`'s aura restrictions exclude the caster on the speed-buff marker (its SpellAuraRestrictions row's
/// ExcludeCasterAuraSpell is SpeedBuffMarker()), so the buff carries it. A spell with no restrictions row answers
/// false, but for Body and Soul's second rank (65081), which retail marks though its data names no marker.
bool CarriesSpeedBuffMarker(SpellEntry const& spell);

#endif
