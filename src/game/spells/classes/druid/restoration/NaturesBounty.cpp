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

#include "spells/classes/druid/restoration/NaturesBounty.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/AuraQueries.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    uint32 const REJUVENATION = 774;
    /// The Rejuvenation the tier 10 set's jump casts: of Rejuvenation's family bit, so counted with his own casts.
    uint32 const JUMPED_REJUVENATION = 70691;

    uint32 const BOUNTY_RANKS[] = { 17074, 17075, 17076 };

    /// The talent's buff: Nourish's cast time, with the amount the rank gives.
    uint32 const BOUNTY_BUFF = 96206;

    Outcome RejuvenationRemoved(AuraRemoveContext& ctx)
    {
        if (ctx.mode != AURA_REMOVE_BY_STACK && ctx.caster)
        {
            Druid::CountRejuvenations(*ctx.caster);
        }
        return Outcome::Continue();
    }

    /// The jumped Rejuvenation, once on: Rejuvenation's own apply row is not its row.
    Outcome JumpedRejuvenationApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && !ctx.target.IsLoading() && ctx.caster)
        {
            Druid::CountRejuvenations(*ctx.caster);
        }
        return Outcome::Continue();
    }

    /// The talent gone (a reset, or a rank that another replaces): the buff goes with it. The next change of his
    /// Rejuvenations puts it on again for a rank he holds then. His death takes it off as any buff.
    Outcome BountyTalentRemoved(AuraRemoveContext& ctx)
    {
        ctx.RemoveAura(ctx.target, BOUNTY_BUFF);
        return Outcome::Continue();
    }
}

int32 Druid::NourishHaste(uint32 targets, int32 rankPercent)
{
    return targets >= 3 ? rankPercent : 0;
}

void Druid::CountRejuvenations(Unit& druid)
{
    // his auras and his list are his own thread's: a removal on another map's thread leaves him as he is
    if (!druid.IsInWorld() || !druid.IsOwnedByThisThread())
    {
        return;
    }
    // effect 1 of the talent's ranks applies no aura: the client's value is read
    uint32 const rank = HeldRank(druid, { 17076, 17075, 17074 });
    SpellEntry const* talent = rank ? sSpellStore.LookupEntry(rank) : NULL;
    int32 const haste = talent ? NourishHaste(LivingTargetsOf(druid, REJUVENATION, JUMPED_REJUVENATION),
                                              talent->CalculateSimpleValue(EFFECT_INDEX_1)) : 0;
    if (haste <= 0)
    {
        druid.Auras().RemoveAurasDueToSpell(BOUNTY_BUFF);
        return;
    }
    SpellAuraHolder* held = druid.Auras().GetSpellAuraHolder(BOUNTY_BUFF);
    if (druid.IsAlive() && (!held || AuraHandle(*held).Amount(EFFECT_INDEX_0) != -haste))
    {
        int32 amount = -haste;
        druid.CastCustomSpell(&druid, BOUNTY_BUFF, &amount, NULL, NULL, true);
    }
}

uint32 Druid::RegisterNaturesBounty(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraRemoveHook>(registry, REJUVENATION, &RejuvenationRemoved) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, JUMPED_REJUVENATION, &RejuvenationRemoved) ? 1 : 0;
    rows += RegisterScript<AuraApplyHook>(registry, JUMPED_REJUVENATION, &JumpedRejuvenationApplied) ? 1 : 0;
    rows += RegisterRanks<AuraRemoveHook>(registry, BOUNTY_RANKS, &BountyTalentRemoved);
    return rows;
}
