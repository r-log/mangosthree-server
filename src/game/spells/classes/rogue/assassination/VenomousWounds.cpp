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

#include "spells/classes/rogue/assassination/VenomousWounds.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>

namespace
{
    /// The higher rank first, as ClassScripts::HeldRankAmount reads them.
    uint32 const VENOMOUS_WOUNDS_RANKS[] = { 79134, 79133 };
    uint32 const VENOMOUS_WOUND = 79136;            ///< the Nature damage
    uint32 const VENOMOUS_VIM = 51637;              ///< the energy
    /// The energy a dying target gives is for each full one of these left of Rupture.
    int32 const RUPTURE_PERIOD_MS = 2000;

    /// The client's mask of the talent names neither bleed, so the spells are named here; an accepted event skips the
    /// mask.
    SpellHandlerOutcome<bool> VenomousWoundsCheckProc(CheckProcContext& ctx)
    {
        bool const bleed = ctx.procSpell &&
            (ctx.procSpell->ID == Rogue::GARROTE || ctx.procSpell->ID == Rogue::RUPTURE);
        return SpellHandlerOutcome<bool>::Return(
            bleed && ctx.victim && Rogue::PoisonedBy(*ctx.victim, ctx.owner.GetObjectGuid()));
    }

    SpellHandlerOutcome<SpellAuraProcResult> VenomousWoundsProc(OnProcContext& ctx)
    {
        // effect 1 only holds the energy
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.victim)
        {
            return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        int32 const energy[MAX_EFFECT_INDEX] = { ctx.aura.Amount(EFFECT_INDEX_1), 0, 0 };
        ctx.CastTriggered(*ctx.victim, VENOMOUS_WOUND);
        ctx.CastTriggered(ctx.caster, VENOMOUS_VIM, energy);
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_OK);
    }

    /// Whoever dealt the killing blow, and poisoned or not.
    SpellHandlerOutcome<void> RuptureDeath(AuraRemoveContext& ctx)
    {
        if (ctx.mode != AURA_REMOVE_BY_DEATH || !ctx.caster || !ctx.caster->IsInWorld() ||
            ctx.caster->FindMap() != ctx.target.FindMap())
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const perPeriod = Rogue::HeldRankAmount(*ctx.caster,
            { VENOMOUS_WOUNDS_RANKS[0], VENOMOUS_WOUNDS_RANKS[1] }, EFFECT_INDEX_1);
        int32 const refund = Rogue::RuptureRefund(ctx.aura.Duration(), perPeriod);
        if (refund > 0)
        {
            int32 const energy[MAX_EFFECT_INDEX] = { refund, 0, 0 };
            ctx.CastTriggeredFrom(*ctx.caster, *ctx.caster, VENOMOUS_VIM, energy);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool Rogue::PoisonedBy(Unit const& target, ObjectGuid const& rogue)
{
    // the holder map is keyed by spell id, so each holder of a key is asked for by its caster
    for (auto const& held : target.Auras().GetSpellAuraHolderMap())
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(held.first);
        if (spell && spell->GetDispel() == DISPEL_POISON && target.Auras().GetSpellAuraHolder(held.first, rogue))
        {
            return true;
        }
    }
    return false;
}

int32 Rogue::RuptureRefund(int32 leftMs, int32 perPeriod)
{
    return std::max(leftMs, 0) / RUPTURE_PERIOD_MS * perPeriod;
}

uint32 Rogue::RegisterVenomousWounds(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckProcHook>(registry, VENOMOUS_WOUNDS_RANKS, &VenomousWoundsCheckProc);
    rows += RegisterRanks<OnProcHook>(registry, VENOMOUS_WOUNDS_RANKS, &VenomousWoundsProc);
    rows += RegisterScript<AuraRemoveHook>(registry, Rogue::RUPTURE, &RuptureDeath) ? 1 : 0;
    return rows;
}
