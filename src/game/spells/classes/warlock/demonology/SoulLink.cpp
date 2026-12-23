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

#include "spells/classes/warlock/demonology/SoulLink.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Soul Link's aura on the demon and, from its area fill, on the demon's owner.
    uint32 const SOUL_LINK_AURA[] = { 25228 };

    /// Glyph of Soul Link: a dummy aura whose first effect holds the percent it adds to the share (5).
    uint32 const GLYPH_OF_SOUL_LINK = 63312;
    SpellEffectIndex const GLYPH_EFFECT = EFFECT_INDEX_0;

    /// 25228, the first effect: the amount of the split share is made when the aura is, for the demon's own holder and for
    /// the holder the area fill puts on his owner (the aura's caster is the demon on both). The amount the engine reckoned
    /// (20) is raised by the amount of Glyph of Soul Link that the demon's owner holds (Warlock::SoulLinkGlyphBonus).
    /// Nothing for another effect, an aura with no caster, a caster with no owner found and an owner without the glyph.
    SpellHandlerOutcome<void> SoulLinkAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Unit* owner = ctx.caster->GetOwner();
        SpellAuraHolder* glyph = owner ? owner->Auras().GetSpellAuraHolder(GLYPH_OF_SOUL_LINK) : NULL;
        if (glyph)
        {
            ctx.amount += Warlock::SoulLinkGlyphBonus(AuraHandle(*glyph).Amount(GLYPH_EFFECT));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterSoulLink(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AuraAmountHook>(registry, SOUL_LINK_AURA, &SoulLinkAmount);
}

int32 Warlock::SoulLinkGlyphBonus(int32 glyphAmount)
{
    return glyphAmount > 0 ? glyphAmount : 0;
}
