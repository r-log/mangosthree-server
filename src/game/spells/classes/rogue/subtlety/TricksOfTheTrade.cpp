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

#include "spells/classes/rogue/subtlety/TricksOfTheTrade.h"
#include "Utilities/Util.h"
#include "combat/HostileRefManager.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/SpellScriptQueries.h"
#include "spells/classes/rogue/Rogue.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const TRICKS_OF_THE_TRADE = 57934;
    uint32 const TRICKS_DAMAGE_BUFF = 57933;        ///< on the friend
    uint32 const TRICKS_REDIRECT_BUFF = 59628;      ///< on the rogue while his threat moves
    uint32 const TIER_12_FOUR_PIECES = 99175;
    uint32 const TIER_13_TWO_PIECES = 105849;
    uint32 const TRICKS_OF_TIME = 105864;           ///< tier 13: what he casts costs less

    SpellHandlerOutcome<void> TricksApplied(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            ctx.aura.SetCharges(1);                         // the client data gives none
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The next attack that deals damage, or white swing absorbed whole (a special attack absorbed whole never gets
    /// here: the proc rules want damage of it): the redirect starts before its threat is counted.
    SpellHandlerOutcome<SpellAuraProcResult> TricksAttack(OnProcContext& ctx)
    {
        // a miss or an interrupt keeps the charge
        if (!ctx.damage && !ctx.absorbed)
        {
            return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_FAILED);
        }

        HostileRefManager& redirect = ctx.caster.Combat().GetHostileRefManager();
        Unit* to = redirect.GetThreatRedirectionTarget();
        if (!to)
        {
            return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_FAILED);
        }

        redirect.StartThreatRedirection();
        ctx.CastTriggered(ctx.caster, TRICKS_REDIRECT_BUFF);
        ctx.CastTriggered(*to, TRICKS_DAMAGE_BUFF);
        if (ctx.caster.Auras().HasAura(TIER_13_TWO_PIECES))
        {
            ctx.CastTriggered(ctx.caster, TRICKS_OF_TIME);
        }
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_OK);
    }

    SpellHandlerOutcome<void> TricksRemoved(AuraRemoveContext& ctx)
    {
        // Spent on its attack, the redirect runs on with the buff. Replaced by a new cast, it is that cast's now.
        if (ctx.mode != AURA_REMOVE_BY_DEFAULT && ctx.mode != AURA_REMOVE_BY_STACK)
        {
            ctx.target.Combat().GetHostileRefManager().ResetThreatRedirection();
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    SpellHandlerOutcome<void> TricksRedirectRemoved(AuraRemoveContext& ctx)
    {
        // A second cast may wait for its attack while the first one's buff runs out, and a new buff replaces an old
        // one: neither ends the redirect that is now set.
        HostileRefManager& redirect = ctx.target.Combat().GetHostileRefManager();
        if (ctx.mode != AURA_REMOVE_BY_STACK && !redirect.ThreatRedirectionWaits())
        {
            redirect.ResetThreatRedirection();
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Tier 12, four pieces: one of three ratings raised by a share of what he has of it.
    SpellHandlerOutcome<void> TricksCast(AfterCastContext& ctx)
    {
        int32 const percent = Rogue::HeldRankAmount(ctx.caster, { TIER_12_FOUR_PIECES }, EFFECT_INDEX_0);
        if (percent <= 0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }

        uint32 const buff = Rogue::TricksRatingAura(urand(0, 2));
        SpellEntry const* info = sSpellStore.LookupEntry(buff);
        SpellEffectEntry const* effect = info ? info->GetSpellEffect(EFFECT_INDEX_0) : NULL;
        if (!effect || !effect->EffectMiscValue_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }

        // the aura names a mask of ratings that hold one value between them: the lowest bit's is read
        uint32 rating = 0;
        while (!(uint32(effect->EffectMiscValue_0) & (1u << rating)))
        {
            ++rating;
        }

        // a running one of the same kind goes first, else it counts itself
        ctx.caster.Auras().RemoveAurasDueToSpell(buff);
        int32 const points[MAX_EFFECT_INDEX] =
            { int32(Spells::RatingOf(ctx.caster, rating)) * percent / 100, 0, 0 };
        // a base point of 0 would keep the spell's own value, 25: a share of no rating is no buff
        if (points[0] > 0)
        {
            ctx.CastTriggered(ctx.caster, buff, points);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Rogue::TricksRatingAura(uint32 roll)
{
    static uint32 const auras[] = { 99186, 99187, 99188 };
    return roll < 3 ? auras[roll] : 0;
}

uint32 Rogue::RegisterTricksOfTheTrade(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraApplyHook>(registry, TRICKS_OF_THE_TRADE, &TricksApplied) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, TRICKS_OF_THE_TRADE, &TricksAttack) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, TRICKS_OF_THE_TRADE, &TricksRemoved) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, TRICKS_REDIRECT_BUFF, &TricksRedirectRemoved) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, TRICKS_OF_THE_TRADE, &TricksCast) ? 1 : 0;
    return rows;
}
