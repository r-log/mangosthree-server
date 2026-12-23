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

#include "spells/classes/warrior/protection/Sentinel.h"
#include "spells/data/SpellMgr.h"
#include "combat/Rage.h"
#include "data/hooks/GameConfig.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// The effect of Sentinel that holds the percent of rage (the dummy aura, 50).
    SpellEffectIndex const RAGE_EFFECT = EFFECT_INDEX_1;

    /// 29144, its dummy effect, at a white swing of his: the effect's percent of the rage the swing itself paid is
    /// added to his rage. The swing paid it before its procs run (UnitCombat::AttackerStateUpdate), by its hand's base
    /// attack time (halved for the off hand) and his Anger Management, times the server's rage income; the row reckons
    /// it again from the same three, the hand read from the event (the off hand's event carries the main hand's flag
    /// too). A swing with a spell (a special attack) and one at a victim that is targeting him answer nothing and leave
    /// the engine's handler its event.
    ProcOutcome SentinelPays(OnProcContext& ctx)
    {
        if (ctx.effIndex != RAGE_EFFECT || ctx.procSpell || !ctx.victim ||
            ctx.victim->GetTargetGuid() == ctx.caster.GetObjectGuid() || ctx.caster.GetPowerType() != POWER_RAGE)
        {
            return ProcOutcome::Continue();
        }
        bool const offHand = (ctx.procFlag & PROC_FLAG_SUCCESSFUL_OFFHAND_HIT) != 0;
        int32 const percentMore = ctx.caster.Auras().GetTotalAuraModifier(SPELL_AURA_MOD_RAGE_FROM_DAMAGE_DEALT);
        uint32 const baseMs = Combat::SwingBaseTimeMs(ctx.caster, offHand ? OFF_ATTACK : BASE_ATTACK);
        uint32 const swing = Combat::WhiteSwingRage(baseMs, offHand, percentMore,
                                                    sGameConfig.getConfig(CONFIG_FLOAT_RATE_POWER_RAGE_INCOME));
        if (uint32 const bonus = Warrior::SentinelBonus(swing, ctx.triggerAmount))
        {
            ctx.caster.ModifyPower(POWER_RAGE, int32(bonus));
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Warrior::RegisterSentinel(SpellHandlerRegistry& registry)
{
    return RegisterScript<OnProcHook>(registry, Warrior::SENTINEL, &SentinelPays) ? 1 : 0;
}

uint32 Warrior::SentinelBonus(uint32 swingRage, int32 percent)
{
    if (percent <= 0)
    {
        return 0;
    }
    return uint32(uint64(swingRage) * uint64(percent) / 100);
}
