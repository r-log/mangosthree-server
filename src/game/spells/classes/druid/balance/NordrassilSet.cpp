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

#include "spells/classes/druid/balance/NordrassilSet.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"
#include "spells/hooks/AuraRemoveHook.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/Register.h"

#include <algorithm>
#include <iterator>

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    /// Feral Regrowth Bonus and the buff it gives; Moonkin Regrowth Bonus and the buff it gives.
    uint32 const FERAL_BONUS = 37315;
    uint32 const FERAL_BUFF = 37316;
    uint32 const MOONKIN_BONUS = 37324;
    uint32 const MOONKIN_BUFF = 37325;

    /// Starfire Bonus: its effect 0 is the percent.
    uint32 const STARFIRE_BONUS = 37327;
    uint32 const STARFIRE = 2912;

    /// Moonfire, Sunfire and Insect Swarm.
    uint32 const DAMAGE_OVER_TIME[] = { 8921, 93402, 5570 };

    Outcome StarfireDone(DamageDoneContext& ctx)
    {
        SpellEntry const* bonus = ctx.caster.Auras().HasAura(STARFIRE_BONUS) ?
                                  sSpellStore.LookupEntry(STARFIRE_BONUS) : NULL;
        if (bonus && std::any_of(std::begin(DAMAGE_OVER_TIME), std::end(DAMAGE_OVER_TIME),
                                 [&ctx](uint32 spellId) { return ctx.victim.Auras().HasAura(spellId); }))
        {
            int32 const percent = ctx.caster.Combat().CalculateSpellDamage(&ctx.victim, bonus, EFFECT_INDEX_0);
            ctx.doneTotalMod *= (100.0f + percent) / 100.0f;
        }
        return Outcome::Continue();
    }
}

void Druid::NordrassilOnLeave(AuraRemoveContext& ctx, ShapeshiftForm form)
{
    if ((form == FORM_CAT || form == FORM_BEAR) && ctx.target.Auras().HasAura(FERAL_BONUS))
    {
        ctx.CastTriggered(ctx.target, FERAL_BUFF);
    }
    else if (form == FORM_MOONKIN && ctx.target.Auras().HasAura(MOONKIN_BONUS))
    {
        ctx.CastTriggered(ctx.target, MOONKIN_BUFF);
    }
}

uint32 Druid::RegisterNordrassilSet(SpellHandlerRegistry& registry)
{
    return RegisterScript<DamageDoneHook>(registry, STARFIRE, &StarfireDone) ? 1 : 0;
}
