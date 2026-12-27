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

#include "spells/classes/rogue/subtlety/Hemorrhage.h"
#include "spells/SpellScriptQueries.h"
#include "spells/classes/rogue/Weapons.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    float const DAGGER_SHARE = 1.45f;               ///< 16511's text: the damage times this with a dagger

    SpellHandlerOutcome<void> HemorrhageHit(PreHitContext& ctx)
    {
        if (Rogue::HoldsDagger(ctx.caster, BASE_ATTACK))
        {
            ctx.ScaleHit(DAGGER_SHARE);
        }
        Spells::GiveComboPoints(ctx.caster, ctx.target, 1);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Rogue::RegisterHemorrhage(SpellHandlerRegistry& registry)
{
    return RegisterScript<PreHitHook>(registry, HEMORRHAGE, &HemorrhageHit) ? 1 : 0;
}
