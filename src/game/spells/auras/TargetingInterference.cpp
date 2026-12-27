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

#include "spells/pipeline/TargetingRules.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellAuraDefines.h"

/**
 * @file TargetingInterference.cpp
 * @brief Spells::TargetingInterfered over two units (spells/pipeline/TargetingRules.h): it reads the holders of the
 * target and of the caster, which the cast's own files may not.
 */

bool Spells::TargetingInterfered(Unit const& caster, Unit const& target)
{
    UnitAuras::AuraList const& holds = target.Auras().GetAurasByType(SPELL_AURA_INTERFERE_TARGETING);
    UnitAuras::AuraList const& around = caster.Auras().GetAurasByType(SPELL_AURA_INTERFERE_TARGETING);
    if (holds.empty() && around.empty())
    {
        return false;
    }

    bool const inReach = InMeleeReach(caster, target);
    for (Aura const* aura : holds)
    {
        // The enemies of a cloud are its maker's, not the target's: an enemy healer outside is friendly to his own
        // man inside. Without a maker to ask, the target's side answers.
        Unit const* maker = aura->GetCaster();
        bool const hostile = caster.IsHostileTo(maker ? maker : &target);
        bool const shares = caster.Auras().GetSpellAuraHolder(aura->GetId(), aura->GetCasterGuid()) != NULL;
        if (TargetingInterfered(true, hostile, inReach, shares))
        {
            return true;
        }
    }
    for (Aura const* aura : around)
    {
        Unit const* maker = aura->GetCaster();
        bool const shares = target.Auras().GetSpellAuraHolder(aura->GetId(), aura->GetCasterGuid()) != NULL;
        if (maker && AimingOutInterfered(maker->IsHostileTo(&caster), inReach, shares))
        {
            return true;
        }
    }
    return false;
}
