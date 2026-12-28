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

#include "spells/data/tables/SummonPetTables.h"
#include "spells/data/tables/TableSupport.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/data/SpellMgr.h"
#include "data/dbc/SharedDefines.h"

namespace
{
    /// The spells that summon while their caster still holds the aura of an earlier cast of the same spell.
    constexpr uint32 SUMMONS_PAST_OWN_AURA[] =
    {
        82676,  // Ring of Frost: a second ring ends the first
    };

    static_assert(SortedBySpellId(SUMMONS_PAST_OWN_AURA), "summon-past-own-aura ids are sorted, each once");

    /// The summon spells whose pet or guardian takes the Assist stance and attacks the target of its summoner.
    constexpr uint32 SUMMONS_OF_ASSISTING_PETS[] =
    {
        34433,  // Shadowfiend
        49028,  // Dancing Rune Weapon
        50452,  // Bloodworm
        86698,  // Guardian of Ancient Kings, the Retribution form
    };

    static_assert(SortedBySpellId(SUMMONS_OF_ASSISTING_PETS), "assisting pet summon ids are sorted, each once");

    /// The summon spells whose summon stands in front of their caster when they are cast at him.
    constexpr uint32 SUMMONS_BEFORE_THEIR_CASTER[] =
    {
        86659,  // Guardian of Ancient Kings, the Protection form
        86669,  // Guardian of Ancient Kings, the Holy form
        86698,  // Guardian of Ancient Kings, the Retribution form
    };

    static_assert(SortedBySpellId(SUMMONS_BEFORE_THEIR_CASTER), "summon-before-caster ids are sorted, each once");

    /// The scaling passives of the pets that follow their owner: "Hunter Pet Scaling 01" to "05", "Warlock Pet Scaling
    /// 01" to "06", "Death Knight Pet Scaling 01" to "03" and "05" and "Mage Pet Scaling 05" in the client's data.
    constexpr uint32 PET_SCALING_PASSIVES[] =
    {
        34902,  // hunter 01: maximum health, attack power, spell damage
        34903,  // hunter 02: fire, frost and nature resistance
        34904,  // hunter 03: shadow and arcane resistance, armor
        34947,  // 01: maximum health, attack power, spell damage
        34956,  // 02: maximum mana, armor and fire resistance
        34957,  // 03: frost, arcane and nature resistance
        34958,  // 04: shadow resistance, mana regeneration, spell hit
        51996,  // death knight 02: damage percent, melee haste
        54566,  // death knight 01: stamina, strength, spell damage
        61013,  // 05: hit, spell hit, expertise
        61017,  // hunter 04: hit, spell hit, expertise
        61697,  // death knight 03: hit, spell hit
        89446,  // hunter 05: crit, haste, spell penetration
        89764,  // mage 05: crit, haste, spell penetration
        89953,  // 06: crit, haste, spell penetration
        110474, // death knight 05: crit, spell penetration
    };

    static_assert(SortedBySpellId(PET_SCALING_PASSIVES), "pet scaling passive ids are sorted, each once");

    /// The attribute bits a family passive holds: ability, passive, and the two bits above passive.
    constexpr uint32 FAMILY_PASSIVE_ATTRIBUTES =
        SPELL_ATTR_ABILITY | SPELL_ATTR_PASSIVE | SPELL_ATTR_UNK7 | SPELL_ATTR_UNK8;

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

    /// The passives of a hunter's pet whose amounts its owner's modifiers fill: the Tamed Pet Passives (01 to 14, but
    /// 00) and Kindred Spirits' passive.
    constexpr uint32 HUNTER_MODIFIED_PASSIVES[] =
    {
        8875,   // 01
        19580,  // 02
        19581,  // 03
        19582,  // 04
        19589,  // 05
        19591,  // 06
        20784,  // 07
        34666,  // 08
        34667,  // 09
        34675,  // 10
        55566,  // 11
        83408,  // 12
        83727,  // 13
        88680,  // Kindred Spirits
        94003,  // 14
    };

    static_assert(SortedBySpellId(HUNTER_MODIFIED_PASSIVES), "hunter modified passive ids are sorted, each once");

    /// The pet spells (demons', the ghoul's, a hunter pet's Basic Attacks and its Growl) that start with their autocast
    /// on. In 4.3.4 a hunter turned Growl off himself for a dungeon.
    constexpr uint32 PET_AUTOCASTS[] =
    {
        2649,   // Growl
        3716,   // Torment
        6307,   // Blood Pact
        16827,  // Claw
        17253,  // Bite
        19647,  // Spell Lock
        30213,  // Legion Strike
        47468,  // Claw (the death knight's ghoul)
        49966,  // Smack
        54049,  // Shadow Bite
        54424,  // Fel Intelligence
    };

    static_assert(SortedBySpellId(PET_AUTOCASTS), "pet autocast ids are sorted, each once");

    /// The strike spells of the ghoul's skill line (782): what the dummies of Claw, Gnaw, Leap and Huddle cast, in the
    /// ghoul's own form and its transformed one. The line has them learnt by level as it has the four abilities.
    constexpr uint32 GHOUL_STRIKES[] =
    {
        91776,  // Claw
        91778,  // Sweeping Claws
        91797,  // Monstrous Blow
        91800,  // Gnaw
        91802,  // Shambling Rush
        91809,  // Leap
        91837,  // Putrid Bulwark
        91838,  // Huddle
    };

    static_assert(SortedBySpellId(GHOUL_STRIKES), "ghoul strike ids are sorted, each once");

    /// The charm spells whose creature obeys the pet bar as a pet does.
    constexpr uint32 PET_BAR_CHARMS[] =
    {
        1098,   // Enslave Demon
    };

    static_assert(SortedBySpellId(PET_BAR_CHARMS), "pet bar charm ids are sorted, each once");
}

bool SummonsPastOwnAura(uint32 spellId)
{
    return Holds(SUMMONS_PAST_OWN_AURA, spellId);
}

bool Spells::SummonedPetAssists(uint32 spellId)
{
    return Holds(SUMMONS_OF_ASSISTING_PETS, spellId);
}

uint32 Spells::GuardianSummonStance(uint32 spellId)
{
    switch (spellId)
    {
        case 32982:     // Fire Elemental
        case 33663:     // Earth Elemental
        case 57879:     // Snake Trap
            return 2;       // REACT_AGGRESSIVE
        case 1122:      // Summon Infernal
        case 60478:     // Summon Doomguard
            return 1;       // REACT_DEFENSIVE
        case 86659:     // Guardian of Ancient Kings, the Protection form
        case 86669:     // Guardian of Ancient Kings, the Holy form
            return 0;       // REACT_PASSIVE
        default:
            return 3;       // REACT_ASSIST
    }
}

bool Spells::StaysOnItsTarget(uint32 spellId)
{
    return spellId == 34433 || spellId == 49206;    // Shadowfiend, Summon Gargoyle
}

bool Spells::SummonsBeforeCaster(uint32 spellId)
{
    return Holds(SUMMONS_BEFORE_THEIR_CASTER, spellId);
}

bool Spells::PetScalingPassive(uint32 spellId)
{
    return Holds(PET_SCALING_PASSIVES, spellId);
}

bool Spells::LearnedAsFamilyPassive(uint32 attributes, uint32 spellId)
{
    return (attributes & FAMILY_PASSIVE_ATTRIBUTES) == FAMILY_PASSIVE_ATTRIBUTES || PetScalingPassive(spellId);
}

bool Spells::DemonMasteryPassive(uint32 spellId)
{
    return Holds(DEMON_MASTERY_PASSIVES, spellId);
}

bool Spells::HunterModifiedPassive(uint32 spellId)
{
    return Holds(HUNTER_MODIFIED_PASSIVES, spellId);
}

bool Spells::GhoulStrike(uint32 spellId)
{
    return Holds(GHOUL_STRIKES, spellId);
}

bool Spells::PetSpellStartsOnAutocast(uint32 spellId)
{
    return Holds(PET_AUTOCASTS, spellId);
}

bool Spells::CharmRunsPetAI(uint32 spellId)
{
    return Holds(PET_BAR_CHARMS, spellId);
}

uint32 Spells::PetBarCharmAt(uint32 index)
{
    return index < sizeof(PET_BAR_CHARMS) / sizeof(PET_BAR_CHARMS[0]) ? PET_BAR_CHARMS[index] : 0;
}
