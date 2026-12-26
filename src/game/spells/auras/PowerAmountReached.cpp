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
 * @file PowerAmountReached.cpp
 * @brief Aura 328: what a unit's auras do when a power of his changes (declared in entities/unit/PowerAmount.h).
 */

#include "entities/unit/PowerAmount.h"
#include "data/dbc/DBCStructure.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/auras/SpellAuras.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/PowerAmountHook.h"

#include <vector>

void PowerAmountReached(Unit& unit, Powers power, int32 before, int32 now, bool emptied)
{
    UnitAuras::AuraList const& auras = unit.Auras().GetAurasByType(SPELL_AURA_PROC_ON_POWER_AMOUNT);
    if (auras.empty())
    {
        return;
    }

    // copied before the first script and cast: either can change the unit's auras
    struct Held
    {
        uint32 spell;
        uint32 trigger;
        int32 amount;
    };
    std::vector<Held> held;
    for (UnitAuras::AuraList::const_iterator itr = auras.begin(); itr != auras.end(); ++itr)
    {
        Aura const* aura = *itr;
        if (aura->GetModifier()->m_miscvalue == int32(power))
        {
            held.push_back({ aura->GetId(), aura->GetSpellEffect()->EffectTriggerSpell,
                             aura->GetModifier()->m_amount });
        }
    }

    for (Held const& aura : held)
    {
        PowerAmountContext context(unit, power, before, now, aura.amount, emptied);
        if (SpellHandlerRegistry::Game().Dispatch<PowerAmountHook>(aura.spell, context).IsReturn())
        {
            continue;
        }
        if (aura.trigger && ReachesPowerAmount(before, now, aura.amount))
        {
            unit.CastSpell(&unit, aura.trigger, true);
        }
    }
}
