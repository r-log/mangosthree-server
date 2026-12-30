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

#include "spells/classes/priest/discipline/DispelMagic.h"
#include "spells/classes/priest/shadow/SinAndPunishment.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/CastStartHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "entities/object/ObjectLookup.h"

#include <cstdint>

namespace
{
    uint32 const DISPEL_MAGIC_SPELL[] = { 527 };
    uint32 const DISPEL_MAGIC_FRIENDLY = 97690;
    uint32 const DISPEL_MAGIC_HOSTILE = 97691;
    uint32 const ABSOLUTION = 33167;
    uint32 const GLYPH_OF_DISPEL_MAGIC = 55677;
    uint32 const GLYPH_OF_DISPEL_MAGIC_HEAL = 56131;

    /// Whether `target` is `priest` himself or a unit friendly to him.
    bool SelfOrFriendly(Unit const& priest, Unit const& target)
    {
        return &target == &priest || priest.IsFriendlyTo(&target);
    }

    /// 527: Dispel Magic: the priest may cast it at himself and at any unit not friendly to him, and at another
    /// friendly unit only while he holds Absolution (33167), which the Discipline and Holy trees teach; a cast at such
    /// a unit without it is refused, SPELL_FAILED_BAD_TARGETS (Priest::DispelMagicRefused). A pure check of the cast's
    /// unit target; nothing for a cast with none.
    SpellHandlerOutcome<SpellCastResult> DispelMagicCheck(CheckCastContext& ctx)
    {
        if (ctx.target && Priest::DispelMagicRefused(ctx.target == &ctx.caster, ctx.caster.IsFriendlyTo(ctx.target),
                                                     ctx.caster.Auras().HasAura(ABSOLUTION)))
        {
            return SpellHandlerOutcome<SpellCastResult>::Return(SPELL_FAILED_BAD_TARGETS);
        }
        return SpellHandlerOutcome<SpellCastResult>::Continue();
    }

    /// Whether a dispel of an aura `target` holds would punish the priest as he begins the cast
    /// (Priest::DispelMagicPunishes): asked for himself and friendly units only, the ones 97690 takes harmful auras off.
    bool HoldsPunishingAura(Unit const& priest, Unit const& target)
    {
        if (!SelfOrFriendly(priest, target))
        {
            return false;
        }
        for (auto const& entry : target.Auras().GetSpellAuraHolderMap())
        {
            // Vampiric Touch punishes only with its caster's talent: he is looked up for that spell alone
            if (!Priest::DispelMagicPunishes(entry.first, true))
            {
                continue;
            }
            bool talent = false;
            if (!Priest::DispelMagicPunishes(entry.first, false))
            {
                Unit const* caster = ObjectLookup::GetUnit(priest, AuraHandle(*entry.second).CasterGuid());
                talent = caster && Priest::SinAndPunishmentRank(*caster) != 0;
            }
            if (Priest::DispelMagicPunishes(entry.first, talent))
            {
                return true;
            }
        }
        return false;
    }

    /// Dispel Magic's dispel at `target`: the one the client's data names for that unit (Priest::DispelMagicSpell), cast
    /// triggered, whose dispel log names it: 97690 at himself or a friendly unit, 97691 at any other. With Glyph of
    /// Dispel Magic (55677) on him, a 97690 that took at least one effect off the unit (CastTriggeredDispel,
    /// Priest::GlyphOfDispelMagicHeals) is followed by 56131 at that unit, triggered, for the glyph's effect 0 value in
    /// the client's data (3) in percent of its maximum health (Priest::GlyphOfDispelMagicHeal); a dispel that took
    /// nothing off heals nothing.
    template <class Context>
    void DispelAt(Context& ctx, Unit& target)
    {
        uint32 const dispel = Priest::DispelMagicSpell(SelfOrFriendly(ctx.caster, target));
        uint32 const taken = ctx.CastTriggeredDispel(target, dispel);
        if (Priest::GlyphOfDispelMagicHeals(dispel, taken, ctx.caster.Auras().HasAura(GLYPH_OF_DISPEL_MAGIC)) &&
            target.IsAlive())
        {
            SpellEntry const* glyph = sSpellStore.LookupEntry(GLYPH_OF_DISPEL_MAGIC);
            int32 const heal = glyph ? Priest::GlyphOfDispelMagicHeal(target.GetMaxHealth(),
                                                                      glyph->CalculateSimpleValue(EFFECT_INDEX_0))
                                     : 0;
            if (heal > 0)
            {
                int32 const points[MAX_EFFECT_INDEX] = { heal, 0, 0 };
                ctx.CastTriggered(target, GLYPH_OF_DISPEL_MAGIC_HEAL, points);
            }
        }
    }

    /// 527 as the priest begins it: the dispel at its unit, before its own go, as the retail capture has it. It is
    /// rolled for by the dispel's own hit, not by 527's. Nothing for a cast with no unit target, and nothing for a
    /// target holding an aura that punishes its dispeller (HoldsPunishingAura): the silence or fear would stop 527
    /// before its go, so the dummy effect dispels then.
    SpellHandlerOutcome<void> DispelMagicStart(CastStartContext& ctx)
    {
        if (ctx.target && !HoldsPunishingAura(ctx.caster, *ctx.target))
        {
            DispelAt(ctx, *ctx.target);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 527's effect 0, a dummy: a triggered cast, which runs no CastStart hook, makes its dispel here, at the unit the
    /// dummy lands on, and so does a cast at a unit holding a punishing aura, whose start left it; any other cast the
    /// priest began has made it already. Start and dummy run in one call for an instant cast, with no aura of the
    /// target's removed between them, so they agree. The cast the priest began is finished first: the punishment
    /// (silence, fear) would otherwise interrupt it and give back its global cooldown. Return(): the effect is the
    /// script's.
    SpellHandlerOutcome<void> DispelMagicEffect(DummyEffectContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0 || !ctx.target)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        bool const punished = HoldsPunishingAura(ctx.caster, *ctx.target);
        if (ctx.CastIsTriggered() || punished)
        {
            if (punished)
            {
                ctx.FinishCast();
            }
            DispelAt(ctx, *ctx.target);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Priest::RegisterDispelMagic(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<CheckCastHook>(registry, DISPEL_MAGIC_SPELL, &DispelMagicCheck);
    rows += RegisterRanks<DummyEffectHook>(registry, DISPEL_MAGIC_SPELL, &DispelMagicEffect);
    rows += RegisterRanks<CastStartHook>(registry, DISPEL_MAGIC_SPELL, &DispelMagicStart);
    return rows;
}

bool Priest::DispelMagicRefused(bool self, bool friendly, bool absolution)
{
    return !self && friendly && !absolution;
}

bool Priest::DispelMagicPunishes(uint32 spellId, bool casterHasSinAndPunishment)
{
    switch (spellId)
    {
        case 30108:     // Unstable Affliction: damage and silence (31117)
        case 34439:     // a creature's Unstable Affliction, both of them
        case 35183:
            return true;
        case 34914:     // Vampiric Touch: its caster's Sin and Punishment fears the dispeller
            return casterHasSinAndPunishment;
        default:
            return false;
    }
}

uint32 Priest::DispelMagicSpell(bool friendly)
{
    return friendly ? DISPEL_MAGIC_FRIENDLY : DISPEL_MAGIC_HOSTILE;
}

bool Priest::GlyphOfDispelMagicHeals(uint32 dispelSpellId, uint32 taken, bool glyph)
{
    return glyph && taken > 0 && dispelSpellId == DISPEL_MAGIC_FRIENDLY;
}

int32 Priest::GlyphOfDispelMagicHeal(uint32 maxHealth, int32 percent)
{
    if (percent <= 0)
    {
        return 0;
    }
    uint64 const heal = uint64(maxHealth) * uint64(percent) / 100;
    return heal < uint64(INT32_MAX) ? int32(heal) : INT32_MAX;
}
