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

#ifndef MANGOSSERVER_SPELLS_DATA_TABLES_SUMMONPETTABLES_H
#define MANGOSSERVER_SPELLS_DATA_TABLES_SUMMONPETTABLES_H

#include "Platform/Define.h"

/**
 * @file SummonPetTables.h
 * @brief What a summon does and how pets are learned and bar-run: the summons whose pets assist, the summons that
 *        come before their caster, the pet passives and the pet spells' autocast.
 */

/// Whether a spell's summon effect summons while its caster still holds the spell's aura from an earlier cast: Ring of
/// Frost (82676), whose second ring ends the first. Any other spell's summon is cancelled then.
bool SummonsPastOwnAura(uint32 spellId);

namespace Spells
{
    /// Whether the pet a summon spell of `spellId` makes for a player takes the Assist stance (REACT_ASSIST) in place of
    /// Defensive, and starts its attack on the cast's unit target at once (Spell::DoSummonPet), for a newly made pet
    /// and for one loaded from its saved row; and whether the guardian such a spell makes (Spell::DoSummonGuardian)
    /// starts its attack on what its summoner attacks or has
    /// selected (Spell::EffectSummonType). The Shadowfiend's summon (34433), which the client's data gives a target
    /// to attack and patch 4.2.0 gives the Assist stance, and the Retribution form of Guardian of Ancient Kings
    /// (86698), whose guardian patch 4.2.0 sets to Assist as well. A death knight's rune weapon (49028) and bloodworm
    /// (50452) attack what he attacks too. The pet or guardian of any other summon keeps its stance.
    bool SummonedPetAssists(uint32 spellId);

    /// The stance the guardian a spell of `spellId` summons starts in, when neither its creature's passive flag nor a
    /// creature that does not fight by itself decides it: Aggressive for the Earth and Fire Elementals (33663, 32982)
    /// and the snakes of Snake Trap (57879); Defensive for the Infernal (1122) and the Doomguard (60478), whose own AI
    /// picks the Bane target; Passive for the Holy and Protection forms of Guardian of Ancient Kings (86669, 86659);
    /// Assist for any other (patch 4.2.0 leaves no pet bar an Aggressive button). The number is the stance's ReactStates.
    uint32 GuardianSummonStance(uint32 spellId);

    /// Whether the pet or guardian a spell of `spellId` summons keeps the target it attacks while that target lives,
    /// whatever its owner turns to: the Shadowfiend (34433) and the Gargoyle (49206).
    bool StaysOnItsTarget(uint32 spellId);

    /// Whether the summon a spell of `spellId` makes stands in front of its caster when the spell is cast at the caster
    /// himself, whatever he attacks or has selected: the three forms of Guardian of Ancient Kings (86659, 86669,
    /// 86698), which the dispatch of Guardian of Ancient Kings (86150) casts at the paladin, and which retail puts
    /// about two yards in front of the paladin even when he has a victim. Spell::SetTargetMap reads it at the
    /// spell's "in front of the victim" and the three other points around the victim (targets 64 to 67): the caster
    /// is the point when the cast's unit target is the caster, and every other spell of those targets keeps its
    /// victim first.
    bool SummonsBeforeCaster(uint32 spellId);

    /// Whether `spellId` is one of the scaling passives of a pet that follows its owner: the warlock's demons' six
    /// (Warlock Pet Scaling 01 to 06 in the client's data: 34947, 34956, 34957, 34958, 61013 and 89953), the death
    /// knight's ghoul's four (51996, 54566, 61697 and 110474) and the hunter's pet's five (34902, 34903, 34904, 61017
    /// and 89446). The client's data lists them in the skill lines of the six demon families (188, 189, 204, 205, 207
    /// and 761), of the ghoul (782) and of the hunter's pets (270) and nowhere else, but their attributes lack the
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

    /// Whether `spellId` is one of the passives of a hunter's pet that carry no amount of their own and are filled by
    /// its owner's modifiers (the Tamed Pet Passives 01 to 14 but 00, and Kindred Spirits' 88680): talents and the
    /// Beast Mastery mastery add to their class masks, so a pet that follows its owner reckons their amounts again as
    /// he changes (Pet::UpdateOwnerScaling). 20782 has amounts of its own and is not one.
    bool HunterModifiedPassive(uint32 spellId);

    /// Whether a pet's `spellId` starts with its autocast on when no saved state names one: Shadow Bite (54049), Spell
    /// Lock (19647), Torment (3716), Blood Pact (6307), Fel Intelligence (54424), Legion Strike (30213) and the death
    /// knight ghoul's Claw (47468). The rule the other pet spells follow (PetSpellAutocastDefault: harmful, damaging,
    /// no cooldown) leaves the demons' six off, for Shadow Bite, Spell Lock, Torment and Legion Strike carry a cooldown
    /// and Blood Pact and Fel Intelligence are no damage; Legion Strike shares the Basic Attack subtext of Torment and
    /// Shadow Bite; the retail 4.3.4 sniff (build 15595, 2012-05-28) shows the demons casting Shadow Bite every 6.4 s
    /// and Blood Pact and Fel Intelligence on themselves, with Spell Lock's casts 24 s apart. A spell with
    /// SPELL_ATTR_EX_NO_PET_AUTOCAST (Devour Magic) is off whatever this table and the rule say.
    bool PetSpellStartsOnAutocast(uint32 spellId);

    /// Whether `spellId` is a strike spell of the ghoul's: one an ability's dummy casts (91776, 91800, 91809, 91838 and
    /// the transformed ghoul's 91778, 91797, 91802, 91837). The client's skill line 782 lists them as learnt by level,
    /// but a pet that knew them would cast them by itself and they would take the four places of its active spells.
    bool GhoulStrike(uint32 spellId);

    /// Whether the creature a charm spell (a mind control aura, Aura::HandleModCharm) puts under a player's control
    /// takes the pet's AI, the one that obeys the pet bar's stance and command buttons (CreatureAISelector), instead of
    /// its own: Enslave Demon (1098). Its demon is a creature of the world, whose own AI ignores the bar, so that the
    /// Passive button held it no more than the Stay one did. Any other charm (Mind Control 605, Charm Beast 21835)
    /// keeps the creature's own AI.
    bool CharmRunsPetAI(uint32 spellId);

    /// The charm spell at `index` of CharmRunsPetAI's table, by ascending id: 1098 at 0; 0 at any later index.
    uint32 PetBarCharmAt(uint32 index);
}

#endif
