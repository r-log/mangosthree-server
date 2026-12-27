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

#include "spells/classes/rogue/subtlety/SerratedBlades.h"
#include "spells/classes/rogue/subtlety/RelentlessStrikes.h"
#include "combat/ForcedProcRoll.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/SpellScriptQueries.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const SERRATED_BLADES_RANKS[] = { 14171, 14172 };

    /// The talent's amount is the chance for each combo point. The Rupture keeps the duration it was applied with, its
    /// tick timer and its amounts; without one of the rogue's own on the target nothing is rolled.
    ProcOutcome SerratedBladesProc(OnProcContext& ctx)
    {
        SpellAuraHolder* rupture = ctx.victim
            ? ctx.victim->Auras().GetSpellAuraHolder(Rogue::RUPTURE, ctx.caster.GetObjectGuid())
            : NULL;
        if (!rupture)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        float const chance =
            Rogue::FinisherChance(Spells::ComboPointsOf(ctx.caster), float(ctx.triggerAmount));
        if (!Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), ctx.spell.ID, chance))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        AuraHandle(*rupture).ResetDuration();
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Rogue::RegisterSerratedBlades(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, SERRATED_BLADES_RANKS, &SerratedBladesProc);
}
