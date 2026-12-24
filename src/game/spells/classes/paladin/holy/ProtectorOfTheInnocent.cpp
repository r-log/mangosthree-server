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

#include "spells/classes/paladin/holy/ProtectorOfTheInnocent.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Protector of the Innocent's three ranks.
    uint32 const PROTECTOR_RANKS[] = { 20138, 20139, 20140 };

    /// The heals the talent's text names, each a direct heal on one unit: Holy Light, Flash of Light, Divine Light, Holy
    /// Shock's heal, Word of Glory (its heal over time has the same id and is refused as a tick) and Lay on Hands.
    uint32 const NAMED_HEALS[] = { 633, 635, 19750, 25914, 82326, 85673 };

    /// Holy Radiance: a direct heal on each ally in its area, of which only the unit the cast named takes its periodic
    /// effect.
    uint32 const HOLY_RADIANCE = 82327;

    bool IsNamedHeal(uint32 spellId)
    {
        for (uint32 heal : NAMED_HEALS)
        {
            if (heal == spellId)
            {
                return true;
            }
        }
        return false;
    }

    /// Whether `victim` is the unit the paladin's Holy Radiance cast just named: it holds the paladin's 82327 with all
    /// of its duration left. The aura stands on the unit before its heal's proc runs, and the aura of an earlier cast,
    /// still standing on another unit of the area when haste cuts the cast short, has lost some of its time.
    bool HoldsFreshRadiance(Unit const& victim, ObjectGuid paladin)
    {
        SpellAuraHolder* holder = victim.Auras().GetSpellAuraHolder(HOLY_RADIANCE, paladin);
        if (!holder)
        {
            return false;
        }
        AuraHandle const aura(*holder);
        return aura.Duration() >= aura.MaxDuration();
    }

    /// The three ranks, the check: the event must be a direct heal of the named spells that landed on another unit.
    SpellHandlerOutcome<bool> ProtectorCheckProc(CheckProcContext& ctx)
    {
        bool const onOther = ctx.victim && ctx.victim->GetObjectGuid() != ctx.owner.GetObjectGuid();
        bool const hit = (ctx.procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)) != 0;
        bool const periodic = (ctx.procFlag & PROC_FLAG_ON_DO_PERIODIC) != 0;
        uint32 const spellId = ctx.procSpell ? ctx.procSpell->ID : 0;
        bool const named = onOther && spellId == HOLY_RADIANCE &&
                           HoldsFreshRadiance(*ctx.victim, ctx.owner.GetObjectGuid());
        return SpellHandlerOutcome<bool>::Return(Paladin::ProtectorAnswers(spellId, onOther, hit, periodic, named));
    }
}

bool Paladin::ProtectorAnswers(uint32 procSpell, bool onOther, bool hit, bool periodic, bool named)
{
    if (!onOther || !hit || periodic)
    {
        return false;
    }
    return procSpell == HOLY_RADIANCE ? named : IsNamedHeal(procSpell);
}

uint32 Paladin::RegisterProtectorOfTheInnocent(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, PROTECTOR_RANKS, &ProtectorCheckProc);
}
