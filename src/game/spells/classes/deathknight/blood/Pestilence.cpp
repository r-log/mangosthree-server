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

#include "spells/classes/deathknight/blood/Pestilence.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const PESTILENCE = 50842;
    uint32 const BLOOD_PLAGUE = 55078;
    uint32 const FROST_FEVER = 55095;

    /// The knight's own disease `id` spread from the source to `to`. A holder of his already there is marked first
    /// (script word 1) so that only a new holder (word 0) has its tick cut: a cast that misses leaves the old one as it
    /// is.
    void Spread(DummyEffectContext& ctx, Unit& to, uint32 id, int32 percent)
    {
        ObjectGuid const knight = ctx.caster.GetObjectGuid();
        if (!ctx.castTarget->Auras().GetSpellAuraHolder(id, knight))
        {
            return;
        }
        if (SpellAuraHolder* old = to.Auras().GetSpellAuraHolder(id, knight))
        {
            AuraHandle(*old).ScriptWord(EFFECT_INDEX_0) = 1;
        }
        ctx.CastTriggered(to, id);
        SpellAuraHolder* holder = to.Auras().GetSpellAuraHolder(id, knight);
        if (holder && AuraHandle(*holder).ScriptWord(EFFECT_INDEX_0) == 0)
        {
            AuraHandle handle(*holder);
            handle.SetAmount(EFFECT_INDEX_0, handle.Amount(EFFECT_INDEX_0) * percent / 100);
        }
    }

    /// Effect 2 alone spreads; the other effects and the source itself are left alone.
    SpellHandlerOutcome<void> PestilenceEffect(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_2)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (ctx.castTarget && ctx.target && ctx.target != ctx.castTarget)
        {
            int32 const percent = ctx.caster.Combat().CalculateSpellDamage(ctx.target, &ctx.spell, EFFECT_INDEX_1);
            Spread(ctx, *ctx.target, BLOOD_PLAGUE, percent);
            Spread(ctx, *ctx.target, FROST_FEVER, percent);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 DeathKnight::RegisterPestilence(SpellHandlerRegistry& registry)
{
    return RegisterScript<DummyEffectHook>(registry, PESTILENCE, &PestilenceEffect) ? 1 : 0;
}
