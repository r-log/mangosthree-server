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

#include "spells/classes/deathknight/unholy/SuddenDoom.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/classes/deathknight/ItemSpells.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const SUDDEN_DOOM_RANKS[] = { 49018, 49529, 49530 };

    /// Only a white swing of the main hand starts it: a swing of the off hand and every spell are refused.
    SpellHandlerOutcome<bool> MainHandSwingOnly(CheckProcContext& ctx)
    {
        if ((ctx.procFlag & PROC_FLAG_SUCCESSFUL_OFFHAND_HIT) || ctx.procSpell)
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }

    /// With 105609 the buff is cast here, for its charges. Without it the engine casts it as it does.
    ProcOutcome SuddenDoomProc(OnProcContext& ctx)
    {
        if (!ctx.caster.Auras().HasAura(DeathKnight::TIER_13_DPS_2P))
        {
            return ProcOutcome::Continue();
        }
        return ProcOutcome::Return(DeathKnight::GiveFreeCast(ctx, DeathKnight::SUDDEN_DOOM_BUFF, EFFECT_INDEX_0));
    }
}

uint32 DeathKnight::RegisterSuddenDoom(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, SUDDEN_DOOM_RANKS, &MainHandSwingOnly);
    rows += RegisterRanks<OnProcHook>(registry, SUDDEN_DOOM_RANKS, &SuddenDoomProc);
    return rows;
}
