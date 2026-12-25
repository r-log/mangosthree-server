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

#include "spells/classes/deathknight/unholy/Diseases.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/classes/deathknight/frost/MercilessCombat.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const BLOOD_STRIKE = 45902;
    uint32 const BLOOD_STRIKE_OFF_HAND = 66215;
    uint32 const OBLITERATE = 49020;
    uint32 const OBLITERATE_OFF_HAND = 66198;
    uint32 const HEART_STRIKE = 55050;
    uint32 const BLOOD_CAKED_STRIKE = 50463;
    uint32 const BLOOD_CAKED_STRIKE_OFF_HAND = 61895;
    uint32 const SCOURGE_STRIKE_SHADOW = 70890;
    uint32 const TIER_EIGHT_FOUR_PIECES = 64736;
    uint32 const BURNING_BLOOD = 98957;
    /// The diseases Burning Blood stands for (its text).
    uint32 const BURNING_BLOOD_DISEASES = 2;

    /// The diseases of `knight`'s own that `target` holds, each spell counted once.
    uint32 HeldDiseases(Unit const& knight, Unit const& target)
    {
        UnitAuras::SpellAuraHolderMap const& holders = target.Auras().GetSpellAuraHolderMap();
        uint32 count = 0;
        uint32 last = 0;
        // the holder map is keyed by spell id (a multimap, ascending): each key is read once with its spell's data
        for (UnitAuras::SpellAuraHolderMap::const_iterator i = holders.begin(); i != holders.end(); ++i)
        {
            if (i->first == last)
            {
                continue;
            }
            last = i->first;
            SpellEntry const* spell = sSpellStore.LookupEntry(i->first);
            if (spell && spell->GetDispel() == DISPEL_DISEASE &&
                target.Auras().GetSpellAuraHolder(i->first, knight.GetObjectGuid()))
            {
                ++count;
            }
        }
        return count;
    }

    /// The percent the tier 8 four pieces bonus raises each disease's share by; 0 without it.
    int32 TierEightRaise(Unit const& knight)
    {
        return DeathKnight::HeldRankAmount(knight, { TIER_EIGHT_FOUR_PIECES }, EFFECT_INDEX_0);
    }

    /// The percent of weapon damage each disease adds to Blood-Caked Strike's own, from its description.
    float const BLOOD_CAKED_DISEASE_PERCENT = 12.5f;

    /// The hit multiplied for each of the caster's own diseases on the victim, the share raised by the set bonus.
    /// `Effect` is the strike's effect that holds the share; `Divisor` is what the share is divided by to give percent.
    /// A periodic amount is left alone.
    template <SpellEffectIndex Effect, int Divisor>
    SpellHandlerOutcome<void> StrikeForDiseases(DamageDoneContext& ctx)
    {
        if (ctx.damageType != SPELL_DIRECT_DAMAGE)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (uint32 const count = DeathKnight::OwnDiseases(ctx.caster, ctx.victim))
        {
            int32 const value = ctx.caster.Combat().CalculateSpellDamage(&ctx.victim, &ctx.spell, Effect);
            ctx.doneTotalMod *= DeathKnight::DiseaseStrikeMultiplier(count, value, float(Divisor),
                                                                    TierEightRaise(ctx.caster));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Obliterate's two hands: the diseases, then Merciless Combat.
    SpellHandlerOutcome<void> ObliterateStrike(DamageDoneContext& ctx)
    {
        StrikeForDiseases<EFFECT_INDEX_2, 2>(ctx);
        DeathKnight::ApplyMercilessCombat(ctx);
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Blood-Caked Strike's two hands: its weapon percent (effect 0) plus the text's points for each disease. The set
    /// bonus does not raise it.
    SpellHandlerOutcome<void> BloodCakedStrike(DamageDoneContext& ctx)
    {
        if (ctx.damageType != SPELL_DIRECT_DAMAGE)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (uint32 const count = DeathKnight::OwnDiseases(ctx.caster, ctx.victim))
        {
            int32 const value = ctx.caster.Combat().CalculateSpellDamage(&ctx.victim, &ctx.spell, EFFECT_INDEX_0);
            ctx.doneTotalMod *= DeathKnight::BloodCakedMultiplier(count, value);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Scourge Strike's disease part, whose value the engine has reckoned for each disease, raised by the set bonus.
    SpellHandlerOutcome<void> ScourgeStrikeShadow(EffectValueContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.value = ctx.value * (100 + TierEightRaise(ctx.caster)) / 100;
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 DeathKnight::OwnDiseases(Unit const& knight, Unit const& target)
{
    uint32 const held = HeldDiseases(knight, target);
    if (held < BURNING_BLOOD_DISEASES && target.Auras().GetSpellAuraHolder(BURNING_BLOOD, knight.GetObjectGuid()))
    {
        return BURNING_BLOOD_DISEASES;
    }
    return held;
}

bool DeathKnight::HasOwnDisease(Unit const& knight, Unit const& target)
{
    return HeldDiseases(knight, target) != 0;
}

float DeathKnight::DiseaseStrikeMultiplier(uint32 count, int32 value, float divisor, int32 raise)
{
    return 1.0f + float(count) * float(value) / divisor * float(100 + raise) / 100.0f / 100.0f;
}

float DeathKnight::BloodCakedMultiplier(uint32 count, int32 value)
{
    return value > 0 ? (float(value) + BLOOD_CAKED_DISEASE_PERCENT * float(count)) / float(value) : 1.0f;
}

uint32 DeathKnight::RegisterDiseases(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<DamageDoneHook>(registry, BLOOD_STRIKE,
                                           &StrikeForDiseases<EFFECT_INDEX_2, 10>) ? 1 : 0;
    rows += RegisterScript<DamageDoneHook>(registry, BLOOD_STRIKE_OFF_HAND,
                                           &StrikeForDiseases<EFFECT_INDEX_2, 10>) ? 1 : 0;
    rows += RegisterScript<DamageDoneHook>(registry, OBLITERATE, &ObliterateStrike) ? 1 : 0;
    rows += RegisterScript<DamageDoneHook>(registry, OBLITERATE_OFF_HAND, &ObliterateStrike) ? 1 : 0;
    rows += RegisterScript<DamageDoneHook>(registry, HEART_STRIKE,
                                           &StrikeForDiseases<EFFECT_INDEX_2, 1>) ? 1 : 0;
    rows += RegisterScript<DamageDoneHook>(registry, BLOOD_CAKED_STRIKE, &BloodCakedStrike) ? 1 : 0;
    rows += RegisterScript<DamageDoneHook>(registry, BLOOD_CAKED_STRIKE_OFF_HAND, &BloodCakedStrike) ? 1 : 0;
    rows += RegisterScript<EffectValueHook>(registry, SCOURGE_STRIKE_SHADOW, &ScourgeStrikeShadow) ? 1 : 0;
    return rows;
}
