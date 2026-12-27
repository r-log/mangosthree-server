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

/**
 * @file Intimidation.cpp
 * @brief Intimidation's stun at once when the pet is already on its target.
 */

#include "spells/classes/hunter/beast_mastery/Intimidation.h"
#include "spells/classes/hunter/beast_mastery/KillCommand.h"
#include "data/dbc/DBCStructure.h"
#include "entities/creature/Pet.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const INTIMIDATION = 19577;              ///< on the pet: its next blow that lands stuns
    uint32 const INTIMIDATION_STUN = 24394;

    /// A pet in melee reach of its victim stuns at once, and the aura that would stun with its next blow goes first:
    /// one stun a cast. Out of reach, or when the pet cannot act, the client's own proc aura does it.
    SpellHandlerOutcome<void> StunAtOnce(AfterCastContext& ctx)
    {
        Pet* pet = ctx.caster.GetPet();
        Unit* victim = pet && pet->IsAlive() ? pet->getVictim() : NULL;
        if (victim && Hunter::PetCanAct(*pet) && InMeleeReach(*pet, *victim))
        {
            pet->Auras().RemoveAurasDueToSpell(INTIMIDATION);
            pet->CastSpell(victim, INTIMIDATION_STUN, true);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Hunter::RegisterIntimidation(SpellHandlerRegistry& registry)
{
    return RegisterScript<AfterCastHook>(registry, INTIMIDATION, &StunAtOnce) ? 1 : 0;
}
