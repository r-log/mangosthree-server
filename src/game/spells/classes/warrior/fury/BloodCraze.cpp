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

#include "spells/classes/warrior/fury/BloodCraze.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellModMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"

namespace
{
    /// 16488, 16490, 16491: the buffs of the three ranks (1%, 2% and 3% of his maximum health in all).
    uint32 const BLOOD_CRAZE_BUFFS[] = { Warrior::BLOOD_CRAZE_BUFF_RANK_1, Warrior::BLOOD_CRAZE_BUFF_RANK_2,
                                         Warrior::BLOOD_CRAZE_BUFF };

    /// The effect of each buff that heals (aura 20, a percent of the maximum health every 1000 ms).
    SpellEffectIndex const HEAL_EFFECT = EFFECT_INDEX_0;

    /// The ticks the buff makes: its duration over its heal effect's period; 0 when it has no period.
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

    /// 16488, 16490, 16491, their heal tick: the amount of one tick is the effect's points, halved, as a percent of his
    /// maximum health over the buff's ticks (the text's 0.6% a second, where the aura alone would heal the whole 6% a
    /// tick), then the caster's DoT operation once (Field Dressing's +20%). The buff has no SpellCategories row in the
    /// 15595 data (2463 is missing), so its damage class is none and SpellHealingBonusDone returns before its own DoT
    /// step (UnitCombatBonus.cpp, the class-none return); nothing else applies the operation, so it is applied here,
    /// once. The healing he receives (Field Dressing's own effect 0, 6%) still comes at the tick.
    SpellHandlerOutcome<void> BloodCrazeHeal(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex != HEAL_EFFECT)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        ctx.amount = uint32(Warrior::BloodCrazeTick(ctx.target.GetMaxHealth(), ctx.aura.Amount(HEAL_EFFECT),
                                                    BuffTicks(ctx.spell)));
        if (ctx.caster)
        {
            if (SpellModMgr* mods = ctx.caster->GetSpellMods())
            {
                mods->ApplySpellMod(ctx.spell.ID, SPELLMOD_DOT, ctx.amount);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterBloodCraze(SpellHandlerRegistry& registry)
{
    return RegisterRanks<PeriodicTickHook>(registry, BLOOD_CRAZE_BUFFS, &BloodCrazeHeal);
}

int32 Warrior::BloodCrazeTick(uint32 maxHealth, int32 percent, uint32 ticks)
{
    if (percent <= 0 || !ticks)
    {
        return 0;
    }
    return int32(uint64(maxHealth) * uint64(percent) / (uint64(100) * BLOOD_CRAZE_HALVING * ticks));
}
