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

#include "spells/classes/druid/feral/FormItems.h"
#include "entities/unit/Unit.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const FORMS_TRINKET = 37336;
    uint32 const FERAL_RELIC = 67353;

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// The form's spell on the druid. A positive spell goes to him, unless the event was a positive spell of his, which
    /// sends it at that spell's target.
    ProcOutcome CastForForm(OnProcContext& ctx, uint32 spellId)
    {
        if (!spellId)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        Unit* const target = !(ctx.procFlag & PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL) && IsPositiveSpell(spellId)
                                 ? &ctx.caster : ctx.victim;
        bool const cast = target && ctx.CastTriggered(*target, spellId);
        return ProcOutcome::Return(cast ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }

    ProcOutcome Trinket(OnProcContext& ctx)
    {
        return CastForForm(ctx, Druid::FormTrinketAnswer(ctx.caster.GetShapeshiftForm()));
    }

    ProcOutcome Relic(OnProcContext& ctx)
    {
        return CastForForm(ctx, Druid::FormRelicAnswer(ctx.caster.GetShapeshiftForm()));
    }
}

uint32 Druid::FormTrinketAnswer(ShapeshiftForm form)
{
    switch (form)
    {
        case FORM_NONE:     return 37344;
        case FORM_CAT:      return 37341;
        case FORM_BEAR:     return 37340;
        case FORM_TREE:     return 37342;
        case FORM_MOONKIN:  return 37343;
        default:            return 0;
    }
}

uint32 Druid::FormRelicAnswer(ShapeshiftForm form)
{
    switch (form)
    {
        case FORM_CAT:      return 67355;
        case FORM_BEAR:     return 67354;
        default:            return 0;
    }
}

uint32 Druid::RegisterFormItems(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<OnProcHook>(registry, FORMS_TRINKET, &Trinket) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, FERAL_RELIC, &Relic) ? 1 : 0;
    return rows;
}
