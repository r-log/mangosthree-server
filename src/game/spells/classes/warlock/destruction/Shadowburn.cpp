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

#include "spells/classes/warlock/destruction/Shadowburn.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// Shadowburn.
    uint32 const SHADOWBURN = 17877;
    uint32 const SHADOWBURN_IDS[] = { SHADOWBURN };

    /// Shadowburn's marker: the 5 s aura its first effect puts on the target, whose effect 0 holds the 3 shards.
    uint32 const SHADOWBURN_MARKER[] = { 29341 };

    /// The Soul Shard Energize, an energize of 3 Soul Shards: the data's own grant of the shards the marker names.
    uint32 const SOUL_SHARD_ENERGIZE = 95810;

    /// Glyph of Shadowburn, a passive dummy aura of the warlock.
    uint32 const GLYPH_OF_SHADOWBURN = 56229;

    /// The glyph's own cooldown, 6 s: the text's "This effect has a $91001d cooldown", the duration of the spell 91001 it
    /// names (6,000 ms in the client's data), which no effect of the glyph holds. It is kept in the warlock's cooldown
    /// store under the glyph's id (a passive spell, never cast: nothing else reads it).
    uint32 const GLYPH_COOLDOWN_MS = 6000;

    /// 29341: Shadowburn's marker leaves its target. When the target's death took it (a marker that ran out, was
    /// dispelled or was cancelled is no kill) and the kill yields experience or honor to the player that cast it
    /// (Warlock::KillPaysAtRemoval), the warlock casts the Soul Shard Energize at himself, triggered, with the marker's
    /// caster as the original caster (AuraRemoveContext::CastTriggeredFrom). Nothing for any other removal, for a
    /// marker whose caster is not found and for a caster who is no player. The holder's own boosts run after it.
    SpellHandlerOutcome<void> ShadowburnMarkerRemoved(AuraRemoveContext& ctx)
    {
        if (Warlock::KillPaysAtRemoval(ctx))
        {
            ctx.CastTriggeredFrom(*ctx.caster, *ctx.caster, SOUL_SHARD_ENERGIZE);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 17877: Shadowburn's damage has landed (the engine never runs this row for a miss). The warlock's Glyph of
    /// Shadowburn, when its own cooldown is not running and the target is still alive, takes Shadowburn's cooldown off him
    /// (the cast started it before its hit, and the client is told) and starts its own.
    SpellHandlerOutcome<void> ShadowburnHit(AfterHitContext& ctx)
    {
        if (!ctx.heal && Warlock::ShadowburnResets(ctx.target.IsAlive(), ctx.caster.Auras().HasAura(GLYPH_OF_SHADOWBURN),
                                                   ctx.OnCooldown(GLYPH_OF_SHADOWBURN)))
        {
            ctx.caster.Casting().RemoveSpellCooldown(SHADOWBURN, true);
            ctx.StartCooldownOf(GLYPH_OF_SHADOWBURN, GLYPH_COOLDOWN_MS);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterShadowburn(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AuraRemoveHook>(registry, SHADOWBURN_MARKER, &ShadowburnMarkerRemoved) +
           RegisterRanks<AfterHitHook>(registry, SHADOWBURN_IDS, &ShadowburnHit);
}

bool Warlock::ShadowburnResets(bool targetAlive, bool holdsGlyph, bool glyphOnCooldown)
{
    return targetAlive && holdsGlyph && !glyphOnCooldown;
}

uint32 Warlock::ShadowburnGlyphCooldownMs()
{
    return GLYPH_COOLDOWN_MS;
}
