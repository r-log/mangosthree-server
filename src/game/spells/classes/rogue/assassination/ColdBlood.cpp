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

#include "spells/classes/rogue/assassination/ColdBlood.h"

#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<bool> CheckOutcome;

    uint32 const MUTILATE = 1329;
    uint32 const MUTILATE_MAIN_HAND = 5374;
    uint32 const MUTILATE_OFF_HAND = 27576;
    uint32 const COLD_BLOOD = 14177;
    uint32 const DEADLY_MOMENTUM = 84590;

    /// The buff's one charge goes with a hit of an ability on its list, not with whatever else its proc flags name. A
    /// missed, dodged or parried ability sends no event that reaches this.
    CheckOutcome NextCritCheck(CheckProcContext& ctx)
    {
        SpellEntry const* ability = ctx.procSpell;
        bool const onList = ability && ability->IsFitToFamily(ctx.spell.GetSpellFamilyName(),
                                                              ctx.spell.GetEffectSpellClassMask(EFFECT_INDEX_0));
        bool const hand = ability && (ability->ID == MUTILATE_MAIN_HAND || ability->ID == MUTILATE_OFF_HAND);
        switch (Rogue::NextCritUsedBy(ability != NULL, onList, hand, ability && ability->Speed > 0.0f,
                                      (ctx.procEx & PROC_EX_CAST_END) != 0))
        {
            case Rogue::NextCritUse::Keep:
                return CheckOutcome::Return(false);
            case Rogue::NextCritUse::Spend:
                return CheckOutcome::Return(true);
            default:
                return CheckOutcome::Continue();
        }
    }

    /// Both hands are behind him when the Mutilate that struck with them has finished.
    SpellHandlerOutcome<void> MutilateSpends(AfterCastContext& ctx)
    {
        if (ctx.enemiesHit != 0)
        {
            Rogue::SpendNextCrit(ctx.caster);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

Rogue::NextCritUse Rogue::NextCritUsedBy(bool ability, bool onList, bool mutilateHand, bool flies, bool castEnd)
{
    if (!ability || !onList || mutilateHand)
    {
        return NextCritUse::Keep;
    }
    if (flies)
    {
        // its hits come after the cast's end: the modifier goes there and stays with that cast
        return castEnd ? NextCritUse::EngineDecides : NextCritUse::Keep;
    }
    // a hit's critical roll is made before its procs run, so the buff has helped the hit that takes it
    return castEnd ? NextCritUse::Keep : NextCritUse::Spend;
}

void Rogue::SpendNextCrit(Unit& rogue)
{
    rogue.Auras().RemoveAurasByCasterSpell(COLD_BLOOD, rogue.GetObjectGuid());
    rogue.Auras().RemoveAurasByCasterSpell(DEADLY_MOMENTUM, rogue.GetObjectGuid());
}

uint32 Rogue::RegisterColdBlood(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckProcHook>(registry, COLD_BLOOD, &NextCritCheck) ? 1 : 0;
    rows += RegisterScript<CheckProcHook>(registry, DEADLY_MOMENTUM, &NextCritCheck) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, MUTILATE, &MutilateSpends) ? 1 : 0;
    return rows;
}
