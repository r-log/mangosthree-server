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

#include "spells/classes/paladin/retribution/PursuitOfJustice.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Pursuit of Justice, ranks 1 and 2: the talent's three effects are its speeds; its proc is the Holy Power gain.
    uint32 const PURSUIT_OF_JUSTICE_RANKS[] = { 26022, 26023 };

    /// The gain: 1 Holy Power (its first effect), then the hidden 8 second aura 32733 that its own caster-aura
    /// restriction reads (its second effect); Blessed Life's 89023 holds the same two.
    uint32 const HOLY_POWER_GAIN = 89024;

    /// The mechanics the talent's text names ("Stun, Fear or Immobilize"): stun 12, fear 5 and root 7. The talent's
    /// text names no freeze: a Freezing Trap (mechanic 13) gives nothing.
    uint32 const STRUCK_BY_MECHANICS = (1u << (MECHANIC_STUN - 1)) | (1u << (MECHANIC_FEAR - 1)) |
                                       (1u << (MECHANIC_ROOT - 1));

    /// 26022, 26023 effect 0: when the event's spell (the spell that struck him) holds the mechanic of a stun, a fear
    /// or a root, in the spell itself or in any of its effects, he casts the gain at himself; the gain's own
    /// restriction (the 8 second aura it starts) refuses it inside the limit. A melee event (no spell), a spell with
    /// none of the three and the talent's two other effects (the speeds of a mount and of flight) fail the proc.
    ProcOutcome PursuitOfJusticeProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.procSpell ||
            !Paladin::PursuitOfJusticeStruck(GetAllSpellMechanicMask(ctx.procSpell)))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(ctx.CastTriggered(ctx.caster, HOLY_POWER_GAIN) ? SPELL_AURA_PROC_OK
                                                                                   : SPELL_AURA_PROC_FAILED);
    }
}

uint32 Paladin::RegisterPursuitOfJustice(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, PURSUIT_OF_JUSTICE_RANKS, &PursuitOfJusticeProc);
}

bool Paladin::PursuitOfJusticeStruck(uint32 mechanicMask)
{
    return (mechanicMask & STRUCK_BY_MECHANICS) != 0;
}
