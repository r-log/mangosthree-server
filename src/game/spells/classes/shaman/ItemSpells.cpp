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

#include "spells/classes/shaman/ItemSpells.h"
#include "entities/Unit.h"

namespace
{
    /// Lightning Shield, Lightning Shield's set spell (28820) and Totemic Mastery's set spell (38443) with the aura it
    /// casts (38437).
    uint32 const LIGHTNING_SHIELD = 324;
    uint32 const LIGHTNING_SHIELD_SET = 28820;
    uint32 const TOTEMIC_MASTERY_SET = 38443;
    uint32 const TOTEMIC_MASTERY = 38437;

    /// Stormstrike (17364), the old Skyshatter set's bonus (38432, an override-class-scripts aura on Stormstrike) and
    /// the Agility buff it gives (38430).
    uint32 const STORMSTRIKE = 17364;
    uint32 const STORMSTRIKE_SET = 38432;
    uint32 const STORMSTRIKE_SET_BUFF = 38430;

    /// 28820: the tick takes the aura off its holder when he holds no Lightning Shield.
    SpellHandlerOutcome<void> LightningShieldSetTick(PeriodicTickContext& ctx)
    {
        if (!Shaman::LightningShieldSetKeeps(ctx.target.HasAura(LIGHTNING_SHIELD)))
        {
            ctx.target.RemoveAurasDueToSpell(LIGHTNING_SHIELD_SET);
        }
        return SpellHandlerOutcome<void>::Return();
    }

    /// 38443: the tick casts 38437 at its holder, triggered by the aura, while all four totem slots are used, and takes it
    /// off him otherwise.
    SpellHandlerOutcome<void> TotemicMasterySetTick(PeriodicTickContext& ctx)
    {
        if (Shaman::TotemicMasteryCasts(ctx.target.IsAllTotemSlotsUsed()))
        {
            ctx.CastTriggeredByAura(ctx.target, TOTEMIC_MASTERY);
        }
        else
        {
            ctx.target.RemoveAurasDueToSpell(TOTEMIC_MASTERY);
        }
        return SpellHandlerOutcome<void>::Return();
    }

    /// 17364: a Stormstrike cast gives its caster the set's Agility buff while he holds the set bonus.
    SpellHandlerOutcome<void> StormstrikeSetBuff(AfterCastContext& ctx)
    {
        if (Shaman::StormstrikeSetBuffs(ctx.caster.HasAura(STORMSTRIKE_SET)))
        {
            ctx.CastTriggered(ctx.caster, STORMSTRIKE_SET_BUFF);
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterItemSpells(SpellHandlerRegistry& registry)
{
    uint32 rows = 0;
    rows += RegisterScript<PeriodicTickHook>(registry, LIGHTNING_SHIELD_SET, &LightningShieldSetTick) ? 1 : 0;
    rows += RegisterScript<PeriodicTickHook>(registry, TOTEMIC_MASTERY_SET, &TotemicMasterySetTick) ? 1 : 0;
    rows += RegisterScript<AfterCastHook>(registry, STORMSTRIKE, &StormstrikeSetBuff) ? 1 : 0;
    return rows;
}

bool Shaman::LightningShieldSetKeeps(bool holdsLightningShield)
{
    return holdsLightningShield;
}

bool Shaman::TotemicMasteryCasts(bool allTotemSlotsUsed)
{
    return allTotemSlotsUsed;
}

bool Shaman::StormstrikeSetBuffs(bool holdsSetBonus)
{
    return holdsSetBonus;
}
