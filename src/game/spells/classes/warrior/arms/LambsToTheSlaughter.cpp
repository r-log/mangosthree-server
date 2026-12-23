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

#include "spells/classes/warrior/arms/LambsToTheSlaughter.h"
#include "spells/classes/warrior/arms/Rend.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const LAMBS_RANKS[] = { Warrior::LAMBS_TO_THE_SLAUGHTER_RANK_1, Warrior::LAMBS_TO_THE_SLAUGHTER_RANK_2,
                                   Warrior::LAMBS_TO_THE_SLAUGHTER_RANK_3 };

    /// 84583, 84587, 84588, their first effect: the warrior's Rend on the victim, when he holds one, is made whole
    /// again (its duration and the due tick, the amount re-made as a re-application makes it). The proc goes on: the
    /// handler casts the stacking buff. A victim with no Rend of his changes nothing.
    ProcOutcome LambsProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.victim)
        {
            return ProcOutcome::Continue();
        }
        if (SpellAuraHolder* const rend = ctx.victim->Auras().GetSpellAuraHolder(Warrior::REND_BLEED, ctx.caster.GetObjectGuid()))
        {
            AuraHandle(*rend).Refresh();
        }
        return ProcOutcome::Continue();
    }
}

uint32 Warrior::RegisterLambsToTheSlaughter(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, LAMBS_RANKS, &LambsProc);
}
