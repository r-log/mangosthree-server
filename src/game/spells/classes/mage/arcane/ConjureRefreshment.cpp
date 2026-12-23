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

#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/arcane/ConjureRefreshment.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// 42955: Conjure Refreshment: the unit target gets 20 of the conjured food its level calls for, made as the spell's
    /// own item effect makes it; the effect ends. A cast with no unit target makes nothing.
    SpellHandlerOutcome<void> ConjureRefreshmentDummy(DummyEffectContext& ctx)
    {
        if (!ctx.target)
        {
            return SpellHandlerOutcome<void>::Return();
        }

        ctx.value = 20; // Used to set stack size.
        ctx.CreateItem(Mage::ConjuredRefreshmentFor(ctx.target->getLevel()));
        return SpellHandlerOutcome<void>::Return();
    }

    uint32 const CONJURE_REFRESHMENT[] = { 42955 };
}

uint32 Mage::ConjuredRefreshmentFor(uint32 level)
{
    if (level < 44)
    {
        return 65500;                                 // Conjured Mana Cookie (lvl 34)
    }
    if (level < 54)
    {
        return 65515;                                 // Conjured Mana Brownie (lvl 44)
    }
    if (level < 64)
    {
        return 65516;                                 // Conjured Mana Cupcake (lvl 54)
    }
    if (level < 65)
    {
        return 65517;                                 // Conjured Mana Lollipop (lvl 64)
    }
    if (level < 74)
    {
        return 34062;                                 // Conjured Mana Biscuit (lvl 65)
    }
    if (level < 80)
    {
        return 43518;                                 // Conjured Mana Pie (lvl 74)
    }
    if (level < 85)
    {
        return 43523;                                 // Conjured Mana Strudel (lvl 80)
    }
    return 65499;                                     // Conjured Mana Cake (lvl 85)
}

namespace Mage
{
    uint32 RegisterConjureRefreshment(SpellHandlerRegistry& registry)
    {
        return RegisterRanks<DummyEffectHook>(registry, CONJURE_REFRESHMENT, &ConjureRefreshmentDummy);
    }
}
