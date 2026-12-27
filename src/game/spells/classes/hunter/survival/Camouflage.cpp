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

#include "spells/classes/hunter/survival/Camouflage.h"
#include "spells/classes/hunter/Hunter.h"
#include "entities/creature/Pet.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "movement/MoveSpline.h"
#include "movement/MovementInfo.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The unit, its own caster, takes the hiding, the watch and the stealth.
    void Blend(Unit& unit)
    {
        for (uint32 spellId : { Hunter::CAMOUFLAGE_HIDDEN, Hunter::CAMOUFLAGE_WATCH, Hunter::CAMOUFLAGE_STEALTH })
        {
            unit.CastSpell(&unit, spellId, true);
        }
    }

    SpellHandlerOutcome<void> CamouflageCast(DummyEffectContext& ctx)
    {
        Blend(ctx.caster);
        if (Pet* pet = ctx.caster.GetPet())
        {
            if (pet->IsInWorld() && pet->IsAlive())
            {
                Blend(*pet);
            }
        }
        return SpellHandlerOutcome<void>::Return();
    }

    /// The stealth is for a unit standing still. A player's own movement takes it off, a pet moved by the server does
    /// not, so the watch takes it off a moving unit. A unit that holds it is left alone: a stealth put on anew would
    /// replay its start.
    SpellHandlerOutcome<void> StealthWhileStill(PeriodicTickContext& ctx)
    {
        if ((ctx.target.WireFlags() & uint32(movementFlagsMask)) != 0 || !ctx.target.movespline->Finalized())
        {
            ctx.target.Auras().RemoveAurasDueToSpell(Hunter::CAMOUFLAGE_STEALTH);
            return SpellHandlerOutcome<void>::Return();
        }
        if (ctx.target.Auras().HasAura(Hunter::CAMOUFLAGE_STEALTH))
        {
            return SpellHandlerOutcome<void>::Return();
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The end for one is the end for both: the bearer loses the stealth and the watch, and the other of owner and pet
    /// its hiding, whose removal comes back here and finds nothing more. A recast only renews.
    SpellHandlerOutcome<void> CamouflageEnds(AuraRemoveContext& ctx)
    {
        if (ctx.mode == AURA_REMOVE_BY_STACK)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.RemoveAura(ctx.target, Hunter::CAMOUFLAGE_STEALTH);
        ctx.RemoveAura(ctx.target, Hunter::CAMOUFLAGE_WATCH);
        Unit* other = ctx.target.GetOwner();
        if (!other)
        {
            other = ctx.target.GetPet();
        }
        if (other)
        {
            ctx.RemoveAura(*other, Hunter::CAMOUFLAGE_HIDDEN);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Hunter::RegisterCamouflage(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<DummyEffectHook>(registry, CAMOUFLAGE, &CamouflageCast) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, CAMOUFLAGE_HIDDEN, &CamouflageEnds) ? 1 : 0;
    rows += RegisterScript<PeriodicTickHook>(registry, CAMOUFLAGE_WATCH, &StealthWhileStill) ? 1 : 0;
    return rows;
}
