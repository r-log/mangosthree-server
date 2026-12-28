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

#include "spells/auras/RaidEffects.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/tables/StackingTables.h"

#include <cmath>
#include <functional>

void Spells::StepRaidEffect(Aura const& aura, float amount, bool apply, std::function<void(float, bool)> const& step)
{
    uint32 const group = Spells::RaidEffectGroup(aura.GetId());
    if (!group)
    {
        step(amount, apply);
        return;
    }

    // the strongest of the group's other auras of this type that are on the unit now; 0 for none. One listed but taken
    // off (all of a unit's auras are, and put back, when its stats are reckoned anew) gave its place up already
    float other = 0.0f;
    for (Aura* listed : aura.GetTarget()->Auras().GetAurasByType(aura.GetModifier()->m_auraname))
    {
        if (listed != &aura && listed->IsApplied() && Spells::RaidEffectGroup(listed->GetId()) == group &&
            std::fabs(listed->ExactAmount()) > std::fabs(other))
        {
            other = listed->ExactAmount();
        }
    }

    float const with = std::fabs(amount) > std::fabs(other) ? amount : other;
    float const before = apply ? other : with;
    float const after = apply ? with : other;
    if (before == after)
    {
        return;
    }
    if (before != 0.0f)
    {
        step(before, false);
    }
    if (after != 0.0f)
    {
        step(after, true);
    }
}
