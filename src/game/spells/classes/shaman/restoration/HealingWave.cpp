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

#include "spells/classes/shaman/restoration/HealingWave.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

#include <cstdint>

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// The Glyph of Healing Wave: effect 0 is the dummy that holds the percent and procs.
    uint32 const GLYPH_OF_HEALING_WAVE = 55440;
    /// The heal the proc casts at the shaman: its base point is the glyph's share of his Healing Wave.
    uint32 const GLYPH_HEAL = 55533;

    /// 55440 effect 0, on a Healing Wave: a heal of himself is a failed proc; a heal of another casts 55533 at him for the
    /// glyph's percent of the heal. Another effect is left to the engine.
    ProcOutcome GlyphOfHealingWaveProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        if (!Shaman::GlyphOfHealingWaveProcs(ctx.victim == &ctx.caster))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const points[MAX_EFFECT_INDEX] = { Shaman::GlyphOfHealingWaveHeal(ctx.triggerAmount, ctx.damage), 0, 0 };
        bool const cast = ctx.CastTriggered(ctx.caster, GLYPH_HEAL, points);
        return ProcOutcome::Return(cast ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Shaman::RegisterHealingWave(SpellHandlerRegistry& registry)
{
    return RegisterScript<OnProcHook>(registry, GLYPH_OF_HEALING_WAVE, &GlyphOfHealingWaveProc) ? 1 : 0;
}

int32 Shaman::GlyphOfHealingWaveHeal(int32 percent, uint32 heal)
{
    if (percent <= 0)
    {
        return 0;
    }
    int64_t const amount = int64_t(heal) * percent / 100;
    return amount > INT32_MAX ? INT32_MAX : int32(amount);
}

bool Shaman::GlyphOfHealingWaveProcs(bool healedHimself)
{
    return !healedHimself;
}
