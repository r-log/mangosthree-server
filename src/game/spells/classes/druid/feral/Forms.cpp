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

#include "spells/classes/druid/feral/Forms.h"
#include "spells/classes/druid/balance/MoonkinForm.h"
#include "spells/classes/druid/balance/NordrassilSet.h"
#include "spells/classes/druid/balance/Starfall.h"
#include "spells/classes/druid/feral/Furor.h"
#include "spells/classes/druid/feral/SavageRoar.h"
#include "spells/classes/druid/feral/Shifting.h"
#include "spells/classes/druid/feral/ThickHide.h"
#include "spells/classes/druid/restoration/MasterShapeshifter.h"
#include "spells/classes/druid/restoration/TreeOfLife.h"
#include "spells/classes/shared/Vengeance.h"
#include "data/dbc/DBCStructure.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    /// Vengeance: entering Cat Form takes the buff off (the passive's text).
    void CatFormEndsVengeance(AuraApplyContext& ctx, ShapeshiftForm form)
    {
        if (form == FORM_CAT)
        {
            Shared::EndVengeance(ctx);
        }
    }

    /// Flight Form takes Leyara's Locket's transform (101185, 101186) off.
    void FlightFormEndsLocket(AuraApplyContext& ctx, ShapeshiftForm form)
    {
        if (form == FORM_FLIGHT || form == FORM_FLIGHT_EPIC)
        {
            ctx.RemoveAura(ctx.target, 101185);
            ctx.RemoveAura(ctx.target, 101186);
        }
    }

    /// The mechanics that follow the forms, called in this order: append a line, never register a form spell again.
    Druid::FormWatcher const WATCHERS[] =
    {
        { NULL, &CatFormEndsVengeance, NULL },
        { NULL, &Druid::ShiftingEntered, &Druid::ShiftingLeft },
        { &Druid::FurorBefore, &Druid::FurorEntered, &Druid::FurorLeft },
        { NULL, &Druid::EnterMoonkinForm, &Druid::LeaveMoonkinForm },
        { NULL, &Druid::EnterFormAsMasterShapeshifter, &Druid::LeaveFormAsMasterShapeshifter },
        { NULL, &Druid::EnterFormWithThickHide, &Druid::LeaveFormWithThickHide },
        { NULL, &Druid::StarfallOnShift, NULL },
        { NULL, NULL, &Druid::NordrassilOnLeave },
        { NULL, &Druid::SavageRoarEntered, NULL },
        { NULL, &Druid::TreeEntered, &Druid::TreeLeft },
        { NULL, &FlightFormEndsLocket, NULL },
    };

    /// The form spells, before the stacking checks (`real` false) and once the holder is added.
    Outcome FormApplied(AuraApplyContext& ctx)
    {
        ShapeshiftForm const form = Druid::FormOfSpell(ctx.spell.ID);
        for (Druid::FormWatcher const& watcher : WATCHERS)
        {
            void (*const run)(AuraApplyContext&, ShapeshiftForm) = ctx.real ? watcher.entered : watcher.before;
            if (run)
            {
                run(ctx, form);
            }
        }
        return Outcome::Continue();
    }

    /// The form spells, once the holder is off.
    Outcome FormRemoved(AuraRemoveContext& ctx)
    {
        ShapeshiftForm const form = Druid::FormOfSpell(ctx.spell.ID);
        for (Druid::FormWatcher const& watcher : WATCHERS)
        {
            if (watcher.left)
            {
                watcher.left(ctx, form);
            }
        }
        return Outcome::Continue();
    }
}

ShapeshiftForm Druid::FormOfSpell(uint32 spellId)
{
    switch (spellId)
    {
        case 768:   return FORM_CAT;
        case 5487:  return FORM_BEAR;
        case 783:   return FORM_TRAVEL;
        case 1066:  return FORM_AQUA;
        case 24858: return FORM_MOONKIN;
        case 33891: return FORM_TREE;
        case 33943: return FORM_FLIGHT;
        case 40120: return FORM_FLIGHT_EPIC;
        default:    return FORM_NONE;
    }
}

uint32 Druid::RegisterForms(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<AuraApplyHook>(registry, FORM_SPELLS, &FormApplied);
    rows += RegisterRanks<AuraRemoveHook>(registry, FORM_SPELLS, &FormRemoved);
    return rows;
}
