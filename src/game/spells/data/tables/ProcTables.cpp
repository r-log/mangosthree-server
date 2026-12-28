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

#include "spells/data/tables/ProcTables.h"
#include "spells/data/tables/TableSupport.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/data/SpellMgr.h"
#include "data/dbc/SharedDefines.h"

namespace
{
    /// The spells whose cast an aura triggered starts the procs of the unit it is cast for and of the units it hits, as
    /// a cast of that unit's own does.
    constexpr uint32 PROC_STARTING_TRIGGERED_CASTS[] =
    {
        5857,   // Hellfire's tick, cast by the channel's aura at each unit around the warlock
        12484,  // Chilled, cast by Ice Shards' first rank at each unit the mage's Blizzard hits
        12485,  // Chilled, cast by Ice Shards' second rank at each unit the mage's Blizzard hits
        27285,  // Seed of Corruption's detonation, cast by the warlock once the seeded unit has taken the Seed's damage
        34913,  // Molten Armor's hit, cast by the armor's aura at the unit that struck the mage
        42223,  // Rain of Fire's tick, cast by the channel's aura at each unit in its area
        44461,  // Living Bomb's explosion, cast for the mage by the bomb's aura when it runs out
        45284,  // Lightning Bolt's overload copy, cast by the Mastery aura at the target of the shaman's Lightning Bolt
        45297,  // Chain Lightning's overload copy, cast by the Mastery aura at each target of the shaman's Chain Lightning
        50622,  // Bladestorm's whirlwind, cast by its aura each second at the warrior's own place
        63544,  // Divine Touch's heal, cast by the talent's aura at the target of the priest's Renew
        63675,  // Improved Devouring Plague's hit, cast by the talent's aura at the target of the priest's Devouring Plague
        64844,  // Divine Hymn's heal, cast by the channel's aura: the era wiki (June 2011) names it among Echo of Light's
                // heals, and a critical one gives Divine Aegis
        76858,  // Opportunity Strike, Strikes of Opportunity's strike, a melee attack of his own; the retail 4.3.4
                // sniff shows Sudden Death after it
        80861,  // Fury Swipes' strike, cast by the talent's aura at the unit the druid's white hit struck
        83154,  // Piercing Chill's chill, cast by the talent's aura at the target of a Frostbolt crit
        86392,  // Main Gauche's strike, the rogue's mastery, a melee attack of his own
        87188,  // Enlightened Judgements' heal, first rank, cast by the talent's aura for the paladin
        87189,  // Enlightened Judgements' heal, second rank, cast by the talent's aura for the paladin
        94286,  // Protector of the Innocent's heal, first rank, cast by the talent's aura for the paladin
        94288,  // Protector of the Innocent's heal, second rank, cast by the talent's aura for the paladin
        94289,  // Protector of the Innocent's heal, third rank, cast by the talent's aura for the paladin
    };

    /// The spells of PROC_STARTING_TRIGGERED_CASTS that start only the procs of auras that can proc from procs.
    constexpr uint32 PROC_STARTING_CASTS_FOR_PROC_PERMITTED_AURAS[] =
    {
        12484,  // Ice Shards' Chilled, first rank
        12485,  // Ice Shards' Chilled, second rank
        34913,  // Molten Armor's hit
        80861,  // Fury Swipes' strike
        83154,  // Piercing Chill's chill
        87188,  // Enlightened Judgements' heal, first rank
        87189,  // Enlightened Judgements' heal, second rank
        94286,  // Protector of the Innocent's heal, first rank
        94288,  // Protector of the Innocent's heal, second rank
        94289,  // Protector of the Innocent's heal, third rank
    };

    constexpr SpellAnswer ARCANE_POTENCY[] =
    {
        { 31571, 57529 },
        { 31572, 57531 },
    };

    /// Arcane Potency's buffs and, for each, the hidden aura that Arcane Missiles' or Blizzard's launch casts on the
    /// mage, whose crit chance names Arcane Missiles' missiles and Blizzard's ticks.
    constexpr SpellAnswer ARCANE_POTENCY_HIDDEN[] =
    {
        { 57529, 33421 },
        { 57531, 33713 },
    };

    constexpr SpellAnswer BLESSED_RECOVERY[] =
    {
        { 27811, 27813 },
        { 27815, 27817 },
        { 27816, 27818 },
    };

    static_assert(SortedBySpellId(PROC_STARTING_TRIGGERED_CASTS), "proc-starting triggered cast ids are sorted, each once");

    static_assert(SortedBySpellId(PROC_STARTING_CASTS_FOR_PROC_PERMITTED_AURAS),
                  "proc-permitted-aura cast ids are sorted, each once");

    static_assert(SortedBySpellId(ARCANE_POTENCY), "Arcane Potency rows are sorted, each once");

    static_assert(SortedBySpellId(ARCANE_POTENCY_HIDDEN), "Arcane Potency hidden aura rows are sorted, each once");

    static_assert(SortedBySpellId(BLESSED_RECOVERY), "Blessed Recovery rows are sorted, each once");

    /// The spells the old exceptions of the mage's family in the trigger system let start procs when an aura triggered
    /// their cast or an item cast them: Arcane Missiles and Blizzard (the mask 0x200080: the ids of trigger-a),
    /// Clearcasting's triggers (the mask 0x200000000 or the third word 0x8, and the family's other spells of those
    /// bits: trigger-b) and Replenish Mana (the mask 0x10000000000, cast from a mana gem: replenish). Written once
    /// each, as the union of the three. The priest's are Mind Flay (15407), Pain and Suffering (47581), Penance's bolts
    /// (47666, 47750, 47757) and Holy Word: Serenity (88684) (the masks 0x1800000800000 and, in the third word, 0x40),
    /// with the creatures' Mind Flays, Mind Sears and beams the two masks match; the player's Mind Sear tick (49821) is
    /// not one. The paladin's are the Judgements (20187, 20271, 31804, 32778, 41461, 41467, 53733, 54158, 57774,
    /// 85064), Holy Shock with its damage and heal (20473, 25912, 25914) and the creatures' (32771, 36340, 38921),
    /// Consecration's tick (81297) and a set bonus (26135): 18 of the 19 spells of the paladin family the mask
    /// 0x0001000900B80400 matches. The 19th, Judgements of the Just's slow (68055), is left out: its talent casts it
    /// for a Judgement that landed, and that cast starts no procs. The hunter's are Concussive Shot (5116), Ice Trap
    /// (13810), Explosive Trap (13812), Rapid Killing (35098, 35099), Snake Trap (57879), Trap Launcher (77769) and
    /// Ice Trap's 71647, with the creatures' traps.
    // generated from the 4.3.4 client data (trigger-a, trigger-b and replenish: the union, each id once)
    // generated from the 4.3.4 client data (trigger)
    constexpr uint32 TRIGGERED_OR_ITEM_CASTS_STARTING_PROCS[] =
    {
        10,     // Blizzard [class]
        130,    // Slow Fall [class]
        133,    // Fireball [class]
        543,    // Mage Ward [class]
        1459,   // Arcane Brilliance [class]
        1463,   // Mana Shield [class]
        2818,   // Deadly Poison [class]
        2823,   // Deadly Poison [class]
        3408,   // Crippling Poison [class]
        3409,   // Crippling Poison [class]
        5116,   // Concussive Shot [class]
        5405,   // Replenish Mana Rank 1 [other]
        5760,   // Mind-numbing Poison [class]
        5761,   // Mind-numbing Poison [class]
        7268,   // Arcane Missiles [other]
        8679,   // Instant Poison [class]
        8680,   // Instant Poison [class]
        10052,  // Replenish Mana Rank 2 [other]
        10057,  // Replenish Mana Rank 3 [other]
        10058,  // Replenish Mana Rank 4 [other]
        11129,  // Combustion [class]
        11366,  // Pyroblast [class]
        11426,  // Ice Barrier [class]
        12042,  // Arcane Power [class]
        12043,  // Presence of Mind [class]
        12051,  // Evocation [class]
        12472,  // Icy Veins [class]
        12536,  // Clearcasting [other]
        12654,  // Ignite [class]
        13218,  // Wound Poison [class]
        13219,  // Wound Poison [class]
        13810,  // Ice Trap [class]
        13812,  // Explosive Trap [class]
        14795,  // Venomhide Poison [other]
        15407,  // Mind Flay [class]
        16568,  // Mind Flay [other]
        17165,  // Mind Flay [other]
        20187,  // Judgement of Righteousness [class]
        20271,  // Judgement [class]
        20473,  // Holy Shock [class]
        22203,  // Blue Beam [other]
        22205,  // Trigger Blue Beam [other]
        22313,  // Purple Hands [other]
        22800,  // Entangling Roots [other]
        22802,  // Choking Spores [other]
        23642,  // Corruption [other]
        23953,  // Mind Flay [other]
        25912,  // Holy Shock [class]
        25914,  // Holy Shock [class]
        26044,  // Mind Flay [other]
        26135,  // Battlegear of Eternal Justice [other]
        26143,  // Mind Flay [other]
        27103,  // Replenish Mana Rank 5 [other]
        27286,  // Shadow Wrath [other]
        27618,  // Blizzard Rank 6 [other]
        27640,  // Baron Rivendare's Soul Drain [other]
        28309,  // Purple Beam [other]
        28310,  // Mind Flay [other]
        28516,  // Sunwell Torrent [other]
        29420,  // Wretched Tap [other]
        29570,  // Mind Flay [other]
        30539,  // Void Zone [other]
        30744,  // Lesser Shadow Fissure [other]
        31643,  // Blazing Speed [class]
        31751,  // Arcane Missiles [other]
        31804,  // Judgement of Truth [class]
        31806,  // Blue Beam [other]
        31902,  // Purple Beam [other]
        32000,  // Mind Sear [other]
        32024,  // Soul Sear [other]
        32224,  // Zangarmarsh Arcane Missiles Rank 9 [other]
        32366,  // Summon Void Zone [other]
        32417,  // Mind Flay [other]
        32445,  // Holy Wrath [other]
        32612,  // Invisibility [other]
        32638,  // Divide Spirit [other]
        32643,  // Spore Cloud [other]
        32771,  // Holy Shock [other]
        32778,  // Judgement of Command [other]
        32862,  // Drain Soul [other]
        32930,  // Blue Beam [other]
        33628,  // Lightning Tether [other]
        34209,  // Blue Beam [other]
        34211,  // Blue Beam [other]
        34212,  // Blue Beam [other]
        34223,  // Fiery Hands [other]
        34224,  // Shadowy Hands [other]
        34225,  // Frosty Hands [other]
        34226,  // Charged Hands [other]
        34227,  // Magic Hands [other]
        34228,  // Holy Hands [other]
        34303,  // Nether Charge [other]
        34373,  // Flame Reflection [other]
        34374,  // Frost Reflection [other]
        34375,  // Nature Reflection [other]
        34376,  // Shadow Reflection [other]
        34380,  // Arcane Reflection [other]
        34381,  // Holy Reflection [other]
        34398,  // Flame Energy [other]
        34399,  // Shadow Energy [other]
        34401,  // Arcane Energy [other]
        34402,  // Nature Energy [other]
        34403,  // Holy Energy [other]
        34404,  // Frost Energy [other]
        34430,  // Purple Beam [other]
        34615,  // Mind-numbing Poison [other]
        35098,  // Rapid Killing [class]
        35099,  // Rapid Killing [class]
        35424,  // Soul Shadows [other]
        35427,  // Blade's Edge Purple Beam [other]
        35460,  // Fury of the Dreghood Elders [other]
        35493,  // Forked Lightning Tether [other]
        35507,  // Mind Flay [other]
        35839,  // Drain Soul [other]
        35919,  // Welding Beam [other]
        35960,  // Blade's Edge Multi Gold Beam [other]
        35961,  // Blade's Edge Multi Gold Beam (02) [other]
        35962,  // Blade's Edge Multi Gold Beam (03) [other]
        36000,  // Blade's Edge Purple Beam (02) [other]
        36032,  // Arcane Blast [other]
        36119,  // Void Zone [other]
        36314,  // The Seer's Presence [other]
        36340,  // Holy Shock [other]
        36384,  // Skartax Purple Beam [other]
        36415,  // Arcane Glare [other]
        36416,  // Shadow Glare [other]
        36417,  // Fiery Glare [other]
        36447,  // Mind Sear [other]
        36452,  // Blade's Edge Arakkoa Mind Control Beam [other]
        36457,  // Random Bursts [other]
        36458,  // Random Bursts [other]
        36475,  // Focused Bursts [other]
        36508,  // Energy Surge [other]
        36580,  // Warp Storm [other]
        36692,  // Blade's Edge Arakkoa Mind Control Beam 02 [other]
        36839,  // Impairing Poison [other]
        36859,  // Mind Rend [other]
        36924,  // Mind Rend [other]
        36927,  // Bone Wastes - Tomb Event Purple Beam [other]
        36929,  // Mind Rend [other]
        37014,  // Void Zone [other]
        37063,  // Void Zone [other]
        37199,  // Dertrok Mind Control [other]
        37216,  // Crystal Control [other]
        37276,  // Mind Flay [other]
        37330,  // Mind Flay [other]
        37372,  // Shadow Wrath [other]
        37621,  // Mind Flay [other]
        37654,  // Lightning Tether [other]
        37986,  // Ancient Fire [other]
        38015,  // Blue Beam [other]
        38034,  // Blue Beam [other]
        38243,  // Mind Flay [other]
        38444,  // Energize Headpiece [other]
        38482,  // Disrupt Dark Conclave Ritual [other]
        38632,  // Cosmetic Purple Beam [other]
        38821,  // Lightning Tether [other]
        38822,  // Lightning Tether [other]
        38880,  // Forked Lightning Tether [other]
        38921,  // Holy Shock [other]
        38985,  // Focused Bursts [other]
        38987,  // Focused Bursts [other]
        38988,  // Fiery Glare [other]
        38989,  // Arcane Glare [other]
        38990,  // Shadow Glare [other]
        39017,  // Mind Rend [other]
        39021,  // Mind Rend [other]
        39538,  // ZapTemp [other]
        39893,  // Ron's Test Spell #3 [other]
        39900,  // Rizzle's Frost Trap [other]
        40225,  // Blue Beam [other]
        40842,  // Mind Flay [other]
        40954,  // TEST - LAB - Shade of Akama Rank 7 [other]
        41086,  // Ice Trap [other]
        41190,  // Mind-numbing Poison [other]
        41264,  // Energy Surge [other]
        41461,  // Judgement of Blood [other]
        41467,  // Judgement [other]
        42208,  // Blizzard [class]
        42396,  // Mind Flay [other]
        42987,  // Replenish Mana Rank 6 [other]
        42988,  // Replenish Mana Rank 7 [other]
        43512,  // Mind Flay [other]
        44178,  // Blizzard [other]
        44413,  // Incanter's Absorption [class]
        44457,  // Living Bomb [class]
        44544,  // Fingers of Frost [other]
        44614,  // Frostfire Bolt [class]
        45145,  // Snake Trap [other]
        45438,  // Ice Block [class]
        46195,  // Blizzard [other]
        46989,  // Improved Blink [other]
        47000,  // Improved Blink [other]
        47581,  // Pain and Suffering Rank 2 [class]
        47666,  // Penance [other]
        47750,  // Penance [other]
        47757,  // Penance [other]
        47784,  // Immolation Trap [other]
        51740,  // Immolation Trap Effect [other]
        52292,  // Pestilience Test [other]
        52606,  // Immolation Trap [other]
        52778,  // Welding Beam [other]
        53638,  // Holy Wrath [other]
        53733,  // Judgement of Corruption [other]
        54158,  // Judgement [other]
        54408,  // Conjure Mana Gem [other]
        54646,  // Focus Magic [class]
        54648,  // Focus Magic [class]
        57529,  // Arcane Potency [other]
        57531,  // Arcane Potency [other]
        57761,  // Brain Freeze [other]
        57774,  // Judgement of Light [other]
        57879,  // Snake Trap [class]
        57941,  // Mind Flay [other]
        59166,  // Welding Beam [other]
        59367,  // Mind Flay [other]
        59974,  // Mind Flay [other]
        60181,  // Arcane Stream [other]
        60472,  // Mind Flay [other]
        61978,  // Ron's Test Spell #5 Rank 9 [other]
        61998,  // Welding Beam [other]
        69608,  // Fireball Rank 1 [other]
        71023,  // Languish [other]
        71647,  // Ice Trap [other]
        73910,  // Ron's Test Fireball [other]
        74402,  // Drain Soul [other]
        76027,  // Invisibility (DND) [other]
        77769,  // Trap Launcher [class]
        78751,  // Mind Flay [other]
        79057,  // Arcane Brilliance [other]
        79058,  // Arcane Brilliance [other]
        79094,  // Drain Soul [other]
        79136,  // Venomous Wound [class]
        79541,  // Mind Flay [other]
        79579,  // Ron's Test Arcane Intellect [other]
        79711,  // Mind Flay [other]
        80819,  // Burning Hatred [other]
        81297,  // Consecration [other]
        82664,  // Burning Hatred [other]
        82886,  // Living Bomb [other]
        83657,  // Hellgaze [other]
        83853,  // Combustion [other]
        85064,  // Judgement [other]
        86572,  // Crimson Glare [other]
        87098,  // Invocation [other]
        88684,  // Holy Word: Serenity [other]
        89032,  // Mind Flay [other]
        91134,  // Mind Flay [other]
        92315,  // Pyroblast! [class]
        95917,  // Test Fireball [other]
        96243,  // Invisibility [other]
        97069,  // Blizzard TEST [other]
        98864,  // Ice Barrier [other]
        103024, // Mind Flay [other]
        105040, // Ron's Test Blizzard [other]
        107082, // Embrace of the Destroyer [other]
    };

    static_assert(SortedBySpellId(TRIGGERED_OR_ITEM_CASTS_STARTING_PROCS), "triggered or item cast ids are sorted, each once");

    /// The shares of a hit that started its own procs, and side effects of another spell's hit, cast with no aura as
    /// their trigger.
    constexpr uint32 CASTS_STARTING_NO_PROCS[] =
    {
        57669,  // Replenishment: a side effect of another spell, not a cast of the player who gives it
        70890,  // Scourge Strike's Shadow part
        89653,  // Drain Life's heal: the tick that casts it has had its roll
        89775,  // Glyph of Hemorrhage's bleed: the Hemorrhage that casts it has had its roll
        101024, // Glyph of Ferocious Bite's heal: the bite that casts it has had its roll
    };

    static_assert(SortedBySpellId(CASTS_STARTING_NO_PROCS), "no-proc cast ids are sorted, each once");

    /// What a hunter's trap does when it goes off: Freezing Trap's hit, Ice Trap's area, Explosive Trap's explosion and
    /// Snake Trap's summon, with the creatures' copies.
    constexpr uint32 TRAP_ACTIVATIONS[] =
    {
        3355,   // Freezing Trap
        13810,  // Ice Trap
        13812,  // Explosive Trap
        31932,  // Freezing Trap Effect
        39900,  // Rizzle's Frost Trap
        41086,  // Ice Trap
        42161,  // Ram Slowdown Trap Effect
        43415,  // Freezing Trap
        45145,  // Snake Trap
        47784,  // Immolation Trap
        51740,  // Immolation Trap Effect
        52606,  // Immolation Trap
        55041,  // Freezing Trap Effect
        57879,  // Snake Trap
        71647,  // Ice Trap
    };

    static_assert(SortedBySpellId(TRAP_ACTIVATIONS), "trap activation ids are sorted, each once");
}

bool TriggeredCastStartsProcs(uint32 spellId)
{
    return Holds(PROC_STARTING_TRIGGERED_CASTS, spellId);
}

bool TriggeredCastStartsProcsOf(uint32 castSpellId, uint32 auraAttributesEx3)
{
    return !Holds(PROC_STARTING_CASTS_FOR_PROC_PERMITTED_AURAS, castSpellId) ||
           (auraAttributesEx3 & SPELL_ATTR_EX3_CAN_PROC_FROM_PROCS);
}

uint32 GetArcanePotencyProcSpell(uint32 rankSpellId)
{
    return AnswerOf(ARCANE_POTENCY, rankSpellId);
}

uint32 GetArcanePotencyHiddenAura(uint32 buffSpellId)
{
    return AnswerOf(ARCANE_POTENCY_HIDDEN, buffSpellId);
}

uint32 GetBlessedRecoveryProcSpell(uint32 rankSpellId)
{
    return AnswerOf(BLESSED_RECOVERY, rankSpellId);
}

bool Spells::TriggeredOrItemCastStartsProcs(uint32 spellId)
{
    return Holds(TRIGGERED_OR_ITEM_CASTS_STARTING_PROCS, spellId);
}

bool Spells::HitStartsTargetProcs(uint32 spellId)
{
    return spellId == 87532;
}

bool Spells::CastStartsNoProcs(uint32 spellId)
{
    return Holds(CASTS_STARTING_NO_PROCS, spellId);
}

bool Spells::IsTrapActivation(uint32 spellId)
{
    return Holds(TRAP_ACTIVATIONS, spellId);
}
