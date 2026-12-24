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

#include "spells/classes/deathknight/blood/Strangulate.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/Register.h"
#include "spells/pipeline/Spell.h"

namespace
{
    /// 47476, before the silence lands: a creature that is casting is interrupted (32747), and a knight with the glyph
    /// keeps in its script word whether the target was casting, before the interrupt ends the cast. The word is written
    /// at every hit, so one a resisted or immune hit left behind is not read.
    SpellHandlerOutcome<void> StrangulateHit(PreHitContext& ctx)
    {
        bool const casting = Spell::InterruptibleSchools(ctx.target) != 0;
        if (SpellAuraHolder* glyph = ctx.caster.Auras().GetSpellAuraHolder(DeathKnight::GLYPH_OF_STRANGULATE))
        {
            AuraHandle(*glyph).ScriptWord(EFFECT_INDEX_0) = casting ? 1 : 0;
        }
        if (casting && ctx.target.GetTypeId() == TYPEID_UNIT)
        {
            ctx.CastTriggered(ctx.target, DeathKnight::STRANGULATE_INTERRUPT);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 47476's apply: the glyph's extra time when the word says the target was casting.
    SpellHandlerOutcome<void> StrangulateApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real || !ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        SpellAuraHolder* glyph = ctx.caster->Auras().GetSpellAuraHolder(DeathKnight::GLYPH_OF_STRANGULATE);
        if (!glyph)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        AuraHandle held(*glyph);
        if (held.ScriptWord(EFFECT_INDEX_0) == 1)
        {
            held.ScriptWord(EFFECT_INDEX_0) = 0;
            ctx.aura.Lengthen(DeathKnight::StrangulateExtraMs(held.Amount(EFFECT_INDEX_0), ctx.aura.MaxDuration(),
                                                              GetSpellDuration(&ctx.spell)));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 DeathKnight::RegisterStrangulate(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<PreHitHook>(registry, STRANGULATE, &StrangulateHit) ? 1 : 0;
    rows += RegisterScript<AuraApplyHook>(registry, STRANGULATE, &StrangulateApplied) ? 1 : 0;
    return rows;
}

int32 DeathKnight::StrangulateExtraMs(int32 glyphMs, int32 maxMs, int32 baseMs)
{
    return baseMs > 0 ? int32(int64(glyphMs) * maxMs / baseMs) : 0;
}
