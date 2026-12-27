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

#include "spells/classes/hunter/survival/Misdirection.h"
#include "combat/HostileRefManager.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const MISDIRECTION = 34477;
    uint32 const MISDIRECTION_BUFF = 35079;
    uint32 const GLYPH_OF_MISDIRECTION = 56829;

    SpellHandlerOutcome<void> MisdirectionApplied(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            ctx.aura.SetCharges(1);                         // the client data gives none
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// The next attack that deals damage or is absorbed: the redirect starts before its threat is counted.
    SpellHandlerOutcome<SpellAuraProcResult> MisdirectedAttack(OnProcContext& ctx)
    {
        // a miss, a taunt or a sting's application keeps the charge
        if (!ctx.damage && !ctx.absorbed)
        {
            return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_FAILED);
        }

        ctx.caster.Combat().GetHostileRefManager().StartThreatRedirection();
        ctx.CastTriggered(ctx.caster, MISDIRECTION_BUFF);
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_OK);
    }

    SpellHandlerOutcome<void> MisdirectionRemoved(AuraRemoveContext& ctx)
    {
        HostileRefManager& redirect = ctx.target.Combat().GetHostileRefManager();
        bool const waits = redirect.ThreatRedirectionWaits();
        if (ctx.mode == AURA_REMOVE_BY_DEFAULT && !waits)
        {
            Unit* to = redirect.GetThreatRedirectionTarget();
            bool const onPet = to && to->GetObjectGuid() == ctx.target.GetPetGuid();
            if (Hunter::GlyphReadiesMisdirection(ctx.mode, waits, onPet,
                                                 ctx.target.Auras().HasAura(GLYPH_OF_MISDIRECTION)))
            {
                ctx.target.Casting().RemoveSpellCooldown(MISDIRECTION, true);
            }
        }

        // Spent on its attack, the redirect runs on with the buff. Replaced by a new cast, it is that cast's now.
        if (ctx.mode != AURA_REMOVE_BY_DEFAULT && ctx.mode != AURA_REMOVE_BY_STACK)
        {
            redirect.ResetThreatRedirection();
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    SpellHandlerOutcome<void> MisdirectionBuffRemoved(AuraRemoveContext& ctx)
    {
        // A second Misdirection may wait for its attack while the first one's buff runs out, and a new buff replaces
        // an old one: neither ends the redirect that is now set.
        HostileRefManager& redirect = ctx.target.Combat().GetHostileRefManager();
        if (ctx.mode != AURA_REMOVE_BY_STACK && !redirect.ThreatRedirectionWaits())
        {
            redirect.ResetThreatRedirection();
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool Hunter::GlyphReadiesMisdirection(AuraRemoveMode mode, bool waits, bool onPet, bool glyphed)
{
    return mode == AURA_REMOVE_BY_DEFAULT && !waits && onPet && glyphed;
}

uint32 Hunter::RegisterMisdirection(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<AuraApplyHook>(registry, MISDIRECTION, &MisdirectionApplied) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, MISDIRECTION, &MisdirectedAttack) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, MISDIRECTION, &MisdirectionRemoved) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, MISDIRECTION_BUFF, &MisdirectionBuffRemoved) ? 1 : 0;
    return rows;
}
