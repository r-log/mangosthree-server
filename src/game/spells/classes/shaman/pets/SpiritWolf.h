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
 * with his hit snapshot, with no pet slot and no `character_pet` row. The wolves have no pet bar in this round: the
 * bar, the wolves' abilities and their numbers are the Enhancement wave's (the Spirit Wolf takes the numbers the guardian
 * rule gives it, the creature template's at the owner's level, and casts nothing of the template's spells, which
 * InitPetCreateSpells would have given it). SpiritWolfAI is registered under the name creature_template 29264 holds
 * (DB-SW1's world update): an AssistGuardianAI (FireElemental.h) that overrides nothing, so it takes no snapshot of its
 * owner's numbers and has no totem to leave with, and attacks the unit its owner fights, else acts as PetAI does.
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

    /// The name SpiritWolfAI is registered under: creature_template 29264's AIName.
    char const* const SPIRIT_WOLF_AI = "SpiritWolfAI";

    /// Registers the Spirit Wolf's AI under SPIRIT_WOLF_AI in the creature AI registry (once; a second call adds no AI)
    /// and the pre-hit row of Spirit Walk (58875) on `registry`: the caster casts 58876 at each unit the spell hits.
    /// Answers 1, the rows registered.
    uint32 RegisterSpiritWolf(SpellHandlerRegistry& registry);
}

#endif
