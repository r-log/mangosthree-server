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

#include "spells/classes/priest/BlessedRecovery.h"
#include "spells/data/tables/ProcTables.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "spells/data/SpellAuraDefines.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Blessed Recovery's ranks, which no skill line, talent or glyph teaches in the 4.3.4 data (creatures' auras and
    /// .learn only).
    uint32 const BLESSED_RECOVERY[] = { 27811, 27815, 27816 };

    /// 27811, 27815, 27816: Blessed Recovery: the proc of its proc-trigger effect: the unit that holds it casts the
    /// rank's heal over time (GetBlessedRecoveryProcSpell) at himself, triggered by the aura, for a third of the
    /// aura's percent of the damage taken, plus the amount of the heal over time he still holds, so that each critical
    /// strike adds to the running heal (patch 3.0.2). FAILED when the cast is refused, and with nothing to heal.
    ProcOutcome BlessedRecoveryProc(OnProcContext& ctx)
    {
        if (!Priest::ProcEffectIs(ctx, SPELL_AURA_PROC_TRIGGER_SPELL))
        {
            return ProcOutcome::Continue();
        }
        uint32 const heal = GetBlessedRecoveryProcSpell(ctx.spell.ID);
        int32 const basePoints[MAX_EFFECT_INDEX] =
        {
            Priest::BlessedRecoveryPoints(ctx.damage, ctx.triggerAmount,
                                          Priest::HeldAmount(ctx.caster, heal, EFFECT_INDEX_0)), 0, 0
        };
        // a critical hit absorbed whole brings no damage: with no running heal there is nothing to cast, and a base point
        // of 0 would keep the heal's own value
        if (basePoints[0] <= 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(Priest::CastProcTriggerSpell(ctx, heal, &ctx.caster, basePoints));
    }
}

uint32 Priest::RegisterBlessedRecovery(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, BLESSED_RECOVERY, &BlessedRecoveryProc);
}

int32 Priest::BlessedRecoveryPoints(uint32 damage, int32 percent, int32 running)
{
    return int32(damage * percent / 100 / 3) + running;
}
