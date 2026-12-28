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

#include "spells/classes/hunter/survival/Entrapment.h"
#include "data/dbc/DBCStructure.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const ENTRAPMENT_RANKS[] = { 19184, 19387 };

    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Snake Trap's summon of its snakes: the trap's owner casts it after the trap's activation.
    uint32 const SNAKE_TRAP_SNAKES = 57879;

    /// The end of the trap's cast alone: a hit of the trap would root again, and whoever walks in later; so would the
    /// end of Snake Trap's summon, which follows the end of its activation.
    ProcOutcome EntrapmentProc(OnProcContext& ctx)
    {
        if (!(ctx.procEx & PROC_EX_CAST_END) || (ctx.procSpell && ctx.procSpell->ID == SNAKE_TRAP_SNAKES))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_CANT_TRIGGER);
        }
        return ProcOutcome::Continue();
    }
}

uint32 Hunter::RegisterEntrapment(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, ENTRAPMENT_RANKS, &EntrapmentProc);
}
