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

#include "spells/classes/warrior/arms/SecondWind.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellModMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/hooks/Register.h"

namespace
{
    typedef SpellHandlerOutcome<SpellAuraProcResult> ProcOutcome;

    /// 29834, 29838: the ranks of Second Wind; 42770: the aura Dragonflayer Ironhelm (creatures 23961, 30747) holds in
    /// the world database, whose text reads "Whenever you are struck by a Stun or Immobilize effect you will regenerate
    /// $42771o2% of your total health over $42771d." and which casts 42771; master answered it by the icon the ranks
    /// share, so it keeps its pair by id. 42771 is a percent heal (OBS_MOD_HEALTH) and has no amount row.
    uint32 const SECOND_WIND_RANKS[] = { 29834, 29838, 42770 };

    /// 29841, 29842: the buffs the ranks cast.
    uint32 const SECOND_WIND_BUFFS[] = { 29841, 29842 };

    /// The effect of the buffs that heals (aura 8, 2 or 5 percent every 2000 ms); the first one gives the rage.
    SpellEffectIndex const HEAL_EFFECT = EFFECT_INDEX_1;

    /// The ticks a buff's heal makes: its duration over its heal effect's period; 0 when it has no period.
    uint32 BuffTicks(SpellEntry const& buff)
    {
        SpellEffectEntry const* effect = buff.GetSpellEffect(HEAL_EFFECT);
        int32 const duration = GetSpellDuration(&buff);
        if (!effect || !effect->EffectAuraPeriod || duration <= 0)
        {
            return 0;
        }
        return uint32(duration) / effect->EffectAuraPeriod;
    }

    /// 29834, 29838, 42770, their first effect: a spell that hit or crit him with a stun or an immobilize in its effects,
    /// cast by another unit, casts the rank's buff on him. A white swing, a miss, his own spell (a mace's stun he put on
    /// himself) and a spell with neither mechanic fail the proc.
    ProcOutcome SecondWindProc(OnProcContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_0)
        {
            return ProcOutcome::Continue();
        }
        if (!ctx.procSpell || !(ctx.procEx & (PROC_EX_NORMAL_HIT | PROC_EX_CRITICAL_HIT)) || ctx.victim == &ctx.caster)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        if (!Warrior::SecondWindAnswers(GetAllSpellMechanicMask(ctx.procSpell)))
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        uint32 const buff = Warrior::SecondWindBuff(ctx.spell.ID);
        if (!buff)
        {
            return ProcOutcome::Return(SPELL_AURA_PROC_FAILED);
        }
        return ProcOutcome::Return(ctx.CastTriggered(ctx.caster, buff) ? SPELL_AURA_PROC_OK : SPELL_AURA_PROC_FAILED);
    }

    /// 29841, 29842, their heal effect: the amount of one tick is the effect's percent of his maximum health over the
    /// buff's ticks, where the effect holds the flat 5 it held in the client's earlier data, then the caster's DoT
    /// operation once (Field Dressing's +20%). The two buffs have no SpellCategories row in the 15595 data (5409 and
    /// 5410 are missing), so their damage class is none and SpellHealingBonusDone returns before its own DoT step
    /// (UnitCombatBonus.cpp, the class-none return); nothing else applies the operation, so it is applied here, once.
    /// The healing he receives (Field Dressing's own effect 0, 6%) still comes at the tick.
    SpellHandlerOutcome<void> SecondWindAmount(AuraAmountContext& ctx)
    {
        if (ctx.effIndex == HEAL_EFFECT)
        {
            ctx.amount = Warrior::SecondWindTick(ctx.target.GetMaxHealth(), ctx.amount, BuffTicks(ctx.spell));
            if (ctx.caster)
            {
                if (SpellModMgr* mods = ctx.caster->GetSpellMods())
                {
                    mods->ApplySpellMod(ctx.spell.ID, SPELLMOD_DOT, ctx.amount);
                }
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterSecondWind(SpellHandlerRegistry& registry)
{
    return RegisterRanks<OnProcHook>(registry, SECOND_WIND_RANKS, &SecondWindProc) +
           RegisterRanks<AuraAmountHook>(registry, SECOND_WIND_BUFFS, &SecondWindAmount);
}

uint32 Warrior::SecondWindBuff(uint32 rankSpellId)
{
    switch (rankSpellId)
    {
        case 29834: return 29841;
        case 29838: return 29842;
        case 42770: return 42771;
        default:    return 0;
    }
}

bool Warrior::SecondWindAnswers(uint32 mechanicMask)
{
    return (mechanicMask & IMMUNE_TO_ROOT_AND_STUN_MASK) != 0;
}

int32 Warrior::SecondWindTick(uint32 maxHealth, int32 percent, uint32 ticks)
{
    if (percent <= 0 || !ticks)
    {
        return 0;
    }
    return int32(uint64(maxHealth) * uint64(percent) / (uint64(100) * ticks));
}
