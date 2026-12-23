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

#include "spells/classes/warrior/protection/Intervene.h"
#include "entities/unit/Unit.h"
#include "combat/ThreatManager.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "entities/unit/UnitCombat.h"

namespace
{
    /// 3411 (Intervene's buff), at the holder's boosts: the protected friend casts the threat cut on himself, triggered.
    /// Nothing at the call before the stacking checks.
    SpellHandlerOutcome<void> InterveneApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.CastTriggeredFrom(ctx.target, ctx.target, Warrior::INTERVENE_THREAT_CUT);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 59667 (Intervene's threat cut), at the targets of its effect: the hostile units within its 100 yards of the friend
    /// whose threat list holds him, and no others. The cut lowers the friend's threat on each of them; a hostile unit that
    /// holds none (a bystander, a stealthed enemy) would take the cast's hit for nothing, and the hit of a spell without
    /// SPELL_ATTR_EX_NOT_BREAK_STEALTH takes stealth off it. The list is read, not the shown threat: a friend whose threat
    /// is held off for a while (Fade) shows 0 and is still on it. Continue(): the engine makes the cut after.
    SpellHandlerOutcome<void> InterveneCutTargets(SelectTargetsContext& ctx)
    {
        ObjectGuid const friendGuid = ctx.caster.GetObjectGuid();
        ctx.targets.remove_if([friendGuid](Unit* unit)
        {
            if (!unit)
            {
                return true;
            }
            ThreatList const& list = unit->Combat().GetThreatManager().getThreatList();
            for (ThreatList::const_iterator itr = list.begin(); itr != list.end(); ++itr)
            {
                if (*itr && (*itr)->getUnitGuid() == friendGuid)
                {
                    return false;
                }
            }
            return true;
        });
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterIntervene(SpellHandlerRegistry& registry)
{
    return RegisterScript<AuraApplyHook>(registry, INTERVENE_BUFF, &InterveneApplied) +
           RegisterScript<SelectTargetsHook>(registry, INTERVENE_THREAT_CUT, &InterveneCutTargets);
}
