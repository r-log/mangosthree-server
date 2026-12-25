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

#include "spells/classes/deathknight/frost/RunicEmpowerment.h"
#include "spells/classes/deathknight/ItemSpells.h"
#include "spells/classes/deathknight/unholy/RunicCorruption.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/RuneService.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 81229: an off-hand strike rolls nothing of its own; the world row decides every other event.
    SpellHandlerOutcome<bool> RunicEmpowermentCheckProc(CheckProcContext& ctx)
    {
        if (ctx.procSpell && DeathKnight::IsOffHandStrike(*ctx.procSpell))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }

    /// 81229: Runic Corruption's haste for a death knight with that talent, else one rune that waits behind its pair
    /// becomes ready; none waiting, nothing happens. Then tier 13's Runic Mastery, when the death knight has the set.
    ProcOutcome RunicEmpowermentProc(OnProcContext& ctx)
    {
        bool const quickened = DeathKnight::QuickenRunes(ctx);
        bool const readied = !quickened && Runes::ReadyQueuedRune(ctx.caster);
        DeathKnight::GrantRunicMastery(ctx, quickened, readied);
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 DeathKnight::RegisterRunicEmpowerment(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckProcHook>(registry, RUNIC_EMPOWERMENT, &RunicEmpowermentCheckProc) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, RUNIC_EMPOWERMENT, &RunicEmpowermentProc) ? 1 : 0;
    return rows;
}
