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

#include "spells/classes/druid/balance/FaerieFire.h"
#include "spells/classes/druid/restoration/TreeOfLife.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const FAERIE_FIRE = 91565;

    /// Another druid's debuff gives way to the new one (the generic rule for a debuff one unit holds once), whose
    /// caster owns it: before the stacking checks the old stacks are read, and once the new holder is on, it takes them
    /// and one more. The same druid's cast stacks on his own holder, which the engine does.
    SpellHandlerOutcome<void> FaerieFireMoves(AuraApplyContext& ctx)
    {
        int32& word = ctx.aura.ScriptWord(EFFECT_INDEX_0);
        if (!ctx.real)
        {
            SpellAuraHolder* held = ctx.target.Auras().GetSpellAuraHolder(FAERIE_FIRE);
            if (held && AuraHandle(*held).CasterGuid() != ctx.aura.CasterGuid())
            {
                word = int32(AuraHandle(*held).Stacks());
            }
        }
        else if (word && !ctx.target.IsLoading())
        {
            ctx.aura.SetStacks(Druid::MovedStacks(uint32(word), ctx.spell.GetStackAmount()));
            word = 0;
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Druid::RegisterFaerieFire(SpellHandlerRegistry& registry)
{
    return RegisterScript<AuraApplyHook>(registry, FAERIE_FIRE, &FaerieFireMoves) ? 1 : 0;
}
