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

#include "spells/classes/shaman/restoration/EarthlivingWeapon.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "Utilities/Util.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

#include <cstdint>

namespace
{
    /// Earthliving Weapon (Passive) (52007): the equip spell of the imbue's enchantment (3345); its proc triggers
    /// Earthliving (51945) on the healed unit.
    uint32 const EARTHLIVING_PASSIVE = 52007;

    /// The spells of his heals the row names, and the percent of the proc's chance each keeps.
    uint32 const HEALING_WAVE = 331;
    uint32 const HEALING_SURGE = 8004;
    uint32 const GREATER_HEALING_WAVE = 77472;
    uint32 const RIPTIDE = 61295;
    uint32 const CHAIN_HEAL = 1064;
    uint32 const HEALING_RAIN = 73921;
    uint32 const UNLEASH_LIFE = 73685;

    /// Blessing of the Eternals, the best rank first: effect 1 holds the bonus percent (40, 80).
    uint32 const ETERNALS_RANKS_BEST_FIRST[] = { 51555, 51554 };

    /// Patch 4.0.3a: "Earthliving Weapon now only has 25% of its full chance to proc from a single hop of Chain Heal."
    uint32 const REDUCED_SHARE = 25;

    /// The bonus percent Blessing of the Eternals gives a heal that lands on the event's victim: the best held rank's
    /// effect 1 when the healed unit is below 35 percent of its health, else 0. The heal's procs run before the heal is
    /// dealt (SpellHit.cpp: ProcDamageAndSpell, then DealHeal), so the health read here is the health the heal meets.
    int32 EternalsBonus(CheckProcContext const& ctx)
    {
        if (!ctx.victim)
        {
            return 0;
        }
        if (!Shaman::BelowEternalsThreshold(ctx.victim->GetHealth(), ctx.victim->GetMaxHealth()))
        {
            return 0;
        }
        for (uint32 rankId : ETERNALS_RANKS_BEST_FIRST)
        {
            if (!ctx.owner.Auras().HasAura(rankId))
            {
                continue;
            }
            SpellEntry const* rank = sSpellStore.LookupEntry(rankId);
            return rank ? rank->CalculateSimpleValue(EFFECT_INDEX_1) : 0;
        }
        return 0;
    }

    /// 52007: the aura's own chance is 100 percent in the database, so the roll is the row's: a heal that keeps no share
    /// is dropped without a roll, and any other rolls (20 percent plus Blessing of the Eternals' bonus) x its share. An
    /// event with no spell has no heal and is dropped, and so is a cast-end event and a heal of 0 (the engine refuses both
    /// later), before any roll: each heal draws the seeded stream once, only where a share is above 0.
    SpellHandlerOutcome<bool> EarthlivingCheckProc(CheckProcContext& ctx)
    {
        if (!ctx.procSpell || (ctx.procEx & PROC_EX_CAST_END) != 0 || ctx.damage == 0 || Shaman::EarthlivingShare(ctx.procSpell->ID) == 0
            || !Shaman::EarthlivingKeeps(ctx.procSpell->ID, EternalsBonus(ctx), &roll_chance_f))
        {
            return SpellHandlerOutcome<bool>::Return(false);
        }
        return SpellHandlerOutcome<bool>::Continue();
    }
}

uint32 Shaman::RegisterEarthlivingWeapon(SpellHandlerRegistry& registry)
{
    return RegisterScript<CheckProcHook>(registry, EARTHLIVING_PASSIVE, &EarthlivingCheckProc) ? 1 : 0;
}

uint32 Shaman::EarthlivingShare(uint32 healSpellId)
{
    switch (healSpellId)
    {
        case HEALING_WAVE:
        case HEALING_SURGE:
        case GREATER_HEALING_WAVE:
        case RIPTIDE:
        case UNLEASH_LIFE:
            return 100;
        case CHAIN_HEAL:
        case HEALING_RAIN:
            return REDUCED_SHARE;
        default:
            return 0;
    }
}

float Shaman::EarthlivingChance(float baseChance, int32 eternals, uint32 share)
{
    float const percent = baseChance + float(eternals);
    return percent > 0.0f ? percent * float(share) / 100.0f : 0.0f;
}

bool Shaman::BelowEternalsThreshold(uint32 health, uint32 maxHealth)
{
    // "an ally who is below 35% of total health" (Blessing of the Eternals' text)
    uint32 const THRESHOLD_PERCENT = 35;
    return maxHealth != 0 && uint64_t(health) * 100 < uint64_t(maxHealth) * THRESHOLD_PERCENT;
}
