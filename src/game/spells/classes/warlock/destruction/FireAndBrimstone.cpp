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

#include "spells/classes/warlock/destruction/FireAndBrimstone.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// The three ranks of the talent, lowest first.
    uint32 constexpr RANK_1 = 47266;
    uint32 constexpr RANK_2 = 47267;
    uint32 constexpr RANK_3 = 47268;
    uint32 const FIRE_AND_BRIMSTONE_RANKS[] = { RANK_1, RANK_2, RANK_3 };

    /// The talent's first effect, a dummy aura whose base points hold the percent.
    SpellEffectIndex const PERCENT_EFFECT = EFFECT_INDEX_0;

    /// Incinerate and Chaos Bolt, the two spells the text names.
    uint32 const INCINERATE = 29722;
    uint32 const CHAOS_BOLT = 50796;

    /// Immolate, which must be the caster's own: the text reads "targets afflicted by your Immolate".
    uint32 const IMMOLATE = 348;

    /// The damage-done row of the talent rank `Talent`. The engine runs it for every damage spell of a caster that holds
    /// the rank's dummy aura, so the spell and the kind of damage are tested first; the caster's Immolate on the victim
    /// is looked up only for Incinerate's and Chaos Bolt's direct hits.
    template <uint32 Talent>
    SpellHandlerOutcome<void> FireAndBrimstoneDone(DamageDoneContext& ctx)
    {
        if (Warlock::FireAndBrimstoneTakes(ctx.spell.ID, ctx.damageType, true))
        {
            bool const immolated = ctx.victim.Auras().GetSpellAuraHolder(IMMOLATE, ctx.caster.GetObjectGuid()) != NULL;
            if (Warlock::FireAndBrimstoneTakes(ctx.spell.ID, ctx.damageType, immolated))
            {
                ctx.doneTotalMod *= (100.0f + float(Warlock::FireAndBrimstonePercent(Talent))) / 100.0f;
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warlock::RegisterFireAndBrimstone(SpellHandlerRegistry& registry)
{
    RegisterScript<DamageDoneHook>(registry, RANK_1, &FireAndBrimstoneDone<RANK_1>);
    RegisterScript<DamageDoneHook>(registry, RANK_2, &FireAndBrimstoneDone<RANK_2>);
    RegisterScript<DamageDoneHook>(registry, RANK_3, &FireAndBrimstoneDone<RANK_3>);
    return uint32(sizeof(FIRE_AND_BRIMSTONE_RANKS) / sizeof(FIRE_AND_BRIMSTONE_RANKS[0]));
}

int32 Warlock::FireAndBrimstonePercent(uint32 talentSpell)
{
    for (uint32 rank : FIRE_AND_BRIMSTONE_RANKS)
    {
        if (rank == talentSpell)
        {
            SpellEntry const* spell = sSpellStore.LookupEntry(talentSpell);
            return spell ? spell->CalculateSimpleValue(PERCENT_EFFECT) : 0;
        }
    }
    return 0;
}

bool Warlock::FireAndBrimstoneTakes(uint32 spellId, DamageEffectType type, bool holdsOwnImmolate)
{
    return (spellId == INCINERATE || spellId == CHAOS_BOLT) && type == SPELL_DIRECT_DAMAGE && holdsOwnImmolate;
}
