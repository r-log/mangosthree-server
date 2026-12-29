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

#ifndef MANGOSSERVER_SPELLS_DATA_TABLES_STACKINGTABLES_H
#define MANGOSSERVER_SPELLS_DATA_TABLES_STACKINGTABLES_H

#include "Platform/Define.h"
#include "spells/data/SpellMgr.h"

/**
 * @file StackingTables.h
 * @brief How auras stack: the spell-specific kinds of each class, the pairs that stand together or replace each
 *        other, the warrior stances and the raid stat buffs.
 */

namespace Spells
{
    /// Whether `formId` and `lookId` are Shadowform (15473) and one of the looks it shows beside it, 107903 and Glyph of
    /// Shadow's 107904, in that order. The pair share an icon, which the generic no-stack rule reads as one aura
    /// replacing the other, and stand together on the priest (SpellMgr::IsNoStackSpellDueToSpell).
    bool IsShadowformWithItsLook(uint32 formId, uint32 lookId);

    /// Whether `secondaryId` is one of Jinx's secondary curses (85547, 86105), which Curse of the Elements spreads, and
    /// `costId` one of the cost auras (85539 to 85542) that Curse of Weakness puts on its target under Jinx, in that
    /// order. All six share an icon, which the generic no-stack rule reads as one aura replacing the other, and they
    /// stand together on one unit (SpellMgr::IsNoStackSpellDueToSpell).
    bool IsJinxSecondaryWithACostAura(uint32 secondaryId, uint32 costId);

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
    /// Havoc (80240) with its tracker (85466). Backdraft, Empowered Imp, Backlash, Shadow Trance and Demonic Rebirth, which cut the casting
    /// time of the warlock's next spells by one same effect, stand with each other; two ranks of Backdraft do not.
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

    /// What GetSpellSpecific answers for a spell of the hunter's family: SPELL_STING for the poisons (Serpent Sting,
    /// Wyvern Sting and the creatures' copies), SPELL_ASPECT for the five aspects; SPELL_NORMAL for any other spell,
    /// which the generic rules of GetSpellSpecific then classify.
    SpellSpecific HunterSpellSpecific(uint32 spellId);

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
    /// Justice, Insight and Truth, and the creatures' Seal of Command, Mark of Light and Seals of Blood),
    /// SPELL_BLESSING for the blessings, SPELL_HAND for the hands, SPELL_JUDGEMENT for the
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
    /// off 90174 or 90174 off it; the two are different buffs and stand together; and any two of Beacon of Light's three
    /// spells (53563, 53651, 53652), icon 3032, the same spell twice included; and the spells of icon 1487 that the
    /// paladin's Concentration Aura (19746) holds beside itself: Improved Concentration Aura (63510) and Aura Mastery's
    /// immunity aura (64364) with it and with each other. (The three passive item auras of that icon, 27733, 30515 and
    /// 30519, need no pair: a passive spell and an active one stand together, and a passive spell is removed only by a
    /// rank of itself.) And Exorcism's damage over time (879) with Denounce (85509), icon 292; and Divine Guardian
    /// (70940) with Power Word: Barrier's ward (81782) and with the healing of the barrier's glyph (90785), icon 3837;
    /// and Devotion Aura (465) with Improved Devotion Aura's area aura (63514), icon 291; Seal of Truth (31801) with
    /// Censure (31803) and two Censures, icon 2292; and Band of the Eternal Champion (35081) with a creature's Seal of
    /// Command (33127), icon 561.
    /// False for every other pair, any other spell beside itself included.
    bool PaladinSpellsStack(uint32 spellId_1, uint32 spellId_2);

    /// Whether `spellId` is an aura that stands beside every other aura of its icon
    /// (SpellMgr::IsNoStackSpellDueToSpell):
    /// Unholy Frenzy (49016), Vampiric Blood (55233), Stoneclaw Totem's absorb (55277), Earthquake (61882), Healing
    /// Rain (73920), Vengeance (76691), the stuns and dazes of icon 15 (7922, 20253, 22703, 61391, 91797), Solar Beam's silence (81261), Burning Blood (98957) and
    /// Vampiric Brood (105588), a hunter's traps, slows and Camouflage watch (80326) and some of his pets' auras among
    /// them; the list says why for each.
    bool StandsBesideIconMates(uint32 spellId);

    /// Whether the two are different effects that only share an icon, in either order, and stand together
    /// (SpellMgr::IsNoStackSpellDueToSpell): the Archangel marker and Blessed Recovery; Spell Warding and the tier 8
    /// healer's Disciplined Power; Power Word: Barrier's ward and Divine Guardian; the two Soulburn marks; Flame Orb's
    /// visual and its snare; Entrapment's roots and Entangling Roots; Eclipse (Lunar) and a Gravity Well's auras; and the
    /// pairs the 4.3.4 sniffs hold on one unit (Cone of Cold and its improved freeze, Frostfire Bolt and Permafrost and
    /// the others the list names).
    bool UnrelatedIconMates(uint32 spellId_1, uint32 spellId_2);

    /// The raid buff or debuff that `spellId` is one class's way of giving, or 0: of one group's auras of one aura type
    /// on a unit only the strongest counts, and all of them stay on it (spells/auras/RaidEffects.h). The groups are
    /// melee and ranged attack speed, attack power percent, armor percent, physical damage done percent, magic
    /// resistance, the raid's damage done percent and the melee and ranged haste of Bloodlust, its like and Unholy
    /// Frenzy (aura 192; no other haste is in a group).
    uint32 RaidEffectGroup(uint32 spellId);

    /// Whether two spells share one slot of their caster on a unit, in either order: Moonfire (8921) and Sunfire
    /// (93402), Lifebloom (33763) and the Tree of Life's (94447), Rejuvenation (774) and the tier 10 set's jumped one
    /// (70691), every two of Serpent Sting (1978) and Serpent Spread's stings (88453, 88466), and a Corruption with a
    /// Seed of Corruption (27243), and Pyroblast (11366) with Pyroblast! (92315). His own takes the other off and another caster's stays
    /// (UnitAuras::RemoveNoStackAurasDueToAuraHolder). False for every other pair, a spell beside itself included.
    bool SharesCastersSlot(uint32 spellId_1, uint32 spellId_2);

    /// Whether each caster's auras of `spell` stand on a unit beside another caster's, whatever they do: the client's
    /// data says so (SPELL_ATTR_EX3_STACK_PER_CASTER, on 136 spells: Renew, Rejuvenation, Serpent Sting, Haunt and
    /// Colossus Smash among them), or the spell is one of five without that attribute: Divine Aegis (47753), Frost
    /// Fever (55095), whose slow counts once (OtherCastersHolderCarries, SpellAuraPeriodic.cpp), Necrotic Strike
    /// (73975) and Serpent Spread's two stings (88453, 88466); and Retribution Aura Overflow (63531), whose percent
    /// comes from the casting paladin's Communion.
    bool StandsPerCaster(SpellEntry const& spell);

    /// Whether an aura of `auraType` stands on a unit beside the same spell's aura from another caster: damage, healing
    /// and drains over time, the auras that only mark a unit, vehicle control and linked auras. A spell all of whose
    /// auras are of these types stands per caster without the attribute (Rend, Deep Wounds, Death and Decay).
    bool AuraStandsPerCaster(uint32 auraType);

    /// Whether the holders of `spellId` and of the others this names add one damage-taken percent to their unit, the
    /// highest of them: the physical vulnerability debuffs, Savage Combat's (58683, 58684, one for each rogue), Brittle
    /// Bones', Blood Frenzy's, Ravage and Acid Spit.
    bool TakenPercentCountsOnce(uint32 spellId);

    /// Whether effect `eff` of the raid area aura `spellId` is put on a unit for each caster: what it does is a
    /// script's, for its own caster. Honor Among Thieves' dummy (51698, 51700, 51701, effect 0); its 5% crit is
    /// given once. And both effects of Retribution Aura Overflow (63531), each paladin's with his own amount.
    bool PulseStandsPerCaster(uint32 spellId, SpellEffectIndex eff);

    /// Whether two spells held on one unit are a death knight pair that stands together, in either order: two spells
    /// of one icon that the icon rule would take one off the other. Path of Frost (3714) and the safe fall its glyph
    /// adds (93061), Lichborne (49039) and 50397, Pillar of Frost (51271) and the glyph's 90259, Blood Presence
    /// (48263), 61261 and 63611 among themselves, Unholy Presence (48265) and 63622, Frost Presence (48266) and 63621,
    /// Chains of Ice (45524) and a Chilblains root (96293, 96294), Blood Shield (77535) and Dark Succor (101568),
    /// Dancing Rune Weapon (49028) and its parry (81256). False for every other pair, the two roots and a
    /// spell beside itself included.
    bool DeathKnightSpellsStack(uint32 spellId_1, uint32 spellId_2);

    /// Whether two spells held on one unit exclude each other as warrior stances, in either order: true for two
    /// different ids of the nine stances (the players' Battle, Defensive and Berserker Stance 2457, 71 and 2458, the
    /// three of a Black Temple creature 41099, 41100 and 41101, and the three of Bjarngrim 53790, 53791 and 53792),
    /// false for a stance beside itself and for every other pair.
    bool WarriorStancesExclude(uint32 spellId_1, uint32 spellId_2);

    /// Whether two spells held on one unit are the one stat buff from two of its sources, in either order: a
    /// Blessing of Kings aura (79062 the single, 79063 the raid), a Mark of the Wild aura (79060, 79061), Embrace of
    /// the Shale Spider (90363) and the drums' Blessing of Forgotten Kings (72586). The later replaces the earlier (SpellMgr::IsNoStackSpellDueToSpell). False for
    /// every other pair, two of one source and a spell beside itself included.
    bool SameStatRaidBuff(uint32 spellId_1, uint32 spellId_2);

    /// The auras of the one stat buff's other sources (SameStatRaidBuff's partners of `spellId`), written to
    /// `partners`; their count, 0 for a spell that is no source. Forgotten Kings, the weaker 4%, is never a partner.
    uint32 StatRaidBuffPartners(uint32 spellId, uint32 (&partners)[4]);

    /// Whether `spellId` gives the raid its 5% spell haste: Wrath of Air (2895), Moonkin Aura (24907) or Mind
    /// Quickening (49868). A unit that holds several takes the haste once (Aura::HandleModCastingSpeed): all three are
    /// passive area auras, which the icon and family rules of two holders never compare.
    bool IsRaidSpellHaste(uint32 spellId);

    /// Whether the two are the single-target and the raid aura of one row of RaidBuffTable (Power Word: Fortitude,
    /// Shadow Protection, Mark of the Wild, Arcane and Dalaran Brilliance, Blessing of Might and of Kings), in either
    /// order; false for a spell with itself. The later of the two replaces the earlier on a unit, whoever cast it.
    bool SameRaidBuffForms(uint32 spellId_1, uint32 spellId_2);

    /// Whether `spellId` is one of the debuffs whose aura raises the magic damage its target takes by 8%; of all on one
    /// target only the highest counts.
    bool IsMagicVulnerability(uint32 spellId);

    /// The percent a debuff of that group gives though it has no aura for it: Ebon Plague's second effect holds the
    /// number and triggers a spell the client's data lacks. 0 for any other spell.
    int32 MagicVulnerabilityWithoutAura(SpellEntry const& spell);

    /// The percent by which the spell raises the bleed damage its target takes (aura 255 of mechanic 15); 0 for none.
    /// Of two different spells that give one, a target holds one (SpellMgr::IsNoStackSpellDueToSpell), and a weaker
    /// one does not replace a stronger (UnitAuras::RemoveNoStackAurasDueToAuraHolder).
    int32 BleedVulnerability(SpellEntry const& spell);

    /// Whether two spells held on one unit are a druid's pair that stands together, in either order, though a later
    /// no-stack rule would part them: Leader of the Pack (24932) beside a Scroll of Stamina's aura, Omen of Clarity
    /// (16864) beside Blood Frenzy (16952, 16954) or the tier 4 set's 37306 and 37311, Survival Instincts (61336) and
    /// 50322, Savage Roar (52610, 62071) with each other and itself, its glyph (63055) with itself, Innervate (29166,
    /// 54833) with each other and itself, 49307 and Glyph of Innervate (54832) with each other and itself, and the two
    /// Dragonmaw Illusions (40216, 42016). False for every other pair.
    bool DruidSpellsStack(uint32 spellId_1, uint32 spellId_2);
}

#endif
