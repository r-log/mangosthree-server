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
 * @file ImprovedMendPet.cpp
 * @brief Improved Mend Pet: a tick of Mend Pet may take an effect off the pet. The talent's own aura is a dummy and
 * procs nothing.
 */

#include "spells/classes/hunter/beast_mastery/ImprovedMendPet.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "spells/classes/hunter/Hunter.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"
#include "Utilities/Util.h"

#include <functional>

namespace
{
    uint32 const MEND_PET = 136;
    uint32 const MEND_PET_CLEANSE = 24406;              ///< one curse, disease, poison or magic effect off the pet

    SpellHandlerOutcome<void> Cleanse(PeriodicTickContext& ctx)
    {
        if (ctx.caster)
        {
            int32 const chance = Hunter::HeldRankAmount(*ctx.caster, { 19573, 19572 }, EFFECT_INDEX_0);
            if (Hunter::MendPetCleanses(chance, [](int32 percent) { return roll_chance_i(percent); }))
            {
                ctx.CastTriggeredByAura(ctx.target, MEND_PET_CLEANSE);
            }
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

bool Hunter::MendPetCleanses(int32 chance, std::function<bool(int32)> const& roll)
{
    return chance > 0 && roll(chance);
}

uint32 Hunter::RegisterImprovedMendPet(SpellHandlerRegistry& registry)
{
    return RegisterScript<PeriodicTickHook>(registry, MEND_PET, &Cleanse) ? 1 : 0;
}
