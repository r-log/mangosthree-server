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

#include "spells/classes/warrior/arms/StrikesOfOpportunity.h"
#include "spells/classes/warrior/arms/ArmsShared.h"
#include "spells/classes/warrior/arms/GlyphOfHeroicThrow.h"
#include "spells/classes/warrior/fury/Execute.h"
#include "spells/classes/warrior/fury/Slam.h"
#include "spells/data/SpellMgr.h"
#include "combat/ForcedProcRoll.h"
#include "combat/SpellBonus.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// The script words of the aura's holder: the last proc spell and the server update it came in (FirstProcOfCast).
    SpellEffectIndex const LAST_SPELL_WORD = EFFECT_INDEX_1;
    SpellEffectIndex const LAST_UPDATE_WORD = EFFECT_INDEX_2;

    /// 76838, the check-proc row: the event reaches the proc, which skips the class-mask test of the aura's data (the
    /// mastery's mask is narrow), unless it is one of the spells the mastery never starts from or an off-hand cast.
    SpellHandlerOutcome<bool> StrikesOfOpportunityCheckProc(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(Warrior::StrikesOfOpportunityProcsFrom(
            ctx.procSpell ? ctx.procSpell->ID : 0, (ctx.procFlag & PROC_FLAG_SUCCESSFUL_OFFHAND_HIT) != 0));
    }

    /// 76838, the proc of its first effect: the first hit of a cast or swing rolls the chance (the coefficient times
    /// the mastery points, through the proc seam); a roll that lands casts Opportunity Strike at the unit hit. A later
    /// target of the same cast, a second effect and a unit that is not a player fail.
    ProcOutcome StrikesOfOpportunityProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.victim || ctx.caster.GetTypeId() != TYPEID_PLAYER)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (!Warrior::FirstProcOfCast(ctx.aura, ctx.procSpell, LAST_SPELL_WORD, LAST_UPDATE_WORD))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        float const chance = Warrior::StrikesOfOpportunityChance(
            MasteryCoefficient(&ctx.spell, ctx.spell.GetSpellEffect(EFFECT_INDEX_0)), ctx.caster.GetFloatValue(PLAYER_MASTERY));
        if (!Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), ctx.spell.ID, chance))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(ctx.CastTriggered(*ctx.victim, Warrior::OPPORTUNITY_STRIKE)
                                       ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Warrior::RegisterStrikesOfOpportunity(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<CheckProcHook>(registry, STRIKES_OF_OPPORTUNITY, &StrikesOfOpportunityCheckProc) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, STRIKES_OF_OPPORTUNITY, &StrikesOfOpportunityProc) ? 1 : 0;
    return rows;
}

bool Warrior::StrikesOfOpportunityProcsFrom(uint32 spellId, bool offHand)
{
    return !(offHand && spellId != 0) && spellId != HEROIC_THROW && spellId != EXECUTE && spellId != SLAM
        && spellId != SLAM_HIT && spellId != OPPORTUNITY_STRIKE;
}

float Warrior::StrikesOfOpportunityChance(float coefficient, float masteryPoints)
{
    return masteryPoints > 0.0f ? Combat::MasteryAmount(coefficient, masteryPoints) : 0.0f;
}
