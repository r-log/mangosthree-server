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

#include "spells/classes/mage/Mage.h"
#include "spells/pipeline/Spell.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellModMgr.h"
#include "entities/unit/Unit.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "data/dbc/DBCStores.h"
#include "Utilities/Util.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"

#include <algorithm>
#include <iterator>
#include <limits>
#include <utility>
#include <vector>

namespace
{
    uint32 const GLYPH_OF_ICE_BLOCK = 56372;

    /// Frost Nova's (122) cooldown category.
    uint32 const FROST_NOVA_CATEGORY = 35;

    /// 45438: Ice Block: as the cast goes off, a caster who holds Glyph of Ice Block (56372) has the cooldowns of
    /// Frost Nova's category ended, and his client told. Nothing for a caster without the glyph.
    SpellHandlerOutcome<void> IceBlockLaunch(LaunchContext& ctx)
    {
        if (ctx.caster.Auras().HasAura(GLYPH_OF_ICE_BLOCK))
        {
            ctx.caster.Casting().RemoveSpellCategoryCooldown(FROST_NOVA_CATEGORY, true);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Hypothermia, which the caster casts at each unit Ice Block hits.
    uint32 const HYPOTHERMIA = 41425;

    /// 45438: Ice Block, and the creatures' 46604 and 68252: before each unit the cast hits takes the spell's aura and
    /// effects, the caster casts Hypothermia (41425) at it, from the cast's item.
    SpellHandlerOutcome<void> IceBlockPreHit(PreHitContext& ctx)
    {
        ctx.CastTriggered(ctx.target, HYPOTHERMIA);
        return SpellHandlerOutcome<void>::Continue();
    }

    uint32 const ICE_BLOCK[] = { 45438 };
    uint32 const ICE_BLOCK_PRE_HIT[] = { 45438, 46604, 68252 };
}

namespace Mage
{
    uint32 RegisterIceBlock(SpellHandlerRegistry& registry)
    {
        uint32 rows = RegisterRanks<LaunchHook>(registry, ICE_BLOCK, &IceBlockLaunch);
        rows += RegisterRanks<PreHitHook>(registry, ICE_BLOCK_PRE_HIT, &IceBlockPreHit);
        return rows;
    }
}
