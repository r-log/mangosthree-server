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

#include "spells/classes/druid/restoration/Harmony.h"
#include "combat/SpellBonus.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    uint32 const HARMONY_MASTERY = 77495;
    uint32 const HARMONY = 100977;                  ///< what a direct heal puts on the druid
    uint32 const SET_TIER_11_FOUR = 90158;
    uint32 const TIER_11_SPIRIT = 90159;

    /// Healing Touch, Regrowth, Swiftmend and Nourish.
    uint32 const DIRECT_HEALS[] = { 5185, 8936, 18562, 50464 };

    /// The percent of `druid`'s Harmony with the mastery he has now; 0 for a unit that is no player.
    float PercentOf(Unit const& druid)
    {
        SpellEntry const* mastery = sSpellStore.LookupEntry(HARMONY_MASTERY);
        if (!mastery || druid.GetTypeId() != TYPEID_PLAYER)
        {
            return 0.0f;
        }
        float const coefficient = MasteryCoefficient(mastery, mastery->GetSpellEffect(EFFECT_INDEX_0));
        return Druid::HarmonyPercent(coefficient, druid.GetFloatValue(PLAYER_MASTERY));
    }

    /// A direct heal of a druid with the mastery: Harmony on him before the spell's own heal over time is made. Both
    /// its effects are given the whole part of the percent.
    Outcome DirectHeal(PreHitContext& ctx)
    {
        if (!ctx.caster.Auras().HasAura(HARMONY_MASTERY))
        {
            return Outcome::Continue();
        }
        int32 const percent = int32(PercentOf(ctx.caster));
        if (percent > 0)
        {
            ctx.caster.CastCustomSpell(&ctx.caster, HARMONY, &percent, &percent, NULL, true);
        }
        return Outcome::Continue();
    }

    /// Harmony's modifiers are listed with the whole numbers the aura holds; the fraction is written after that, where
    /// those numbers are the druid's own. Then tier 11's Spirit. A login brings back what was saved and casts nothing.
    Outcome HarmonyApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real || ctx.target.IsLoading())
        {
            return Outcome::Continue();
        }
        float const percent = PercentOf(ctx.target);
        for (SpellEffectIndex eff : { EFFECT_INDEX_0, EFFECT_INDEX_1 })
        {
            if (ctx.aura.Amount(eff) == int32(percent))
            {
                ctx.aura.SetExactAmount(eff, percent);
            }
        }
        if (ctx.target.Auras().HasAura(SET_TIER_11_FOUR))
        {
            // triggered by Harmony's aura, so the cast starts no procs of its own
            ctx.CastTriggeredByAura(ctx.target, ctx.target, TIER_11_SPIRIT, EFFECT_INDEX_0);
        }
        return Outcome::Continue();
    }

    /// Tier 11's Spirit ends with Harmony; a renewal (by stack) keeps it.
    Outcome HarmonyRemoved(AuraRemoveContext& ctx)
    {
        if (ctx.mode != AURA_REMOVE_BY_STACK)
        {
            ctx.RemoveAura(ctx.target, TIER_11_SPIRIT);
        }
        return Outcome::Continue();
    }

    /// The set's aura names Lifebloom as its trigger in the client data; its Spirit comes with Harmony instead.
    SpellHandlerOutcome<bool> NoProc(CheckProcContext& /*ctx*/)
    {
        return SpellHandlerOutcome<bool>::Return(false);
    }
}

float Druid::HarmonyPercent(float coefficient, float mastery)
{
    return Combat::MasteryAmount(coefficient, mastery);
}

uint32 Druid::RegisterHarmony(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<PreHitHook>(registry, DIRECT_HEALS, &DirectHeal);
    rows += RegisterScript<AuraApplyHook>(registry, HARMONY, &HarmonyApplied) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, HARMONY, &HarmonyRemoved) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, SET_TIER_11_FOUR, &NoProc) ? 1 : 0;
    return rows;
}
