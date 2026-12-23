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

#include "spells/classes/warlock/demonology/ImpendingDoom.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

#include <cstdint>

namespace
{
    /// Impending Doom, ranks 1 to 3: the first effect is the flat modifier of Bane of Doom's chance, the second holds the
    /// seconds the cut takes off the cooldown.
    uint32 const IMPENDING_DOOM[] = { 85106, 85107, 85108 };

    /// Metamorphosis, the "Demon Form" of the talent's text: a 180 s cooldown that runs from its cast.
    uint32 const METAMORPHOSIS = 47241;

    /// The effect that holds the seconds of the cut (15).
    SpellEffectIndex const CUT_EFFECT = EFFECT_INDEX_1;

    /// The seconds are of a thousand milliseconds.
    uint32 const MS_PER_SECOND = 1000;

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 85106, 85107, 85108: Impending Doom's proc, rolled by the engine at the rank's chance (5, 10, 15 percent) for the
    /// hit of the first effect's spells: the cooldown of Metamorphosis loses the second effect's seconds
    /// (Warlock::ImpendingDoomCutMs), in the warlock's store and to his client (OnProcContext::ShortenCooldown). CANT_TRIGGER
    /// for the second effect and for the end of a cast (Warlock::ImpendingDoomTakes); OK when the cooldown was cut, FAILED
    /// when it was not (Metamorphosis is ready, or its cooldown is held for its aura).
    ProcOutcome ImpendingDoomProc(OnProcContext& ctx)
    {
        if (!Warlock::ImpendingDoomTakes(ctx.effIndex, ctx.procEx))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        uint32 const cut = Warlock::ImpendingDoomCutMs(ctx.spell.CalculateSimpleValue(CUT_EFFECT));
        return ProcOutcome::Return(ctx.ShortenCooldown(METAMORPHOSIS, cut) ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Warlock::RegisterImpendingDoom(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, IMPENDING_DOOM, &ImpendingDoomProc);
}

uint32 Warlock::ImpendingDoomCutMs(int32 seconds)
{
    if (seconds <= 0)
    {
        return 0;
    }
    uint64 const ms = uint64(seconds) * MS_PER_SECOND;
    return ms < uint64(UINT32_MAX) ? uint32(ms) : UINT32_MAX;
}

bool Warlock::ImpendingDoomTakes(SpellEffectIndex effIndex, uint32 procEx)
{
    return effIndex == EFFECT_INDEX_0 && (procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)) != 0;
}
