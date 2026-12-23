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

#include "spells/classes/warlock/affliction/EverlastingAffliction.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// Everlasting Affliction's script spell: a script effect at the enemy that the talent's proc triggers.
    uint32 const EVERLASTING_REFRESH[] = { 47422 };

    /// The three ranks of the talent, lowest first.
    uint32 const EVERLASTING_RANKS[] = { 47201, 47202, 47203 };

    /// Corruption, the spell the refresh is for.
    uint32 const CORRUPTION = 172;

    /// 47422: the script effect. The warlock's Corruption on the effect's target takes AuraHandle::Refresh (the whole
    /// duration again after the tick that is due, with the warlock's stats of now). Return(): the effect ends here, and
    /// the engine's legacy table, which refreshed every Corruption-masked holder of his by its maximum, has no row.
    /// Nothing for another effect.
    SpellHandlerOutcome<void> EverlastingRefresh(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (ctx.target)
        {
            if (SpellAuraHolder* holder = ctx.target->Auras().GetSpellAuraHolder(CORRUPTION, ctx.caster.GetObjectGuid()))
            {
                AuraHandle(*holder).Refresh();
            }
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Warlock::RegisterEverlastingAffliction(SpellHandlerRegistry& registry)
{
    return RegisterRanks<DummyEffectHook>(registry, EVERLASTING_REFRESH, &EverlastingRefresh);
}

uint32 Warlock::EverlastingRank(Unit const& warlock)
{
    for (uint32 rank = 3; rank >= 1; --rank)
    {
        if (warlock.Auras().HasAura(EVERLASTING_RANKS[rank - 1]))
        {
            return rank;
        }
    }
    return 0;
}

int32 Warlock::EverlastingChance(uint32 rank)
{
    if (rank < 1 || rank > 3)
    {
        return 0;
    }
    SpellEntry const* spell = sSpellStore.LookupEntry(EVERLASTING_RANKS[rank - 1]);
    return spell ? int32(spell->GetProcChance()) : 0;
}
