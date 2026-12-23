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
#include "spells/classes/mage/fire/HotStreak.h"
#include "spells/classes/mage/frost/FrostShared.h"
#include "spells/pipeline/Spell.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellModMgr.h"
#include "entities/unit/Unit.h"
#include "entities/creature/Creature.h"
#include "entities/creature/Pet.h"
#include "data/dbc/DBCStores.h"
#include "Utilities/Util.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

#include <algorithm>
#include <iterator>
#include <limits>
#include <utility>
#include <vector>

namespace
{
    uint32 const FIREBALL = 133;
    uint32 const BRAIN_FREEZE_BUFFS[] = { BRAIN_FREEZE_BUFF };

    /// 57761: Brain Freeze (the buff): when it is used up, removed in the default mode as casting a Fireball or a
    /// Frostfire Bolt removes it, and its caster holds Item - Mage T10 2P Bonus (70752), the mage casts Pushing the
    /// Limit (70753) on himself for that caster, as Hot Streak's buff does (its body is the same code). Its running
    /// out, a dispel or a cancel gives nothing. The script ends the removal's boosts.
    SpellHandlerOutcome<void> BrainFreezeBuffRemove(AuraRemoveContext& ctx)
    {
        if (Mage::PushingTheLimitOnRemove(ctx.mode, ctx.caster && ctx.caster->Auras().HasAura(Mage::ITEM_MAGE_T10_2P_BONUS)))
        {
            ctx.CastTriggered(ctx.target, Mage::PUSHING_THE_LIMIT);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

bool Mage::UsesBrainFreeze(Unit const& caster, SpellEntry const& spell, uint32 castTime)
{
    return castTime == 0 && (spell.ID == FIREBALL || spell.ID == FROSTFIRE_BOLT) && caster.Auras().HasAura(BRAIN_FREEZE_BUFF);
}

namespace Mage
{
    /// Brain Freeze's check-proc row shares its body with Fingers of Frost's and lives with it, as does the launch
    /// row that takes the buff (FingersOfFrost.cpp); this file holds UsesBrainFreeze and the row of the buff's removal.
    uint32 RegisterBrainFreeze(SpellHandlerRegistry& registry)
    {
        return RegisterRanks<AuraRemoveHook>(registry, BRAIN_FREEZE_BUFFS, &BrainFreezeBuffRemove);
    }
}
