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

#include "spells/classes/shaman/restoration/TidalWaves.h"
#include "spells/pipeline/Spell.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitCasting.h"

#include <cstdint>

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Tidal Waves, ranks 1 to 3: effect 0 is the dummy that holds the percent and procs.
    uint32 const TIDAL_WAVES_RANKS[] = { 51562, 51563, 51564 };
    /// The buff the proc casts at the shaman: two charges, 15 seconds, its two modifier effects at 0 in the client's data.
    uint32 const TIDAL_WAVES_BUFF = 53390;

    /// 51562, 51563, 51564 effect 0, on a hit of Chain Heal or Riptide: 53390 is cast at the shaman with the rank's percent
    /// in its two modifier effects. A hit that lands more than once (Chain Heal's jumps) recasts it, which refreshes its
    /// charges and its time. Another effect of the talent is left to the engine.
    ProcOutcome TidalWavesProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        int32 points[MAX_EFFECT_INDEX];
        for (uint32 i = 0; i < MAX_EFFECT_INDEX; ++i)
        {
            points[i] = Shaman::TidalWavesPoints(ctx.triggerAmount, i);
        }
        bool const cast = ctx.CastTriggered(ctx.caster, TIDAL_WAVES_BUFF, points);
        return ProcOutcome::Return(cast ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }

    /// 53390, at every proc event: the engine's cast-end rule spends a charge at a spell its masks name, but it lets a
    /// spell with no class options through (a potion, 52759, 52752, 55533), so only the three spells the masks name reach
    /// the engine's check, and every other spell, or none, answers Return(false), never true (a true answer would mark the
    /// holder script-decided and drop the cast-end event).
    SpellHandlerOutcome<bool> BuffCheck(CheckProcContext& ctx)
    {
        if (ctx.procSpell)
        {
            // the cast-end event is raised while the cast is still the caster's current spell, so its final cast time
            // is there to read (a Nature's Swiftness cast has none); an event with no such cast keeps the spell's
            // own answer
            Spell const* cast = ctx.owner.Casting().FindCurrentSpellBySpellId(ctx.procSpell->ID);
            int32 const castTime = cast ? cast->GetCastTime() : INT32_MAX;
            if (Shaman::TidalWavesSpendsAt(ctx.procSpell->ID, castTime))
            {
                return SpellHandlerOutcome<bool>::Continue();
            }
        }
        return SpellHandlerOutcome<bool>::Return(false);
    }
}

uint32 Shaman::RegisterTidalWaves(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<OnProcHook>(registry, TIDAL_WAVES_RANKS, &TidalWavesProc);
    rows += RegisterScript<CheckProcHook>(registry, TIDAL_WAVES_BUFF, &BuffCheck) ? 1 : 0;
    return rows;
}

bool Shaman::TidalWavesSpends(uint32 spellId)
{
    switch (spellId)
    {
        case 331:       // Healing Wave
        case 8004:      // Healing Surge
        case 77472:     // Greater Healing Wave
            return true;
        default:
            return false;
    }
}

bool Shaman::TidalWavesSpendsAt(uint32 spellId, int32 castTimeMs)
{
    if (!TidalWavesSpends(spellId))
    {
        return false;
    }
    // the buff's cast-time effect names Healing Wave and Greater Healing Wave: one made instant (Nature's Swiftness)
    // spends no charge (the retail 4.3.4 sniff, build 15595: an instant Greater Healing Wave left both charges);
    // Healing Surge's effect is its crit, which an instant cast keeps
    if ((spellId == 331 || spellId == 77472) && castTimeMs <= 0)
    {
        return false;
    }
    return true;
}

int32 Shaman::TidalWavesPoints(int32 percent, uint32 effect)
{
    if (percent <= 0)
    {
        return 0;
    }
    switch (effect)
    {
        case 0:
            return -percent;
        case 1:
            return percent;
        default:
            return 0;
    }
}
