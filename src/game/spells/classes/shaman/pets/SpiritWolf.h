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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_PETS_SPIRITWOLF_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_PETS_SPIRITWOLF_H

#include "spells/classes/shaman/pets/FireElemental.h"

/**
 * @file SpiritWolf.h
 * @brief Feral Spirit's Spirit Wolves (creature 29264) and Spirit Walk: the leaves of SpiritWolf.cpp.
 *
 * Feral Spirit (51533) summons two Spirit Wolves under the command of the shaman for 30 s: the effect's value is 2 and
 * its summon properties are 1161, a summon of the pets group that Spell::EffectSummonType sends to DoSummonGuardian as
 * Force of Nature's treants, so that the wolves are guardians of the shaman's (owner, creator and guardian list), made
 * with his hit snapshot, with no pet slot and no `character_pet` row. The wolves are commanded from one pet bar (the
 * engine's commanded guardian: summon properties 1161, Pet::IsCommanded): at its first update each learns Bash (58861),
 * Twin Howl (58857) and Spirit Walk (58875), which the bar lists, and casts Spirit Hunt (58877) at itself; a command
 * the client sends reaches both wolves. SpiritWolfAI is registered under the name creature_template 29264 holds
 * (DB-SW1's world update): an AssistGuardianAI (FireElemental.h) that takes a share of its owner's attack power (30
 * percent, a ruling, and the glyph's 30 on top: SpiritWolfAttackPower) at that first update, has no totem to leave with,
 * leaps behind an enemy it cannot reach (Spirit Wolf Leap, 58867, every 20 s), and attacks the unit its owner fights,
 * else acts as PetAI does. While it stands, its swing follows its owner's melee haste and its crit his melee crit.
 *
 * Spirit Hunt (58877) is a passive aura of the wolf: each of its melee hits heals it and its master for 150 percent of
 * the damage dealt (58879, cast by the wolf, at each of the two).
 *
 * Spirit Walk (58875, the wolf's own spell) hits the wolf and its master; the cast of Spirit Walk's immunity (58876:
 * immunity to the root, snare and freeze mechanics for 4 s) at each unit it hits is a pre-hit row, as the precast spell the
 * engine used to add for it was.
 */

namespace Shaman
{
    /// The creature of Feral Spirit's summon: the Spirit Wolf.
    uint32 const SPIRIT_WOLF_ENTRY = 29264;

    /// Feral Spirit: effect 0 summons the wolves (value 2, summon properties 1161, creature 29264) for 30 s.
    uint32 const FERAL_SPIRIT_SPELL = 51533;

    /// Spirit Walk, the wolf's spell, and the spell it casts at each unit it hits.
    uint32 const SPIRIT_WALK_SPELL = 58875;
    uint32 const SPIRIT_WALK_IMMUNITY_SPELL = 58876;

    /// The wolf's other spells: Bash (a 2 s stun), Twin Howl (a 6 s taunt around the wolves), Spirit Wolf Leap (behind an
    /// enemy out of reach, 30 yards, 20 s), Spirit Hunt (the passive aura: its attacks heal it and its master) and the
    /// heal it casts, and Glyph of Feral Spirit (effect 0: the wolves' further share of his attack power).
    uint32 const SPIRIT_WOLF_BASH = 58861;
    uint32 const SPIRIT_WOLF_TWIN_HOWL = 58857;
    uint32 const SPIRIT_WOLF_LEAP = 58867;
    uint32 const SPIRIT_HUNT_AURA = 58877;
    uint32 const SPIRIT_HUNT_HEAL = 58879;
    uint32 const GLYPH_OF_FERAL_SPIRIT = 63271;

    /// The share of its master's attack power a wolf takes, in percent (the user's ruling of 2026-12-04: the client data
    /// holds the glyph's further 30 and no base; the wolves last 30 s of every 2 min). Glyph of Feral Spirit adds its
    /// own effect 0 amount to it.
    int32 const SPIRIT_WOLF_ATTACK_POWER_SHARE = 30;

    /// Spirit Wolf Leap's range in yards (the client's data: 30) and the milliseconds between two leaps (its cooldown).
    float const SPIRIT_WOLF_LEAP_RANGE = 30.0f;
    uint32 const SPIRIT_WOLF_LEAP_MS = 20000;

    /// The name SpiritWolfAI is registered under: creature_template 29264's AIName.
    char const* const SPIRIT_WOLF_AI = "SpiritWolfAI";

    /// The attack power a wolf takes of its master's, in the whole: `ownerAp` times `share` plus `glyphShare` percent,
    /// truncated (a negative power or share counts as 0). It is added to the attack power the wolf was made with.
    int32 SpiritWolfAttackPower(float ownerAp, int32 share, int32 glyphShare);

    /// What a wolf's hit of `damage` heals, for the aura's `percent` (Spirit Hunt: 150), truncated, as the engine's old
    /// handler computed it (`percent` times `damage` over 100).
    int32 SpiritHuntHeal(uint32 damage, int32 percent);

    /// Whether a wolf leaps now: its leap is due (`ready`) and its victim stands beyond its melee `reach` and within the
    /// leap's range, `distance` being how far away it stands (both in yards).
    bool WolfLeaps(float distance, float reach, bool ready);

    /// Registers the Spirit Wolf's AI under SPIRIT_WOLF_AI in the creature AI registry (once; a second call adds no AI),
    /// the pre-hit row of Spirit Walk (58875) on `registry` (the caster casts 58876 at each unit the spell hits) and the
    /// on-proc row of Spirit Hunt (58877: the wolf casts 58879 at itself and at its master). Answers 2, the rows
    /// registered.
    uint32 RegisterSpiritWolf(SpellHandlerRegistry& registry);
}

#endif
