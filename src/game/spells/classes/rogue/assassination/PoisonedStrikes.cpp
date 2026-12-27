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

#include "spells/classes/rogue/assassination/PoisonedStrikes.h"

#include "combat/WeaponPoison.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// The hook runs only on a hit that landed.
    SpellHandlerOutcome<void> PoisonOnLanding(PreHitContext& ctx)
    {
        Combat::RollWeaponPoison(ctx.caster, ctx.target, BASE_ATTACK);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Rogue::RegisterPoisonedStrikes(SpellHandlerRegistry& registry)
{
    // Gouge, Sap, Blind (they stop the attack), Kick, Dismantle and Feint apply no poison
    uint32 rows = 0;
    for (uint32 spell : { Rogue::KIDNEY_SHOT, Rogue::GARROTE, Rogue::CHEAP_SHOT, Rogue::RUPTURE,
                          Rogue::EXPOSE_ARMOR })
    {
        rows += RegisterScript<PreHitHook>(registry, spell, &PoisonOnLanding) ? 1 : 0;
    }
    return rows;
}
