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

#include "spells/classes/deathknight/blood/BoneShield.h"
#include "Utilities/Timer.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const BONE_SHIELD = 49222;

    /// The time between two charges.
    uint32 const BONE_SHIELD_CHARGE_GAP_MS = 2000;

    /// 49222: a charge goes for another unit's hit that left damage, and the next not before the gap has passed.
    SpellHandlerOutcome<bool> BoneShieldCheckProc(CheckProcContext& ctx)
    {
        if (!ctx.victim || ctx.victim == &ctx.owner || !ctx.damage)
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Return(DeathKnight::OpensGate(ctx.aura.ScriptWord(EFFECT_INDEX_0),
                                                                       getMSTime(), BONE_SHIELD_CHARGE_GAP_MS));
    }
}

uint32 DeathKnight::RegisterBoneShield(SpellHandlerRegistry& registry)
{
    return RegisterScript<CheckProcHook>(registry, BONE_SHIELD, &BoneShieldCheckProc) ? 1 : 0;
}
