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

#include "spells/classes/shaman/enhancement/LightningShield.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const LIGHTNING_SHIELD = 324;
    uint32 const GLYPH_OF_LIGHTNING_SHIELD = 55448;
    uint32 const LIGHTNING_SHIELD_DAMAGE = 26364;

    /// The charges Lightning Shield is cast with (324's proc charges): the glyph keeps this many.
    uint32 const SHIELD_CHARGES = 3;

    /// 324 effect 0: the proc of the shield. With the glyph the shield is given one charge here, before the engine's drop
    /// after the proc, so that it holds 3 charges after each proc. No charge is given when the ball will not fire (the
    /// proc's cooldown, no living attacker), since the engine then drops none. The row ends nothing: the proc goes on
    /// as the aura type's own handler runs it.
    ProcOutcome LightningShieldProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        // The proc-trigger arm that runs after the row fails, and the engine then drops no charge, when the attacker is
        // gone or dead or the ball is on the proc's cooldown (324's 3 s): the shield is given nothing then, or it would
        // keep a fourth charge.
        if (!ctx.victim || !ctx.victim->IsAlive() || (ctx.cooldown && ctx.OnCooldown(LIGHTNING_SHIELD_DAMAGE)))
        {
            return ProcOutcome::Continue();
        }
        uint32 const charges = ctx.aura.Charges();
        uint32 const kept = Shaman::LightningShieldChargesAtProc(ctx.caster.Auras().HasAura(GLYPH_OF_LIGHTNING_SHIELD), charges);
        if (kept != charges)
        {
            ctx.aura.SetCharges(kept);
        }
        return ProcOutcome::Continue();
    }
}

uint32 Shaman::RegisterLightningShield(SpellHandlerRegistry& registry)
{
    return RegisterScript<OnProcHook>(registry, LIGHTNING_SHIELD, &LightningShieldProc) ? 1 : 0;
}

uint32 Shaman::LightningShieldChargesAtProc(bool glyph, uint32 charges)
{
    return glyph && charges > 0 && charges <= SHIELD_CHARGES ? charges + 1 : charges;
}
