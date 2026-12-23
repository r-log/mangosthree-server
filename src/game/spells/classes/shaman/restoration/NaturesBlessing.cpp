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

#include "spells/classes/shaman/restoration/NaturesBlessing.h"
#include "spells/data/SpellMgr.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/UnitAuras.h"

namespace
{
    /// Nature's Blessing, the better rank first: effect 0 holds the percent (18, 12, 6).
    uint32 const NATURES_BLESSING_RANKS[] = { 30869, 30868, 30867 };

    /// Earth Shield: the aura the heals read on their target.
    uint32 const EARTH_SHIELD = 974;

    /// The heals the 4.3 theorycraft's table gives Nature's Blessing, but Chain Heal's (ChainHeal.cpp): Healing Wave,
    /// Healing Surge, Riptide's direct heal and its periodic heal (61295 is both), Unleash Life and Greater Healing
    /// Wave.
    uint32 const BLESSED_HEALS[] = { 331, 8004, 61295, 73685, 77472 };

    /// The done row of each blessed heal: the heal's multiplier grows by the talent's percent when its target holds
    /// the shaman's Earth Shield.
    SpellHandlerOutcome<void> BlessedHeal(DamageDoneContext& ctx)
    {
        ctx.doneTotalMod *= Shaman::NaturesBlessingMultiplier(ctx.caster, ctx.victim);
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Shaman::RegisterNaturesBlessing(SpellHandlerRegistry& registry)
{
    return RegisterRanks<DamageDoneHook>(registry, BLESSED_HEALS, &BlessedHeal);
}

float Shaman::NaturesBlessingMultiplier(int32 rankPercent, bool shielded)
{
    return shielded && rankPercent > 0 ? (100.0f + rankPercent) / 100.0f : 1.0f;
}

float Shaman::NaturesBlessingMultiplier(Unit const& caster, Unit const& victim)
{
    int32 percent = 0;
    for (uint32 rank : NATURES_BLESSING_RANKS)
    {
        if (SpellAuraHolder* holder = caster.Auras().GetSpellAuraHolder(rank))
        {
            percent = AuraHandle(*holder).Amount(EFFECT_INDEX_0);
            break;
        }
    }
    bool const shielded = percent > 0 && victim.Auras().GetSpellAuraHolder(EARTH_SHIELD, caster.GetObjectGuid()) != NULL;
    return NaturesBlessingMultiplier(percent, shielded);
}
