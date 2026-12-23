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

#include "spells/classes/shaman/totems/GroundingTotem.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

namespace
{
    /// Grounding Totem Effect: the magnet (area aura of the party, 30 yards, one charge) the totem casts as its first spell.
    uint32 const GROUNDING_MAGNET = 8178;
    /// Grounding Totem: the reflect (area aura of the party, 30 yards, 100 percent, one charge) the totem casts as its
    /// second spell.
    uint32 const GROUNDING_REFLECT = 89523;
    /// Glyph of Grounding Totem: a dummy aura of the shaman (it also adds 35 s to the cooldown of Grounding Totem).
    uint32 const GLYPH_OF_GROUNDING_TOTEM = 55441;
    /// The creature entry of Grounding Totem.
    uint32 const GROUNDING_TOTEM_ENTRY = 5925;

    /// 8178 and 89523: the totem casts the spell the glyph names (Shaman::GroundingRefused); the refusal is
    /// SPELL_FAILED_DONT_REPORT, which no client is told of. Any other caster passes.
    SpellHandlerOutcome<SpellCastResult> GroundingCheck(CheckCastContext& ctx)
    {
        Unit* owner = ctx.caster.GetOwner();
        if (Shaman::GroundingRefused(ctx.spell.ID, ctx.caster.GetEntry(), owner && owner->Auras().HasAura(GLYPH_OF_GROUNDING_TOTEM)))
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_DONT_REPORT);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }

    /// 89523: a reflect of the holder's owner spends the reflect, which ends the totem that cast it, as the magnet's
    /// proc ends the totem (UnitAuras::HandleSpellMagnetAuraProc): the holder's caster takes its whole health as plain
    /// damage. A proc that was not a reflect spends nothing (SPELL_AURA_PROC_FAILED keeps the charge).
    SpellHandlerOutcome<SpellAuraProcResult> GroundingReflected(OnProcContext& ctx)
    {
        if (!Shaman::GroundingReflectSpent(ctx.procEx))
        {
            return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_FAILED);
        }
        Unit* totem = ctx.aura.Caster();
        if (totem && totem->IsAlive() && totem->IsTotem())
        {
            totem->Combat().DealDamage(totem, totem->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
        }
        return SpellHandlerOutcome<SpellAuraProcResult>::Return(SPELL_AURA_PROC_OK);
    }
}

uint32 Shaman::RegisterGroundingTotem(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<CheckCastHook>(registry, GROUNDING_MAGNET, &GroundingCheck) ? 1 : 0;
    rows += RegisterScript<CheckCastHook>(registry, GROUNDING_REFLECT, &GroundingCheck) ? 1 : 0;
    rows += RegisterScript<OnProcHook>(registry, GROUNDING_REFLECT, &GroundingReflected) ? 1 : 0;
    return rows;
}

bool Shaman::GroundingRefused(uint32 spellId, uint32 casterEntry, bool ownerHoldsGlyph)
{
    if (casterEntry != GROUNDING_TOTEM_ENTRY)
    {
        return false;
    }
    if (spellId == GROUNDING_MAGNET)
    {
        return ownerHoldsGlyph;
    }
    return spellId == GROUNDING_REFLECT && !ownerHoldsGlyph;
}

bool Shaman::GroundingReflectSpent(uint32 procEx)
{
    return (procEx & PROC_EX_REFLECT) != 0;
}
