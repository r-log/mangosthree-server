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

#include "spells/classes/warlock/demonology/DemonSoul.h"
#include "entities/Unit.h"
#include "entities/Pet.h"

namespace
{
    /// Demon Soul.
    uint32 const DEMON_SOUL[] = { 77801 };

    /// A demon's creature entry and the power Demon Soul gives with it out.
    struct DemonPower
    {
        uint32 demonEntry;
        uint32 spellId;
    };

    /// The five demons' powers, each a spell of the client's data named in Demon Soul's text.
    DemonPower const POWERS[] =
    {
        { 416,   79459 },   // the Imp: Demon Soul: Imp
        { 417,   79460 },   // the Felhunter: Demon Soul: Felhunter
        { 1860,  79464 },   // the Voidwalker: Demon Soul: Voidwalker
        { 1863,  79463 },   // the Succubus: Demon Soul: Succubus
        { 17252, 79462 }    // the Felguard: Demon Soul: Felguard
    };

    /// 77801: a Demon Soul cast that went through. The power of the demon he has out (Warlock::DemonSoulSpellOf of its
    /// entry) is cast at the warlock himself, triggered, with this cast as its trigger. Nothing for a warlock with no
    /// living demon or a demon with no power.
    SpellHandlerOutcome<void> DemonSoulCast(AfterCastContext& ctx)
    {
        Pet* demon = ctx.caster.GetPet();
        if (!demon || !demon->IsAlive())
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (uint32 const power = Warlock::DemonSoulSpellOf(demon->GetEntry()))
        {
            ctx.CastTriggered(ctx.caster, power);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterDemonSoul(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AfterCastHook>(registry, DEMON_SOUL, &DemonSoulCast);
}

uint32 Warlock::DemonSoulSpellOf(uint32 demonEntry)
{
    for (DemonPower const& power : POWERS)
    {
        if (power.demonEntry == demonEntry)
        {
            return power.spellId;
        }
    }
    return 0;
}
