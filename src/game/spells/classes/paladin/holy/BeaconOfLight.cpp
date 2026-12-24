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

#include "spells/classes/paladin/holy/BeaconOfLight.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/tables/HealTables.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>
#include <cstdint>

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Beacon of Light's three spells: the talent's aura on the holder, the area aura on his raid and the heal it casts.
    uint32 const BEACON_OF_LIGHT = Spells::BeaconAura();
    uint32 const BEACON_AREA_AURA = 53651;
    uint32 const BEACON_HEAL = 53652;

    /// 53651, effect 0: a heal on the unit that holds the area aura. The holder is the aura's caster; the healer is the
    /// other unit of the event and must be the paladin whose 53563 the holder carries. The proc fails when the heal is
    /// on the holder, when the holder is gone, when the holder has no Beacon from the healer, and when the heal copies
    /// nothing. Otherwise the holder casts 53652 at himself with the healer as the original caster, which keeps the
    /// cast free of a line-of-sight check and puts the healer's name in the log.
    ProcOutcome BeaconProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.victim || !ctx.procSpell)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        Unit* const holder = ctx.aura.Caster();
        if (!holder || holder == &ctx.caster)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (!holder->Auras().GetSpellAuraHolder(BEACON_OF_LIGHT, ctx.victim->GetObjectGuid()))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const copy = Paladin::BeaconCopy(ctx.triggerAmount, Spells::BeaconShares(ctx.procSpell->ID),
                                               ctx.healBeforeTaken);
        if (copy <= 0)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { copy, 0, 0 };
        ctx.CastTriggeredFor(*holder, *holder, *ctx.victim, BEACON_HEAL, basePoints);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Paladin::RegisterBeaconOfLight(SpellHandlerRegistry& registry)
{
    return RegisterScript<OnProcHook>(registry, BEACON_AREA_AURA, &BeaconProc) ? 1 : 0;
}

int32 Paladin::BeaconCopy(int32 auraPercent, uint32 shares, uint32 healBeforeTaken)
{
    if (auraPercent <= 0 || shares == 0 || healBeforeTaken == 0)
    {
        return 0;
    }
    int64_t const copy = int64_t(auraPercent) * int64_t(shares) * int64_t(healBeforeTaken) / 100;
    return int32(std::min(copy, int64_t(INT32_MAX)));
}
