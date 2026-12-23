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

#include "spells/classes/warlock/affliction/BaneOfDoom.h"
#include "entities/unit/Unit.h"
#include "Utilities/Util.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "entities/unit/UnitCombat.h"

namespace
{
    /// Bane of Doom: its first effect is the periodic damage and its second holds the chance of the imp.
    uint32 const BANE_OF_DOOM[] = { 603 };

    /// The summon of the Ebon Imp: one summon effect.
    uint32 const EBON_IMP_SUMMON = 18662;
    uint32 const EBON_IMP_SUMMONS[] = { EBON_IMP_SUMMON };

    /// The effect of Bane of Doom that holds the chance in percent (20).
    SpellEffectIndex const CHANCE_EFFECT = EFFECT_INDEX_1;

    /// The draws a roll is made from: 0 to 99.
    int32 const ROLL_RANGE = 100;

    /// The chance in percent the warlock's tick rolls: the effect's own value (20), with the warlock's modifiers of that
    /// effect on it (Impending Doom's flat +10, +20 or +30 on the second effect of Bane of Doom). The effect's value is
    /// handed to UnitCombat::CalculateSpellDamage as its points, as a cast hands it to the engine; the effect has no spread, so the
    /// call returns it as it is, with or without the points. The effect's own value when the caster is not found.
    int32 DoomChance(PeriodicTickContext const& ctx)
    {
        int32 const own = ctx.spell.CalculateSimpleValue(CHANCE_EFFECT);
        return ctx.caster ? ctx.caster->Combat().CalculateSpellDamage(&ctx.target, &ctx.spell, CHANCE_EFFECT, &own) : own;
    }

    /// 603: Bane of Doom's tick. For each tick of the damage effect (effect 0), whatever it deals, a draw at the chance
    /// of effect 1 as the warlock holds it (DoomChance; Warlock::BaneOfDoomSummons) casts the imp's summon at the position
    /// of the bane's target, triggered by the bane; the tick itself is the engine's. Nothing for a dummy tick or another
    /// effect.
    SpellHandlerOutcome<void> DoomTicks(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || ctx.dummy)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (Warlock::BaneOfDoomSummons(DoomChance(ctx), irand(0, ROLL_RANGE - 1)))
        {
            ctx.CastTriggeredAt(ctx.target.Where().X(), ctx.target.Where().Y(), ctx.target.Where().Z(),
                                EBON_IMP_SUMMON);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 18662: the Ebon Imp's summon, at the targets of its effect: the summon takes the warlock alone, so that the cast
    /// aimed at a point reaches its effect; the imp stands at the point the cast carries, not at the warlock.
    /// Return(): the list is final. Any other effect keeps its list.
    SpellHandlerOutcome<void> EbonImpTargets(SelectTargetsContext& ctx)
    {
        SpellEffectEntry const* effect = ctx.spell.GetSpellEffect(ctx.effIndex);
        if (!effect || effect->Effect != SPELL_EFFECT_SUMMON)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.targets.clear();
        ctx.targets.push_back(&ctx.caster);
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Warlock::RegisterBaneOfDoom(SpellHandlerRegistry& registry)
{
    return RegisterRanks<PeriodicTickHook>(registry, BANE_OF_DOOM, &DoomTicks) +
           RegisterRanks<SelectTargetsHook>(registry, EBON_IMP_SUMMONS, &EbonImpTargets);
}

bool Warlock::BaneOfDoomSummons(int32 chance, int32 roll)
{
    return chance >= ROLL_RANGE || (chance > 0 && roll < chance);
}
