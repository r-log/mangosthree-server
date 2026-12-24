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

#include "spells/classes/paladin/holy/TowerOfRadiance.h"
#include "combat/ForcedProcRoll.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/HealTables.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Tower of Radiance's three ranks and the energize they name: a point of Holy Power on the paladin.
    uint32 const TOWER_OF_RADIANCE_RANKS[] = { 84800, 85511, 85512 };
    uint32 const TOWER_OF_RADIANCE_ENERGIZE = 88852;

    /// The effect of each rank that holds the chance (33, 66 or 100) and names the energize.
    SpellEffectIndex const CHANCE_EFFECT = EFFECT_INDEX_0;

    /// The three ranks, the check: the heal's target must hold the Beacon of Light the paladin gave him, and the rank's
    /// own chance must land. The row's class mask on the heals (Flash of Light, Divine Light) is the proc row's, so an
    /// event that passes goes on to it (Continue). The cast-end event of a heal is refused at once: the row takes only
    /// the hit's event, and a roll at the end of the cast would be wasted. The chance is the rank's amount; the row's
    /// custom chance of 100 lets every event of the mask through to here.
    SpellHandlerOutcome<bool> TowerCheckProc(CheckProcContext& ctx)
    {
        if (!ctx.victim || ctx.procEx == PROC_EX_CAST_END)
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        if (!ctx.victim->Auras().GetSpellAuraHolder(Spells::BeaconAura(), ctx.owner.GetObjectGuid()))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        if (!Combat::ProcChanceLands(ctx.owner.GetObjectGuid(), ctx.spell.ID,
                                     float(ctx.aura.Amount(CHANCE_EFFECT))))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }

    /// The three ranks, the proc: the first effect gives the paladin a point of Holy Power (88852), whether the first
    /// two ranks' proc trigger or the third's dummy holds it (one body for the three). The second effect is a flat
    /// modifier of Holy Radiance's energize and never procs.
    ProcOutcome TowerProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != CHANCE_EFFECT)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        ctx.CastTriggered(ctx.caster, TOWER_OF_RADIANCE_ENERGIZE);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Paladin::RegisterTowerOfRadiance(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, TOWER_OF_RADIANCE_RANKS, &TowerCheckProc);
    rows += RegisterRanks<OnProcHook>(registry, TOWER_OF_RADIANCE_RANKS, &TowerProc);
    return rows;
}
