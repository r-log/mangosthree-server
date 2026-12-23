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

#include "spells/classes/paladin/retribution/SealOfTruth.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

#include <algorithm>

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const SEAL_OF_TRUTH = 31801;
    /// Censure, the seal's damage over time, and the extra hit (a weapon-percent hit of the seal's name).
    uint32 const CENSURE = 31803;
    uint32 const SEAL_OF_TRUTH_HIT = 42463;

    /// 31801 effect 0: an attack the seal strikes with casts Censure at the victim; with Censure on him before the
    /// attack it also casts the extra hit, at the part of the weapon damage his stacks give. The stacks are read before
    /// the cast of Censure, which adds one. With Seals of Command the strike of the talent comes last, once for each
    /// attack the seal strikes with, a judgement included. Effects 1 and 2 (the expertise, the judgement's dummy) and
    /// every other event fail the proc.
    ProcOutcome SealOfTruthProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.victim || !Paladin::IsSealTriggerAttack(ctx.procSpell, ctx.procFlag))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }

        uint32 stacks = 0;
        if (SpellAuraHolder* censure = ctx.victim->Auras().GetSpellAuraHolder(CENSURE, ctx.caster.GetObjectGuid()))
        {
            stacks = AuraHandle(*censure).Stacks();
        }
        if (!ctx.CastTriggered(*ctx.victim, CENSURE))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }

        SpellEntry const* hit = sSpellStore.LookupEntry(SEAL_OF_TRUTH_HIT);
        SpellEntry const* censureSpell = sSpellStore.LookupEntry(CENSURE);
        if (stacks > 0 && hit && censureSpell)
        {
            int32 const basePoints[MAX_EFFECT_INDEX] =
            {
                Paladin::SealOfTruthHitPoints(hit->CalculateSimpleValue(EFFECT_INDEX_0), stacks,
                                              censureSpell->GetStackAmount()),
                0, 0
            };
            ctx.CastTriggered(*ctx.victim, SEAL_OF_TRUTH_HIT, basePoints);
        }
        Paladin::StrikeSealsOfCommand(ctx);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Paladin::RegisterSealOfTruth(SpellHandlerRegistry& registry)
{
    return RegisterScript<OnProcHook>(registry, SEAL_OF_TRUTH, &SealOfTruthProc) ? 1 : 0;
}

int32 Paladin::SealOfTruthHitPoints(int32 full, uint32 stacks, uint32 limit)
{
    if (!limit)
    {
        return 0;
    }
    return int32(int64(full) * std::min(stacks, limit) / limit);
}
