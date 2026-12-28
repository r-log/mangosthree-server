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

#include "spells/classes/priest/shadow/Shadowfiend.h"
#include "spells/classes/shared/GuardianAI.h"
#include "entities/creature/Pet.h"
#include "entities/unit/Unit.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraAmountHook.h"
#include "spells/hooks/Register.h"

namespace
{
    uint32 const SHADOWFIEND[] = { 34433 };
    uint32 const PRIEST_PET_SCALING = 89962;
    uint32 const SHADOWFIEND_ENTRY = 19668;

    /// 34433: Shadowfiend, the fiend then summoned: it casts its scaling passive and its avoidance of area damage.
    SpellHandlerOutcome<void> ShadowfiendSummoned(AfterCastContext& ctx)
    {
        Pet* fiend = ctx.caster.GetPet();
        if (fiend && fiend->GetEntry() == SHADOWFIEND_ENTRY)
        {
            fiend->CastSpell(fiend, PRIEST_PET_SCALING, true);
            fiend->CastSpell(fiend, Shared::CREATURE_AREA_AVOIDANCE, true);
        }
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 89962: its amounts from the fiend's priest.
    SpellHandlerOutcome<void> ShadowfiendScaling(AuraAmountContext& ctx)
    {
        Unit* owner = ctx.target.GetOwner();
        if (!owner || owner->GetTypeId() != TYPEID_PLAYER || owner->getClass() != CLASS_PRIEST)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        switch (ctx.effIndex)
        {
            case EFFECT_INDEX_0:
                ctx.amount = int32(owner->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_SHADOW));
                break;
            case EFFECT_INDEX_1:
                ctx.amount = owner->GetInt32Value(PLAYER_FIELD_MOD_TARGET_RESISTANCE);
                break;
            default:
                break;
        }
        return SpellHandlerOutcome<void>::Continue();
    }
}

uint32 Priest::RegisterShadowfiend(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterRanks<AfterCastHook>(registry, SHADOWFIEND, &ShadowfiendSummoned);
    uint32 const scaling[] = { PRIEST_PET_SCALING };
    rows += RegisterRanks<AuraAmountHook>(registry, scaling, &ShadowfiendScaling);
    return rows;
}
