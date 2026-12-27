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

#include "spells/classes/rogue/assassination/CutToTheChase.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "spells/pipeline/SpellRules.h"

namespace
{
    uint32 const CUT_TO_THE_CHASE_RANKS[] = { 51664, 51665, 51667 };
    uint32 const SLICE_AND_DICE = 5171;
    uint32 const FULL_COMBO = 5;

    /// The rank's chance and the finishers that start it (Eviscerate, Envenom) are decided before the hook. The rogue's
    /// running Slice and Dice gets the length of a five-point cast, his duration modifiers included, whatever it was
    /// cast with; without a running one nothing happens.
    SpellHandlerOutcome<SpellAuraProcResult> CutToTheChaseProc(OnProcContext& ctx)
    {
        SpellAuraHolder* const slice =
            ctx.caster.Auras().GetSpellAuraHolder(SLICE_AND_DICE, ctx.caster.GetObjectGuid());
        SpellEntry const* const spell = sSpellStore.LookupEntry(SLICE_AND_DICE);
        if (!slice || !spell)
        {
            return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_FAILED);
        }
        // the finisher's own points are still on him, so they are given, not read
        AuraHandle(*slice).SetDuration(UnhastedSpellDuration(spell, &ctx.caster, FULL_COMBO));
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Rogue::RegisterCutToTheChase(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, CUT_TO_THE_CHASE_RANKS, &CutToTheChaseProc);
}
