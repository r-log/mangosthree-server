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

/**
 * @file Readiness.cpp
 * @brief Readiness: the hunter's cooldowns end.
 */

#include "spells/classes/hunter/marksmanship/Readiness.h"
#include "spells/classes/hunter/Hunter.h"
#include "data/dbc/DBCStores.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/Register.h"

namespace
{
    constexpr uint32 READINESS = 23989;
    constexpr uint32 BESTIAL_WRATH = 19574;

    bool ReadinessPicks(SpellEntry const& spell)
    {
        return Hunter::ReadinessResets(spell.ID, spell.GetSpellFamilyName(), GetSpellRecoveryTime(&spell));
    }

    SpellHandlerOutcome<void> EndCooldowns(DummyEffectContext& ctx)
    {
        ctx.EndCooldownsWhere(&ReadinessPicks);
        return SpellHandlerOutcome<void>::Return();
    }
}

bool Hunter::ReadinessResets(uint32 spellId, uint32 family, uint32 recoveryMs)
{
    return family == SPELLFAMILY_HUNTER && recoveryMs > 0 && spellId != READINESS && spellId != BESTIAL_WRATH;
}

uint32 Hunter::RegisterReadiness(SpellHandlerRegistry& registry)
{
    return RegisterScript<DummyEffectHook>(registry, READINESS, &EndCooldowns) ? 1 : 0;
}
