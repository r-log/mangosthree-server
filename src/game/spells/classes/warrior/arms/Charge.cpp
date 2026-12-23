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

#include "spells/classes/warrior/arms/Charge.h"
#include "spells/classes/warrior/arms/Juggernaut.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    uint32 const CHARGE = 100;

    /// 100 (Charge), its second effect, the dummy effect at the caster: the caster casts the rage bonus at himself,
    /// with the effect's own value as its base points (150, and Blitz's 80976 / 80977 raise it to 200 / 250 through the
    /// second effect's value modifier), and the stun at the cast's unit target, triggered; with Juggernaut (64976) he
    /// also casts 96216 and 65156 at himself; the effect ends. The first effect (the charge itself) is not a dummy
    /// effect and does not come here.
    SpellHandlerOutcome<void> ChargeDummy(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const rage[MAX_EFFECT_INDEX] = { ctx.value, 0, 0 };
        ctx.CastTriggered(ctx.caster, Warrior::CHARGE_RAGE_BONUS, rage);
        if (ctx.castTarget)
        {
            ctx.CastTriggered(*ctx.castTarget, Warrior::CHARGE_STUN);
        }
        if (ctx.caster.Auras().HasAura(Warrior::JUGGERNAUT))
        {
            // Juggernaut: Intercept's shared cooldown, then the next Mortal Strike's or Slam's critical strike chance
            ctx.CastTriggered(ctx.caster, Warrior::JUGGERNAUT_COOLDOWN);
            ctx.CastTriggered(ctx.caster, Warrior::JUGGERNAUT_CHARGE);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Warrior::RegisterCharge(SpellHandlerRegistry& registry)
{
    return RegisterScript<DummyEffectHook>(registry, CHARGE, &ChargeDummy);
}
