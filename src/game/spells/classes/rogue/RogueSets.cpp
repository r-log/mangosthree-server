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

#include "spells/classes/rogue/RogueSets.h"
#include "combat/SpellBonus.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/SpellScriptQueries.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const VANISH = 1856;
    uint32 const CLEAN_ESCAPE = 23582;
    uint32 const CLEAN_ESCAPE_HEAL = 23583;
    uint32 const TIER_12_TWO = 99174;
    uint32 const BURNING_WOUNDS = 99173;
    uint32 const FINISHER_COMBO = 37168;
    uint32 const FINISHER_COMBO_POINT = 14189;

    /// Tier 12, two pieces: a critical hit with damage, by a white swing or a melee ability.
    SpellHandlerOutcome<bool> BurningWoundsCheck(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return((ctx.procEx & PROC_EX_CRITICAL_HIT) && ctx.damage > 0 &&
                                                 (!ctx.procSpell ||
                                                  ctx.procSpell->GetDmgClass() == SPELL_DAMAGE_CLASS_MELEE));
    }

    /// The aura's percent of the hit burns over Burning Wounds' duration. The engine adds what a running burn has
    /// left to the new one, as it does for Ignite.
    SpellHandlerOutcome<SpellAuraProcResult> BurningWoundsProc(OnProcContext& ctx)
    {
        typedef SpellHandlerOutcome<SpellAuraProcResult> Outcome;
        SpellEntry const* burn = sSpellStore.LookupEntry(BURNING_WOUNDS);
        SpellEffectEntry const* effect = burn ? burn->GetSpellEffect(EFFECT_INDEX_0) : NULL;
        int32 const duration = burn ? GetSpellDuration(burn) : 0;
        if (!ctx.victim || !ctx.victim->IsAlive() || ctx.triggerAmount <= 0 || !effect || !effect->EffectAuraPeriod ||
            duration <= 0)
        {
            return Outcome::Return(SPELL_AURA_PROC_FAILED);
        }
        float const taken = Spells::DamageTakenMultiplier(*ctx.victim, ctx.caster, *burn);
        int32 const tick = Combat::HitShareTick(ctx.damage, taken, uint32(ctx.triggerAmount),
                                                uint32(duration) / effect->EffectAuraPeriod);
        if (tick <= 0)
        {
            return Outcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32 const basePoints[MAX_EFFECT_INDEX] = { tick, 0, 0 };
        return Outcome::Return(ctx.CastTriggered(*ctx.victim, BURNING_WOUNDS, basePoints) ? SPELL_AURA_PROC_OK
                                                                                          : SPELL_AURA_PROC_FAILED);
    }

    /// The set bonus 37168: a finisher's point has to come after the finisher has spent its own; any other ability's
    /// comes at once. Slice and Dice is cast on the rogue: its point goes to the enemy that holds the others.
    SpellHandlerOutcome<SpellAuraProcResult> FinisherComboProc(OnProcContext& ctx)
    {
        typedef SpellHandlerOutcome<SpellAuraProcResult> Outcome;
        Unit* target = ctx.victim == &ctx.caster ? ctx.ComboTarget() : ctx.victim;
        if (!target)
        {
            return Outcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (ctx.procSpell && NeedsComboPoints(ctx.procSpell))
        {
            ctx.CastAfterFinish(*target, FINISHER_COMBO_POINT);
            return Outcome::Return(SPELL_AURA_PROC_OK);
        }
        return Outcome::Return(ctx.CastTriggered(*target, FINISHER_COMBO_POINT) ? SPELL_AURA_PROC_OK
                                                                              : SPELL_AURA_PROC_FAILED);
    }

    /// Clean Escape: Vanish itself, not the stealth it casts, which the same class mask names.
    SpellHandlerOutcome<bool> CleanEscapeCheck(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(ctx.procSpell && ctx.procSpell->ID == VANISH);
    }

    SpellHandlerOutcome<SpellAuraProcResult> CleanEscapeProc(OnProcContext& ctx)
    {
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(
            ctx.CastTriggered(ctx.caster, CLEAN_ESCAPE_HEAL) ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Rogue::RegisterRogueSets(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckProcHook>(registry, TIER_12_TWO, &BurningWoundsCheck) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, TIER_12_TWO, &BurningWoundsProc) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, CLEAN_ESCAPE, &CleanEscapeCheck) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, CLEAN_ESCAPE, &CleanEscapeProc) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, FINISHER_COMBO, &FinisherComboProc) ? 1 : 0;
    return rows;
}
