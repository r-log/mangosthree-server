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

#include "spells/classes/priest/holy/PrayerOfHealing.h"
#include "entities/unit/Unit.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const GLYPH_OF_PRAYER_OF_HEALING[] = { 55680 };

    /// The heal over time the glyph casts: Glyph of Prayer of Healing.
    uint32 const GLYPH_HEAL_OVER_TIME = 56161;

    /// 55680: Glyph of Prayer of Healing: the proc of its dummy effect, a heal of the priest's: the priest casts 56161
    /// at the unit healed, triggered by the glyph, for half the glyph's percent of the heal (the heal over time
    /// ticks twice: the glyph's 20 gives a tick of 10% of the heal). FAILED for an event with no unit healed, for a
    /// cast the proc cooldown or a dead target refuses (Priest::CastProcSpell) and for a spell store without 56161.
    ProcOutcome GlyphOfPrayerOfHealingProc(OnProcContext& ctx)
    {
        if (!Priest::ProcEffectIs(ctx, SPELL_AURA_DUMMY))
        {
            return ProcOutcome::Continue();
        }
        if (!ctx.victim)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { Priest::GlyphHealPoints(ctx.damage, ctx.triggerAmount), 0, 0 };
        return ProcOutcome::Return(Priest::CastProcSpell(ctx, *ctx.victim, GLYPH_HEAL_OVER_TIME, basePoints));
    }
}

uint32 Priest::RegisterPrayerOfHealing(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, GLYPH_OF_PRAYER_OF_HEALING, &GlyphOfPrayerOfHealingProc);
}

int32 Priest::GlyphHealPoints(uint32 damage, int32 percent)
{
    return int32(damage * percent / 200);
}
