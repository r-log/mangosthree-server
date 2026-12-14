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

#include "spells/classes/warrior/arms/SuddenDeath.h"
#include "spells/classes/warrior/arms/ColossusSmash.h"
#include "spells/classes/warrior/arms/GlyphOfHeroicThrow.h"
#include "spells/classes/warrior/arms/Retaliation.h"
#include "spells/classes/warrior/fury/Execute.h"
#include "spells/classes/warrior/fury/Slam.h"
#include "spells/data/SpellMgr.h"
#include "combat/ForcedProcRoll.h"
#include "entities/Unit.h"
#include "DBCStores.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    uint32 const SUDDEN_DEATH_RANKS[] = { Warrior::SUDDEN_DEATH_RANK_1, Warrior::SUDDEN_DEATH_RANK_2 };

    /// 29723, 29725, the check-proc row: the aura's class mask would let only a white swing through, so the row
    /// decides: the event reaches the proc (which skips the class-mask test) unless it is one of the spells the retail
    /// sniff shows never starting it.
    SpellHandlerOutcome<bool> SuddenDeathCheckProc(CheckProcContext& ctx)
    {
        return SpellHandlerOutcome<bool>::Return(Warrior::SuddenDeathProcsFrom(ctx.procSpell ? ctx.procSpell->ID : 0));
    }

    /// 29723, 29725, the proc of the first effect: Colossus Smash's cooldown ends whole (its recovery time in the
    /// client data, taken off what the store holds). The proc goes on: the handler casts the buff.
    ProcOutcome SuddenDeathProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        SpellEntry const* smash = sSpellStore.LookupEntry(Warrior::COLOSSUS_SMASH);
        if (smash)
        {
            ctx.ShortenCooldown(Warrior::COLOSSUS_SMASH, smash->GetRecoveryTime());
        }
        return ProcOutcome::Continue();
    }

    /// 52437, once the buff is cast: a warrior who wears the T10 piece (70847) casts Extra Charge! (70849) at himself
    /// with the chance of the piece's first effect, a percent, rolled through the proc seam.
    SpellHandlerOutcome<void> SuddenDeathBuffAfterCast(AfterCastContext& ctx)
    {
        SpellAuraHolder* const piece = ctx.caster.GetSpellAuraHolder(Warrior::T10_MELEE_4P_BONUS);
        if (piece)
        {
            float const chance = float(AuraHandle(*piece).Amount(EFFECT_INDEX_0));
            if (Combat::ProcChanceLands(ctx.caster.GetObjectGuid(), Warrior::T10_MELEE_4P_BONUS, chance))
            {
                ctx.CastTriggered(ctx.caster, Warrior::EXTRA_CHARGE);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterSuddenDeath(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterRanks<CheckProcHook>(registry, SUDDEN_DEATH_RANKS, &SuddenDeathCheckProc);
    rows += RegisterRanks<OnProcHook>(registry, SUDDEN_DEATH_RANKS, &SuddenDeathProc);
    rows += RegisterScript<AfterCastHook>(registry, SUDDEN_DEATH_BUFF, &SuddenDeathBuffAfterCast) ? 1 : 0;
    return rows;
}

bool Warrior::SuddenDeathProcsFrom(uint32 spellId)
{
    return spellId != HEROIC_THROW && spellId != EXECUTE && spellId != SLAM_HIT && spellId != RETALIATION_STRIKE;
}

int32 Warrior::SuddenDeathKeptRage(Unit const& caster)
{
    int32 kept = 0;
    for (uint32 const rank : SUDDEN_DEATH_RANKS)
    {
        SpellEntry const* spell = caster.HasAura(rank) ? sSpellStore.LookupEntry(rank) : NULL;
        SpellEffectEntry const* effect = spell ? spell->GetSpellEffect(EFFECT_INDEX_0) : NULL;
        if (effect && effect->EffectBasePoints > kept / 10)
        {
            kept = effect->EffectBasePoints * 10;
        }
    }
    return kept;
}
