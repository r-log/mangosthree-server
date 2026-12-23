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

#include "spells/classes/warrior/arms/Bladestorm.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// 46924 (Bladestorm), the tick of its periodic trigger: a warrior who holds a disarm loses the aura, which runs out at
    /// his next update, and the tick casts no whirlwind; any other tick casts it as the data says.
    SpellHandlerOutcome<void> BladestormTick(PeriodicTickContext& ctx)
    {
        if (!Warrior::BladestormTickEnds(ctx.effIndex, ctx.target.Auras().HasAuraType(SPELL_AURA_MOD_DISARM)))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.aura.Expire();
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Warrior::RegisterBladestorm(SpellHandlerRegistry& registry)
{
    return RegisterScript<PeriodicTickHook>(registry, BLADESTORM, &BladestormTick) ? 1 : 0;
}

bool Warrior::IsBladestormTick(uint32 spellId)
{
    return spellId == BLADESTORM_WHIRLWIND || spellId == BLADESTORM_WHIRLWIND_OFF_HAND;
}

bool Warrior::BladestormTickEnds(SpellEffectIndex effIndex, bool disarmed)
{
    return effIndex == EFFECT_INDEX_0 && disarmed;
}
