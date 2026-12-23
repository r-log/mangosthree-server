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

#include "spells/classes/warlock/affliction/Haunt.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/Register.h"

#include <cstdint>

namespace
{
    /// Haunt.
    uint32 const HAUNT[] = { 48181 };

    /// The soul's heal: the target casts it at the warlock when the aura ends.
    uint32 const HAUNT_HEAL = 48210;

    /// Where the holder keeps what the soul heals: the script word of its second effect, the dummy aura whose value the
    /// client's data holds (100) and no script or engine step reads.
    SpellEffectIndex const HAUNT_WORD = EFFECT_INDEX_1;

    /// 48181: Haunt's hit, after the damage is dealt. When the target still holds the warlock's Haunt, the soul's heal
    /// (Warlock::HauntHealAmount of what the hit dealt and what was absorbed of it) goes into the holder's word. When it
    /// does not, the hit killed the target and its death took the holder off before this row ran, with a word of 0 (no
    /// heal then), so the target casts the heal at the warlock now, triggered, with the warlock as the original caster
    /// (AfterHitContext::CastTriggeredFrom). Nothing for a heal, and nothing when the hit dealt and absorbed nothing.
    SpellHandlerOutcome<void> HauntHit(AfterHitContext& ctx)
    {
        if (ctx.heal)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const heal = Warlock::HauntHealAmount(ctx.amount, ctx.absorbed);
        if (SpellAuraHolder* holder = ctx.target.Auras().GetSpellAuraHolder(HAUNT[0], ctx.caster.GetObjectGuid()))
        {
            AuraHandle(*holder).ScriptWord(HAUNT_WORD) = heal;
        }
        else if (heal > 0)
        {
            int32 const points[MAX_EFFECT_INDEX] = { heal, 0, 0 };
            ctx.CastTriggeredFrom(ctx.target, ctx.caster, HAUNT_HEAL, points);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 48181: Haunt's holder leaves its target, by an expiry, a dispel, a cancel, a death, a recast or any other removal
    /// but its deletion: the target casts the soul's heal at the warlock for the holder's word, triggered, for the
    /// holder's caster (AuraRemoveContext::CastTriggered), and the word is taken back to 0. Nothing for a word of 0 (a
    /// hit that dealt and absorbed nothing, or none dealt yet: the holder of a hit that kills goes before it is dealt),
    /// and nothing when the holder's caster cannot be found.
    SpellHandlerOutcome<void> HauntRemoved(AuraRemoveContext& ctx)
    {
        if (ctx.mode == AURA_REMOVE_BY_DELETE || !ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32& word = ctx.aura.ScriptWord(HAUNT_WORD);
        if (word <= 0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        int32 const points[MAX_EFFECT_INDEX] = { word, 0, 0 };
        word = 0;
        ctx.CastTriggered(*ctx.caster, HAUNT_HEAL, points);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterHaunt(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AfterHitHook>(registry, HAUNT, &HauntHit) +
           RegisterRanks<AuraRemoveHook>(registry, HAUNT, &HauntRemoved);
}

int32 Warlock::HauntHealAmount(uint32 dealt, uint32 absorbed)
{
    uint64 const heal = uint64(dealt) + uint64(absorbed);
    return heal > uint64(INT32_MAX) ? INT32_MAX : int32(heal);
}
