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

#include "spells/classes/warrior/fury/VictoryRush.h"
#include "spells/classes/warrior/protection/ImpendingVictory.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// 84572, 84571, 84570: the ranks of War Academy, the highest first.
    uint32 const WAR_ACADEMY_RANKS[] = { 84572, 84571, 84570 };

    /// The percent the caster's War Academy rank adds to Victory Rush: its first effect's points in the client's data
    /// (5, 10, 15); 0 when he holds no rank.
    int32 WarAcademyPercent(Unit const& caster)
    {
        for (uint32 rank : WAR_ACADEMY_RANKS)
        {
            if (caster.Auras().HasAura(rank))
            {
                SpellEntry const* spell = sSpellStore.LookupEntry(rank);
                int32 const percent = spell ? spell->CalculateSimpleValue(EFFECT_INDEX_0) : 0;
                return percent > 0 ? percent : 0;
            }
        }
        return 0;
    }

    /// 80129, 80128: the ranks of Impending Victory, the highest first.
    uint32 const IMPENDING_VICTORY_RANKS[] = { Warrior::IMPENDING_VICTORY_RANK_2, Warrior::IMPENDING_VICTORY_RANK_1 };

    /// The percent of his health the caster's Impending Victory rank lets Victory Rush heal: its first effect's points
    /// in the client's data (5); 0 when he holds no rank.
    int32 ImpendingVictoryPercent(Unit const& caster)
    {
        for (uint32 rank : IMPENDING_VICTORY_RANKS)
        {
            if (caster.Auras().HasAura(rank))
            {
                SpellEntry const* spell = sSpellStore.LookupEntry(rank);
                int32 const percent = spell ? spell->CalculateSimpleValue(EFFECT_INDEX_0) : 0;
                return percent > 0 ? percent : 0;
            }
        }
        return 0;
    }

    /// The effect of Victory Rush (34428) that heals the caster, a percent of his maximum health.
    SpellEffectIndex const HEAL_EFFECT = EFFECT_INDEX_2;

    /// 34428 (Victory Rush), its first effect: the value is the spell's percent of the caster's attack power, raised by
    /// his War Academy rank's percent (the data's mask for it does not reach Victory Rush), and he loses the aura state
    /// the cast needs. Its third effect, the heal: while he holds the Victorious that talent casts (82368) and not the
    /// one a kill gives (32216), the value the engine hands the row (the spell's 20, 30 with Glyph of Victory Rush,
    /// which the engine has applied) is scaled to Impending Victory's percent (5, 7 with the glyph); else the spell's
    /// own.
    SpellHandlerOutcome<void> VictoryRushEffect(EffectValueContext& ctx)
    {
        if (ctx.effIndex == EFFECT_INDEX_0)
        {
            ctx.value = Warrior::WarAcademyValue(
                Warrior::VictoryRushValue(ctx.value, ctx.caster.GetTotalAttackPowerValue(BASE_ATTACK)),
                WarAcademyPercent(ctx.caster));
            ctx.caster.Auras().ModifyAuraState(AURA_STATE_WARRIOR_VICTORY_RUSH, false);
        }
        else if (ctx.effIndex == HEAL_EFFECT)
        {
            ctx.value = Warrior::VictoryRushHealPercent(ctx.value, ctx.spell.CalculateSimpleValue(HEAL_EFFECT),
                                                        ctx.caster.Auras().HasAura(Warrior::IMPENDING_VICTORIOUS),
                                                        ctx.caster.Auras().HasAura(Warrior::VICTORIOUS),
                                                        ImpendingVictoryPercent(ctx.caster));
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// Whether the caster's Victorious (32216) was put on in this cast, by its killing blow: its remaining time still
    /// equals its full length. This is exact because a holder's timer runs only in the world's ticks and no tick runs
    /// inside an instant cast, so a holder that was on when the cast began has already lost time to the ticks since it
    /// was put on, and one put on inside the cast has lost none. The one limit: a kill by another swing in the same
    /// server tick, just before the cast, leaves a holder that has not ticked either, and the row then keeps it.
    bool FreshVictorious(Unit const& caster)
    {
        SpellAuraHolder* const holder = caster.Auras().GetSpellAuraHolder(Warrior::VICTORIOUS);
        if (!holder)
        {
            return false;
        }
        AuraHandle const handle(*holder);
        return handle.Duration() >= handle.MaxDuration();
    }

    /// 34428, once the cast is over: the Victorious buffs the cast used end, whether or not the strike landed. The
    /// retail 4.3.4 sniff (build 15595, 2012-05-28) shows the caster's 32216 slot cleared within 0 to 405 ms after each
    /// of its 14 Victory Rush casts. The heal read them when it was valued, which is before the cast is finished.
    /// Impending Victory's (82368) always ends: Victory Rush never gives it. The kill's (32216) ends unless this cast's
    /// own killing blow has just given a fresh one, which `FreshVictorious` tells apart: the cast's hit runs inside the
    /// cast and the kill's proc casts the new 32216 before this row, so taking it off too would leave a warrior who
    /// has just killed with Victory Rush without the buff the kill earned (master leaves it, as does the 4.3.4 text:
    /// "within 20 sec after you kill an enemy that yields experience or honor").
    SpellHandlerOutcome<void> VictoryRushAfterCast(AfterCastContext& ctx)
    {
        if (!FreshVictorious(ctx.caster))
        {
            ctx.caster.Auras().RemoveAurasDueToSpell(Warrior::VICTORIOUS);
        }
        ctx.caster.Auras().RemoveAurasDueToSpell(Warrior::IMPENDING_VICTORIOUS);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterVictoryRush(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<EffectValueHook>(registry, VICTORY_RUSH, &VictoryRushEffect) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, VICTORY_RUSH, &VictoryRushAfterCast) ? 1 : 0;
    return rows;
}

int32 Warrior::VictoryRushValue(int32 percent, float attackPower)
{
    return int32(percent * attackPower / 100);
}

int32 Warrior::WarAcademyValue(int32 value, int32 percent)
{
    return int32(int64(value) * (100 + percent) / 100);
}

int32 Warrior::VictoryRushHealPercent(int32 value, int32 own, bool impendingHeld, bool victoriousHeld,
                                      int32 impendingPercent)
{
    if (!impendingHeld || victoriousHeld || impendingPercent <= 0 || own <= 0)
    {
        return value;
    }
    return int32(int64(value) * impendingPercent / own);
}
