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

#include "spells/classes/warlock/affliction/Fear.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

#include <cstdint>

namespace
{
    /// Fear.
    uint32 const FEAR[] = { 5782 };

    /// Glyph of Fear: a dummy aura on the warlock whose first effect holds the cooldown in seconds (5).
    uint32 const GLYPH_OF_FEAR = 56244;
    SpellEffectIndex const GLYPH_COOLDOWN_EFFECT = EFFECT_INDEX_0;

    /// The effect of Fear that holds the root (aura 26).
    SpellEffectIndex const ROOT_EFFECT = EFFECT_INDEX_2;

    /// The two ranks of Improved Fear, dummy auras on the warlock: 53754 (rank 1) and 53759 (rank 2).
    uint32 const IMPROVED_FEAR_RANKS[] = { 53754, 53759 };

    /// 5782: Fear's holder, at the call before it is added (`real` false). Without Glyph of Fear on its caster the
    /// holder loses the root of its third effect, so that its aura is the sniffed one of two effects; with the glyph it
    /// keeps it. Nothing at the call after the add.
    SpellHandlerOutcome<void> FearApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real && !Warlock::HoldsGlyphOfFear(ctx.caster))
        {
            ctx.aura.RemoveEffect(ROOT_EFFECT);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 5782: Fear's holder taken off its target, however it ends but with its unit's deletion, a fear broken by damage
    /// included. When the caster holds a rank of Improved Fear, the target casts that rank's Nightmare at itself for him
    /// (Warlock::ImprovedFearNightmare).
    SpellHandlerOutcome<void> FearRemoved(AuraRemoveContext& ctx)
    {
        if (ctx.caster)
        {
            for (uint32 talent : IMPROVED_FEAR_RANKS)
            {
                if (ctx.caster->Auras().HasAura(talent))
                {
                    ctx.CastTriggered(ctx.target, Warlock::ImprovedFearNightmare(talent));
                    break;
                }
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 5782: a Fear cast that went through. When the caster holds Glyph of Fear, Fear gets the glyph's cooldown in his
    /// store and at his client (AfterCastContext::StartCooldown).
    SpellHandlerOutcome<void> FearCast(AfterCastContext& ctx)
    {
        if (Warlock::HoldsGlyphOfFear(&ctx.caster))
        {
            SpellEntry const* glyph = sSpellStore.LookupEntry(GLYPH_OF_FEAR);
            ctx.StartCooldown(Warlock::FearGlyphCooldownMs(glyph ? glyph->CalculateSimpleValue(GLYPH_COOLDOWN_EFFECT) : 0));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterFear(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AuraApplyHook>(registry, FEAR, &FearApplied) +
           RegisterRanks<AuraRemoveHook>(registry, FEAR, &FearRemoved) +
           RegisterRanks<AfterCastHook>(registry, FEAR, &FearCast);
}

bool Warlock::HoldsGlyphOfFear(Unit const* unit)
{
    return unit && unit->Auras().HasAura(GLYPH_OF_FEAR);
}

uint32 Warlock::FearGlyphCooldownMs(int32 seconds)
{
    if (seconds <= 0)
    {
        return 0;
    }
    uint64 const ms = uint64(seconds) * 1000u;
    return ms > uint64(UINT32_MAX) ? UINT32_MAX : uint32(ms);
}

uint32 Warlock::ImprovedFearNightmare(uint32 talentSpell)
{
    switch (talentSpell)
    {
        case 53754: return 60946;       // Improved Fear rank 1: Nightmare, -15
        case 53759: return 60947;       // Improved Fear rank 2: Nightmare, -30
        default:    return 0;
    }
}
