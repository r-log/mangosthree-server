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

#include "spells/data/SpellTables.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/data/SpellMgr.h"
#include "data/dbc/SharedDefines.h"

#include <algorithm>
#include <cstddef>
#include <iterator>
#include <limits>

namespace
{
    /// A spell and the most-targets range it fixes.
    struct SpellMaxTargetsRow
    {
        uint32 spellId;
        SpellMaxTargetsRange range;
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(SpellMaxTargetsRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    template <std::size_t N>
    constexpr bool SortedBySpellId(uint32 const (&ids)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(ids[i - 1] < ids[i]))
            {
                return false;
            }
        }
        return true;
    }

    /// The generic spells that fix how many targets their effects hit.
    constexpr SpellMaxTargetsRow MAX_TARGETS[] =
    {
        { 802, { 1, 1 } },   // Mutate Bug (AQ40, Emperor Vek'nilash)
        { 804, { 1, 1 } },   // Explode Bug (AQ40, Emperor Vek'lor)
        { 10258, { 2, 2 } },   // Awaken Vault Warder (Uldaman)
        { 23138, { 1, 1 } },   // Gate of Shazzrah (MC, Shazzrah)
        { 25991, { 15, 15 } },   // Poison Bolt Volley (AQ40, Pincess Huhuran)
        { 28542, { 2, 2 } },   // Life Drain (Naxx, Sapphiron)
        { 28560, { 1, 1 } },   // Summon Blizzard (Naxx, Sapphiron)
        { 28796, { 3, 3 } },   // Poison Bolt Volley (Naxx, Faerlina)
        { 29213, { 3, 3 } },   // Curse of the Plaguebringer (Naxx, Noth the Plaguebringer)
        { 30004, { 3, 3 } },   // Flame Wreath (Karazhan, Shade of Aran)
        { 30541, { 1, 1 } },   // Blaze (Magtheridon)
        { 30572, { 1, 1 } },   // Quake (Magtheridon)
        { 30769, { 1, 1 } },   // Pick Red Riding Hood (Karazhan, Big Bad Wolf)
        { 30835, { 1, 1 } },   // Infernal Relay (Karazhan, Prince Malchezaar)
        { 30843, { 5, 5 } },   // Enfeeble (Karazhan, Prince Malchezaar)
        { 31298, { 3, 3 } },   // Sleep (Hyjal Summit, Anetheron)
        { 31347, { 1, 1 } },   // Doom (Hyjal Summit, Azgalor)
        { 32312, { 1, 1 } },   // Move 1 (Karazhan, Chess Event)
        { 33711, { 1, 1 } },   // Murmur's Touch (Shadow Labyrinth, Murmur)
        { 37388, { 1, 1 } },   // Move 2 (Karazhan, Chess Event)
        { 37676, { 4, 4 } },   // Insidious Whisper (SSC, Leotheras the Blind)
        { 38028, { 4, 4 } },   // Watery Grave (SSC, Morogrim Tidewalker)
        { 38054, { 8, 8 } },   // Random Rocket Missile
        { 38794, { 1, 1 } },   // Murmur's Touch (h) (Shadow Labyrinth, Murmur)
        { 39338, { 1, 1 } },   // Karazhan - Chess, Medivh CHEAT: Hand of Medivh, Target Horde
        { 39341, { 3, 3 } },   // Karazhan - Chess, Medivh CHEAT: Fury of Medivh, Target Horde
        { 39342, { 1, 1 } },   // Karazhan - Chess, Medivh CHEAT: Hand of Medivh, Target Alliance
        { 39344, { 3, 3 } },   // Karazhan - Chess, Medivh CHEAT: Fury of Medivh, Target Alliance
        { 39992, { 3, 3 } },   // Needle Spine Targeting (BT, Warlord Najentus)
        { 40243, { 5, 5 } },   // Crushing Shadows (BT, Teron Gorefiend)
        { 40834, { 1, 1 } },   // Agonizing Flames (BT, Illidan Stormrage)
        { 40869, { 3, 3 } },   // Fatal Attraction (BT, Mother Shahraz)
        { 41303, { 3, 3 } },   // Soul Drain (BT, Reliquary of Souls)
        { 41376, { 3, 3 } },   // Spite (BT, Reliquary of Souls)
        { 41537, { 1, 1 } },   // Summon Enslaved Soul (BT, Reliquary of Souls)
        { 42005, { 5, 5 } },   // Bloodboil (BT, Gurtogg Bloodboil)
        { 44869, { 1, 1 } },   // Spectral Blast (SWP, Kalecgos)
        { 45391, { 1, 1 } },   // Summon Demonic Vapor (SWP, Felmyst)
        { 45641, { 5, 5 } },   // Fire Bloom (SWP, Kil'jaeden)
        { 45785, { 1, 1 } },   // Sinister Reflection Clone (SWP, Kil'jaeden)
        { 45863, { 1, 1 } },   // Cosmetic - Incinerate to Random Target (Borean Tundra)
        { 45892, { 1, 1 } },   // Sinister Reflection (SWP, Kil'jaeden)
        { 45976, { 1, 1 } },   // Open Portal (SWP, M'uru)
        { 46372, { 1, 1 } },   // Ice Spear Target Picker (Slave Pens, Ahune)
        { 46650, { 4, 4 } },   // Open Brutallus Back Door (SWP, Felmyst)
        { 46771, { 3, 5 } },   // Flame Sear (SWP, Grand Warlock Alythess)
        { 47669, { 1, 1 } },   // Awaken Subboss (Utgarde Pinnacle)
        { 48278, { 1, 1 } },   // Paralyze (Utgarde Pinnacle)
        { 50742, { 1, 1 } },   // Ooze Combine (Halls of Stone)
        { 50988, { 1, 1 } },   // Glare of the Tribunal (Halls of Stone)
        { 51003, { 1, 1 } },   // Summon Dark Matter Target (Halls of Stone)
        { 51146, { 1, 1 } },   // Summon Searing Gaze Target (Halls Of Stone)
        { 51904, { 3, 3 } },   // Summon Ghouls On Scarlet Crusade
        { 52438, { 1, 1 } },   // Summon Skittering Swarmer (Azjol Nerub,  Krik'thir the Gatewatcher)
        { 52449, { 1, 1 } },   // Summon Skittering Infector (Azjol Nerub,  Krik'thir the Gatewatcher)
        { 53457, { 1, 1 } },   // Impale (Azjol Nerub,  Anub'arak)
        { 54098, { 10, 10 } },   // Poison Bolt Volley (h) (Naxx, Faerlina)
        { 54148, { 1, 1 } },   // Ritual of the Sword (Utgarde Pinnacle, Svala)
        { 54522, { 3, 3 } },   // Summon Ghouls On Scarlet Crusade
        { 54835, { 10, 10 } },   // Curse of the Plaguebringer (h) (Naxx, Noth the Plaguebringer)
        { 55479, { 1, 1 } },   // Forced Obedience (Naxxramas, Razovius)
        { 55665, { 5, 5 } },   // Life Drain (h) (Naxx, Sapphiron)
        { 56140, { 1, 1 } },   // Summon Power Spark (Eye of Eternity, Malygos)
        { 57578, { 1, 1 } },   // Lava Strike (Obsidian Sanctum, Sartharion)
        { 58917, { 5, 5 } },   // Consume Minions
        { 59870, { 1, 1 } },   // Glare of the Tribunal (h) (Halls of Stone)
        { 60936, { 3, 3 } },   // Surge of Power (h) (Malygos)
        { 61693, { 3, 3 } },   // Arcane Storm (Malygos)
        { 61694, { 7, 7 } },   // Arcane Storm (h) (Malygos)
        { 61916, { 2, 3 } },   // Lightning Whirl (Ulduar, Stormcaller Brundir)
        { 62016, { 1, 1 } },   // Charge Orb (Ulduar, Thorim)
        { 62042, { 1, 1 } },   // Stormhammer (Ulduar, Thorim)
        { 62166, { 1, 1 } },   // Stone Grip (Ulduar, Kologarn)
        { 62301, { 1, 1 } },   // Cosmic Smash (Ulduar, Algalon)
        { 62374, { 1, 1 } },   // Pursued (Ulduar, Flame Leviathan)
        { 62476, { 2, 2 } },   // Icicle (Ulduar, Hodir)
        { 62477, { 3, 3 } },   // Icicle (h) (Ulduar, Hodir)
        { 62488, { 1, 1 } },   // Activate Construct (Ulduar, Ignis)
        { 62577, { 1, 1 } },   // Blizzard (Ulduar, Thorim)
        { 62603, { 1, 1 } },   // Blizzard (h) (Ulduar, Thorim)
        { 62797, { 1, 1 } },   // Storm Cloud (Ulduar, Hodir)
        { 62978, { 1, 1 } },   // Summon Guardian (Ulduar, Yogg Saron)
        { 63018, { 1, 1 } },   // Searing Light (Ulduar, XT-002)
        { 63024, { 1, 1 } },   // Gravity Bomb (Ulduar, XT-002)
        { 63482, { 3, 6 } },   // Lightning Whirl (h) (Ulduar, Stormcaller Brundir)
        { 63545, { 1, 1 } },   // Icicle (Ulduar, Hodir)
        { 63744, { 1, 1 } },   // Sara's Anger (Ulduar, Yogg-Saron)
        { 63745, { 1, 1 } },   // Sara's Blessing (Ulduar, Yogg-Saron)
        { 63747, { 1, 1 } },   // Sara's Fervor (Ulduar, Yogg-Saron)
        { 63795, { 1, 1 } },   // Psychosis (Ulduar, Yogg-Saron)
        { 63802, { 2, 2 } },   // Brain Link (Ulduar, Yogg-Saron)
        { 63820, { 1, 1 } },   // Summon Scrap Bot Trigger (Ulduar, Mimiron) use for Scrap Bots, hits npc 33856
        { 63830, { 1, 1 } },   // Malady of the Mind (Ulduar, Yogg-Saron)
        { 63981, { 3, 3 } },   // StoneGrip (h) (Ulduar, Kologarn)
        { 64218, { 1, 1 } },   // Overcharge (VoA, Emalon)
        { 64234, { 1, 1 } },   // Gravity Bomb (h) (Ulduar, XT-002)
        { 64402, { 1, 1 } },   // Rocket Strike (Ulduar, Mimiron)
        { 64425, { 1, 1 } },   // Summon Scrap Bot Trigger (Ulduar, Mimiron) use for Assault Bots, hits npc 33856
        { 64465, { 1, 1 } },   // Shadow Beacon (Ulduar, Yogg-Saron)
        { 64543, { 1, 1 } },   // Melt Ice (Ulduar, Hodir)
        { 64598, { 3, 3 } },   // Cosmic Smash (h) (Ulduar, Algalon)
        { 64604, { 5, 5 } },   // Nature Bomb (Ulduar, Freya)
        { 64620, { 3, 3 } },   // Summon Fire Bot Trigger (Ulduar, Mimiron) hits npc 33856
        { 64623, { 1, 1 } },   // Frost Bomb (Ulduar, Mimiron)
        { 65121, { 1, 1 } },   // Searing Light (h) (Ulduar, XT-002)
        { 65301, { 1, 1 } },   // Psychosis (Ulduar, Yogg-Saron)
        { 65872, { 1, 1 } },   // Pursuing Spikes (ToCrusader, Anub'arak)
        { 65950, { 1, 1 } },   // Touch of Light (ToCrusader, Val'kyr Twins)
        { 66001, { 1, 1 } },   // Touch of Darkness (ToCrusader, Val'kyr Twins)
        { 66013, { 2, 2 } },   // Penetrating Cold (10 man) (ToCrusader, Anub'arak)
        { 66152, { 1, 1 } },   // Bullet Controller Summon Periodic Trigger Light (ToCrusader)
        { 66153, { 1, 1 } },   // Bullet Controller Summon Periodic Trigger Dark (ToCrusader)
        { 66332, { 1, 1 } },   // Nerubian Burrower (Mode 0) (ToCrusader, Anub'arak)
        { 66336, { 1, 1 } },   // Mistress' Kiss (ToCrusader, Jaraxxus)
        { 66339, { 1, 1 } },   // Summon Scarab (ToCrusader, Anub'arak)
        { 67076, { 5, 5 } },   // Mistress' Kiss (Mode 1) (ToCrusader, Jaraxxus)
        { 67077, { 1, 1 } },   // Mistress' Kiss (Mode 2) (ToCrusader, Jaraxxus)
        { 67078, { 5, 5 } },   // Mistress' Kiss (Mode 3) (ToCrusader, Jaraxxus)
        { 67281, { 1, 1 } },   // Touch of Darkness (Mode 1)
        { 67282, { 1, 1 } },   // Touch of Darkness (Mode 2)
        { 67283, { 1, 1 } },   // Touch of Darkness (Mode 3)
        { 67296, { 1, 1 } },   // Touch of Light (Mode 1)
        { 67297, { 1, 1 } },   // Touch of Light (Mode 2)
        { 67298, { 1, 1 } },   // Touch of Light (Mode 3)
        { 67700, { 5, 5 } },   // Penetrating Cold (25 man)
        { 67755, { 2, 2 } },   // Nerubian Burrower (Mode 1) (ToCrusader, Anub'arak)
        { 67756, { 2, 2 } },   // Nerubian Burrower (Mode 2) (ToCrusader, Anub'arak)
        { 67757, { 4, 4 } },   // Nerubian Burrower (Mode 3) (ToCrusader, Anub'arak)
        { 68509, { 2, 2 } },   // Penetrating Cold (10 man heroic)
        { 68510, { 5, 5 } },   // Penetrating Cold (25 man, heroic)
        { 68912, { 1, 1 } },   // Wailing Souls (FoS)
        { 68950, { 1, 1 } },   // Fear (FoS)
        { 68987, { 1, 1 } },   // Pursuit (PoS)
        { 69048, { 1, 1 } },   // Mirrored Soul (FoS)
        { 69055, { 2, 2 } },   // Bone Slice (ICC, Lord Marrowgar)
        { 69057, { 1, 1 } },   // Bone Spike Graveyard (Icecrown Citadel, Lord Marrowgar) 10 man
        { 69140, { 1, 1 } },   // Coldflame (ICC, Marrowgar)
        { 69278, { 2, 2 } },   // Gas spore (ICC, Festergut)
        { 69674, { 1, 1 } },   // Mutated Infection (ICC, Rotface)
        { 70341, { 2, 2 } },   // Slime Puddle (ICC, Putricide)
        { 70450, { 1, 1 } },   // Blood Mirror
        { 70814, { 3, 3 } },   // Bone Slice (ICC, Lord Marrowgar, heroic)
        { 70826, { 3, 3 } },
        { 70837, { 1, 1 } },   // Blood Mirror
        { 70882, { 1, 1 } },   // Slime Spray Summon Trigger (ICC, Rotface)
        { 70920, { 1, 1 } },   // Unbound Plague Search Effect (ICC, Putricide)
        { 71221, { 4, 4 } },   // Gas spore (Mode 1) (ICC, Festergut)
        { 71224, { 1, 1 } },   // Mutated Infection (Mode 1)
        { 71336, { 2, 2 } },   // Pact of the Darkfallen
        { 71390, { 2, 2 } },   // Pact of the Darkfallen
        { 71445, { 1, 1 } },   // Twilight Bloodbolt
        { 71471, { 1, 1 } },   // Twilight Bloodbolt
        { 71837, { 1, 1 } },   // Vampiric Bite
        { 71861, { 1, 1 } },   // Swarming Shadows
        { 72088, { 1, 1 } },
        { 72089, { 3, 3 } },   // Bone Spike Graveyard (Icecrown Citadel, Lord Marrowgar) 25 man
        { 72091, { 1, 1 } },   // Frozen Orb (Vault of Archavon, Toravon)
        { 72095, { 3, 3 } },   // Frozen Orb (h) (Vault of Archavon, Toravon)
        { 72254, { 1, 1 } },   // Mark of Fallen Champion (target selection) (ICC, Deathbringer Saurfang)
        { 73022, { 1, 1 } },   // Mutated Infection (Mode 2)
        { 73023, { 1, 1 } },   // Mutated Infection (Mode 3)
        { 73142, { 1, 1 } },
        { 73143, { 3, 3 } },
        { 73144, { 1, 1 } },
        { 73145, { 3, 3 } },
    };

    /// The generic spells whose effects reach the instance visibility distance.
    constexpr uint32 INSTANCE_VISIBILITY_RADIUS[] =
    {
        69057,   // Bone Spike Graveyard (Icecrown Citadel, Lord Marrowgar encounter, 10N)
        70826,   // Bone Spike Graveyard (Icecrown Citadel, Lord Marrowgar encounter, 25N)
        72088,   // Bone Spike Graveyard (Icecrown Citadel, Lord Marrowgar encounter, 10H)
        72089,   // Bone Spike Graveyard (Icecrown Citadel, Lord Marrowgar encounter, 25H)
        72350,   // Fury of Frostmourne
        72351,   // Fury of Frostmourne
        72706,   // Achievement Check
        72830,   // Achievement Check
        73142,   // Bone Spike Graveyard (during Bone Storm) (Icecrown Citadel, Lord Marrowgar encounter, 10N)
        73143,   // Bone Spike Graveyard (during Bone Storm) (Icecrown Citadel, Lord Marrowgar encounter, 25N)
        73144,   // Bone Spike Graveyard (during Bone Storm) (Icecrown Citadel, Lord Marrowgar encounter, 10H)
        73145,   // Bone Spike Graveyard (during Bone Storm) (Icecrown Citadel, Lord Marrowgar encounter, 25H)
    };

    /// The druid spells whose effects take the contact distance.
    constexpr uint32 CONTACT_RADIUS[] =
    {
        49376,  // Feral Charge - Cat
    };

    /// The modifier auras that get exactly one charge.
    constexpr uint32 ONE_CHARGE_MODIFIER_AURAS[] =
    {
        17941,  // Shadow Trance
        22008,  // Netherwind Focus
        34936,  // Backlash
        47283,  // Empowered Imp (the Imp's proc: the warlock's next Soul Fire is instant)
        51124,  // Killing Machine
        57761,  // Brain Freeze
        64823,  // Elune's Wrath (Balance druid t8 set)
    };

    /// The max-health percent auras that set their target's health to the new maximum.
    constexpr uint32 HEALTH_TO_MAX_AURAS[] =
    {
        60430,  // Molten Fury
        64193,  // Heartbreak
        65737,  // Heartbreak
    };

    /// The auras whose holders start at the spell's maximum stack.
    constexpr uint32 MAX_STACK_AT_CREATE_AURAS[] =
    {
        24575,  // Brittle Armor
        24659,  // Unstable Power
        24662,  // Restless Strength
        26464,  // Mercurial Shield
        62519,  // Attuned to Nature
        63050,  // Sanity
        64455,  // Feral Essence
        65294,  // Empowered
        71564,  // Deadly Precision
    };

    /// The overload spells: zero-cost triggered copies of a spell that carry its cast time, which the triggering
    /// spell has already spent, or whose scaling row repeats the copied spell's cast time.
    constexpr uint32 OVERLOAD_SPELLS[] =
    {
        45284,  // Lightning Bolt overload
        45297,  // Chain Lightning overload
        77451,  // Lava Burst overload
        88148,  // Flamestrike, the free one
    };

    /// The spells that may target a player on a taxi flight.
    constexpr uint32 TAXI_FLYER_TARGETS[] =
    {
        36573,  // Vision Guide
        42316,  // Alcaz Survey Credit
        42385,  // Alcaz Survey Aura
    };

    /// The spells whose control effect also counts in the shared diminishing-returns group.
    constexpr uint32 SHARED_DIMINISHING[] =
    {
        44572,  // Deep Freeze
        82691,  // Ring of Frost (the freeze)
    };

    /// The spells that summon while their caster still holds the aura of an earlier cast of the same spell.
    constexpr uint32 SUMMONS_PAST_OWN_AURA[] =
    {
        82676,  // Ring of Frost: a second ring ends the first
    };

    /// The spells whose cast an aura triggered starts the procs of the unit it is cast for and of the units it hits, as
    /// a cast of that unit's own does.
    constexpr uint32 PROC_STARTING_TRIGGERED_CASTS[] =
    {
        5857,   // Hellfire's tick, cast by the channel's aura at each unit around the warlock
        12484,  // Chilled, cast by Ice Shards' first rank at each unit the mage's Blizzard hits
        12485,  // Chilled, cast by Ice Shards' second rank at each unit the mage's Blizzard hits
        27285,  // Seed of Corruption's detonation, cast by the seeded unit for the warlock once it has taken the Seed's damage
        34913,  // Molten Armor's hit, cast by the armor's aura at the unit that struck the mage
        42223,  // Rain of Fire's tick, cast by the channel's aura at each unit in its area
        44461,  // Living Bomb's explosion, cast for the mage by the bomb's aura when it runs out
        45284,  // Lightning Bolt's overload copy, cast by the Mastery aura at the target of the shaman's Lightning Bolt
        45297,  // Chain Lightning's overload copy, cast by the Mastery aura at each target of the shaman's Chain Lightning
        50622,  // Bladestorm's whirlwind, cast by its aura each second at the warrior's own place
        63544,  // Divine Touch's heal, cast by the talent's aura at the target of the priest's Renew
        63675,  // Improved Devouring Plague's hit, cast by the talent's aura at the target of the priest's Devouring Plague
        76858,  // Opportunity Strike, Strikes of Opportunity's strike, a melee attack of his own; the retail 4.3.4
                // sniff shows Sudden Death after it
        83154,  // Piercing Chill's chill, cast by the talent's aura at the target of a Frostbolt crit
    };

    /// The spells of PROC_STARTING_TRIGGERED_CASTS that start only the procs of auras that can proc from procs.
    constexpr uint32 PROC_STARTING_CASTS_FOR_PROC_PERMITTED_AURAS[] =
    {
        12484,  // Ice Shards' Chilled, first rank
        12485,  // Ice Shards' Chilled, second rank
        34913,  // Molten Armor's hit
        83154,  // Piercing Chill's chill
    };

    /// A spell id and the value it answers.
    struct SpellAnswer
    {
        uint32 spellId;
        uint32 answer;
    };

    /// The spells one caster may keep on only so many targets at a time, and that number.
    constexpr SpellAnswer AURA_TARGET_LIMITS[] =
    {
        { 44457, 3 },       // Living Bomb: "Limit 3 targets."
    };

    /// The creatures spells summon that show the viewers friendly to their summoner another display, by creature
    /// entry (the row's key), and that display.
    constexpr SpellAnswer FRIENDLY_VIEWER_DISPLAYS[] =
    {
        { 44199, 38203 },   // Ring of Frost's ring: the friendly ring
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

    constexpr SpellAnswer RAPID_RECUPERATION[] =
    {
        { 53228, 56654 },
        { 53232, 58882 },
    };

    constexpr SpellAnswer BLESSED_RECOVERY[] =
    {
        { 27811, 27813 },
        { 27815, 27817 },
        { 27816, 27818 },
    };

    constexpr SpellAnswer THREAT_OF_THASSARIAN[] =
    {
        { 45462, 66216 },   // Plague Strike
        { 45902, 66215 },   // Blood Strike
        { 49020, 66198 },   // Obliterate
        { 49143, 66196 },   // Frost Strike
        { 49998, 66188 },   // Death Strike
        { 56815, 66217 },   // Rune Strike
    };

    constexpr SpellAnswer HOLY_SHOCK_OF_HEAL[] =
    {
        { 25914, 20473 },
    };

    constexpr uint32 BLAZING_SPEED_RANKS[] =
    {
        31641,
        31642,
    };

    /// The shields whose absorbs Incanter's Absorption counts: Mage Ward and Mana Shield.
    constexpr uint32 INCANTERS_ABSORPTION_SHIELDS[] =
    {
        543,
        1463,
    };

    /// The death-prevention auras. The chance and the percent are read from the holder's effects the row names; the
    /// follow-up is cast by the bearer on himself, and its cooldown on him is the lockout between two saves.
    constexpr DeathPreventionRow DEATH_PREVENTION[] =
    {
        // Cheat Death: "reduce you to 10% of your maximum health ... cannot occur more than once per 90 seconds."
        { 31228, 0, -1, 10, DEATH_PREVENTION_FLOOR, 31231, -1, 90, false },
        { 31229, 0, -1, 10, DEATH_PREVENTION_FLOOR, 31231, -1, 90, false },
        { 31230, 0, -1, 10, DEATH_PREVENTION_FLOOR, 31231, -1, 90, false },
        // Guardian Spirit: "prevents the target from dying by sacrificing itself ... heals the target of $s2%"
        { 47788, -1, 1, 0, DEATH_PREVENTION_HEAL_PERCENT, 48153, 0, 0, true },
        // Cauterize: "bring you to $s2% of your maximum health ... burn ... once per minute."
        { 86948, 0, 1, 0, DEATH_PREVENTION_FLOOR_AND_HEAL, 87023, 1, 60, false },
        { 86949, 0, 1, 0, DEATH_PREVENTION_FLOOR_AND_HEAL, 87023, 1, 60, false },
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(DeathPreventionRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    constexpr SpellAnswer STARFALL_STAR[] =
    {
        { 50286, 50288 },
    };

    constexpr SpellAnswer DISENGAGE[] =
    {
        { 57635, 57636 },
        { 61507, 61508 },
    };

    constexpr SpellAnswer WYVERN_STING_DOT[] =
    {
        { 19386, 24131 },
    };

    constexpr SpellAnswer REQUIRED_AREA[] =
    {
        { 41617, 3905 },    // Cenarion Mana Salve
        { 41618, 3842 },    // Bottled Nethergon Energy
        { 41619, 3905 },    // Cenarion Healing Salve
        { 41620, 3842 },    // Bottled Nethergon Vapor
        { 45373, 4075 },    // Bloodberry Elixir
    };

    /// A spell and the damage and heal spells it casts in its place.
    struct SpellHurtHealRow
    {
        uint32 spellId;
        SpellHurtHeal spells;
    };

    constexpr SpellHurtHealRow PENANCE[] =
    {
        { 47540, { 47758, 47757 } },
    };

    constexpr SpellHurtHealRow HOLY_SHOCK[] =
    {
        { 20473, { 25912, 25914 } },
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(SpellHurtHealRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    /// The spells of the row holding `spellId`, or NULL when no row holds it.
    template <std::size_t N>
    SpellHurtHeal const* SpellsOf(SpellHurtHealRow const (&rows)[N], uint32 spellId)
    {
        SpellHurtHealRow const* end = std::end(rows);
        SpellHurtHealRow const* row = std::lower_bound(std::begin(rows), end, spellId,
                                                       [](SpellHurtHealRow const& r, uint32 id) { return r.spellId < id; });
        return row != end && row->spellId == spellId ? &row->spells : NULL;
    }

    template <std::size_t N>
    constexpr bool SortedBySpellId(SpellAnswer const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    /// The answer of the row holding `spellId`, or 0 when no row holds it.
    template <std::size_t N>
    uint32 AnswerOf(SpellAnswer const (&rows)[N], uint32 spellId)
    {
        SpellAnswer const* end = std::end(rows);
        SpellAnswer const* row = std::lower_bound(std::begin(rows), end, spellId,
                                                  [](SpellAnswer const& r, uint32 id) { return r.spellId < id; });
        return row != end && row->spellId == spellId ? row->answer : 0;
    }

    constexpr uint32 POSITIVE_DUMMY_EFFECTS[] =
    {
        10258,  // Awaken Vault Warder
        18153,  // Kodo Kombobulator
        32312,  // Move 1
        37388,  // Move 2
        45863,  // Cosmetic - Incinerate to Random Target
        49634,  // Sergeant's Flare
        54530,  // Opening
        56099,  // Throw Ice
        58533,  // Return to Stormwind
        58552,  // Return to Orgrimmar
        62105,  // To'kini's Blowgun
        63745,  // Sara's Blessing
        63747,  // Sara's Fervor
        64402,  // Rocket Strike
    };

    constexpr uint32 NEGATIVE_DUMMY_EFFECTS[] =
    {
        28441,  // AB Effect 000
    };

    constexpr uint32 POSITIVE_SCRIPT_EFFECTS[] =
    {
        42436,  // Drink!
        42492,  // Cast Energized
        46650,  // Open Brutallus Back Door
        62488,  // Activate Construct
        64503,  // Water
    };

    constexpr uint32 POSITIVE_DUMMY_AURAS[] =
    {
        27184,
        27190,
        27191,
        27201,
        27202,
        27203,
        47669,
        64996,  // Reorigination
    };

    constexpr uint32 NEGATIVE_DUMMY_AURAS[] =
    {
        11196,  // Recently Bandaged
        13139,  // net-o-matic special effect
        23182,  // Mark of Frost
        23445,  // evil twin
        25040,  // Mark of Nature
        35679,  // Protectorate Demolitionist
        37695,  // Stanky
        38637,  // Nether Exhaustion (red)
        38638,  // Nether Exhaustion (green)
        38639,  // Nether Exhaustion (blue)
        44689,  // Relay Race Accept Hidden Debuff - DND
        58600,  // Restricted Flight Area
    };

    constexpr uint32 POSITIVE_PACIFY_SILENCE_AURAS[] =
    {
        24740,  // Wisp Costume
        47585,  // Dispersion
    };

    constexpr uint32 NEGATIVE_TRANSFORM_AURAS[] =
    {
        36897,  // Transporter Malfunction (race mutation to horde)
        36899,  // Transporter Malfunction (race mutation to alliance)
        37097,  // Crate Disguise
    };

    constexpr uint32 POSITIVE_SCALE_AURAS[] =
    {
        802,  // Mutate Bug, wrongly negative by target modes
        38449,  // Blessing of the Tides
        50312,  // Unholy Frenzy
    };

    constexpr uint32 NEGATIVE_SCALE_AURAS[] =
    {
        36893,  // Transporter Malfunction (decrease size case)
        36895,  // Transporter Malfunction (increase size case)
        36900,  // Soul Split: Evil!
        36901,  // Soul Split: Good
    };

    constexpr uint32 POSITIVE_MELEE_HASTE_AURAS[] =
    {
        38449,  // Blessing of the Tides
    };

    constexpr uint32 NEGATIVE_FORCE_REACTION_AURAS[] =
    {
        42792,  // Recently Dropped Flag (prevent cancel)
        46221,  // Animal Blood
    };

    constexpr uint32 NEGATIVE_PHASE_AURAS[] =
    {
        57508,  // Insanity (16)
        57509,  // Insanity (32)
        57510,  // Insanity (64)
        57511,  // Insanity (128)
        57512,  // Insanity (256)
    };

    /// Whether `ids`, sorted, holds `spellId`.
    template <std::size_t N>
    bool Holds(uint32 const (&ids)[N], uint32 spellId)
    {
        return std::binary_search(std::begin(ids), std::end(ids), spellId);
    }

    static_assert(SortedBySpellId(MAX_TARGETS), "max-targets rows are sorted by spell id, each once");
    static_assert(SortedBySpellId(INSTANCE_VISIBILITY_RADIUS), "instance visibility ids are sorted, each once");
    static_assert(SortedBySpellId(CONTACT_RADIUS), "contact radius ids are sorted, each once");
    static_assert(SortedBySpellId(ONE_CHARGE_MODIFIER_AURAS), "one-charge modifier ids are sorted, each once");
    static_assert(SortedBySpellId(HEALTH_TO_MAX_AURAS), "health-to-max ids are sorted, each once");
    static_assert(SortedBySpellId(MAX_STACK_AT_CREATE_AURAS), "max-stack ids are sorted, each once");
    static_assert(SortedBySpellId(OVERLOAD_SPELLS), "overload ids are sorted, each once");
    static_assert(SortedBySpellId(TAXI_FLYER_TARGETS), "taxi flyer ids are sorted, each once");
    static_assert(SortedBySpellId(SHARED_DIMINISHING), "shared diminishing ids are sorted, each once");
    static_assert(SortedBySpellId(SUMMONS_PAST_OWN_AURA), "summon-past-own-aura ids are sorted, each once");
    static_assert(SortedBySpellId(PROC_STARTING_TRIGGERED_CASTS), "proc-starting triggered cast ids are sorted, each once");
    static_assert(SortedBySpellId(PROC_STARTING_CASTS_FOR_PROC_PERMITTED_AURAS),
                  "proc-permitted-aura cast ids are sorted, each once");
    static_assert(SortedBySpellId(AURA_TARGET_LIMITS), "aura target limit rows are sorted, each once");
    static_assert(SortedBySpellId(FRIENDLY_VIEWER_DISPLAYS), "friendly viewer display rows are sorted, each once");
    static_assert(SortedBySpellId(ARCANE_POTENCY), "Arcane Potency rows are sorted, each once");
    static_assert(SortedBySpellId(ARCANE_POTENCY_HIDDEN), "Arcane Potency hidden aura rows are sorted, each once");
    static_assert(SortedBySpellId(RAPID_RECUPERATION), "Rapid Recuperation rows are sorted, each once");
    static_assert(SortedBySpellId(BLESSED_RECOVERY), "Blessed Recovery rows are sorted, each once");
    static_assert(SortedBySpellId(THREAT_OF_THASSARIAN), "Threat of Thassarian rows are sorted, each once");
    static_assert(SortedBySpellId(HOLY_SHOCK_OF_HEAL), "Holy Shock rows are sorted, each once");
    static_assert(SortedBySpellId(BLAZING_SPEED_RANKS), "Blazing Speed ranks are sorted, each once");
    static_assert(SortedBySpellId(INCANTERS_ABSORPTION_SHIELDS), "Incanter's Absorption shields are sorted, each once");
    static_assert(SortedBySpellId(DEATH_PREVENTION), "death-prevention rows are sorted, each once");
    static_assert(SortedBySpellId(STARFALL_STAR), "Starfall rows are sorted, each once");
    static_assert(SortedBySpellId(DISENGAGE), "Disengage rows are sorted, each once");
    static_assert(SortedBySpellId(WYVERN_STING_DOT), "Wyvern Sting rows are sorted, each once");
    static_assert(SortedBySpellId(REQUIRED_AREA), "required area rows are sorted, each once");
    static_assert(SortedBySpellId(PENANCE), "Penance rows are sorted, each once");
    static_assert(SortedBySpellId(HOLY_SHOCK), "Holy Shock rows are sorted, each once");
    static_assert(SortedBySpellId(POSITIVE_DUMMY_EFFECTS), "positive dummy effects ids are sorted, each once");
    static_assert(SortedBySpellId(NEGATIVE_DUMMY_EFFECTS), "negative dummy effects ids are sorted, each once");
    static_assert(SortedBySpellId(POSITIVE_SCRIPT_EFFECTS), "positive script effects ids are sorted, each once");
    static_assert(SortedBySpellId(POSITIVE_DUMMY_AURAS), "positive dummy auras ids are sorted, each once");
    static_assert(SortedBySpellId(NEGATIVE_DUMMY_AURAS), "negative dummy auras ids are sorted, each once");
    static_assert(SortedBySpellId(POSITIVE_PACIFY_SILENCE_AURAS), "positive pacify silence auras ids are sorted, each once");
    static_assert(SortedBySpellId(NEGATIVE_TRANSFORM_AURAS), "negative transform auras ids are sorted, each once");
    static_assert(SortedBySpellId(POSITIVE_SCALE_AURAS), "positive scale auras ids are sorted, each once");
    static_assert(SortedBySpellId(NEGATIVE_SCALE_AURAS), "negative scale auras ids are sorted, each once");
    static_assert(SortedBySpellId(POSITIVE_MELEE_HASTE_AURAS), "positive melee haste auras ids are sorted, each once");
    static_assert(SortedBySpellId(NEGATIVE_FORCE_REACTION_AURAS), "negative force reaction auras ids are sorted, each once");
    static_assert(SortedBySpellId(NEGATIVE_PHASE_AURAS), "negative phase auras ids are sorted, each once");
}

SpellMaxTargetsRange const* FindSpellMaxTargets(uint32 spellId)
{
    SpellMaxTargetsRow const* end = std::end(MAX_TARGETS);
    SpellMaxTargetsRow const* row = std::lower_bound(std::begin(MAX_TARGETS), end, spellId,
                                                     [](SpellMaxTargetsRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? &row->range : NULL;
}

bool HasInstanceVisibilityRadius(uint32 spellId)
{
    return Holds(INSTANCE_VISIBILITY_RADIUS, spellId);
}

bool HasContactRadius(uint32 spellId)
{
    return Holds(CONTACT_RADIUS, spellId);
}

bool IsOneChargeModifierAura(uint32 spellId)
{
    return Holds(ONE_CHARGE_MODIFIER_AURAS, spellId);
}

bool IsHealthToMaxAura(uint32 spellId)
{
    return Holds(HEALTH_TO_MAX_AURAS, spellId);
}

bool IsMaxStackAtCreateAura(uint32 spellId)
{
    return Holds(MAX_STACK_AT_CREATE_AURAS, spellId);
}

bool IsOverloadIgnoringCastTime(uint32 spellId)
{
    return Holds(OVERLOAD_SPELLS, spellId);
}

bool MayTargetTaxiFlyer(uint32 spellId)
{
    return Holds(TAXI_FLYER_TARGETS, spellId);
}

bool SharesDiminishingReturns(uint32 spellId)
{
    return Holds(SHARED_DIMINISHING, spellId);
}

bool SummonsPastOwnAura(uint32 spellId)
{
    return Holds(SUMMONS_PAST_OWN_AURA, spellId);
}

bool HasViewerDisplay(uint32 creatureEntry)
{
    return AnswerOf(FRIENDLY_VIEWER_DISPLAYS, creatureEntry) != 0;
}

uint32 ViewerDisplayId(uint32 creatureEntry, uint32 display, bool friendlyToSummoner)
{
    uint32 const friendly = AnswerOf(FRIENDLY_VIEWER_DISPLAYS, creatureEntry);
    return friendly && friendlyToSummoner ? friendly : display;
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

bool DamageBreaksAuras(uint32 attributesEx4)
{
    return !(attributesEx4 & SPELL_ATTR_EX4_REACTIVE_DAMAGE_PROC);
}

bool BreaksOnDamageProc(uint32 damage, bool takenDamage, uint32 charges, bool ownSpell, uint32 procAttributesEx4,
                        uint32 auraInterruptFlags, uint32 auraType)
{
    if (!takenDamage || !damage || charges || ownSpell || !DamageBreaksAuras(procAttributesEx4))
    {
        return false;
    }

    switch (auraType)
    {
        case SPELL_AURA_MOD_CONFUSE:
            return true;
        case SPELL_AURA_MOD_STUN:
            return (auraInterruptFlags & AURA_INTERRUPT_FLAG_DAMAGE) != 0;
        default:
            return false;
    }
}

bool BreaksOnAnyDamage(uint32 auraInterruptFlags, uint32 auraType)
{
    return BreaksOnDamageProc(1, true, 0, false, 0, auraInterruptFlags, auraType);
}

bool BreaksOnFirstDamageByCharge(uint32 charges, uint32 procFlags, uint32 auraType)
{
    uint32 const anyDamageTaken = PROC_FLAG_TAKEN_MELEE_HIT | PROC_FLAG_TAKEN_MELEE_SPELL_HIT |
                                  PROC_FLAG_TAKEN_RANGED_HIT | PROC_FLAG_TAKEN_RANGED_SPELL_HIT |
                                  PROC_FLAG_TAKEN_AOE_SPELL_HIT | PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT |
                                  PROC_FLAG_ON_TAKE_PERIODIC;
    return charges == 1 && (procFlags & anyDamageTaken) == anyDamageTaken &&
           (auraType == SPELL_AURA_MOD_CONFUSE || auraType == SPELL_AURA_MOD_STUN);
}

bool CountsPreventedDamage(uint32 auraType, uint32 auraInterruptFlags, uint32 charges)
{
    if (auraType == SPELL_AURA_MOD_STUN)
    {
        return !charges && (auraInterruptFlags & AURA_INTERRUPT_FLAG_DAMAGE2) &&
               !(auraInterruptFlags & AURA_INTERRUPT_FLAG_DAMAGE);
    }
    return auraType == SPELL_AURA_MOD_FEAR || auraType == SPELL_AURA_MOD_ROOT ||
           auraType == SPELL_AURA_MOD_PACIFY_SILENCE;
}

uint32 ThresholdDamage(uint32 damage, uint32 absorbed, float reductionMultiplier)
{
    double const taken = double(damage) + double(absorbed);
    double const counted = reductionMultiplier > 0.0f && reductionMultiplier < 1.0f
                           ? taken / reductionMultiplier + 0.5 : taken;
    uint32 const most = std::numeric_limits<uint32>::max();
    return counted >= double(most) ? most : uint32(counted);
}

float BreakOnDamageChance(uint32 countedDamage, uint32 holderMaxHealth, int32 msSinceApplied)
{
    // the window and the health share quote the retail 4.3.4 sniff (build 15595): 62 hits inside 0.5 s broke nothing,
    // and after it the chance fits the hit's damage over 0.080 of the holder's maximum health
    if (msSinceApplied < kBreakWindowMs || !holderMaxHealth)
    {
        return 0.0f;
    }
    float const chance = 100.0f * float(countedDamage) / (kBreakHealthShare * float(holderMaxHealth));
    return chance < 100.0f ? chance : 100.0f;
}

uint32 AuraTargetLimit(uint32 spellId)
{
    return AnswerOf(AURA_TARGET_LIMITS, spellId);
}

uint32 GetArcanePotencyProcSpell(uint32 rankSpellId)
{
    return AnswerOf(ARCANE_POTENCY, rankSpellId);
}

uint32 GetArcanePotencyHiddenAura(uint32 buffSpellId)
{
    return AnswerOf(ARCANE_POTENCY_HIDDEN, buffSpellId);
}

uint32 GetRapidRecuperationProcSpell(uint32 rankSpellId)
{
    return AnswerOf(RAPID_RECUPERATION, rankSpellId);
}

uint32 GetBlessedRecoveryProcSpell(uint32 rankSpellId)
{
    return AnswerOf(BLESSED_RECOVERY, rankSpellId);
}

uint32 GetThreatOfThassarianOffHandSpell(uint32 strikeSpellId)
{
    return AnswerOf(THREAT_OF_THASSARIAN, strikeSpellId);
}

uint32 GetHolyShockOfHeal(uint32 healSpellId)
{
    return AnswerOf(HOLY_SHOCK_OF_HEAL, healSpellId);
}

bool IsBlazingSpeedRank(uint32 spellId)
{
    return Holds(BLAZING_SPEED_RANKS, spellId);
}

bool CountsForIncantersAbsorption(uint32 spellId)
{
    return Holds(INCANTERS_ABSORPTION_SHIELDS, spellId);
}

namespace
{
    /// The damage shields a hit spends before every other, in the order it spends them: Divine Aegis goes before Power
    /// Word: Shield however old each is. The shields the table does not name keep the order they were applied in.
    constexpr uint32 ABSORB_SPENT_FIRST[] =
    {
        47753,  // Divine Aegis
    };
}

uint32 Spells::AbsorbSpendOrder(uint32 spellId)
{
    const uint32 count = uint32(sizeof(ABSORB_SPENT_FIRST) / sizeof(ABSORB_SPENT_FIRST[0]));
    for (uint32 place = 0; place < count; ++place)
    {
        if (ABSORB_SPENT_FIRST[place] == spellId)
        {
            return place;
        }
    }
    return count;
}

namespace
{
    /// The heals that take none of their caster's healing-done bonus.
    constexpr uint32 HEALS_WITHOUT_DONE_BONUS[] =
    {
        56160,  // Glyph of Power Word: Shield
        63544,  // Divine Touch
    };
}

bool Spells::HealTakesNoDoneBonus(uint32 spellId)
{
    return std::find(std::begin(HEALS_WITHOUT_DONE_BONUS), std::end(HEALS_WITHOUT_DONE_BONUS), spellId) !=
           std::end(HEALS_WITHOUT_DONE_BONUS);
}

bool Spells::ZeroDispelTakesNone(uint32 spellId)
{
    return spellId == 51886 || spellId == 30823;
}

int Spells::ChainHealNextJump(std::vector<Spells::ChainHealCandidate> const& candidates)
{
    int best = -1;
    for (size_t i = 0; i < candidates.size(); ++i)
    {
        Spells::ChainHealCandidate const& c = candidates[i];
        if (!c.inGroup || !c.withinJump || !c.inSight || c.maxHealth == 0 || c.health >= c.maxHealth)
        {
            continue;
        }
        if (best >= 0)
        {
            Spells::ChainHealCandidate const& b = candidates[size_t(best)];
            // the most missing health wins: c's maximum less its health against b's
            uint64 const cMissing = uint64(c.maxHealth) - c.health;
            uint64 const bMissing = uint64(b.maxHealth) - b.health;
            if (cMissing < bMissing || (cMissing == bMissing && c.distance >= b.distance))
            {
                continue;
            }
        }
        best = int(i);
    }
    return best;
}

float Spells::ChainJumpRadius(uint32 spellId)
{
    // Chain Heal reaches 12.5 yards from the unit before (the 4.3 guide); every other chain keeps the engine's radius
    return spellId == 1064 ? 12.5f : float(CHAIN_SPELL_JUMP_RADIUS);
}

bool Spells::InterruptStopsCast(uint32 preventionType, uint32 attributesEx7)
{
    return (preventionType & SPELL_PREVENTION_TYPE_SILENCE) != 0 || (attributesEx7 & SPELL_ATTR_EX7_UNK13) != 0;
}

namespace
{
    /// The damage spells that take none of their caster's damage-done bonus.
    constexpr uint32 DAMAGE_WITHOUT_DONE_BONUS[] =
    {
        12723,  // Sweeping Strikes' copy (the hit's dealt damage, which already holds the done percents; its damage
                // class is none, so the done step would run in full)
        17962,  // Conflagrate's hit (a share of the Immolate tick, which holds the done bonus)
        63675,  // Improved Devouring Plague's hit
        85421,  // Burning Embers' tick (a share of a hit that already holds the warlock's bonus)
        85455,  // Bane of Havoc's copy (a share of a hit that already holds the warlock's bonus)
    };

    static_assert(SortedBySpellId(DAMAGE_WITHOUT_DONE_BONUS), "no-done-bonus damage ids are sorted, each once");
}

bool Spells::DamageTakesNoDoneBonus(uint32 spellId)
{
    return Holds(DAMAGE_WITHOUT_DONE_BONUS, spellId);
}

namespace
{
    /// The periodic damage spells whose recast rolls the damage the old one had not dealt into the new one's ticks.
    constexpr uint32 ROLLS_UNSPENT_DAMAGE[] =
    {
        12721,  // Deep Wounds: the retail sniff's 72 refreshes (new tick = (own x 6 + old x ticks left) / 7)
    };

    static_assert(SortedBySpellId(ROLLS_UNSPENT_DAMAGE), "unspent-damage rolling ids are sorted, each once");
}

bool Spells::RollsUnspentDamage(uint32 spellId)
{
    return Holds(ROLLS_UNSPENT_DAMAGE, spellId);
}

namespace
{
    /// The melee-class hits that roll no miss, dodge or parry of their own.
    constexpr uint32 ROLLS_NO_AVOIDANCE[] =
    {
        85384,  // Raging Blow's off-hand hit: the blow 85288 rolled miss, dodge and parry for both of its hits
        96103,  // Raging Blow's main-hand hit
        96172,  // Hand of Light's hit: its parent's hit landed, and it is never dodged or parried
    };

    static_assert(SortedBySpellId(ROLLS_NO_AVOIDANCE), "no-avoidance ids are sorted, each once");
}

bool Spells::RollsNoAvoidance(uint32 spellId)
{
    return Holds(ROLLS_NO_AVOIDANCE, spellId);
}

namespace
{
    /// Titan's Grip's weapon mask: the equipped item subclass of 46917 in the client data (the item subclasses 0, 1, 4,
    /// 5, 7, 8, 13 and 15: axes, maces and swords of one and of two hands, fist weapons and daggers).
    constexpr int32 TITAN_GRIP_WEAPONS = 41395;
}

bool Spells::ItemSubclassInMask(int32 mask, uint32 itemSubclass)
{
    return itemSubclass < 32 && (uint32(mask) & (1u << itemSubclass)) != 0;
}

bool Spells::TitanGripHolds(uint32 itemSubclass)
{
    return ItemSubclassInMask(TITAN_GRIP_WEAPONS, itemSubclass);
}

namespace
{
    /// A spell whose holder sets an aura state on the unit that holds it.
    struct HolderAuraStateRow
    {
        uint32 spellId;
        AuraState state;
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(HolderAuraStateRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    /// The spells whose holders set an aura state on their holder. Conflagrate's state is per caster
    /// (Unit::HasAuraStateForCaster): its cast check asks for the warlock's own Immolate. The warrior's Victorious
    /// states are the unit's: Victory Rush's usable state stands while either holder does. The paladin's seals are the
    /// spells PALADIN_SPELL_SPECIFICS answers SPELL_SEAL for: the state Judgement's cast check asks for stands while
    /// any seal does.
    constexpr HolderAuraStateRow HOLDER_AURA_STATES[] =
    {
        { 348, AURA_STATE_CONFLAGRATE },            // Immolate
        { 20154, AURA_STATE_JUDGEMENT },            // Seal of Righteousness
        { 20164, AURA_STATE_JUDGEMENT },            // Seal of Justice
        { 20165, AURA_STATE_JUDGEMENT },            // Seal of Insight
        { 31801, AURA_STATE_JUDGEMENT },            // Seal of Truth
        { 32216, AURA_STATE_WARRIOR_VICTORY_RUSH }, // Victorious
        { 33127, AURA_STATE_JUDGEMENT },            // Seal of Command, a creature's
        { 37555, AURA_STATE_JUDGEMENT },            // Mark of Light, a creature's seal
        { 38008, AURA_STATE_JUDGEMENT },            // Seal of Blood, a creature's
        { 41459, AURA_STATE_JUDGEMENT },            // Seal of Blood, a creature's
        { 82368, AURA_STATE_WARRIOR_VICTORY_RUSH }, // Victorious (Impending Victory's)
        { 94286, AURA_STATE_JUDGEMENT },            // Protector of the Innocent
        { 94288, AURA_STATE_JUDGEMENT },            // Protector of the Innocent
        { 94289, AURA_STATE_JUDGEMENT },            // Protector of the Innocent
    };

    static_assert(SortedBySpellId(HOLDER_AURA_STATES), "holder aura state rows are sorted by spell id, each once");
}

AuraState Spells::HolderAuraState(uint32 spellId)
{
    HolderAuraStateRow const* end = std::end(HOLDER_AURA_STATES);
    HolderAuraStateRow const* row = std::lower_bound(std::begin(HOLDER_AURA_STATES), end, spellId,
                                                     [](HolderAuraStateRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? row->state : NoAuraState;
}

namespace
{
    /// The Enrage-dispel spells whose holders set no Enrage aura state.
    constexpr uint32 SETS_NO_ENRAGE_STATE[] =
    {
        76691,  // Vengeance: its text, "but does not activate Enraged Regeneration" (dispel type 9 in the data)
    };

    static_assert(SortedBySpellId(SETS_NO_ENRAGE_STATE), "no-enrage-state ids are sorted, each once");

    /// The spells whose aura of critical block chance takes the excess of its holder's avoidance as well.
    constexpr uint32 EXCESS_TO_CRITICAL_BLOCK[] =
    {
        2565,   // Shield Block: effect 2 (aura 253, base points 0), the text's "increased by the excess"
    };

    static_assert(SortedBySpellId(EXCESS_TO_CRITICAL_BLOCK), "excess-to-critical-block ids are sorted, each once");
}

bool Spells::SetsNoEnrageState(uint32 spellId)
{
    return Holds(SETS_NO_ENRAGE_STATE, spellId);
}

bool Spells::ExcessToCriticalBlock(uint32 spellId)
{
    return Holds(EXCESS_TO_CRITICAL_BLOCK, spellId);
}

uint32 Spells::ExcessToCriticalBlockSpellAt(uint32 index)
{
    return index < std::size(EXCESS_TO_CRITICAL_BLOCK) ? EXCESS_TO_CRITICAL_BLOCK[index] : 0;
}

namespace
{
    /// The heals of damage class none that act as spell heals: done bonus, taken bonuses and crit roll.
    constexpr uint32 CLASS_NONE_SPELL_HEALS[] =
    {
        7001,   // Lightwell's Renew
        64844,  // Divine Hymn's heal
        73685,  // Unleash Life's heal
        86958,  // Cleansing Waters' heal, rank 2 (coefficient 0.282 in the client's data)
        86961,  // Cleansing Waters' heal, rank 1 (coefficient 0.141 in the client's data)
    };

    /// The heals that ignore the healed unit's healing-taken percent.
    constexpr uint32 HEALS_IGNORING_TAKEN_PERCENT[] =
    {
        77489,  // Echo of Light's heal over time
    };

    static_assert(SortedBySpellId(CLASS_NONE_SPELL_HEALS), "class-none spell heal ids are sorted, each once");
    static_assert(SortedBySpellId(HEALS_IGNORING_TAKEN_PERCENT),
                  "taken-percent-ignoring heal ids are sorted, each once");
}

bool Spells::HealActsAsSpellHeal(uint32 spellId)
{
    return Holds(CLASS_NONE_SPELL_HEALS, spellId);
}

uint32 Spells::HealRuleDamageClass(uint32 spellId, uint32 damageClass)
{
    return damageClass == SPELL_DAMAGE_CLASS_NONE && HealActsAsSpellHeal(spellId) ? uint32(SPELL_DAMAGE_CLASS_MAGIC)
                                                                                 : damageClass;
}

bool Spells::HealIgnoresTakenPercent(uint32 spellId)
{
    return Holds(HEALS_IGNORING_TAKEN_PERCENT, spellId);
}

namespace
{
    /// A jump spell and the speed it moves at, in yards a second, and the arc it flies.
    struct SpellJumpSpeed
    {
        uint32 spellId;
        float speed;
        bool naturalArc;    ///< true: the arc of natural gravity; false: the heights the spell's own effect names
        bool floorBow;      ///< true (with naturalArc false): a constant bow about the chord of the effect's floor height
    };

    /// The jumps whose Spell.dbc speed is 0 or differs from the retail spline, at the speed the retail 4.3.4 sniff
    /// (build 15595, 2012-05-28) measures for them: each pull's 3D leg over its SMSG_ON_MONSTER_MOVE MoveTime.
    constexpr SpellJumpSpeed JUMP_SPEEDS[] =
    {
        // Heroic Leap: 19 of 19 jumps at 49.6 to 49.8 on the ground distance, and on every one the bow of its parabola about
        // its chord (JumpGravity * MoveTime^2 / 8) is 2.50 yd, the floor of its effect (miscvalue 25), whatever the leap's
        // length (15.2 to 33.3 yd) or its drop (-23.9 to +3.9 yd): gravity 20 / MoveTime^2
        { 6544, 50.0f, false, true },
        { 92832, 50.0f, true, false },  // Leap of Faith's jump: packets 21369, 39813, 67099, 99028 and 133404, 49.95 to 50.00
    };

    /// A charge spell and the speed it moves at, in yards a second.
    struct SpellChargeSpeed
    {
        uint32 spellId;
        float speed;
    };

    /// The charges the retail 4.3.4 sniff (build 15595, 2012-05-28) measures at 22.9 to 28.1 yd/s, median 27.7 on the
    /// spline's path length (83 of 83 Charges, packet 48626: 15.18 yd in 550 ms), at 28.
    constexpr SpellChargeSpeed CHARGE_SPEEDS[] =
    {
        { 100, 28.0f },     // Charge
        { 3411, 28.0f },    // Intervene
        { 20252, 28.0f },   // Intercept
    };
}

float Spells::JumpSpeed(uint32 spellId)
{
    for (SpellJumpSpeed const& row : JUMP_SPEEDS)
    {
        if (row.spellId == spellId)
        {
            return row.speed;
        }
    }
    return 0.0f;
}

bool Spells::JumpFliesFloorBow(uint32 spellId)
{
    for (SpellJumpSpeed const& row : JUMP_SPEEDS)
    {
        if (row.spellId == spellId)
        {
            return row.floorBow;
        }
    }
    return false;
}

bool Spells::JumpFliesNaturalArc(uint32 spellId)
{
    for (SpellJumpSpeed const& row : JUMP_SPEEDS)
    {
        if (row.spellId == spellId)
        {
            return row.naturalArc;
        }
    }
    return false;
}

float Spells::ChargeSpeed(uint32 spellId)
{
    for (SpellChargeSpeed const& row : CHARGE_SPEEDS)
    {
        if (row.spellId == spellId)
        {
            return row.speed;
        }
    }
    return 0.0f;
}

namespace
{
    /// The summon spells whose pet or guardian takes the Assist stance and attacks the target of its summoner.
    constexpr uint32 SUMMONS_OF_ASSISTING_PETS[] =
    {
        34433,  // Shadowfiend
        86698,  // Guardian of Ancient Kings, the Retribution form
    };

    static_assert(SortedBySpellId(SUMMONS_OF_ASSISTING_PETS), "assisting pet summon ids are sorted, each once");
}

bool Spells::SummonedPetAssists(uint32 spellId)
{
    return Holds(SUMMONS_OF_ASSISTING_PETS, spellId);
}

namespace
{
    /// The summon spells whose summon stands in front of their caster when they are cast at him.
    constexpr uint32 SUMMONS_BEFORE_THEIR_CASTER[] =
    {
        86659,  // Guardian of Ancient Kings, the Protection form
        86669,  // Guardian of Ancient Kings, the Holy form
        86698,  // Guardian of Ancient Kings, the Retribution form
    };

    static_assert(SortedBySpellId(SUMMONS_BEFORE_THEIR_CASTER), "summon-before-caster ids are sorted, each once");
}

bool Spells::SummonsBeforeCaster(uint32 spellId)
{
    return Holds(SUMMONS_BEFORE_THEIR_CASTER, spellId);
}

namespace
{
    /// Shadowform, whose looks stand beside it.
    constexpr uint32 SHADOWFORM = 15473;

    /// The looks Shadowform shows beside it: the form's own and Glyph of Shadow's.
    constexpr uint32 SHADOWFORM_LOOKS[] =
    {
        107903,  // Shadowform's look
        107904,  // the look with Glyph of Shadow
    };

    static_assert(SortedBySpellId(SHADOWFORM_LOOKS), "Shadowform look ids are sorted, each once");
}

bool Spells::IsShadowformWithItsLook(uint32 formId, uint32 lookId)
{
    return formId == SHADOWFORM && Holds(SHADOWFORM_LOOKS, lookId);
}

namespace
{
    /// Jinx's secondary curses, which Curse of the Elements casts around its target.
    constexpr uint32 JINX_SECONDARIES[] =
    {
        85547,  // Jinx: Curse of the Elements, rank 1's 20 yards
        86105,  // Jinx: Curse of the Elements, rank 2's 40 yards
    };

    /// The cost auras Curse of Weakness puts on its target under Jinx, one per power.
    constexpr uint32 JINX_COST_AURAS[] =
    {
        85539,  // rage
        85540,  // energy
        85541,  // runic power
        85542,  // focus
    };

    static_assert(SortedBySpellId(JINX_SECONDARIES), "Jinx secondary ids are sorted, each once");
    static_assert(SortedBySpellId(JINX_COST_AURAS), "Jinx cost aura ids are sorted, each once");
}

bool Spells::IsJinxSecondaryWithACostAura(uint32 secondaryId, uint32 costId)
{
    return Holds(JINX_SECONDARIES, secondaryId) && Holds(JINX_COST_AURAS, costId);
}

namespace
{
    /// The warlock's demons' scaling passives, "Warlock Pet Scaling 01" to "06" in the client's data.
    constexpr uint32 PET_SCALING_PASSIVES[] =
    {
        34947,  // 01: maximum health, attack power, spell damage
        34956,  // 02: maximum mana, armor and fire resistance
        34957,  // 03: frost, arcane and nature resistance
        34958,  // 04: shadow resistance, mana regeneration, spell hit
        61013,  // 05: hit, spell hit, expertise
        89953,  // 06: crit, haste, spell penetration
    };

    static_assert(SortedBySpellId(PET_SCALING_PASSIVES), "pet scaling passive ids are sorted, each once");

    /// The attribute bits a family passive holds: ability, passive, and the two bits above passive.
    constexpr uint32 FAMILY_PASSIVE_ATTRIBUTES =
        SPELL_ATTR_ABILITY | SPELL_ATTR_PASSIVE | SPELL_ATTR_UNK7 | SPELL_ATTR_UNK8;
}

bool Spells::PetScalingPassive(uint32 spellId)
{
    return Holds(PET_SCALING_PASSIVES, spellId);
}

bool Spells::LearnedAsFamilyPassive(uint32 attributes, uint32 spellId)
{
    return (attributes & FAMILY_PASSIVE_ATTRIBUTES) == FAMILY_PASSIVE_ATTRIBUTES || PetScalingPassive(spellId);
}

namespace
{
    /// The Tamed Pet Passives of the warlock's demons, one for each family: the Voidwalker's, the Imp's, the Succubus',
    /// the Felhunter's and the Felguard's. Each holds the demon's done percent (an aura of MOD_DAMAGE_PERCENT_DONE for
    /// the physical school and one for the magic schools) at 0 base points and the class mask of the warlock's Mastery:
    /// Master Demonologist's spell modifier adds its amount, so that the amount follows the owner's mastery.
    constexpr uint32 DEMON_MASTERY_PASSIVES[] =
    {
        18727,  // Voidwalker
        18728,  // Imp
        18729,  // Succubus
        18730,  // Felhunter
        30147,  // Felguard
    };

    static_assert(SortedBySpellId(DEMON_MASTERY_PASSIVES), "demon mastery passive ids are sorted, each once");
}

bool Spells::DemonMasteryPassive(uint32 spellId)
{
    return Holds(DEMON_MASTERY_PASSIVES, spellId);
}

namespace
{
    /// The warlock's banes, which the client's data types as curses.
    constexpr uint32 WARLOCK_BANES[] =
    {
        603,    // Bane of Doom
        980,    // Bane of Agony
        80240,  // Bane of Havoc
    };

    static_assert(SortedBySpellId(WARLOCK_BANES), "warlock bane ids are sorted, each once");
}

bool Spells::IsWarlockBane(uint32 spellId)
{
    return Holds(WARLOCK_BANES, spellId);
}

namespace
{
    /// A spell and the SpellSpecific it is classified as.
    struct SpecificRow
    {
        uint32 spellId;
        SpellSpecific specific;
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(SpecificRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    /// The spells of the warlock's family, banes apart (WARLOCK_BANES), that the client's data gives a SpellSpecific by the
    /// old tests of the family's case of GetSpellSpecific: the dispel type curse, the armor mask and the mask of
    /// Unstable Affliction and Immolate. Each row is a spell of that family that a test caught, tested in that order, but
    /// Drain Life under Soulburn (89420): the armor test caught it by its third mask word's bit, so it and an enemy
    /// warlock's armor on one unit took each other off; it is a plain spell here.
    constexpr SpecificRow WARLOCK_SPELL_SPECIFICS[] =
    {
        { 265, SPELL_UA_IMMOLATE },         // Area Death (TEST), a test spell of the mask
        { 348, SPELL_UA_IMMOLATE },         // Immolate
        { 687, SPELL_WARLOCK_ARMOR },       // Demon Armor
        { 702, SPELL_CURSE },               // Curse of Weakness
        { 1490, SPELL_CURSE },              // Curse of the Elements
        { 1714, SPELL_CURSE },              // Curse of Tongues
        { 12256, SPELL_UA_IMMOLATE },       // a test spell of the mask
        { 18223, SPELL_CURSE },             // Curse of Exhaustion
        { 18671, SPELL_CURSE },             // Curse of Agony, a creature's
        { 28176, SPELL_WARLOCK_ARMOR },     // Fel Armor
        { 29539, SPELL_CURSE },             // Curse of Exhaustion, a creature's
        { 29540, SPELL_CURSE },             // Curse of Past Burdens
        { 30108, SPELL_UA_IMMOLATE },       // Unstable Affliction
        { 30879, SPELL_UA_IMMOLATE },       // a test spell of the mask
        { 34438, SPELL_UA_IMMOLATE },       // Unstable Affliction, a creature's
        { 34439, SPELL_UA_IMMOLATE },       // Unstable Affliction, a creature's
        { 35183, SPELL_UA_IMMOLATE },       // Unstable Affliction, a creature's
        { 35958, SPELL_UA_IMMOLATE },       // Mana Bomb Explosion
        { 36541, SPELL_CURSE },             // Curse of Burning Shadows
        { 36831, SPELL_CURSE },             // Curse of the Elements, a creature's
        { 38027, SPELL_CURSE },             // Boiling Blood
        { 43556, SPELL_CURSE },             // Curse of the Sepulcher
        { 44267, SPELL_UA_IMMOLATE },       // Immolate, a creature's
        { 44332, SPELL_CURSE },             // Curse of the Elements, a creature's
        { 44520, SPELL_WARLOCK_ARMOR },     // Fel Armor, a creature's
        { 44977, SPELL_WARLOCK_ARMOR },     // Fel Armor, a creature's
        { 46191, SPELL_UA_IMMOLATE },       // Immolate, a creature's
        { 51261, SPELL_WARLOCK_ARMOR },     // a test buff of the armor mask
        { 51264, SPELL_WARLOCK_ARMOR },     // a test buff of the armor mask
        { 52592, SPELL_CURSE },             // Curse of Fatigue
        { 54090, SPELL_UA_IMMOLATE },       // Area Despawn, a test spell of the mask
        { 59368, SPELL_CURSE },             // Curse of Fatigue
        { 69404, SPELL_CURSE },             // Curse of Agony, a creature's
        { 71112, SPELL_CURSE },             // Curse of Agony, a creature's
        { 75015, SPELL_CURSE },             // Curse of Shadows
        { 75021, SPELL_CURSE },             // Prismatic Gaze
        { 75527, SPELL_CURSE },             // Haunted Touch
        { 95737, SPELL_WARLOCK_ARMOR },     // a test buff of the armor mask
    };

    static_assert(SortedBySpellId(WARLOCK_SPELL_SPECIFICS), "warlock spell specific rows are sorted by spell id, each once");

    /// The kinds of warlock aura that share an icon in the client's data, which the old stacking case told apart by
    /// icon: a Corruption (icon 313), a Seed of Corruption (1932), an Unstable Affliction (2039), a Bane of Agony or
    /// Curse of Agony (544), a Bane of Doom (91), Shadowflame (3317), Siphon Life (152), Drain Life (546) and the
    /// auras of Metamorphosis (3314).
    enum StackingKind
    {
        KIND_NONE = 0,
        KIND_CORRUPTION,
        KIND_SEED,
        KIND_UNSTABLE_AFFLICTION,
        KIND_AGONY,
        KIND_DOOM,
        KIND_SHADOWFLAME,
        KIND_SIPHON_LIFE,
        KIND_DRAIN_LIFE,
        KIND_METAMORPHOSIS
    };

    /// A spell and its kind.
    struct KindRow
    {
        uint32 spellId;
        StackingKind kind;
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(KindRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    /// The spells of the warlock's family that a unit can hold (an aura effect, not passive) whose icon is one the old
    /// stacking case named. The two kinds the case tested for a visual (Corruption and Seed) are held only by spells
    /// with one: the Soulburn marks of icon 1932 (93312, 93313) have none and are no Seed here.
    constexpr KindRow WARLOCK_STACKING_KINDS[] =
    {
        { 172, KIND_CORRUPTION },           // Corruption
        { 603, KIND_DOOM },                 // Bane of Doom
        { 689, KIND_DRAIN_LIFE },           // Drain Life
        { 980, KIND_AGONY },                // Bane of Agony
        { 18376, KIND_CORRUPTION },         // Corruption, a creature's
        { 18671, KIND_AGONY },              // Curse of Agony, a creature's
        { 21068, KIND_CORRUPTION },         // Corruption, a creature's
        { 27243, KIND_SEED },               // Seed of Corruption
        { 30108, KIND_UNSTABLE_AFFLICTION },// Unstable Affliction
        { 30412, KIND_DRAIN_LIFE },         // Drain Life, a creature's
        { 30938, KIND_CORRUPTION },         // Corruption, a creature's
        { 31405, KIND_CORRUPTION },         // Corruption, a creature's
        { 32063, KIND_CORRUPTION },         // Corruption, a creature's
        { 32197, KIND_CORRUPTION },         // Corruption, a creature's
        { 32863, KIND_SEED },               // Seed of Corruption, a creature's
        { 34438, KIND_UNSTABLE_AFFLICTION },// Unstable Affliction, a creature's
        { 34439, KIND_UNSTABLE_AFFLICTION },// Unstable Affliction, a creature's
        { 35183, KIND_UNSTABLE_AFFLICTION },// Unstable Affliction, a creature's
        { 35195, KIND_SIPHON_LIFE },        // Siphon Life, a creature's DoT
        { 36123, KIND_SEED },               // Seed of Corruption, a creature's
        { 37113, KIND_CORRUPTION },         // Corruption, a creature's
        { 38252, KIND_SEED },               // Seed of Corruption, a creature's
        { 39212, KIND_CORRUPTION },         // Corruption, a creature's
        { 39367, KIND_SEED },               // Seed of Corruption, a creature's
        { 39621, KIND_CORRUPTION },         // Corruption, a creature's
        { 41597, KIND_SIPHON_LIFE },        // Siphon Life, a creature's DoT
        { 41988, KIND_CORRUPTION },         // Corruption, a creature's
        { 44141, KIND_SEED },               // Seed of Corruption, a creature's
        { 47241, KIND_METAMORPHOSIS },      // Metamorphosis
        { 47782, KIND_CORRUPTION },         // Corruption, a creature's
        { 47960, KIND_SHADOWFLAME },        // Shadowflame
        { 50027, KIND_SIPHON_LIFE },        // Tug Soul, a creature's DoT of Siphon Life's icon
        { 54501, KIND_DOOM },               // Consume Shadows, the Voidwalker's, of Bane of Doom's icon
        { 54817, KIND_METAMORPHOSIS },      // Metamorphosis' companion aura
        { 54879, KIND_METAMORPHOSIS },      // Metamorphosis' companion aura
        { 56898, KIND_CORRUPTION },         // Corruption, a creature's
        { 58811, KIND_CORRUPTION },         // Corruption, a creature's
        { 61610, KIND_METAMORPHOSIS },      // Metamorphosis' companion aura
        { 69404, KIND_AGONY },              // Curse of Agony, a creature's
        { 70388, KIND_SEED },               // Seed of Corruption, a creature's
        { 71112, KIND_AGONY },              // Curse of Agony, a creature's
        { 82811, KIND_CORRUPTION },         // Corrupted Dreams, a creature's DoT of Corruption's icon
        { 87389, KIND_CORRUPTION },         // Corruption, the spell Soulburn: Seed of Corruption spreads
        { 89420, KIND_DRAIN_LIFE },         // Drain Life, under Soulburn
    };

    static_assert(SortedBySpellId(WARLOCK_STACKING_KINDS), "warlock stacking kind rows are sorted by spell id, each once");

    /// What a kind of aura answers beside another kind, in either order; none when the rules name no such pair.
    Spells::WarlockStacking AnswerForKinds(StackingKind a, StackingKind b)
    {
        auto pair = [a, b](StackingKind x, StackingKind y) { return (a == x && b == y) || (a == y && b == x); };

        // Siphon Life and Drain Life
        if (pair(KIND_SIPHON_LIFE, KIND_DRAIN_LIFE))
        {
            return Spells::WARLOCK_STACKING_STACK;
        }
        // Corruption and Seed of Corruption: the Seed replaces the Corruption and the reverse
        if (pair(KIND_CORRUPTION, KIND_SEED))
        {
            return Spells::WARLOCK_STACKING_NO_STACK;
        }
        // Corruption and Unstable Affliction
        if (pair(KIND_CORRUPTION, KIND_UNSTABLE_AFFLICTION))
        {
            return Spells::WARLOCK_STACKING_STACK;
        }
        // Corruption or Unstable Affliction, and Agony or Doom
        if ((a == KIND_CORRUPTION || a == KIND_UNSTABLE_AFFLICTION) && (b == KIND_AGONY || b == KIND_DOOM))
        {
            return Spells::WARLOCK_STACKING_STACK;
        }
        if ((b == KIND_CORRUPTION || b == KIND_UNSTABLE_AFFLICTION) && (a == KIND_AGONY || a == KIND_DOOM))
        {
            return Spells::WARLOCK_STACKING_STACK;
        }
        // Shadowflame and Agony, Shadowflame and Doom
        if (pair(KIND_SHADOWFLAME, KIND_AGONY) || pair(KIND_SHADOWFLAME, KIND_DOOM))
        {
            return Spells::WARLOCK_STACKING_STACK;
        }
        // Metamorphosis' auras among themselves, a spell beside itself included
        if (a == KIND_METAMORPHOSIS && b == KIND_METAMORPHOSIS)
        {
            return Spells::WARLOCK_STACKING_STACK;
        }
        return Spells::WARLOCK_STACKING_NONE;
    }

    /// A pair of spells that stand together though they share an icon and no other rule names them.
    struct StackingPair
    {
        uint32 first;
        uint32 second;
        Spells::WarlockStacking answer;
    };

    /// Pairs of spells that share an icon and that the warlock's talents put on one unit, which the generic rule of one
    /// icon would make replace each other. Aftermath's daze (18118) and stun (85387) have one icon
    /// and no modifier effect, so a Rain of Fire stun would end a Conflagrate daze and the reverse; Bane of Havoc (80240)
    /// and its tracker (85466) have one icon and are neither passive, so another warlock's Havoc landing on a warlock
    /// would take his own tracker off him, and his own Havoc's tracker would take an enemy's bane from him. Each pair
    /// stands together. Each pair is written once, the lesser id first, and sorted by it.
    constexpr StackingPair WARLOCK_STACKING_PAIRS[] =
    {
        { 18118, 85387, Spells::WARLOCK_STACKING_STACK },   // Aftermath's daze and stun
        { 80240, 85466, Spells::WARLOCK_STACKING_STACK },   // Bane of Havoc and its tracker
    };

    template <std::size_t N>
    constexpr bool SortedPairs(StackingPair const (&rows)[N])
    {
        for (std::size_t i = 0; i < N; ++i)
        {
            if (!(rows[i].first < rows[i].second) || (i > 0 && !(rows[i - 1].first < rows[i].first)))
            {
                return false;
            }
        }
        return true;
    }

    static_assert(SortedPairs(WARLOCK_STACKING_PAIRS), "warlock stacking pairs are written lesser id first and sorted, each once");

    StackingKind KindOf(uint32 spellId)
    {
        KindRow const* end = std::end(WARLOCK_STACKING_KINDS);
        KindRow const* row = std::lower_bound(std::begin(WARLOCK_STACKING_KINDS), end, spellId,
                                              [](KindRow const& r, uint32 id) { return r.spellId < id; });
        return row != end && row->spellId == spellId ? row->kind : KIND_NONE;
    }
}

SpellSpecific Spells::WarlockSpellSpecific(uint32 spellId)
{
    if (IsWarlockBane(spellId))
    {
        return SPELL_BANE;
    }
    SpecificRow const* end = std::end(WARLOCK_SPELL_SPECIFICS);
    SpecificRow const* row = std::lower_bound(std::begin(WARLOCK_SPELL_SPECIFICS), end, spellId,
                                              [](SpecificRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? row->specific : SPELL_NORMAL;
}

Spells::WarlockStacking Spells::WarlockStackingAnswer(uint32 spellId_1, uint32 spellId_2)
{
    uint32 const first = spellId_1 < spellId_2 ? spellId_1 : spellId_2;
    uint32 const second = spellId_1 < spellId_2 ? spellId_2 : spellId_1;
    for (StackingPair const& pair : WARLOCK_STACKING_PAIRS)
    {
        if (pair.first == first && pair.second == second)
        {
            return pair.answer;
        }
    }

    StackingKind const kind1 = KindOf(spellId_1);
    StackingKind const kind2 = KindOf(spellId_2);
    return kind1 != KIND_NONE && kind2 != KIND_NONE ? AnswerForKinds(kind1, kind2) : WARLOCK_STACKING_NONE;
}

namespace
{
    /// The spells of the mage's family that the client's data gives a SpellSpecific by the old tests of the family's case
    /// of GetSpellSpecific: the armor mask (the family bits of Mage, Frost and Molten Armor, 0x12040000) and the
    /// polymorph test (the bit 0x1000000 with a confuse aura at effect 0). Each row is a spell of that family that a
    /// test caught; the confuse test is part of the list, no longer a test.
    // generated from the 4.3.4 client data (armor, then polymorph)
    constexpr SpecificRow MAGE_SPELL_SPECIFICS[] =
    {
        { 118, SPELL_MAGE_POLYMORPH },          // Polymorph [class]
        { 6117, SPELL_MAGE_ARMOR },             // Mage Armor [class]
        { 7302, SPELL_MAGE_ARMOR },             // Frost Armor [class]
        { 28271, SPELL_MAGE_POLYMORPH },        // Polymorph Turtle [class]
        { 28272, SPELL_MAGE_POLYMORPH },        // Polymorph Pig [class]
        { 30482, SPELL_MAGE_ARMOR },            // Molten Armor [class]
        { 35915, SPELL_MAGE_ARMOR },            // Molten Armor [other]
        { 35917, SPELL_MAGE_ARMOR },            // Fiery Intellect [other]
        { 36881, SPELL_MAGE_ARMOR },            // Ice Armor [other]
        { 53325, SPELL_MAGE_POLYMORPH },        // SelfSheep Rank 4 [other]
        { 59634, SPELL_MAGE_POLYMORPH },        // Polymorph - Penguin [other]
        { 61025, SPELL_MAGE_POLYMORPH },        // Polymorph Serpent [other]
        { 61305, SPELL_MAGE_POLYMORPH },        // Polymorph Black Cat [class]
        { 61721, SPELL_MAGE_POLYMORPH },        // Polymorph Rabbit [class]
        { 61780, SPELL_MAGE_POLYMORPH },        // Polymorph Turkey [other]
        { 71319, SPELL_MAGE_POLYMORPH },        // Polymorph Turkey [other]
        { 79563, SPELL_MAGE_ARMOR },            // Ice Armor [other]
    };

    static_assert(SortedBySpellId(MAGE_SPELL_SPECIFICS), "mage spell specific rows are sorted by spell id, each once");

    /// The kinds of aura the old stacking case of the mage's family told apart, as bits: Blizzard and what shares its
    /// mask (the creatures' Void Zones, Blizzards and tests), a Chilled or Cone of Cold (the mask 0x100000), Living
    /// Bomb, Ignite, a Fireball (the mask 0x1: Fireball and the creatures' Throws), Pyroblast, an Arcane Brilliance or
    /// Intellect (icon 125) and Insight (18820, a generic spell).
    enum MageKind
    {
        MAGE_KIND_BLIZZARD = 0x01,
        MAGE_KIND_CHILL = 0x02,
        MAGE_KIND_LIVING_BOMB = 0x04,
        MAGE_KIND_IGNITE = 0x08,
        MAGE_KIND_FIREBALL = 0x10,
        MAGE_KIND_PYROBLAST = 0x20,
        MAGE_KIND_ARCANE_BRILLIANCE = 0x40,
        MAGE_KIND_INSIGHT = 0x80
    };

    /// A spell and the kinds it is, as MageKind bits (an id may carry two).
    struct MageKindRow
    {
        uint32 spellId;
        uint32 kinds;
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(MageKindRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    /// The spells of the mage's family (and Insight) the old stacking rules named by mask, icon or id. The rules read
    /// the pair in either order, so the kinds are asked of each spell alone.
    // generated from the 4.3.4 client data (blizzard chill livingbomb ignite fireball pyroblast icon125, one query each)
    constexpr MageKindRow MAGE_STACKING_KINDS[] =
    {
        { 10, MAGE_KIND_BLIZZARD },                     // Blizzard [class]
        { 133, MAGE_KIND_FIREBALL },                    // Fireball [class]
        { 1459, MAGE_KIND_ARCANE_BRILLIANCE },          // Arcane Brilliance [class]
        { 6136, MAGE_KIND_CHILL },                      // Chilled [other]
        { 7321, MAGE_KIND_CHILL },                      // Chilled [other]
        { 11366, MAGE_KIND_PYROBLAST },                 // Pyroblast [class]
        { 12484, MAGE_KIND_CHILL },                     // Chilled Rank 1 [class]
        { 12485, MAGE_KIND_CHILL },                     // Chilled Rank 2 [class]
        { 12486, MAGE_KIND_CHILL },                     // Chilled Rank 3 [other]
        { 12531, MAGE_KIND_CHILL },                     // Chilling Touch [other]
        { 12557, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 12611, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 12654, MAGE_KIND_IGNITE },                    // Ignite [class]
        { 13326, MAGE_KIND_ARCANE_BRILLIANCE },         // Arcane Intellect [other]
        { 15244, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 15850, MAGE_KIND_CHILL },                     // Chilled [other]
        { 16876, MAGE_KIND_ARCANE_BRILLIANCE },         // Arcane Intellect Rank 5 [other]
        { 17011, MAGE_KIND_CHILL },                     // Freezing Claw [other]
        { 18101, MAGE_KIND_CHILL },                     // Chilled Rank 1 [other]
        { 18820, MAGE_KIND_INSIGHT },                   // Insight [generic]
        { 20828, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 21230, MAGE_KIND_FIREBALL },                  // Fireball, Improved DoT [other]
        { 22746, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 27618, MAGE_KIND_BLIZZARD },                  // Blizzard Rank 6 [other]
        { 30095, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 30539, MAGE_KIND_BLIZZARD },                  // Void Zone [other]
        { 30744, MAGE_KIND_BLIZZARD },                  // Lesser Shadow Fissure [other]
        { 31257, MAGE_KIND_CHILL },                     // Chilled [other]
        { 32366, MAGE_KIND_BLIZZARD },                  // Summon Void Zone [other]
        { 32557, MAGE_KIND_ARCANE_BRILLIANCE },         // Test Int [other]
        { 34752, MAGE_KIND_CHILL },                     // Freezing Touch [other]
        { 36119, MAGE_KIND_BLIZZARD },                  // Void Zone [other]
        { 36880, MAGE_KIND_ARCANE_BRILLIANCE },         // Arcane Intellect [other]
        { 37014, MAGE_KIND_BLIZZARD },                  // Void Zone [other]
        { 37063, MAGE_KIND_BLIZZARD },                  // Void Zone [other]
        { 37265, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 37921, MAGE_KIND_FIREBALL },                  // Test Spiral Rank 1 [other]
        { 38274, MAGE_KIND_FIREBALL },                  // TEST Item Main Hand Rank 1 [other]
        { 38275, MAGE_KIND_FIREBALL },                  // TEST Ammo Basic Rank 1 [other]
        { 38276, MAGE_KIND_FIREBALL },                  // TEST Ammo Preferred Rank 1 [other]
        { 38384, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 38557, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38558, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38559, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38560, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38561, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38562, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38563, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38564, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38565, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38566, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38567, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38568, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38569, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38570, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 38644, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 39235, MAGE_KIND_ARCANE_BRILLIANCE },         // Arcane Intellect Rank 6 [other]
        { 39893, MAGE_KIND_BLIZZARD },                  // Ron's Test Spell #3 [other]
        { 40822, MAGE_KIND_FIREBALL },                  // ZoomTemp Rank 1 [other]
        { 41060, MAGE_KIND_FIREBALL },                  // Return [other]
        { 41346, MAGE_KIND_FIREBALL },                  // Poisonous Throw [other]
        { 42208, MAGE_KIND_BLIZZARD },                  // Blizzard [class]
        { 42332, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 42357, MAGE_KIND_FIREBALL },                  // Axe Volley [other]
        { 42359, MAGE_KIND_FIREBALL },                  // Axe Volley [other]
        { 42412, MAGE_KIND_FIREBALL },                  // Throw Chum [other]
        { 43409, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 43515, MAGE_KIND_FIREBALL },                  // Cosmetic - Ashli's Fireball [other]
        { 43520, MAGE_KIND_FIREBALL },                  // Cosmetic - Ashli's Fireball 01 [other]
        { 43525, MAGE_KIND_FIREBALL },                  // Cosmetic - Ashli's Fireball 02 [other]
        { 43665, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 43993, MAGE_KIND_FIREBALL },                  // Harpoon Rank 1 [other]
        { 44178, MAGE_KIND_BLIZZARD },                  // Blizzard [other]
        { 44457, MAGE_KIND_LIVING_BOMB },               // Living Bomb [class]
        { 45525, MAGE_KIND_ARCANE_BRILLIANCE },         // Arcane Intellect [other]
        { 46195, MAGE_KIND_BLIZZARD },                  // Blizzard [other]
        { 46440, MAGE_KIND_FIREBALL },                  // Cosmetic - Ashli's Fireball TEST [other]
        { 46580, MAGE_KIND_CHILL },                     // TEST - Frostfire 2 Rank 1 [other]
        { 46602, MAGE_KIND_FIREBALL },                  // VehicleScriptTest Rank 1 [other]
        { 46704, MAGE_KIND_FIREBALL },                  // Raelorasz Fireball [other]
        { 46745, MAGE_KIND_CHILL },                     // Chilling Touch [other]
        { 46984, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 47700, MAGE_KIND_CHILL },                     // Crystal Freeze [other]
        { 48975, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 49512, MAGE_KIND_FIREBALL },                  // Fireball [other]
        { 50302, MAGE_KIND_CHILL },                     // Shard Spray [other]
        { 51235, MAGE_KIND_FIREBALL },                  // Dan's Test Fireball Rank 1 [other]
        { 51236, MAGE_KIND_FIREBALL },                  // Dan's Test Iceblast Rank 1 [other]
        { 52356, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 54540, MAGE_KIND_CHILL },                     // Test Frostbolt Weapon Rank 2 [other]
        { 57051, MAGE_KIND_CHILL },                     // Shard Spray [other]
        { 57924, MAGE_KIND_ARCANE_BRILLIANCE },         // Glyph of Arcane Brilliance [class]
        { 59138, MAGE_KIND_FIREBALL },                  // Throw Weapon [other]
        { 59603, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 68669, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 68812, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 69608, MAGE_KIND_FIREBALL },                  // Fireball Rank 1 [other]
        { 71023, MAGE_KIND_IGNITE },                    // Languish [other]
        { 73910, MAGE_KIND_FIREBALL },                  // Ron's Test Fireball [other]
        { 75761, MAGE_KIND_CHILL },                     // Bubble Blast [other]
        { 75775, MAGE_KIND_CHILL },                     // Throw Gears [other]
        { 76102, MAGE_KIND_CHILL },                     // Gust [other]
        { 76733, MAGE_KIND_CHILL },                     // Flame Wave [other]
        { 76735, MAGE_KIND_CHILL },                     // Flame Wave [other]
        { 78743, MAGE_KIND_CHILL },                     // Bubblebeam [other]
        { 79057, MAGE_KIND_ARCANE_BRILLIANCE },         // Arcane Brilliance [other]
        { 79058, MAGE_KIND_ARCANE_BRILLIANCE },         // Arcane Brilliance [other]
        { 79280, MAGE_KIND_CHILL },                     // Gust [other]
        { 79289, MAGE_KIND_CHILL },                     // Gust [other]
        { 79579, MAGE_KIND_ARCANE_BRILLIANCE },         // Ron's Test Arcane Intellect [other]
        { 82488, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 82801, MAGE_KIND_FIREBALL },                  // Foreman's Pickaxe [other]
        { 82886, MAGE_KIND_LIVING_BOMB },               // Living Bomb [other]
        { 83918, MAGE_KIND_CHILL },                     // Shuriken Toss [other]
        { 83920, MAGE_KIND_CHILL },                     // Throw Bananas [other]
        { 85746, MAGE_KIND_FIREBALL },                  // Throw [other]
        { 85786, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 90052, MAGE_KIND_CHILL },                     // Cone of Cold [other]
        { 92315, MAGE_KIND_PYROBLAST },                 // Pyroblast! [class]
        { 95917, MAGE_KIND_FIREBALL },                  // Test Fireball [other]
        { 97069, MAGE_KIND_BLIZZARD },                  // Blizzard TEST [other]
        { 101684, MAGE_KIND_CHILL },                    // Bubblebeam [other]
        { 105040, MAGE_KIND_BLIZZARD },                 // Ron's Test Blizzard [other]
        { 107835, MAGE_KIND_CHILL },                    // Cleansing Flames [other]
        { 109847, MAGE_KIND_CHILL },                    // Cleansing Flames [other]
        { 109849, MAGE_KIND_CHILL },                    // Cleansing Flames [other]
    };

    static_assert(SortedBySpellId(MAGE_STACKING_KINDS), "mage stacking kind rows are sorted by spell id, each once");

    uint32 MageKindsOf(uint32 spellId)
    {
        MageKindRow const* end = std::end(MAGE_STACKING_KINDS);
        MageKindRow const* row = std::lower_bound(std::begin(MAGE_STACKING_KINDS), end, spellId,
                                                  [](MageKindRow const& r, uint32 id) { return r.spellId < id; });
        return row != end && row->spellId == spellId ? row->kinds : 0;
    }

    /// Whether the kinds of two spells make one of the four pairs that stand together, in either order.
    bool MageKindsStandTogether(uint32 a, uint32 b)
    {
        auto pair = [a, b](uint32 x, uint32 y) { return ((a & x) && (b & y)) || ((a & y) && (b & x)); };
        return pair(MAGE_KIND_BLIZZARD, MAGE_KIND_CHILL) || pair(MAGE_KIND_LIVING_BOMB, MAGE_KIND_IGNITE) ||
               pair(MAGE_KIND_FIREBALL, MAGE_KIND_PYROBLAST) || pair(MAGE_KIND_ARCANE_BRILLIANCE, MAGE_KIND_INSIGHT);
    }

    /// The spells of the priest's family that the client's data gives a SpellSpecific by the old test of the family's case
    /// of GetSpellSpecific: the foods' Well Fed (castable while sitting, broken by an auto attack, icon 52 or 79).
    // generated from the 4.3.4 client data (wellfed)
    constexpr SpecificRow PRIEST_SPELL_SPECIFICS[] =
    {
        { 18125, SPELL_WELL_FED },       // Blessed Sunfruit [other]
        { 18141, SPELL_WELL_FED },       // Blessed Sunfruit Juice [other]
        { 23697, SPELL_WELL_FED },       // Alterac Spring Water [other]
    };

    static_assert(SortedBySpellId(PRIEST_SPELL_SPECIFICS), "priest spell specific rows are sorted by spell id, each once");

    /// The kinds of aura the old stacking case of the priest's family told apart, as bits: Devouring Plague, Chakra (the
    /// bit the old rule read as Shadow Vulnerability), the Starshards and the Holy Words (the mask 0x200000), Shadow
    /// Word: Pain (the mask 0x8000), Dispersion and its mana regeneration.
    enum PriestKind
    {
        PRIEST_KIND_DEVOURING_PLAGUE = 0x01,
        PRIEST_KIND_CHAKRA = 0x02,
        PRIEST_KIND_STARSHARDS = 0x04,
        PRIEST_KIND_SHADOW_WORD_PAIN = 0x08,
        PRIEST_KIND_DISPERSION = 0x10,
        PRIEST_KIND_DISPERSION_REGEN = 0x20
    };

    /// A spell and the kinds it is, as PriestKind bits.
    struct PriestKindRow
    {
        uint32 spellId;
        uint32 kinds;
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(PriestKindRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    /// The spells of the priest's family the old stacking rules named by mask or id. The rules read the pair in either
    /// order, so the kinds are asked of each spell alone.
    // generated from the 4.3.4 client data (dp shadowvuln starshards swp: the ids of the stacking kinds)
    constexpr PriestKindRow PRIEST_STACKING_KINDS[] =
    {
        { 589, PRIEST_KIND_SHADOW_WORD_PAIN },          // Shadow Word: Pain [class]
        { 2944, PRIEST_KIND_DEVOURING_PLAGUE },         // Devouring Plague [class]
        { 14751, PRIEST_KIND_CHAKRA },                  // Chakra [class]
        { 27605, PRIEST_KIND_SHADOW_WORD_PAIN },        // Shadow Word: Pain Rank 8 [other]
        { 27636, PRIEST_KIND_STARSHARDS },              // Starshards [other]
        { 47585, PRIEST_KIND_DISPERSION },              // Dispersion [class]
        { 60069, PRIEST_KIND_DISPERSION_REGEN },        // Dispersion [other]
        { 88625, PRIEST_KIND_STARSHARDS },              // Holy Word: Chastise [class]
        { 88684, PRIEST_KIND_STARSHARDS },              // Holy Word: Serenity [other]
        { 88685, PRIEST_KIND_STARSHARDS },              // Holy Word: Sanctuary [other]
        { 88686, PRIEST_KIND_STARSHARDS },              // Holy Word: Sanctuary [other]
    };

    static_assert(SortedBySpellId(PRIEST_STACKING_KINDS), "priest stacking kind rows are sorted by spell id, each once");

    uint32 PriestKindsOf(uint32 spellId)
    {
        PriestKindRow const* end = std::end(PRIEST_STACKING_KINDS);
        PriestKindRow const* row = std::lower_bound(std::begin(PRIEST_STACKING_KINDS), end, spellId,
                                                    [](PriestKindRow const& r, uint32 id) { return r.spellId < id; });
        return row != end && row->spellId == spellId ? row->kinds : 0;
    }

    /// Whether the kinds of two spells make one of the three pairs that stand together, in either order.
    bool PriestKindsStandTogether(uint32 a, uint32 b)
    {
        auto pair = [a, b](uint32 x, uint32 y) { return ((a & x) && (b & y)) || ((a & y) && (b & x)); };
        return pair(PRIEST_KIND_DEVOURING_PLAGUE, PRIEST_KIND_CHAKRA) ||
               pair(PRIEST_KIND_STARSHARDS, PRIEST_KIND_SHADOW_WORD_PAIN) ||
               pair(PRIEST_KIND_DISPERSION, PRIEST_KIND_DISPERSION_REGEN);
    }

    /// The spells the old test of the shaman's family answered SPELL_ELEMENTAL_SHIELD for: the family mask bits 10
    /// (Lightning Shield), 37 (Water Shield) and 42 (Earth Shield), and the Ten Storms proc shield (23552) by id. One
    /// elemental shield stands on a target at a time, from any caster. The client's data gives the mask to twelve spells.
    // generated from the 4.3.4 client data (family 11, mask 0x42000000400)
    constexpr SpecificRow SHAMAN_SPELL_SPECIFICS[] =
    {
        { 324, SPELL_ELEMENTAL_SHIELD },    // Lightning Shield: mask bit 10
        { 974, SPELL_ELEMENTAL_SHIELD },    // Earth Shield: mask bit 42
        { 23552, SPELL_ELEMENTAL_SHIELD },  // Lightning Shield, the free shield of the Ten Storms bonus: by id (its mask is 0)
        { 26364, SPELL_ELEMENTAL_SHIELD },  // Lightning Shield's damage: mask bit 10
        { 27635, SPELL_ELEMENTAL_SHIELD },  // Lightning Shield's damage, the free shield's: mask bit 10
        { 32642, SPELL_ELEMENTAL_SHIELD },  // Spore Cloud, a creature's passive: mask bit 10
        { 34828, SPELL_ELEMENTAL_SHIELD },  // Water Shield, a creature's 4 s aura: mask bit 10
        { 35320, SPELL_ELEMENTAL_SHIELD },  // Electric Skin, a creature's shield damage: mask bit 10
        { 52127, SPELL_ELEMENTAL_SHIELD },  // Water Shield: mask bit 37
        { 52128, SPELL_ELEMENTAL_SHIELD },  // Water Shield's orb: mask bit 37
        { 79949, SPELL_ELEMENTAL_SHIELD },  // Water Shield, a copy with its own orb: mask bit 37
        { 79950, SPELL_ELEMENTAL_SHIELD },  // Water Shield's orb, the copy's: mask bit 37
        { 88767, SPELL_ELEMENTAL_SHIELD },  // Fulmination's damage, which spends Lightning Shield's charges: mask bit 10
    };

    static_assert(SortedBySpellId(SHAMAN_SPELL_SPECIFICS), "shaman spell specific rows are sorted by spell id, each once");

    /// The spells of the paladin's family that the client's data gives a SpellSpecific by the old tests of the family's
    /// case of GetSpellSpecific, taken in their order: a seal (the family mask bits of the seals, with the first effect
    /// aimed at the caster), a blessing, a hand, a judgement (the judgements' mask bits with the third attribute word's
    /// 0x200 and an icon other than the Heart of the Crusader's) and an aura (the third mask word's 0x20). Seal of
    /// Justice is a seal by id: its mask bit is not among the old seal mask's.
    // generated from the 4.3.4 client data (family 10)
    constexpr SpecificRow PALADIN_SPELL_SPECIFICS[] =
    {
        { 465, SPELL_AURA },        // Devotion Aura
        { 1022, SPELL_HAND },       // Hand of Protection
        { 1038, SPELL_HAND },       // Hand of Salvation
        { 1044, SPELL_HAND },       // Hand of Freedom
        { 6940, SPELL_HAND },       // Hand of Sacrifice
        { 7294, SPELL_AURA },       // Retribution Aura
        { 19740, SPELL_BLESSING },  // Blessing of Might
        { 19746, SPELL_AURA },      // Concentration Aura
        { 19891, SPELL_AURA },      // Resistance Aura
        { 20154, SPELL_SEAL },      // Seal of Righteousness
        { 20164, SPELL_SEAL },      // Seal of Justice: by id, its mask bit 63 is outside the old seal mask
        { 20165, SPELL_SEAL },      // Seal of Insight
        { 20187, SPELL_JUDGEMENT }, // Judgement of Righteousness
        { 20217, SPELL_BLESSING },  // Blessing of Kings
        { 23415, SPELL_BLESSING },  // Improved Blessing of Protection
        { 25282, SPELL_BLESSING },  // Shield of Rajaxx
        { 29381, SPELL_BLESSING },  // Greater Blessing of Might
        { 31745, SPELL_BLESSING },  // Salvation
        { 31801, SPELL_SEAL },      // Seal of Truth
        { 31804, SPELL_JUDGEMENT }, // Judgement of Truth
        { 32223, SPELL_AURA },      // Crusader Aura
        { 32770, SPELL_BLESSING },  // Blessing of Light
        { 32778, SPELL_JUDGEMENT }, // Judgement of Command
        { 33127, SPELL_SEAL },      // Seal of Command
        { 33564, SPELL_BLESSING },  // Greater Blessing of Might
        { 35360, SPELL_BLESSING },  // Salvation
        { 36886, SPELL_BLESSING },  // Spiteful Fury
        { 37555, SPELL_SEAL },      // Mark of Light
        { 38008, SPELL_SEAL },      // Seal of Blood
        { 41450, SPELL_BLESSING },  // Blessing of Protection
        { 41459, SPELL_SEAL },      // Seal of Blood
        { 41461, SPELL_JUDGEMENT }, // Judgement of Blood
        { 43223, SPELL_BLESSING },  // Greater Blessing of Kings
        { 43940, SPELL_BLESSING },  // Greater Blessing of Might
        { 53733, SPELL_JUDGEMENT }, // Judgement of Corruption
        { 56520, SPELL_BLESSING },  // Blessing of Might, rank 10
        { 56521, SPELL_BLESSING },  // Blessing of Wisdom
        { 56525, SPELL_BLESSING },  // Blessing of Kings
        { 58054, SPELL_BLESSING },  // Blessing of Kings
        { 59191, SPELL_BLESSING },  // Kingly
        { 66115, SPELL_HAND },      // Hand of Freedom
        { 68055, SPELL_JUDGEMENT }, // Judgements of the Just
        { 68756, SPELL_HAND },      // Hand of Freedom
        { 68757, SPELL_HAND },      // Hand of Freedom
        { 68758, SPELL_HAND },      // Hand of Freedom
        { 70115, SPELL_BLESSING },  // 1% Threat Aura
        { 72065, SPELL_BLESSING },  // Shroud of Protection
        { 74500, SPELL_BLESSING },  // 1% Threat Aura
        { 79062, SPELL_BLESSING },  // Blessing of Kings
        { 79063, SPELL_BLESSING },  // Blessing of Kings
        { 79101, SPELL_BLESSING },  // Blessing of Might
        { 79102, SPELL_BLESSING },  // Blessing of Might
        { 79233, SPELL_BLESSING },  // 1% Threat Aura
        { 93744, SPELL_BLESSING },  // Blessing of Might
        { 94286, SPELL_SEAL },      // Protector of the Innocent
        { 94288, SPELL_SEAL },      // Protector of the Innocent
        { 94289, SPELL_SEAL },      // Protector of the Innocent
    };

    static_assert(SortedBySpellId(PALADIN_SPELL_SPECIFICS),
                  "paladin spell specific rows are sorted by spell id, each once");

    /// The kinds of aura the old stacking case of the shaman's family told apart.
    enum ShamanKind
    {
        SHAMAN_KIND_NONE = 0,
        SHAMAN_KIND_GHOST_WOLF
    };

    /// A spell and the kind it is.
    struct ShamanKindRow
    {
        uint32 spellId;
        ShamanKind kind;
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(ShamanKindRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    /// The Ghost Wolf auras of one icon (67) that carry no modifier aura: the generic rule of one icon would make each
    /// replace the other, but the form, its speed floor, a creature's transform and its speed aura stand together.
    // generated from the 4.3.4 client data (the held family 11 auras of icon 67; the passives 22801 and 59289 are exempt)
    constexpr ShamanKindRow SHAMAN_STACKING_KINDS[] =
    {
        { 2645, SHAMAN_KIND_GHOST_WOLF },   // Ghost Wolf: the form
        { 45528, SHAMAN_KIND_GHOST_WOLF },  // Ghost Wolf, a creature's transform
        { 47017, SHAMAN_KIND_GHOST_WOLF },  // Ghost Wolf Speed
        { 67116, SHAMAN_KIND_GHOST_WOLF },  // Ghost Wolf, the speed floor cast with the form
    };

    static_assert(SortedBySpellId(SHAMAN_STACKING_KINDS), "shaman stacking kind rows are sorted by spell id, each once");

    ShamanKind ShamanKindOf(uint32 spellId)
    {
        ShamanKindRow const* end = std::end(SHAMAN_STACKING_KINDS);
        ShamanKindRow const* row = std::lower_bound(std::begin(SHAMAN_STACKING_KINDS), end, spellId,
                                                    [](ShamanKindRow const& r, uint32 id) { return r.spellId < id; });
        return row != end && row->spellId == spellId ? row->kind : SHAMAN_KIND_NONE;
    }

    /// Whether two spells make a pair that stands together: two Ghost Wolf auras of different ids, or Bloodlust (2825)
    /// beside the warrior's Bloodthirst aura (23885), which share an icon, in either order. The old rule let 2825 stand
    /// beside nine auras of icon 38 and visual 0; the other eight are creatures' Bloodthirst auras that 2825 never
    /// reaches (they sit on the creature that casts them), so only 23885 is kept.
    bool ShamanPairStands(uint32 spellId_1, uint32 spellId_2)
    {
        if (spellId_1 == spellId_2)
        {
            return false;
        }
        if (ShamanKindOf(spellId_1) == SHAMAN_KIND_GHOST_WOLF && ShamanKindOf(spellId_2) == SHAMAN_KIND_GHOST_WOLF)
        {
            return true;
        }
        return (spellId_1 == 2825 && spellId_2 == 23885) || (spellId_1 == 23885 && spellId_2 == 2825);
    }

    /// The kinds of aura the old stacking cases of the warrior's family told apart.
    enum WarriorKind
    {
        WARRIOR_KIND_NONE = 0,
        WARRIOR_KIND_HAMSTRING,
        WARRIOR_KIND_IMPROVED_HAMSTRING_ROOT,
        WARRIOR_KIND_REND,
        WARRIOR_KIND_DEEP_WOUNDS,
        WARRIOR_KIND_DEFENSIVE_STANCE,
        WARRIOR_KIND_ARMOR_SCROLL
    };

    /// A spell and the kind it is.
    struct WarriorKindRow
    {
        uint32 spellId;
        WarriorKind kind;
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(WarriorKindRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    /// The warrior's auras whose pairs stand together though the generic rules would make one replace the other.
    // generated from the 4.3.4 client data: the warrior's spells of Hamstring's, Rend's and Deep Wounds' mask bits, and
    // the generic Armor auras of icon 276 and visual 196 (the Scrolls of Protection and the test spell 9234)
    constexpr WarriorKindRow WARRIOR_STACKING_KINDS[] =
    {
        { 71, WARRIOR_KIND_DEFENSIVE_STANCE },      // Defensive Stance
        { 772, WARRIOR_KIND_REND },                 // Rend: mask bit 5
        { 1715, WARRIOR_KIND_HAMSTRING },           // Hamstring: mask bit 1
        { 8091, WARRIOR_KIND_ARMOR_SCROLL },        // Armor (Scroll of Protection)
        { 8094, WARRIOR_KIND_ARMOR_SCROLL },        // Armor (Scroll of Protection)
        { 8095, WARRIOR_KIND_ARMOR_SCROLL },        // Armor (Scroll of Protection)
        { 9234, WARRIOR_KIND_ARMOR_SCROLL },        // Armor Debuff (TEST)
        { 12175, WARRIOR_KIND_ARMOR_SCROLL },       // Armor (Scroll of Protection)
        { 12721, WARRIOR_KIND_DEEP_WOUNDS },        // Deep Wounds: mask bit 36
        { 23694, WARRIOR_KIND_IMPROVED_HAMSTRING_ROOT }, // Improved Hamstring, the root: no mask
        { 24428, WARRIOR_KIND_HAMSTRING },          // Improved Hamstring: mask bit 1
        { 33079, WARRIOR_KIND_ARMOR_SCROLL },       // Armor (Scroll of Protection)
        { 43104, WARRIOR_KIND_DEEP_WOUNDS },        // Deep Wound: mask bit 36
        { 43196, WARRIOR_KIND_ARMOR_SCROLL },       // Armor (Scroll of Protection)
        { 58452, WARRIOR_KIND_ARMOR_SCROLL },       // Armor (Scroll of Protection)
        { 58453, WARRIOR_KIND_ARMOR_SCROLL },       // Armor (Scroll of Protection)
        { 84124, WARRIOR_KIND_REND },               // Gushing Wound: mask bit 5
        { 84154, WARRIOR_KIND_REND },               // Gushing Wound: mask bit 5
        { 84939, WARRIOR_KIND_REND },               // Rend: mask bit 5
        { 89344, WARRIOR_KIND_ARMOR_SCROLL },       // Armor (Scroll of Protection)
        { 94009, WARRIOR_KIND_REND },               // Rend: mask bit 5
    };

    static_assert(SortedBySpellId(WARRIOR_STACKING_KINDS), "warrior stacking kind rows are sorted by spell id, each once");

    WarriorKind WarriorKindOf(uint32 spellId)
    {
        WarriorKindRow const* end = std::end(WARRIOR_STACKING_KINDS);
        WarriorKindRow const* row = std::lower_bound(std::begin(WARRIOR_STACKING_KINDS), end, spellId,
                                                     [](WarriorKindRow const& r, uint32 id) { return r.spellId < id; });
        return row != end && row->spellId == spellId ? row->kind : WARRIOR_KIND_NONE;
    }

    /// Whether two kinds make a pair that stands together, in either order: Hamstring with Improved Hamstring's root,
    /// Rend with Deep Wounds, Defensive Stance with an Armor scroll.
    bool WarriorKindsStand(WarriorKind a, WarriorKind b)
    {
        if (a > b)
        {
            std::swap(a, b);
        }
        return (a == WARRIOR_KIND_HAMSTRING && b == WARRIOR_KIND_IMPROVED_HAMSTRING_ROOT) ||
               (a == WARRIOR_KIND_REND && b == WARRIOR_KIND_DEEP_WOUNDS) ||
               (a == WARRIOR_KIND_DEFENSIVE_STANCE && b == WARRIOR_KIND_ARMOR_SCROLL);
    }

    /// The warrior's stances: the players' three, the three of a creature in the Black Temple that EventAI and spell
    /// bars cast, and the three of the boss Bjarngrim in the Halls of Lightning. The client data marks them by one bit
    /// of the class mask (bit 23 of the first word), which no other warrior spell holds.
    // generated from the 4.3.4 client data: every warrior spell whose class mask holds bit 23 of the first word
    constexpr uint32 WARRIOR_STANCES[] =
    {
        71,                                         // Defensive Stance
        2457,                                       // Battle Stance
        2458,                                       // Berserker Stance
        41099,                                      // Battle Stance (the Black Temple creature's)
        41100,                                      // Berserker Stance (the Black Temple creature's)
        41101,                                      // Defensive Stance (the Black Temple creature's)
        53790,                                      // Defensive Stance (Bjarngrim's)
        53791,                                      // Berserker Stance (Bjarngrim's)
        53792,                                      // Battle Stance (Bjarngrim's)
    };

    static_assert(SortedBySpellId(WARRIOR_STANCES), "warrior stance ids are sorted, each once");

    /// A spell and the diminishing-returns group its control effect belongs to.
    struct DiminishingRow
    {
        uint32 spellId;
        DiminishingGroup group;
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(DiminishingRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    /// The spells the old tests of the mage's and the priest's cases of GetDiminishingReturnsGroupForSpell gave the
    /// disorient group: the icon 1548 of Dragon's Breath and of its glyph's passive, and the icon 27 of Shackle Undead
    /// and of its glyph's passive.
    /// Hamstring (1715) and Improved Hamstring (24428) are the limit-only group, the duration limit of a hit on a player
    /// (the default 8 s): the rows the warrior's case of that function answered by the family's mask 0x2.
    // generated from the 4.3.4 client data (dragonsbreath)
    // generated from the 4.3.4 client data (shackle)
    constexpr DiminishingRow DIMINISHING_GROUPS[] =
    {
        { 1715, DIMINISHING_LIMITONLY },        // Hamstring [class]
        { 9484, DIMINISHING_DISORIENT },        // Shackle Undead [class]
        { 24428, DIMINISHING_LIMITONLY },       // Improved Hamstring [other]
        { 31661, DIMINISHING_DISORIENT },       // Dragon's Breath [class]
        { 35250, DIMINISHING_DISORIENT },       // Dragon's Breath [other]
        { 37289, DIMINISHING_DISORIENT },       // Dragon's Breath [other]
        { 40135, DIMINISHING_DISORIENT },       // Shackle Undead [other]
        { 56373, DIMINISHING_DISORIENT },       // Glyph of Dragon's Breath [class]
        { 57986, DIMINISHING_DISORIENT },       // Glyph of Shackle Undead [class]
    };

    static_assert(SortedBySpellId(DIMINISHING_GROUPS), "diminishing rows are sorted by spell id, each once");

    /// The spells the old exceptions of the mage's family in the trigger system let start procs when an aura triggered
    /// their cast or an item cast them: Arcane Missiles and Blizzard (the mask 0x200080: the ids of trigger-a),
    /// Clearcasting's triggers (the mask 0x200000000 or the third word 0x8, and the family's other spells of those
    /// bits: trigger-b) and Replenish Mana (the mask 0x10000000000, cast from a mana gem: replenish). Written once
    /// each, as the union of the three. The priest's are Mind Flay (15407), Pain and Suffering (47581), Penance's bolts
    /// (47666, 47750, 47757) and Holy Word: Serenity (88684) (the masks 0x1800000800000 and, in the third word, 0x40),
    /// with the creatures' Mind Flays, Mind Sears and beams the two masks match; the player's Mind Sear tick (49821) is
    /// not one. The paladin's are the Judgements (20187, 20271, 31804, 32778, 41461, 41467, 53733, 54158, 57774, 68055,
    /// 85064), Holy Shock with its damage and heal (20473, 25912, 25914) and the creatures' (32771, 36340, 38921),
    /// Consecration's tick (81297) and a set bonus (26135): the 19 spells of the paladin family the mask
    /// 0x0001000900B80400 matches.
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
        5405,   // Replenish Mana Rank 1 [other]
        7268,   // Arcane Missiles [other]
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
        40225,  // Blue Beam [other]
        40842,  // Mind Flay [other]
        40954,  // TEST - LAB - Shade of Akama Rank 7 [other]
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
        45438,  // Ice Block [class]
        46195,  // Blizzard [other]
        46989,  // Improved Blink [other]
        47000,  // Improved Blink [other]
        47581,  // Pain and Suffering Rank 2 [class]
        47666,  // Penance [other]
        47750,  // Penance [other]
        47757,  // Penance [other]
        52292,  // Pestilience Test [other]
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
        57941,  // Mind Flay [other]
        59166,  // Welding Beam [other]
        59367,  // Mind Flay [other]
        59974,  // Mind Flay [other]
        60181,  // Arcane Stream [other]
        60472,  // Mind Flay [other]
        61978,  // Ron's Test Spell #5 Rank 9 [other]
        61998,  // Welding Beam [other]
        68055,  // Judgements of the Just [other]
        69608,  // Fireball Rank 1 [other]
        71023,  // Languish [other]
        73910,  // Ron's Test Fireball [other]
        74402,  // Drain Soul [other]
        76027,  // Invisibility (DND) [other]
        78751,  // Mind Flay [other]
        79057,  // Arcane Brilliance [other]
        79058,  // Arcane Brilliance [other]
        79094,  // Drain Soul [other]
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
}

SpellSpecific Spells::MageSpellSpecific(uint32 spellId)
{
    SpecificRow const* end = std::end(MAGE_SPELL_SPECIFICS);
    SpecificRow const* row = std::lower_bound(std::begin(MAGE_SPELL_SPECIFICS), end, spellId,
                                              [](SpecificRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? row->specific : SPELL_NORMAL;
}

bool Spells::MageSpellsStack(uint32 spellId_1, uint32 spellId_2)
{
    return MageKindsStandTogether(MageKindsOf(spellId_1), MageKindsOf(spellId_2));
}

bool Spells::PriestSpellsStack(uint32 spellId_1, uint32 spellId_2)
{
    return PriestKindsStandTogether(PriestKindsOf(spellId_1), PriestKindsOf(spellId_2));
}

SpellSpecific Spells::PriestSpellSpecific(uint32 spellId)
{
    SpecificRow const* end = std::end(PRIEST_SPELL_SPECIFICS);
    SpecificRow const* row = std::lower_bound(std::begin(PRIEST_SPELL_SPECIFICS), end, spellId,
                                              [](SpecificRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? row->specific : SPELL_NORMAL;
}

bool Spells::ShamanSpellsStack(uint32 spellId_1, uint32 spellId_2)
{
    return ShamanPairStands(spellId_1, spellId_2);
}

bool Spells::WarriorSpellsStack(uint32 spellId_1, uint32 spellId_2)
{
    return WarriorKindsStand(WarriorKindOf(spellId_1), WarriorKindOf(spellId_2));
}

bool Spells::PaladinSpellsStack(uint32 spellId_1, uint32 spellId_2)
{
    uint32 const retributionAura = 7294;       // Retribution Aura
    uint32 const retributionOverflow = 63531;  // Retribution Aura Overflow, cast beside another paladin aura
    uint32 const avengingWrath = 31884;        // Avenging Wrath
    uint32 const sanctifiedWrath = 57318;      // Sanctified Wrath's aura, cast at Avenging Wrath's apply
    uint32 const divinePurpose = 90174;        // Divine Purpose's aura, of the icon 502 that dozens of auras share
    return (spellId_1 == retributionAura && spellId_2 == retributionOverflow) ||
           (spellId_1 == retributionOverflow && spellId_2 == retributionAura) ||
           (spellId_1 == avengingWrath && spellId_2 == sanctifiedWrath) ||
           (spellId_1 == sanctifiedWrath && spellId_2 == avengingWrath) ||
           spellId_1 == divinePurpose || spellId_2 == divinePurpose;
}

bool Spells::WarriorStancesExclude(uint32 spellId_1, uint32 spellId_2)
{
    return spellId_1 != spellId_2 && Holds(WARRIOR_STANCES, spellId_1) && Holds(WARRIOR_STANCES, spellId_2);
}

uint32 Spells::ImmunityMaskOf(uint32 spellId, uint32 dataMask)
{
    // Bladestorm: the mask names the disarm (mechanic 3, bit 1 << 2), which the 15595 text leaves out of what it ignores
    uint32 const BLADESTORM = 46924;
    uint32 const DISARM_BIT = 1u << (MECHANIC_DISARM - 1);
    return spellId == BLADESTORM ? (dataMask & ~DISARM_BIT) : dataMask;
}

SpellSpecific Spells::ShamanSpellSpecific(uint32 spellId)
{
    SpecificRow const* end = std::end(SHAMAN_SPELL_SPECIFICS);
    SpecificRow const* row = std::lower_bound(std::begin(SHAMAN_SPELL_SPECIFICS), end, spellId,
                                              [](SpecificRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? row->specific : SPELL_NORMAL;
}

SpellSpecific Spells::PaladinSpellSpecific(uint32 spellId)
{
    SpecificRow const* end = std::end(PALADIN_SPELL_SPECIFICS);
    SpecificRow const* row = std::lower_bound(std::begin(PALADIN_SPELL_SPECIFICS), end, spellId,
                                              [](SpecificRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? row->specific : SPELL_NORMAL;
}

DiminishingGroup Spells::DiminishingGroupOf(uint32 spellId)
{
    DiminishingRow const* end = std::end(DIMINISHING_GROUPS);
    DiminishingRow const* row = std::lower_bound(std::begin(DIMINISHING_GROUPS), end, spellId,
                                                 [](DiminishingRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? row->group : DIMINISHING_NONE;
}

bool Spells::TriggeredOrItemCastStartsProcs(uint32 spellId)
{
    return Holds(TRIGGERED_OR_ITEM_CASTS_STARTING_PROCS, spellId);
}

namespace
{
    /// The demon spells that start with their autocast on.
    constexpr uint32 DEMON_AUTOCASTS[] =
    {
        3716,   // Torment
        6307,   // Blood Pact
        19647,  // Spell Lock
        30213,  // Legion Strike
        54049,  // Shadow Bite
        54424,  // Fel Intelligence
    };

    static_assert(SortedBySpellId(DEMON_AUTOCASTS), "demon autocast ids are sorted, each once");
}

bool Spells::DemonAutocastsByDefault(uint32 spellId)
{
    return Holds(DEMON_AUTOCASTS, spellId);
}

namespace
{
    /// The spells that last their duration for each Holy Power the cast spent.
    constexpr uint32 LASTS_PER_HOLY_POWER[] =
    {
        84963,  // Inquisition
    };

    static_assert(SortedBySpellId(LASTS_PER_HOLY_POWER), "per-Holy-Power duration ids are sorted, each once");
}

bool Spells::LastsPerHolyPower(uint32 spellId)
{
    return Holds(LASTS_PER_HOLY_POWER, spellId);
}

namespace
{
    /// A spell and the index of its effect that holds the cap of its split-damage aura.
    struct SplitCapRow
    {
        uint32 spellId;
        int32 effect;
    };

    template <std::size_t N>
    constexpr bool SortedBySpellId(SplitCapRow const (&rows)[N])
    {
        for (std::size_t i = 1; i < N; ++i)
        {
            if (!(rows[i - 1].spellId < rows[i].spellId))
            {
                return false;
            }
        }
        return true;
    }

    /// The split-damage spells that end once they have moved a share of their caster's maximum health.
    constexpr SplitCapRow SPLIT_DAMAGE_CAPS[] =
    {
        { 6940, EFFECT_INDEX_1 },   // Hand of Sacrifice
    };

    static_assert(SortedBySpellId(SPLIT_DAMAGE_CAPS), "split-damage cap rows are sorted by spell id, each once");
}

int32 Spells::SplitDamageCapEffect(uint32 spellId)
{
    SplitCapRow const* end = std::end(SPLIT_DAMAGE_CAPS);
    SplitCapRow const* row = std::lower_bound(std::begin(SPLIT_DAMAGE_CAPS), end, spellId,
                                              [](SplitCapRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? row->effect : NoSplitDamageCap;
}

int32 Spells::SplitDamageWord(int32 word, uint32 moved)
{
    int64 const total = int64(word) + int64(moved);
    return int32(std::min<int64>(total, std::numeric_limits<int32>::max()));
}

bool Spells::SplitDamageCapReached(int32 word, uint32 casterMaxHealth, int32 percent)
{
    if (word <= 0 || percent <= 0)
    {
        return false;
    }
    return uint64(word) >= uint64(casterMaxHealth) * uint64(percent) / 100;
}

namespace
{
    /// The charm spells whose creature obeys the pet bar as a pet does.
    constexpr uint32 PET_BAR_CHARMS[] =
    {
        1098,   // Enslave Demon
    };

    static_assert(SortedBySpellId(PET_BAR_CHARMS), "pet bar charm ids are sorted, each once");
}

bool Spells::CharmRunsPetAI(uint32 spellId)
{
    return Holds(PET_BAR_CHARMS, spellId);
}

uint32 Spells::PetBarCharmAt(uint32 index)
{
    return index < sizeof(PET_BAR_CHARMS) / sizeof(PET_BAR_CHARMS[0]) ? PET_BAR_CHARMS[index] : 0;
}

int32 Spells::HighestExclusive(int32 const* amounts, std::size_t count)
{
    int32 highest = 0;
    for (std::size_t i = 0; i < count; ++i)
    {
        highest = std::max(highest, amounts[i]);
    }
    return highest;
}

int32 Spells::ExclusiveChange(int32 const* others, std::size_t count, int32 amount, bool apply)
{
    if (amount <= 0)
    {
        return apply ? amount : -amount;
    }
    int32 const alone = HighestExclusive(others, count);
    int32 const together = std::max(alone, amount);
    return apply ? together - alone : alone - together;
}

namespace
{
    /// The auras of Blessing of Kings (the single, the raid) and of Mark of the Wild (the single, the raid).
    constexpr uint32 KINGS_AURAS[] =
    {
        79062,  // Blessing of Kings, single
        79063,  // Blessing of Kings, raid
    };

    constexpr uint32 MARK_OF_THE_WILD_AURAS[] =
    {
        79060,  // Mark of the Wild, single
        79061,  // Mark of the Wild, raid
    };

    /// Embrace of the Shale Spider, the exotic pet's raid aura: the same 5% to the four stats and the same resistance
    /// formula as Kings and Mark of the Wild (the client's own text and effects).
    constexpr uint32 SHALE_SPIDER_AURAS[] =
    {
        90363,  // Embrace of the Shale Spider
    };

    /// The raid auras of the raid buffs of RaidBuffTable.
    constexpr uint32 RAID_STAT_BUFF_AURAS[] =
    {
        79038,  // Dalaran Brilliance
        79058,  // Arcane Brilliance
        79061,  // Mark of the Wild
        79063,  // Blessing of Kings
        79102,  // Blessing of Might
        79105,  // Power Word: Fortitude
        79107,  // Shadow Protection
    };

    static_assert(SortedBySpellId(KINGS_AURAS), "Blessing of Kings aura ids are sorted, each once");
    static_assert(SortedBySpellId(MARK_OF_THE_WILD_AURAS), "Mark of the Wild aura ids are sorted, each once");
    static_assert(SortedBySpellId(SHALE_SPIDER_AURAS), "Embrace of the Shale Spider aura ids are sorted, each once");
    static_assert(SortedBySpellId(RAID_STAT_BUFF_AURAS), "raid stat buff aura ids are sorted, each once");
}

namespace
{
    /// Which of the one stat buff's three sources an aura is: 1 Kings, 2 Mark of the Wild, 3 Embrace of the Shale
    /// Spider; 0 for any other spell.
    uint32 StatRaidBuffSource(uint32 spellId)
    {
        return Holds(KINGS_AURAS, spellId) ? 1 : Holds(MARK_OF_THE_WILD_AURAS, spellId) ? 2 :
               Holds(SHALE_SPIDER_AURAS, spellId) ? 3 : 0;
    }
}

bool Spells::SameStatRaidBuff(uint32 spellId_1, uint32 spellId_2)
{
    uint32 const source_1 = StatRaidBuffSource(spellId_1);
    uint32 const source_2 = StatRaidBuffSource(spellId_2);
    return source_1 && source_2 && source_1 != source_2;
}

uint32 Spells::StatRaidBuffPartners(uint32 spellId, uint32 (&partners)[4])
{
    uint32 count = 0;
    auto take = [&](uint32 const* ids, std::size_t size)
    {
        for (std::size_t i = 0; i < size; ++i)
        {
            if (count < 4 && SameStatRaidBuff(spellId, ids[i]))
            {
                partners[count++] = ids[i];
            }
        }
    };
    take(KINGS_AURAS, sizeof(KINGS_AURAS) / sizeof(KINGS_AURAS[0]));
    take(MARK_OF_THE_WILD_AURAS, sizeof(MARK_OF_THE_WILD_AURAS) / sizeof(MARK_OF_THE_WILD_AURAS[0]));
    take(SHALE_SPIDER_AURAS, sizeof(SHALE_SPIDER_AURAS) / sizeof(SHALE_SPIDER_AURAS[0]));
    return count;
}

bool Spells::IsRaidStatBuffAura(uint32 spellId)
{
    return Holds(RAID_STAT_BUFF_AURAS, spellId);
}

namespace
{
    /// The haste spells that put a lockout on each unit they haste, and that lockout, whose holder none of the four
    /// hastes ("Cannot benefit from Time Warp or other similar effects.").
    constexpr SpellAnswer LUST_LOCKOUTS[] =
    {
        { 2825, 57724 },    // Bloodlust: Sated
        { 32182, 57723 },   // Heroism: Exhaustion
        { 80353, 80354 },   // Time Warp: Temporal Displacement
        { 90355, 95809 },   // Ancient Hysteria: Insanity
    };

    static_assert(SortedBySpellId(LUST_LOCKOUTS), "lust lockout rows are sorted, each once");
}

uint32 LustLockoutOf(uint32 spellId)
{
    return AnswerOf(LUST_LOCKOUTS, spellId);
}

uint32 LustSpellAt(uint32 index)
{
    return index < sizeof(LUST_LOCKOUTS) / sizeof(LUST_LOCKOUTS[0]) ? LUST_LOCKOUTS[index].spellId : 0;
}

bool IsLustLockout(uint32 spellId)
{
    for (SpellAnswer const& row : LUST_LOCKOUTS)
    {
        if (row.answer == spellId)
        {
            return true;
        }
    }
    return false;
}

DeathPreventionRow const* DeathPreventionFor(uint32 spellId)
{
    DeathPreventionRow const* end = std::end(DEATH_PREVENTION);
    DeathPreventionRow const* row = std::lower_bound(std::begin(DEATH_PREVENTION), end, spellId,
                                                     [](DeathPreventionRow const& r, uint32 id) { return r.spellId < id; });
    return row != end && row->spellId == spellId ? row : NULL;
}

SpellHurtHeal const* FindPenanceSpells(uint32 spellId)
{
    return SpellsOf(PENANCE, spellId);
}

SpellHurtHeal const* FindHolyShockSpells(uint32 spellId)
{
    return SpellsOf(HOLY_SHOCK, spellId);
}

uint32 GetStarfallStarSpell(uint32 spellId)
{
    return AnswerOf(STARFALL_STAR, spellId);
}

uint32 GetDisengageSpell(uint32 spellId)
{
    return AnswerOf(DISENGAGE, spellId);
}

uint32 GetWyvernStingDotSpell(uint32 spellId)
{
    return AnswerOf(WYVERN_STING_DOT, spellId);
}

uint32 GetSpellRequiredAreaId(uint32 spellId)
{
    return AnswerOf(REQUIRED_AREA, spellId);
}

bool HasPositiveDummyEffect(uint32 spellId)
{
    return Holds(POSITIVE_DUMMY_EFFECTS, spellId);
}

bool HasNegativeDummyEffect(uint32 spellId)
{
    return Holds(NEGATIVE_DUMMY_EFFECTS, spellId);
}

bool HasPositiveScriptEffect(uint32 spellId)
{
    return Holds(POSITIVE_SCRIPT_EFFECTS, spellId);
}

bool HasPositiveDummyAura(uint32 spellId)
{
    return Holds(POSITIVE_DUMMY_AURAS, spellId);
}

bool HasNegativeDummyAura(uint32 spellId)
{
    return Holds(NEGATIVE_DUMMY_AURAS, spellId);
}

bool HasPositivePacifySilenceAura(uint32 spellId)
{
    return Holds(POSITIVE_PACIFY_SILENCE_AURAS, spellId);
}

bool HasNegativeTransformAura(uint32 spellId)
{
    return Holds(NEGATIVE_TRANSFORM_AURAS, spellId);
}

bool HasPositiveScaleAura(uint32 spellId)
{
    return Holds(POSITIVE_SCALE_AURAS, spellId);
}

bool HasNegativeScaleAura(uint32 spellId)
{
    return Holds(NEGATIVE_SCALE_AURAS, spellId);
}

bool HasPositiveMeleeHasteAura(uint32 spellId)
{
    return Holds(POSITIVE_MELEE_HASTE_AURAS, spellId);
}

bool HasNegativeForceReactionAura(uint32 spellId)
{
    return Holds(NEGATIVE_FORCE_REACTION_AURAS, spellId);
}

bool HasNegativePhaseAura(uint32 spellId)
{
    return Holds(NEGATIVE_PHASE_AURAS, spellId);
}

namespace
{
    /// Run Speed Marker: the hidden aura a speed buff's aura restrictions row excludes its caster on.
    constexpr uint32 SPEED_BUFF_MARKER = 96223;

    /// The speed buffs that carry the marker though the client's data gives them no restrictions row naming it: Body
    /// and Soul's second rank (65081), whose every holder takes 96223 with it in the retail capture, 11 of 11.
    constexpr uint32 MARKER_CARRIERS_WITHOUT_A_ROW[] =
    {
        65081,  // Body and Soul, rank 2
    };
}

uint32 SpeedBuffMarker()
{
    return SPEED_BUFF_MARKER;
}

bool CarriesSpeedBuffMarker(SpellEntry const& spell)
{
    if (Holds(MARKER_CARRIERS_WITHOUT_A_ROW, spell.ID))
    {
        return true;
    }
    SpellAuraRestrictionsEntry const* restrictions = spell.GetSpellAuraRestrictions();
    return restrictions && restrictions->ExcludeCasterAuraSpell == SPEED_BUFF_MARKER;
}

namespace
{
    /// The spells that hold a player for a limit of their own, and that limit in milliseconds.
    constexpr SpellAnswer PVP_DURATION_LIMITS[] =
    {
        { 20066, 6000 },    // Repentance
    };

    static_assert(SortedBySpellId(PVP_DURATION_LIMITS), "PvP duration limit rows are sorted by spell id, each once");
}

int32 Spells::PvpDurationLimitMs(uint32 spellId)
{
    return int32(AnswerOf(PVP_DURATION_LIMITS, spellId));
}
