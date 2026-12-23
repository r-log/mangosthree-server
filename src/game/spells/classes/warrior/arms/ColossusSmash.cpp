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

#include "spells/classes/warrior/arms/ColossusSmash.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// 86346 (Colossus Smash), after its hit lands: the caster, when he holds Glyph of Colossus Smash, casts Sunder
    /// Armor at the target, triggered. A Smash that missed deals no hit and puts no stack on.
    SpellHandlerOutcome<void> ColossusSmashAfterHit(AfterHitContext& ctx)
    {
        if (!ctx.heal && ctx.caster.Auras().HasAura(Warrior::GLYPH_OF_COLOSSUS_SMASH))
        {
            ctx.CastTriggered(ctx.target, Warrior::SUNDER_ARMOR_EFFECT);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterColossusSmash(SpellHandlerRegistry& registry)
{
    return RegisterScript<AfterHitHook>(registry, COLOSSUS_SMASH, &ColossusSmashAfterHit);
}
