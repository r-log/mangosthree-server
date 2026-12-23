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

#include "spells/classes/paladin/retribution/SealsOfCommand.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 85126, every effect: the proc fails, and nothing is cast. The first effect names 20424 as its trigger spell on
    /// the class mask [8,0,0], which fits no seal's event or attack (only Retribution Aura, Battle Aura and the
    /// Retribution Aura overflow hold it), but the seals cast the strike themselves, once for each attack they strike
    /// with, so the aura's own proc must never cast a second one.
    ProcOutcome SealsOfCommandProc(OnProcContext&)
    {
        return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
    }
}

uint32 Paladin::RegisterSealsOfCommand(SpellHandlerRegistry& registry)
{
    return RegisterScript<OnProcHook>(registry, SEALS_OF_COMMAND, &SealsOfCommandProc) ? 1 : 0;
}
