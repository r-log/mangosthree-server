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

#include "spells/classes/warlock/demonology/DemonicEmpowerment.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Demonic Empowerment.
    uint32 const DEMONIC_EMPOWERMENT[] = { 47193 };

    /// 47193, effect 0: the demon (the effect's unit target, the caster's pet) casts the buff of its kind at itself,
    /// triggered: a cast of its own, so the buff is the demon's and not the warlock's. The demon's creature entry is
    /// read through Object::GetEntry. A cast with no unit target, and a target that is none of the five demons, end the
    /// effect with nothing cast.
    SpellHandlerOutcome<void> EmpowermentEffect(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (ctx.target)
        {
            if (uint32 const buff = Warlock::DemonicEmpowermentBuff(ctx.target->GetEntry()))
            {
                ctx.target->CastSpell(ctx.target, buff, true);
            }
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Warlock::RegisterDemonicEmpowerment(SpellHandlerRegistry& registry)
{
    return RegisterRanks<DummyEffectHook>(registry, DEMONIC_EMPOWERMENT, &EmpowermentEffect);
}

uint32 Warlock::DemonicEmpowermentBuff(uint32 demonEntry)
{
    switch (demonEntry)
    {
        case 416:   return 54444;       // Imp
        case 417:   return 54509;       // Felhunter
        case 1860:  return 54443;       // Voidwalker
        case 1863:  return 54435;       // Succubus
        case 17252: return 54508;       // Felguard
        default:    return 0;
    }
}
