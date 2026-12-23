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

#include "spells/classes/shared/Vengeance.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/DamageTakenHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

#include <algorithm>
#include <limits>

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    /// 93098, 84839, 93099, 84840: the four tanks' passives, each keyed by its own id (the death knight's carries the
    /// warrior's class set in the client data).
    uint32 const VENGEANCE_PASSIVES[] =
    {
        Shared::VENGEANCE_WARRIOR, Shared::VENGEANCE_PALADIN, Shared::VENGEANCE_DEATH_KNIGHT, Shared::VENGEANCE_DRUID
    };

    /// The first hit's share of itself, in percent: the notes of patch 4.3.0 and the retail 4.3.4 capture (2012-05-28:
    /// 12 gave 4, 9 gave 3). The client data holds no such number (the passive's first effect, 5, is the later hits').
    int64 const FIRST_PERCENT = 33;

    /// The share of the value at its last gain that an empty 2 second window takes off, in percent: ruling P1, the fit
    /// of the two series of the retail 4.3.4 capture (2012-05-28), 16 integers, which the shown amount rounds up.
    int64 const STEP_PERCENT = 12;

    /// The part of the base health the cap adds to the Stamina, as a divisor: a tenth (ruling P1).
    uint32 const CAP_BASE_HEALTH_DIVISOR = 10;

    /// The hundredths of a point in a point: the value keeps two decimals.
    int64 const HUNDREDTHS = 100;

    /// The most a script word holds: a sum that would pass it stays there.
    int64 const WORD_MOST = std::numeric_limits<int32>::max();

    /// `value` as a script word, held to what a word holds.
    int32 AsWord(int64 value)
    {
        return int32(std::max<int64>(std::min<int64>(value, WORD_MOST), -WORD_MOST));
    }

    /// Whether `unit` is in Bear Form (5487: the form the druid passive's text names, "while in Bear Form").
    bool InBearForm(Unit const& unit)
    {
        return unit.GetShapeshiftForm() == FORM_BEAR;
    }

    /// The percent the tank's own passive gives each later hit: the first effect of the passive he holds (all four hold
    /// 5); the warrior's when he holds none (a Vigilance that reaches a warrior with no passive).
    int32 LaterPercentOf(Unit const& tank)
    {
        uint32 spellId = Shared::VENGEANCE_WARRIOR;
        for (uint32 passive : VENGEANCE_PASSIVES)
        {
            if (tank.Auras().HasAura(passive))
            {
                spellId = passive;
                break;
            }
        }
        SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
        return spell ? spell->CalculateSimpleValue(EFFECT_INDEX_0) : 0;
    }

    /// The cap of `tank`, in hundredths of a point: his Stamina and a tenth of his base health.
    int64 CapOf(Unit const& tank)
    {
        return Shared::VengeanceCap(uint32(tank.GetStat(STAT_STAMINA)), tank.GetCreateHealth()) * HUNDREDTHS;
    }

    /// The three effects of the buff `aura` show `value` (hundredths of a point), whole part rounded up: the attack
    /// power moves and the clients are told.
    void Show(AuraHandle aura, int64 value)
    {
        int32 const shown = Shared::VengeanceShown(value);
        aura.ChangeAmount(EFFECT_INDEX_0, shown);
        aura.ChangeAmount(EFFECT_INDEX_1, shown);
        aura.ChangeAmount(EFFECT_INDEX_2, shown);
    }

    /// 93098, 84839, 93099, 84840: a hit on the tank that left damage gives him Vengeance, but one by a player (or by
    /// a unit a player owns or charms: patch 4.3.2) unless it is his own (the environmental hit), and the druid's only
    /// in Bear Form.
    Outcome VengeanceTaken(DamageTakenContext& ctx)
    {
        if (!ctx.damage)
        {
            return Outcome::Continue();                 // a fully absorbed hit gives none (the hotfix of 2011-08-16)
        }
        if (&ctx.attacker != &ctx.victim && ctx.attacker.GetCharmerOrOwnerPlayerOrPlayerItself())
        {
            return Outcome::Continue();
        }
        if (ctx.spell.ID == Shared::VENGEANCE_DRUID && !InBearForm(ctx.victim))
        {
            return Outcome::Continue();
        }
        Shared::VengeanceGain(ctx, ctx.victim, ctx.damage + ctx.absorbed);
        return Outcome::Continue();
    }

    /// 76691, its 2 second periodic dummy: the update of the value (Shared::VengeanceTicked) from the holder's words;
    /// the buff ends at a value of 0 or below (taken off as run out: its holder is in use through its own update),
    /// else the three effects show the value.
    Outcome VengeanceTick(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex != Shared::VENGEANCE_TICK_EFFECT)
        {
            return Outcome::Continue();
        }
        Shared::VengeanceWords words;
        words.value = ctx.aura.ScriptWord(Shared::VENGEANCE_VALUE_WORD);
        words.step = ctx.aura.ScriptWord(Shared::VENGEANCE_STEP_WORD);
        words.window = ctx.aura.ScriptWord(Shared::VENGEANCE_WINDOW_WORD);
        words = Shared::VengeanceTicked(words, Shared::VengeanceCap(uint32(ctx.target.GetStat(STAT_STAMINA)),
                                                                    ctx.target.GetCreateHealth()));
        if (words.value <= 0)
        {
            ctx.aura.Remove(AURA_REMOVE_BY_EXPIRE);
            return Outcome::Return();
        }
        ctx.aura.ScriptWord(Shared::VENGEANCE_VALUE_WORD) = AsWord(words.value);
        ctx.aura.ScriptWord(Shared::VENGEANCE_STEP_WORD) = AsWord(words.step);
        ctx.aura.ScriptWord(Shared::VENGEANCE_WINDOW_WORD) = AsWord(words.window);
        Show(ctx.aura, words.value);
        return Outcome::Return();
    }

    /// 76691: a dispel of the buff (it is an Enrage) casts Tranquilized at the tank, which keeps him from regaining it
    /// for 20 seconds.
    Outcome VengeanceRemoved(AuraRemoveContext& ctx)
    {
        if (ctx.mode == AURA_REMOVE_BY_DISPEL)
        {
            ctx.CastTriggeredFrom(ctx.target, ctx.target, Shared::TRANQUILIZED);
        }
        return Outcome::Continue();
    }

    /// 768: Cat Form, at the holder's real apply, takes the druid's buff off (the passive's text: "Entering Cat Form
    /// will cancel this effect").
    Outcome CatFormEntered(AuraApplyContext& ctx)
    {
        if (ctx.real)
        {
            ctx.RemoveAura(ctx.target, Shared::VENGEANCE_BUFF);
        }
        return Outcome::Continue();
    }
}

uint32 Shared::RegisterVengeance(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<DamageTakenHook>(registry, VENGEANCE_PASSIVES, &VengeanceTaken);
    rows += RegisterScript<PeriodicTickHook>(registry, VENGEANCE_BUFF, &VengeanceTick) ? 1 : 0;
    rows += RegisterScript<AuraRemoveHook>(registry, VENGEANCE_BUFF, &VengeanceRemoved) ? 1 : 0;
    rows += RegisterScript<AuraApplyHook>(registry, CAT_FORM, &CatFormEntered) ? 1 : 0;
    return rows;
}

int64 Shared::VengeanceCap(uint32 stamina, uint32 baseHealth)
{
    return int64(stamina) + int64(baseHealth / CAP_BASE_HEALTH_DIVISOR);
}

int64 Shared::VengeanceFirst(uint32 hit)
{
    return FIRST_PERCENT * int64(hit);
}

int64 Shared::VengeanceLater(uint32 hit, int32 percent)
{
    return percent > 0 ? int64(percent) * int64(hit) : 0;
}

int64 Shared::VengeanceStep(int64 value)
{
    return value > 0 ? STEP_PERCENT * value / HUNDREDTHS : 0;
}

int32 Shared::VengeanceShown(int64 value)
{
    return value > 0 ? AsWord((value + HUNDREDTHS - 1) / HUNDREDTHS) : 0;
}

Shared::VengeanceWords Shared::VengeanceTicked(VengeanceWords words, int64 cap)
{
    if (words.window > 0)
    {
        int64 const taken = VengeanceFirst(uint32(std::min<int64>(words.window, std::numeric_limits<uint32>::max())));
        words.value = std::min<int64>(cap * HUNDREDTHS, std::max(words.value, taken));
        words.step = VengeanceStep(words.value);
        words.window = 0;
    }
    else
    {
        // a step of 0 would never end the buff: it takes at least the least amount a value shows
        words.value -= std::max<int64>(words.step, 1);
    }
    return words;
}

void Shared::VengeanceGain(DamageTakenContext& ctx, Unit& tank, uint32 hit)
{
    if (!hit || !tank.IsAlive() || tank.Auras().HasAura(TRANQUILIZED))
    {
        return;
    }

    SpellAuraHolder* holder = tank.Auras().GetSpellAuraHolder(VENGEANCE_BUFF, tank.GetObjectGuid());
    if (holder)
    {
        // the value gains the later hit at once and shows it at the next update, with the hit in the window
        AuraHandle aura(*holder);
        int32& value = aura.ScriptWord(VENGEANCE_VALUE_WORD);
        int32& window = aura.ScriptWord(VENGEANCE_WINDOW_WORD);
        value = AsWord(int64(value) + VengeanceLater(hit, LaterPercentOf(tank)));
        window = AsWord(int64(window) + int64(hit));
        return;
    }

    int64 const value = std::min<int64>(CapOf(tank), VengeanceFirst(hit));
    int32 const shown = VengeanceShown(value);
    if (shown <= 0)
    {
        return;
    }
    int32 const basePoints[MAX_EFFECT_INDEX] = { shown, shown, shown };
    ctx.CastTriggeredFrom(tank, tank, VENGEANCE_BUFF, basePoints);

    // the holder the cast made starts with empty words: it takes the value, its step and an empty window
    holder = tank.Auras().GetSpellAuraHolder(VENGEANCE_BUFF, tank.GetObjectGuid());
    if (holder)
    {
        AuraHandle aura(*holder);
        aura.ScriptWord(VENGEANCE_VALUE_WORD) = AsWord(value);
        aura.ScriptWord(VENGEANCE_STEP_WORD) = AsWord(VengeanceStep(value));
        aura.ScriptWord(VENGEANCE_WINDOW_WORD) = 0;
    }
}
