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

#include "spells/classes/warlock/pets/Succubus.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellAuraDefines.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Seduction.
    uint32 const SEDUCTION[] = { 6358 };

    /// Glyph of Seduction, the aura the glyph puts on the warlock.
    uint32 const GLYPH_OF_SEDUCTION = 56250;

    /// 6358: Seduction's holder has landed. When the Succubus' owner holds Glyph of Seduction, the target loses every
    /// holder with a periodic damage aura (UnitAuras::RemoveSpellsCausingAura); Seduction's own holder has none and stays.
    /// Nothing for the call before the stacking checks, nor for a holder whose caster is not found.
    SpellHandlerOutcome<void> SeductionApplied(AuraApplyContext& ctx)
    {
        if (!ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Unit* owner = ctx.caster->GetOwner();
        if (Warlock::SeductionStripsDamageOverTime(ctx.real, owner && owner->Auras().HasAura(GLYPH_OF_SEDUCTION)))
        {
            ctx.target.Auras().RemoveSpellsCausingAura(SPELL_AURA_PERIODIC_DAMAGE);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterSuccubus(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AuraApplyHook>(registry, SEDUCTION, &SeductionApplied);
}

bool Warlock::SeductionStripsDamageOverTime(bool landed, bool ownerHoldsGlyph)
{
    return landed && ownerHoldsGlyph;
}
