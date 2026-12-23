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

#include "spells/classes/paladin/retribution/AvengingWrath.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Avenging Wrath: the paladin's aura of 20% more damage and healing for 20 s.
    uint32 const AVENGING_WRATH = 31884;

    /// Whether `paladin` knows a rank of Sanctified Wrath.
    bool KnowsRank(Unit const& paladin)
    {
        bool knows[3];
        for (size_t i = 0; i < 3; ++i)
        {
            knows[i] = paladin.HasSpell(Paladin::SANCTIFIED_WRATH_RANKS[i]);
        }
        return Paladin::KnowsSanctifiedWrath(knows);
    }

    /// 31884: Avenging Wrath: once its holder is added to the paladin and its auras applied (not at the call before the
    /// stacking checks), a paladin who knows a rank of Sanctified Wrath casts the talent's aura at himself, triggered,
    /// for the caster of the holder, as the holder's boosts cast. The aura's own 180 s cooldown, which every cast
    /// starts, triggered ones too, is taken off him first: the talent shortens Avenging Wrath's cooldown to 160, 140 or
    /// 120 s, so the next Avenging Wrath would find the aura still on cooldown and get none.
    SpellHandlerOutcome<void> AvengingWrathApplied(AuraApplyContext& ctx)
    {
        if (ctx.real && ctx.caster && KnowsRank(*ctx.caster))
        {
            ctx.target.Casting().RemoveSpellCooldown(Paladin::SANCTIFIED_WRATH_AURA);
            ctx.CastTriggered(ctx.target, Paladin::SANCTIFIED_WRATH_AURA);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 31884: Avenging Wrath: once its holder is taken off, the talent's aura goes with it: the auras of it that the
    /// holder's caster put on the paladin.
    SpellHandlerOutcome<void> AvengingWrathRemoved(AuraRemoveContext& ctx)
    {
        ctx.RemoveAuraOfCaster(ctx.target, Paladin::SANCTIFIED_WRATH_AURA);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Paladin::RegisterAvengingWrath(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraApplyHook>(registry, AVENGING_WRATH, &AvengingWrathApplied) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, AVENGING_WRATH, &AvengingWrathRemoved) ? 1 : 0;
    return rows;
}

bool Paladin::KnowsSanctifiedWrath(bool const (&knowsRank)[3])
{
    return knowsRank[0] || knowsRank[1] || knowsRank[2];
}
