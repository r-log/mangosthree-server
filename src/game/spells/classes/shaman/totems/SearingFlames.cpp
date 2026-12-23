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

#include "spells/classes/shaman/totems/SearingFlames.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "Utilities/Util.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// Searing Bolt, the bolt of Searing Totem.
    uint32 const SEARING_BOLT = 3606;
    /// The DoT: effect 0 is its periodic damage.
    uint32 const SEARING_FLAMES_DOT = 77661;
    /// The talent's ranks; effect 0 holds the chance in percent.
    uint32 const SEARING_FLAMES_RANK_ONE = 77655;
    uint32 const SEARING_FLAMES_RANK_TWO = 77656;
    uint32 const SEARING_FLAMES_RANK_THREE = 77657;

    /// The percent the rank `rank` holds in its first effect; 0 when the spell is not in the client's data.
    int32 RankPoints(uint32 rank)
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(rank);
        return spell ? spell->CalculateSimpleValue(EFFECT_INDEX_0) : 0;
    }

    /// 3606: a bolt that landed on a living target sets it aflame at the chance of the rank the totem's owner holds;
    /// the owner, not the totem, casts the DoT, and the holder keeps the latest bolt's fifth (of the bolt's damage
    /// before absorbs and resists, which the tick meets again). A totem with no owner, an owner with no rank and a heal
    /// do nothing, and roll nothing.
    SpellHandlerOutcome<void> SearingBoltHit(AfterHitContext& ctx)
    {
        Unit* owner = ctx.caster.GetOwner();
        if (!owner || ctx.heal || !ctx.target.IsAlive())
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const chance = Shaman::SearingFlamesChance(owner->Auras().HasAura(SEARING_FLAMES_RANK_ONE),
                                                          owner->Auras().HasAura(SEARING_FLAMES_RANK_TWO),
                                                          owner->Auras().HasAura(SEARING_FLAMES_RANK_THREE),
                                                          RankPoints(SEARING_FLAMES_RANK_ONE),
                                                          RankPoints(SEARING_FLAMES_RANK_TWO),
                                                          RankPoints(SEARING_FLAMES_RANK_THREE));
        if (chance <= 0 || (chance < 100 && !roll_chance_i(chance)))
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.CastTriggeredAsOwn(*owner, ctx.target, SEARING_FLAMES_DOT);
        if (SpellAuraHolder* holder = ctx.target.Auras().GetSpellAuraHolder(SEARING_FLAMES_DOT, owner->GetObjectGuid()))
        {
            AuraHandle(*holder).ScriptWord(EFFECT_INDEX_0) = Shaman::SearingFlamesWord(ctx.amount + ctx.absorbed + ctx.resisted);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 77661: the tick deals the holder's word a stack; the engine then takes the target's side, the absorbs and the
    /// crit roll.
    SpellHandlerOutcome<void> SearingFlamesTicks(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || ctx.dummy)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.amount = Shaman::SearingFlamesTick(ctx.aura.ScriptWord(EFFECT_INDEX_0), ctx.aura.Stacks(), ctx.amount);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterSearingFlames(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AfterHitHook>(registry, SEARING_BOLT, &SearingBoltHit) ? 1 : 0;
    rows += RegisterScript<PeriodicTickHook>(registry, SEARING_FLAMES_DOT, &SearingFlamesTicks) ? 1 : 0;
    return rows;
}

int32 Shaman::SearingFlamesChance(bool r1, bool r2, bool r3, int32 p1, int32 p2, int32 p3)
{
    return r3 ? p3 : r2 ? p2 : r1 ? p1 : 0;
}

uint32 Shaman::SearingFlamesTick(int32 word, uint32 stacks, uint32 engineAmount)
{
    return word > 0 ? uint32(word) * stacks : engineAmount;
}

int32 Shaman::SearingFlamesWord(uint32 boltDamage)
{
    return int32(boltDamage / 5);
}
