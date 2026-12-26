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

#ifndef MANGOSSERVER_SPELLS_HOOKS_PETDEATHHOOK_H
#define MANGOSSERVER_SPELLS_HOOKS_PETDEATHHOOK_H

#include "SeamOwner.h"
#include "HookKeys.h"

struct SpellEntry;
class Unit;

/**
 * @file PetDeathHook.h
 * @brief The PetDeath hook of a spell script: its context and its hook type.
 *
 * Where the hook runs, what its outcome does and what a body may change are in
 * design/spell-script-hooks.md, with the full text of every member below.
 */

/// PetDeath's context: a summoned pet that has just died, before it is unsummoned. Value: void.
struct PetDeathContext
{
    PetDeathContext(Unit& deadPet, Unit* petOwner, SpellEntry const& summonSpellEntry)
        : pet(deadPet), owner(petOwner), summonSpell(summonSpellEntry)
    {
        AssertSpellSeamOwner(pet);
        if (owner)
        {
            AssertSpellSeamOwner(*owner);
        }
    }

    /// The owner casts `spellId` at `to`, triggered, with no trigger spell and no triggering aura: the dead pet casts
    /// nothing, so the cast is the owner's.
    void CastTriggered(Unit& to, uint32 spellId, int32 const* basePoints = NULL);

    void CastTriggeredAt(float x, float y, float z, uint32 spellId);

    Unit& pet;                                      ///< the pet that died
    Unit* owner;                                    ///< its owner; NULL when none is found
    SpellEntry const& summonSpell;                  ///< the spell that summoned it (its UNIT_CREATED_BY_SPELL)
};

/// `Pet::SetDeathState`, once when a summoned pet (SUMMON_PET) dies, keyed by the spell that summoned it
/// (UNIT_CREATED_BY_SPELL), before it is unsummoned. The outcome is not read: Return() is the same as Continue().
struct PetDeathHook
{
    static constexpr uint32 Key = SPELL_SCRIPT_HOOK_PET_DEATH;
    typedef void Value;
    typedef PetDeathContext Context;
};

#endif
