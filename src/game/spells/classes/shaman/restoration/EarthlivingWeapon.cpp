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

#include "spells/classes/shaman/restoration/EarthlivingWeapon.h"
#include "entities/Unit.h"
#include "Utilities/Util.h"

namespace
{
    /// Earthliving Weapon (Passive) (52007): the equip spell of the imbue's enchantment (3345); its proc triggers
    /// Earthliving (51945) on the healed unit.
    uint32 const EARTHLIVING_PASSIVE = 52007;

    /// The spells of his heals the row names, and the percent of the proc's chance each keeps.
    uint32 const HEALING_WAVE = 331;
    uint32 const HEALING_SURGE = 8004;
    uint32 const GREATER_HEALING_WAVE = 77472;
    uint32 const RIPTIDE = 61295;
    uint32 const CHAIN_HEAL = 1064;
    uint32 const HEALING_RAIN = 73921;

    /// Patch 4.0.3a: "Earthliving Weapon now only has 25% of its full chance to proc from a single hop of Chain Heal."
    uint32 const REDUCED_SHARE = 25;

    /// 52007: the proc, which the aura's own chance (20 percent) accepted, is dropped for every heal that keeps no share
    /// and for one that keeps a part of it when the roll of that part fails. An event with no spell has no heal and is
    /// dropped.
    SpellHandlerOutcome<bool> EarthlivingCheckProc(CheckProcContext& ctx)
    {
        if (!ctx.procSpell || !Shaman::EarthlivingKeeps(ctx.procSpell->ID, &roll_chance_i))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }
}

uint32 Shaman::RegisterEarthlivingWeapon(SpellHandlerRegistry& registry)
{
    return RegisterScript<CheckProcHook>(registry, EARTHLIVING_PASSIVE, &EarthlivingCheckProc) ? 1 : 0;
}

uint32 Shaman::EarthlivingShare(uint32 healSpellId)
{
    switch (healSpellId)
    {
        case HEALING_WAVE:
        case HEALING_SURGE:
        case GREATER_HEALING_WAVE:
        case RIPTIDE:
            return 100;
        case CHAIN_HEAL:
        case HEALING_RAIN:
            return REDUCED_SHARE;
        default:
            return 0;
    }
}
