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

#include "spells/classes/druid/feral/Pulverize.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const PULVERIZE = 80313;
    uint32 const PULVERIZE_BUFF = 80951;
    uint32 const LACERATE = 33745;

    /// The applications of `caster`'s Lacerate on `target`; 0 for none.
    uint32 OwnLacerateStacks(Unit const& target, Unit const& caster)
    {
        SpellAuraHolder* const holder = target.Auras().GetSpellAuraHolder(LACERATE, caster.GetObjectGuid());
        return holder ? AuraHandle(*holder).Stacks() : 0;
    }

    /// 80313, its third effect (2706 of normalized weapon damage): the text gives the first effect's percent (60) of it
    /// for each application, and the weapon damage handler multiplies only what stands before that percent. The count
    /// is kept in the cast's word for the AfterHit row, which runs when a killing blow has taken the auras off.
    SpellHandlerOutcome<void> PulverizeEffect(EffectValueContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_2 && ctx.target)
        {
            uint32 const stacks = OwnLacerateStacks(*ctx.target, ctx.caster);
            int32 const percent = ctx.caster.Combat().CalculateSpellDamage(ctx.target, &ctx.spell, EFFECT_INDEX_0);
            ctx.value = Druid::PulverizeFlat(ctx.value, percent, stacks);
            ctx.SetCastWord(int32(stacks));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 80313, on the unit a landed hit reaches (an absorbed one too; a dodged, parried or missed one never gets here):
    /// the buff for the applications the strike counted, then they are used up.
    SpellHandlerOutcome<void> PulverizeAfterHit(AfterHitContext& ctx)
    {
        uint32 const stacks = uint32(ctx.CastWord());
        SpellEntry const* const buff = sSpellStore.LookupEntry(PULVERIZE_BUFF);
        if (ctx.heal || !stacks || !buff)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 points[MAX_EFFECT_INDEX] = { 0, 0, 0 };
        points[EFFECT_INDEX_0] = Druid::PulverizeCrit(
            ctx.caster.Combat().CalculateSpellDamage(&ctx.caster, buff, EFFECT_INDEX_0), stacks);
        ctx.CastTriggered(ctx.caster, PULVERIZE_BUFF, points);
        ctx.target.Auras().RemoveAurasByCasterSpell(LACERATE, ctx.caster.GetObjectGuid());
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Druid::RegisterPulverize(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<EffectValueHook>(registry, PULVERIZE, &PulverizeEffect) ? 1 : 0;
    rows += RegisterScript<AfterHitHook>(registry, PULVERIZE, &PulverizeAfterHit) ? 1 : 0;
    return rows;
}

int32 Druid::PulverizeFlat(int32 perStack, int32 percent, uint32 stacks)
{
    return int32((int64(perStack) * percent * int64(stacks) + 50) / 100);
}

int32 Druid::PulverizeCrit(int32 perStack, uint32 stacks)
{
    return perStack * int32(stacks);
}
