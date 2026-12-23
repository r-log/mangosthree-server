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

#include "spells/classes/priest/discipline/Penance.h"
#include "spells/data/tables/HealTables.h"
#include "entities/unit/Unit.h"
#include "Log/Log.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const PENANCE[] = { 47540 };

    /// 47540: Penance: no unit target ends the effect; a spell the table of Penance's bolts lacks logs the error and
    /// ends it; else the cast is finished as a successful one (no interrupt message for the main spell) and the caster
    /// casts the heal at a unit he is friendly to, the hurt at any other, not triggered, so that the cast is
    /// interruptible and ends with the target's death.
    SpellHandlerOutcome<void> PenanceEffect(DummyEffectContext& ctx)
    {
        if (!ctx.target)
        {
            return SpellHandlerOutcome<void>::Return();
        }

        SpellHurtHeal const* penance = FindPenanceSpells(ctx.spell.ID);
        if (!penance)
        {
            sLog.outError("Spell::EffectDummy: Spell %u Penance need set correct heal/damage spell", ctx.spell.ID);
            return SpellHandlerOutcome<void>::Return();
        }

        ctx.FinishCast();
        ctx.caster.CastSpell(ctx.target, ctx.caster.IsFriendlyTo(ctx.target) ? penance->heal : penance->hurt, false);
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Priest::RegisterPenance(SpellHandlerRegistry& registry)
{
    return RegisterRanks<DummyEffectHook>(registry, PENANCE, &PenanceEffect);
}
