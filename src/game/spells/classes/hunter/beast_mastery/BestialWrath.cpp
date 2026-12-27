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
 * @file BestialWrath.cpp
 * @brief What Bestial Wrath's pet is immune to, and The Beast Within's part for its hunter.
 */

#include "spells/classes/hunter/beast_mastery/BestialWrath.h"
#include "data/dbc/DBCStructure.h"
#include "data/dbc/SharedDefines.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/classes/hunter/pets/OwnerPowerShare.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

#include <vector>

namespace
{
    uint32 const BESTIAL_WRATH = 19574;
    uint32 const BEAST_WITHIN_TALENT = 34692;
    uint32 const BEAST_WITHIN = 34471;                  ///< the hunter's 10 s of cheaper and stronger shots
    uint32 const BEAST_WITHIN_FREES = 70029;            ///< frees him once of control and snares

    /// Each removal takes off one entry of Bestial Wrath, so there is one call for each entry added; the engine's own
    /// entry for the stun is the one added here for that mechanic.
    void Immunities(Unit& pet, bool apply)
    {
        for (uint32 const mechanic : Hunter::BestialWrathMechanics())
        {
            pet.Auras().ApplySpellImmune(BESTIAL_WRATH, IMMUNITY_MECHANIC, mechanic, apply);
        }
    }

    SpellHandlerOutcome<void> WrathApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Immunities(ctx.target, true);
        ctx.target.Auras().RemoveAurasAtMechanicImmunity(IMMUNE_TO_MOVEMENT_IMPAIRMENT_AND_LOSS_CONTROL_MASK,
                                                         BESTIAL_WRATH);
        // a loaded pet's saved auras are put on before it enters the world; the hunter's own buff is saved with him
        Unit* hunter = ctx.target.IsInWorld() ? Hunter::HunterOfPet(ctx.target) : NULL;
        if (hunter && hunter->Auras().HasAura(BEAST_WITHIN_TALENT))
        {
            ctx.CastTriggeredFrom(*hunter, *hunter, BEAST_WITHIN);
            ctx.CastTriggeredFrom(*hunter, *hunter, BEAST_WITHIN_FREES);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    SpellHandlerOutcome<void> WrathRemoved(AuraRemoveContext& ctx)
    {
        Immunities(ctx.target, false);
        if (Unit* hunter = Hunter::HunterOfPet(ctx.target))
        {
            ctx.RemoveAura(*hunter, BEAST_WITHIN);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

std::vector<uint32> Hunter::BestialWrathMechanics()
{
    std::vector<uint32> mechanics;
    for (uint32 mechanic = FIRST_MECHANIC; mechanic < MAX_MECHANIC; ++mechanic)
    {
        if (IMMUNE_TO_MOVEMENT_IMPAIRMENT_AND_LOSS_CONTROL_MASK & (1 << (mechanic - 1)))
        {
            mechanics.push_back(mechanic);
        }
    }
    return mechanics;
}

uint32 Hunter::RegisterBestialWrath(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<AuraApplyHook>(registry, BESTIAL_WRATH, &WrathApplied) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, BESTIAL_WRATH, &WrathRemoved) ? 1 : 0;
    return rows;
}
