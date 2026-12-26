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

#include "spells/classes/deathknight/pets/GhoulAbilities.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/classes/deathknight/unholy/DarkTransformation.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    struct GhoulAbility
    {
        uint32 ability;                                     ///< the dummy the ghoul casts
        uint32 strike;                                      ///< the spell its dummy casts
        uint32 transformed;                                 ///< the same under Dark Transformation
    };

    GhoulAbility const GHOUL_ABILITIES[] =
    {
        { DeathKnight::GHOUL_CLAW, DeathKnight::GHOUL_CLAW_STRIKE, DeathKnight::GHOUL_SWEEPING_CLAWS },
        { DeathKnight::GHOUL_GNAW, DeathKnight::GHOUL_GNAW_STRIKE, DeathKnight::GHOUL_MONSTROUS_BLOW },
        { DeathKnight::GHOUL_LEAP, DeathKnight::GHOUL_LEAP_JUMP, DeathKnight::GHOUL_SHAMBLING_RUSH },
        { DeathKnight::GHOUL_HUDDLE, DeathKnight::GHOUL_HUDDLE_CROUCH, DeathKnight::GHOUL_PUTRID_BULWARK },
    };

    /// The second spell at the dummy's target, the ghoul itself when it has none.
    SpellHandlerOutcome<void> GhoulAbilityDummy(DummyEffectContext& ctx)
    {
        bool const transformed = ctx.caster.Auras().HasAura(DeathKnight::DARK_TRANSFORMATION);
        uint32 const strike = DeathKnight::GhoulStrikeOf(ctx.spell.ID, transformed);
        ctx.CastTriggered(ctx.target ? *ctx.target : ctx.caster, strike);
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 DeathKnight::GhoulStrikeOf(uint32 ability, bool transformed)
{
    for (GhoulAbility const& row : GHOUL_ABILITIES)
    {
        if (row.ability == ability)
        {
            return transformed ? row.transformed : row.strike;
        }
    }
    return 0;
}

uint32 DeathKnight::RegisterGhoulAbilities(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    for (GhoulAbility const& row : GHOUL_ABILITIES)
    {
        rows += RegisterScript<DummyEffectHook>(registry, row.ability, &GhoulAbilityDummy) ? 1 : 0;
    }
    return rows;
}
