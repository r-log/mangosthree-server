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

#include "spells/classes/warrior/protection/StanceMastery.h"
#include "entities/unit/Unit.h"
#include "data/dbc/DBCStores.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/Register.h"

#include <cstddef>

namespace
{
    uint32 const BATTLE_STANCE = 2457;
    uint32 const DEFENSIVE_STANCE = 71;
    uint32 const BERSERKER_STANCE = 2458;

    uint32 const STANCE_MASTERY = 12678;
    uint32 const TACTICAL_MASTERY_RANK_1 = 12295;
    uint32 const TACTICAL_MASTERY_RANK_2 = 12676;

    uint32 const STANCES[] = { BATTLE_STANCE, DEFENSIVE_STANCE, BERSERKER_STANCE };

    /// The rage points of effect 0 of `spellId` in the client's data, in whole rage; 0 when the store lacks the spell.
    uint32 RagePoints(uint32 spellId)
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
        int32 const points = spell ? spell->CalculateSimpleValue(EFFECT_INDEX_0) : 0;
        return points > 0 ? uint32(points) : 0;
    }

    /// 2457, 71, 2458: a stance's holder is on the warrior: the rage he holds above what his masteries keep is set to
    /// it. Nothing at the call before the stacking checks.
    SpellHandlerOutcome<void> StanceApplied(AuraApplyContext& ctx)
    {
        if (!ctx.real)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        uint32 const rage = ctx.target.GetPower(POWER_RAGE);
        uint32 const kept = Warrior::StanceRageKept(rage, Warrior::StanceRageCap(ctx.target));
        if (kept != rage)
        {
            ctx.target.SetPower(POWER_RAGE, int32(kept));
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Warrior::RegisterStanceMastery(SpellHandlerRegistry& registry)
{
    return RegisterRanks<AuraApplyHook>(registry, STANCES, &StanceApplied);
}

uint32 Warrior::StanceRageCap(bool stanceMastery, uint32 tacticalMasteryRank)
{
    uint32 rage = stanceMastery ? RagePoints(STANCE_MASTERY) : 0;
    if (tacticalMasteryRank >= 2)
    {
        rage += RagePoints(TACTICAL_MASTERY_RANK_2);
    }
    else if (tacticalMasteryRank == 1)
    {
        rage += RagePoints(TACTICAL_MASTERY_RANK_1);
    }
    return rage * 10;
}

uint32 Warrior::StanceRageCap(Unit const& warrior)
{
    uint32 const tactical = warrior.HasSpell(TACTICAL_MASTERY_RANK_2) ? 2 : (warrior.HasSpell(TACTICAL_MASTERY_RANK_1) ? 1 : 0);
    return StanceRageCap(warrior.HasSpell(STANCE_MASTERY), tactical);
}

uint32 Warrior::StanceRageKept(uint32 rage, uint32 cap)
{
    return rage > cap ? cap : rage;
}
