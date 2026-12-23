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
#include "spells/classes/mage/arcane/Invisibility.h"
#include "spells/handlers/AurasHandlers.h"
#include "spells/handlers/SpellEffectDummyHandlers.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "spells/pipeline/Spell.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "entities/creature/Pet.h"
#include "data/dbc/DBCStores.h"
#include "Log/Log.h"
#include "Utilities/Util.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"
#include "combat/HostileRefManager.h"
#include "entities/unit/UnitCombat.h"

namespace
{
    /// Invisibility Speed: the mage's run speed raised by its own effect 0 value while Invisibility (32612) holds him.
    uint32 const INVISIBILITY_SPEED = 87833;
    uint32 const INVISIBILITY[] = { 32612 };
    uint32 const PET_INVISIBILITY = 96243;
    uint32 const FADE[] = { 66 };

    /// 66: Invisibility's fade: the tick of its effect 1 (its only aura), a periodic trigger whose trigger spell,
    /// 35009, is not in the client's spell data: it takes a tenth of the mage's threat from every enemy's list
    /// instead and casts nothing.
    SpellHandlerOutcome<void> InvisibilityFadeTick(PeriodicTickContext& ctx)
    {
        if (!ctx.dummy || ctx.effIndex != EFFECT_INDEX_1)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.target.Combat().GetHostileRefManager().addThreatPercent(Mage::InvisibilityThreatPercent(ctx.spell.ID));
        return SpellHandlerOutcome<void>::Return();
    }

    /// 32612: Invisibility: when it lands on the mage, his living pet casts its own Invisibility (96243) on itself, and
    /// when the holder's third effect holds an amount above 0 (Mage::InvisibilitySpeedFor) he casts Invisibility Speed
    /// (87833) on himself, triggered. The call before the holder is added does nothing.
    SpellHandlerOutcome<void> InvisibilityAuraApply(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            Pet* pet = ctx.target.GetPet();
            if (pet && pet->IsAlive())
            {
                ctx.CastTriggeredFrom(*pet, *pet, PET_INVISIBILITY);
            }
            if (uint32 const speed = Mage::InvisibilitySpeedFor(ctx.aura))
            {
                ctx.CastTriggeredFrom(ctx.target, ctx.target, speed);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 32612: Invisibility: when it leaves the mage, for any reason, his pet's Invisibility (96243) and his
    /// Invisibility Speed (87833) go with it.
    SpellHandlerOutcome<void> InvisibilityAuraRemove(AuraRemoveContext& ctx)
    {
        if (Pet* pet = ctx.target.GetPet())
        {
            ctx.RemoveAura(*pet, PET_INVISIBILITY);
        }
        ctx.RemoveAura(ctx.target, INVISIBILITY_SPEED);
        return SpellHandlerOutcome<void>::Continue();
    }
}

int32 Mage::InvisibilityThreatPercent(uint32 spellId)
{
    constexpr uint32 INVISIBILITY_FADE = 66;
    constexpr int32 FADE_TICK_PERCENT = -10;
    return spellId == INVISIBILITY_FADE ? FADE_TICK_PERCENT : 0;
}

uint32 Mage::InvisibilitySpeedFor(AuraHandle const& invisibility)
{
    return invisibility.Amount(EFFECT_INDEX_2) > 0 ? INVISIBILITY_SPEED : 0;
}

namespace Mage
{
    uint32 RegisterInvisibility(SpellHandlerRegistry& registry)
    {
        uint32 rows = RegisterRanks<PeriodicTickHook>(registry, FADE, &InvisibilityFadeTick);
        rows += RegisterRanks<AuraApplyHook>(registry, INVISIBILITY, &InvisibilityAuraApply);
        rows += RegisterRanks<AuraRemoveHook>(registry, INVISIBILITY, &InvisibilityAuraRemove);
        return rows;
    }
}
