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

#include "spells/classes/rogue/combat/MainGauche.h"

#include "combat/ForcedProcRoll.h"
#include "combat/SpellBonus.h"
#include "combat/WeaponPoison.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 76806, the check-proc row: it skips the class-mask and hit-kind tests of the aura's data, whose mask names fewer
    /// abilities than the client's main-hand mark, and lets a hit without damage (Rupture, Kidney Shot) through.
    SpellHandlerOutcome<bool> MainGaucheCheckProc(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(
            Rogue::StartsMainGauche(ctx.procSpell, (ctx.procFlag & PROC_FLAG_SUCCESSFUL_OFFHAND_HIT) != 0));
    }

    /// 76806, the proc of its first effect: the chance (the coefficient times the mastery points, through the proc
    /// seam), then the strike at the unit hit. The second effect and a unit that is not a player fail.
    ProcOutcome MainGaucheProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.victim || ctx.caster.GetTypeId() != TYPEID_PLAYER)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        float const chance = Rogue::MainGaucheChance(
            MasteryCoefficient(&ctx.spell, ctx.spell.GetSpellEffect(EFFECT_INDEX_0)),
            ctx.caster.GetFloatValue(PLAYER_MASTERY));
        if (!Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), ctx.spell.ID, chance))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(ctx.CastTriggered(*ctx.victim, Rogue::MAIN_GAUCHE_STRIKE)
                                       ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }

    /// 86392: a strike that hits, a fully absorbed one included, rolls the main hand's poison as a swing does; one that
    /// killed has nothing left to poison.
    SpellHandlerOutcome<void> PoisonOnTheStrike(AfterHitContext& ctx)
    {
        if (ctx.target.IsAlive() && (ctx.amount || ctx.absorbed))
        {
            Combat::RollWeaponPoison(ctx.caster, ctx.target, BASE_ATTACK);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

bool Rogue::StartsMainGauche(SpellEntry const* spell, bool offHand)
{
    if (!spell)
    {
        return !offHand;
    }
    return spell->HasAttribute(SPELL_ATTR_EX3_MAIN_HAND) && !spell->HasAttribute(SPELL_ATTR_STOP_ATTACK_TARGET) &&
           spell->ID != Rogue::MAIN_GAUCHE_STRIKE;
}

float Rogue::MainGaucheChance(float coefficient, float masteryPoints)
{
    return masteryPoints > 0.0f ? Combat::MasteryAmount(coefficient, masteryPoints) : 0.0f;
}

uint32 Rogue::RegisterMainGauche(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckProcHook>(registry, Rogue::MAIN_GAUCHE, &MainGaucheCheckProc) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, Rogue::MAIN_GAUCHE, &MainGaucheProc) ? 1 : 0;
    rows += RegisterScript<AfterHitHook>(registry, Rogue::MAIN_GAUCHE_STRIKE, &PoisonOnTheStrike) ? 1 : 0;
    return rows;
}
