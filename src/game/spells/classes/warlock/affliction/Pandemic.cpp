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

#include "spells/classes/warlock/affliction/Pandemic.h"
#include "spells/classes/warlock/affliction/UnstableAffliction.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// Pandemic's script spell: a script effect at the enemy that Drain Soul's script casts.
    uint32 const PANDEMIC_REFRESH[] = { 92931 };

    /// The two ranks of the talent: the first effect of each, a dummy effect, holds the chance.
    uint32 const PANDEMIC_RANK_1 = 85099;
    uint32 const PANDEMIC_RANK_2 = 85100;
    SpellEffectIndex const CHANCE_EFFECT = EFFECT_INDEX_0;

    /// Unstable Affliction, the spell the refresh is for, and the effect whose script word keeps the backlash a dispel
    /// casts (UnstableAffliction.cpp: its periodic damage effect).
    uint32 const UNSTABLE_AFFLICTION = 30108;
    SpellEffectIndex const BACKLASH_WORD = EFFECT_INDEX_1;

    /// The chance of one rank: its first effect in the client's data; 0 for a rank the data lacks.
    int32 RankChance(uint32 spellId)
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
        return spell ? spell->CalculateSimpleValue(CHANCE_EFFECT) : 0;
    }

    /// 92931: the script effect. The warlock's Unstable Affliction on the effect's target is refreshed
    /// (Warlock::RefreshUnstableAffliction). Return(): the effect ends here. Nothing for another effect.
    SpellHandlerOutcome<void> PandemicRefresh(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (ctx.target)
        {
            SpellAuraHolder* holder = ctx.target->Auras().GetSpellAuraHolder(UNSTABLE_AFFLICTION, ctx.caster.GetObjectGuid());
            SpellEntry const* spell = sSpellStore.LookupEntry(UNSTABLE_AFFLICTION);
            if (holder && spell)
            {
                Warlock::RefreshUnstableAffliction(ctx.caster, *ctx.target, *holder, *spell);
            }
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Warlock::RegisterPandemic(SpellHandlerRegistry& registry)
{
    return RegisterRanks<DummyEffectHook>(registry, PANDEMIC_REFRESH, &PandemicRefresh);
}

int32 Warlock::PandemicChance(bool knowsRank2, bool knowsRank1)
{
    if (knowsRank2)
    {
        return RankChance(PANDEMIC_RANK_2);
    }
    return knowsRank1 ? RankChance(PANDEMIC_RANK_1) : 0;
}

void Warlock::RefreshUnstableAffliction(Unit& warlock, Unit& target, SpellAuraHolder& holder, SpellEntry const& spell)
{
    AuraHandle handle(holder);
    handle.Refresh();
    handle.ScriptWord(BACKLASH_WORD) = ReckonUnstableAfflictionBacklash(warlock, target, spell);
}

int32 Warlock::PandemicChanceOf(Unit const& warlock)
{
    return PandemicChance(warlock.HasSpell(PANDEMIC_RANK_2), warlock.HasSpell(PANDEMIC_RANK_1));
}

bool Warlock::PandemicBelow(uint32 health, uint32 maxHealth, int32 percent)
{
    if (!maxHealth || percent <= 0)
    {
        return false;
    }
    return uint64(health) * 100 < uint64(maxHealth) * uint64(percent);
}
