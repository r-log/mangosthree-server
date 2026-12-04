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

#include "spells/classes/shaman/enhancement/MaelstromWeapon.h"
#include "spells/data/SpellMgr.h"

namespace
{
    /// Maelstrom Weapon, ranks 1 to 3: 3, 6 and 10 procs a minute (the rows' PPM).
    uint32 const MAELSTROM_WEAPON[] = { 51528, 51529, 51530 };

    /// Stormstrike: its own cast, which deals no damage; its two weapon hits are 32175 and 32176.
    uint32 const STORMSTRIKE = 17364;

    /// 51528, 51529, 51530: Stormstrike's own event answers false; every other event is left to the rows and the engine.
    SpellHandlerOutcome<bool> MaelstromCheck(CheckProcContext& ctx)
    {
        uint32 const procSpell = ctx.procSpell ? ctx.procSpell->ID : 0;
        if (!Shaman::MaelstromAdmits(procSpell))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }
}

uint32 Shaman::RegisterMaelstromWeapon(SpellHandlerRegistry& registry)
{
    return RegisterRanks<CheckProcHook>(registry, MAELSTROM_WEAPON, &MaelstromCheck);
}

bool Shaman::MaelstromAdmits(uint32 procSpell)
{
    return procSpell != STORMSTRIKE;
}

bool Shaman::MaelstromKeepsSwing(bool holdsAffectedAura)
{
    return holdsAffectedAura;
}
