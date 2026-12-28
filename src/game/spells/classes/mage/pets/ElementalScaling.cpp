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

#include "spells/classes/mage/Mage.h"
#include "data/dbc/SharedDefines.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/Register.h"
#include "entities/unit/Unit.h"

/**
 * @file ElementalScaling.cpp
 * @brief The scaling passive of the mage's Water Elemental (Mage Pet Scaling 05, 89764 in the client's data), whose
 * auras carry no amount there: effect 0 the crit chance, the owner's frost spell crit as a whole percent; effect 2 the
 * spell penetration, as his field holds it. Effect 1 (haste) keeps the data's 0: an integer aura cannot carry it, the
 * pet's cast haste takes his in Pet::UpdateOwnerScaling, which also reckons the two amounts again as he changes.
 */

namespace
{
    uint32 const SCALING_CRIT_HASTE_PENETRATION = 89764;

    SpellHandlerOutcome<void> ElementalScalingCritPenetration(AuraAmountContext& ctx)
    {
        // the owner's pet guid is not asked: a loaded pet casts its passives before its owner takes it
        Unit* owner = ctx.target.GetObjectGuid().IsPet() ? ctx.target.GetOwner() : NULL;
        if (!owner || owner->GetTypeId() != TYPEID_PLAYER || owner->getClass() != CLASS_MAGE)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        switch (ctx.effIndex)
        {
            case EFFECT_INDEX_0:
                ctx.amount = int32(owner->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FROST));
                break;
            case EFFECT_INDEX_2:
                ctx.amount = owner->GetInt32Value(PLAYER_FIELD_MOD_TARGET_RESISTANCE);
                break;
            default:
                break;
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

namespace Mage
{
    uint32 RegisterElementalScaling(SpellHandlerRegistry& registry)
    {
        return RegisterScript<AuraAmountHook>(registry, SCALING_CRIT_HASTE_PENETRATION, &ElementalScalingCritPenetration)
                   ? 1 : 0;
    }
}
