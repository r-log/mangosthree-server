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

#include "spells/classes/warlock/demonology/Soulstone.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

namespace
{
    /// Soulstone Resurrection, the spell of the Soulstone item: 3,000 ms, a stone on a live target, a resurrection of a
    /// dead one.
    uint32 const SOULSTONE_RESURRECTION[] = { 20707 };

    /// Soulstone Resurrection's resurrection: a resurrect effect at target mode 121, 30 percent.
    uint32 const RESURRECTION_SPELL = 95750;
    uint32 const RESURRECTION[] = { RESURRECTION_SPELL };

    /// 20707, once the cast has finished: a dead target is resurrected by the warlock's own cast of 95750, so that
    /// his modifiers of that spell (Glyph of Soulstone) reckon its value. A live target keeps the stone the cast put on
    /// him, and nothing is cast for a cast with no target found.
    SpellHandlerOutcome<void> StoneCast(AfterCastContext& ctx)
    {
        if (ctx.target && Warlock::SoulstoneResurrects(ctx.target->IsAlive()))
        {
            ctx.CastTriggered(*ctx.target, RESURRECTION_SPELL);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 95750: the targets of its resurrect effect, which the engine's target mode 121 fills with nobody, are the cast's
    /// unit target when it has one. Return(): the list is final. Any other effect keeps its list.
    SpellHandlerOutcome<void> ResurrectionTargets(SelectTargetsContext& ctx)
    {
        SpellEffectEntry const* effect = ctx.spell.GetSpellEffect(ctx.effIndex);
        if (!effect || effect->Effect != SPELL_EFFECT_RESURRECT)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.targets.clear();
        if (ctx.castTarget)
        {
            ctx.targets.push_back(ctx.castTarget);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

bool Warlock::SoulstoneResurrects(bool targetAlive)
{
    return !targetAlive;
}

uint32 Warlock::RegisterSoulstone(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AfterCastHook>(registry, SOULSTONE_RESURRECTION, &StoneCast) +
           RegisterRanks<SelectTargetsHook>(registry, RESURRECTION, &ResurrectionTargets);
}
