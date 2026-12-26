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

#include "spells/auras/AuraPeriod.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/auras/SpellAuras.h"
#include "spells/pipeline/SpellRules.h"
#include "spells/SpellModMgr.h"

Spells::HastedTicks Spells::NewAuraTiming(SpellEntry const& spell, uint32 period, Unit* caster)
{
    HastedTicks timing = { 0, 0, 0, 0 };
    SpellModMgr* const modOwner = caster ? caster->GetSpellMods() : NULL;
    if (modOwner && period)
    {
        modOwner->ApplySpellMod(spell.ID, SPELLMOD_ACTIVATION_TIME, period);
    }
    timing.period = int32(period);
    if (!period || !spell.HasAttribute(SPELL_ATTR_EX5_HASTE_AFFECTS_PERIODIC) ||
        spell.HasAttribute(SPELL_ATTR_EX3_NO_DONE_BONUS))
    {
        return timing;
    }

    float const castHaste = caster ? caster->GetFloatValue(UNIT_MOD_CAST_HASTE) : 1.0f;
    if (caster && spell.HasAttribute(SPELL_ATTR_EX8_HASTE_AFFECTS_DURATION))
    {
        return HastedPeriodAndDuration(timing.period, UnhastedSpellDuration(&spell, caster),
            spell.HasAttribute(SPELL_ATTR_EX5_START_PERIODIC_AT_APPLY), castHaste);
    }
    timing.period = HastedPeriod(timing.period, castHaste);
    return timing;
}

void Spells::SetRenewedPeriods(SpellAuraHolder& holder, Unit& caster)
{
    SpellEntry const* const spell = holder.GetSpellProto();
    if (!spell->GetStackAmount())
    {
        return;
    }

    for (int32 i = 0; i < MAX_EFFECT_INDEX; ++i)
    {
        Aura* const aura = holder.GetAuraByEffectIndex(SpellEffectIndex(i));
        SpellEffectEntry const* const effect = aura ? spell->GetSpellEffect(SpellEffectIndex(i)) : NULL;
        if (effect && effect->EffectAuraPeriod && aura->IsPeriodic())
        {
            aura->GetModifier()->periodictime =
                uint32(NewAuraTiming(*spell, effect->EffectAuraPeriod, &caster).period);
        }
    }
}
