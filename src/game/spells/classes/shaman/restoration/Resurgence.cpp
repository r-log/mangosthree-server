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

#include "spells/classes/shaman/restoration/Resurgence.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

#include <cstdint>

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// Resurgence, ranks 1 and 2: effect 0 is the dummy that holds the percent (50, 100) and procs.
    uint32 const RESURGENCE_RANKS[] = { 16180, 16196 };
    /// The better rank first, as the energize row reads the holder.
    uint32 const RESURGENCE_BEST_FIRST[] = { 16196, 16180 };
    /// Water Shield: the aura whose presence lets a critical heal return mana.
    uint32 const WATER_SHIELD = 52127;
    /// The energize a proc casts at the shaman.
    uint32 const RESURGENCE_ENERGIZE = 101033;

    /// The word of `caster`'s Resurgence holder, the best rank first; NULL when he holds neither.
    int32* ResurgenceWord(Unit& caster)
    {
        for (uint32 rank : RESURGENCE_BEST_FIRST)
        {
            if (SpellAuraHolder* holder = caster.Auras().GetSpellAuraHolder(rank))
            {
                return &AuraHandle(*holder).ScriptWord(EFFECT_INDEX_0);
            }
        }
        return NULL;
    }

    /// 16180, 16196 effect 0, on a critical heal of the six: with Water Shield up the shaman hands the energize its
    /// factor through the holder's word and casts it at himself. Anything else is a failed proc: the legacy branch that
    /// cast Water Shield's orb on a roll is gone.
    ProcOutcome ResurgenceProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        int32 const factor = ctx.procSpell ? Shaman::ResurgenceFactor(ctx.procSpell->ID) : 0;
        if (!factor || !ctx.caster.Auras().HasAura(WATER_SHIELD))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        int32& word = ctx.aura.ScriptWord(EFFECT_INDEX_0);
        word = ctx.triggerAmount * factor;
        ctx.CastTriggered(ctx.caster, RESURGENCE_ENERGIZE);
        word = 0;
        return ProcOutcome::Return(SPELL_AURA_PROC_OK);
    }

    /// 101033 effect 0: the value the client scales for the caster's level, taken to the rank's and the heal's share when
    /// the talent's holder carries a word; any other cast of the energize keeps the value.
    SpellHandlerOutcome<void> ResurgenceValue(EffectValueContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (int32 const* word = ResurgenceWord(ctx.caster))
        {
            ctx.value = Shaman::ResurgenceMana(ctx.value, *word);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterResurgence(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<OnProcHook>(registry, RESURGENCE_RANKS, &ResurgenceProc);
    rows += RegisterScript<EffectValueHook>(registry, RESURGENCE_ENERGIZE, &ResurgenceValue) ? 1 : 0;
    return rows;
}

int32 Shaman::ResurgenceFactor(uint32 healSpellId)
{
    switch (healSpellId)
    {
        case 331:       // Healing Wave
        case 77472:     // Greater Healing Wave
            return 1000;
        case 8004:      // Healing Surge
        case 61295:     // Riptide
        case 73685:     // Unleash Life
            return 600;
        case 1064:      // Chain Heal
            return 333;
        default:
            return 0;
    }
}

int32 Shaman::ResurgenceMana(int32 scaledValue, int32 word)
{
    if (scaledValue <= 0)
    {
        return 0;
    }
    return word > 0 ? int32(int64_t(scaledValue) * word / 100000) : scaledValue;
}
