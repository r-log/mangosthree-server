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

#include "spells/classes/rogue/RogueLegendary.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/SpellScriptQueries.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<bool> CheckOutcome;
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// The equip spells of the three stages: the last one, then the two lesser ones.
    uint32 const DAGGER_STAGES[] = { 109939, 109956, 109960 };
    uint32 const LAST_STAGE = 109939;
    uint32 const SHADOWS = 109941;          ///< the last stage's stacks
    uint32 const FURY = 109949;
    uint32 const FURY_POINTS = 109950;

    /// One roll a hit, by the primary tree. The answer also lets the hit past the equip spell's class mask.
    CheckOutcome DaggerCheck(CheckProcContext& ctx)
    {
        if (ctx.procEx == PROC_EX_CAST_END)
        {
            return CheckOutcome::Return(false);
        }
        uint32 const tree = Spells::ActiveSpecialization(ctx.owner).primaryTree;
        return CheckOutcome::Return(roll_chance_f(Rogue::DaggerChance(tree)));
    }

    /// The stage's stack; with the last stage, past 30 stacks, maybe Fury in place of them. A finisher that starts Fury
    /// gets it after it has spent its points.
    ProcOutcome DaggerProc(OnProcContext& ctx)
    {
        SpellEffectEntry const* effect = ctx.spell.GetSpellEffect(ctx.effIndex);
        if (!effect || !ctx.CastTriggered(ctx.caster, effect->EffectTriggerSpell))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (ctx.spell.ID != LAST_STAGE || !ctx.victim || !ctx.victim->IsAlive())
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_OK);
        }
        uint32 const stacks = Spells::AuraStacksOf(ctx.caster, SHADOWS, ctx.caster.GetObjectGuid());
        if (roll_chance_f(Rogue::FuryChance(stacks)))
        {
            ctx.caster.Auras().RemoveAurasDueToSpell(SHADOWS);
            if (ctx.procSpell)
            {
                ctx.CastAfterFinish(*ctx.victim, FURY);
            }
            else
            {
                ctx.CastTriggered(*ctx.victim, FURY);
            }
        }
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }

    /// Fury's finishing move: the five points go to the unit his points stand on, once the move has spent them. Slice
    /// and Dice and Recuperate hit himself, so the event's victim is not that unit.
    ProcOutcome FuryProc(OnProcContext& ctx)
    {
        // a cast without class options passes the aura's class mask
        SpellClassOptionsEntry const* options = ctx.procSpell ? ctx.procSpell->GetSpellClassOptions() : NULL;
        if (!options || options->SpellClassSet != SPELLFAMILY_ROGUE)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        Unit* comboTarget = ctx.ComboTarget();
        if (!comboTarget)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        ctx.CastAfterFinish(*comboTarget, FURY_POINTS);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

float Rogue::DaggerChance(uint32 primaryTree)
{
    switch (primaryTree)
    {
        case 182:           // Assassination
            return 23.5f;
        case 181:           // Combat
            return 9.5f;
        case 183:           // Subtlety
            return 27.5f;
        default:
            return 0.0f;
    }
}

float Rogue::FuryChance(uint32 stacks)
{
    // 30 is 109939's first effect, 50 the stacks' limit
    if (stacks <= 30)
    {
        return 0.0f;
    }
    return stacks >= 49 ? 100.0f : 100.0f / float(50 - stacks);
}

uint32 Rogue::RegisterRogueLegendary(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, DAGGER_STAGES, &DaggerCheck);
    rows += RegisterRanks<OnProcHook>(registry, DAGGER_STAGES, &DaggerProc);
    rows += RegisterScript<OnProcHook>(registry, FURY, &FuryProc) ? 1u : 0u;
    return rows;
}
