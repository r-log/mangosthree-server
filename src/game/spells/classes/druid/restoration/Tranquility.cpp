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

#include "spells/classes/druid/restoration/Tranquility.h"
#include "data/dbc/DBCStores.h"
#include "data/dbc/SharedDefines.h"
#include "entities/unit/Unit.h"
#include "entities/unit/UnitCombat.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <list>

namespace
{
    typedef SpellHandlerOutcome<void> Outcome;

    /// Tranquility: its effect 2, which has no type, holds the number of members a pulse heals.
    uint32 const TRANQUILITY = 740;

    /// Its pulse: effect 0 the heal, effect 1 the heal over time.
    uint32 const TRANQUILITY_PULSE = 44203;

    /// Every member of a raid and every pet: twice the largest raid (40 members), the count that keeps them all.
    uint32 const ALL_MEMBERS_AND_PETS = 80;

    /// 44203, once the area is filled: the party or raid members of the lowest health in reach, as many as 740 says.
    /// The pulse's two effects share their target modes, so effect 1 takes effect 0's list and this runs once for
    /// both: they reach the same members, picked before anything heals. The reach is effect 1's radius, the larger
    /// and the one the text names; effect 0 also holds a smaller one. The pulse ignores line of sight.
    Outcome PulseTargets(SelectTargetsContext& ctx)
    {
        if (ctx.targetMode != TARGET_ALL_FRIENDLY_UNITS_AROUND_CASTER)
        {
            return Outcome::Continue();
        }
        SpellEntry const* channel = sSpellStore.LookupEntry(TRANQUILITY);
        SpellEffectEntry const* overTime = ctx.spell.GetSpellEffect(EFFECT_INDEX_1);
        if (!channel || !overTime)
        {
            return Outcome::Continue();
        }
        int32 const healed = ctx.caster.Combat().CalculateSpellDamage(&ctx.caster, channel, EFFECT_INDEX_2);

        ctx.castTarget = NULL;
        ctx.RaidOrPartyByHealthWithPets(ALL_MEMBERS_AND_PETS,
                                        GetSpellRadius(sSpellRadiusStore.LookupEntry(overTime->GetRadiusIndex())));
        // members only, and none the cast would refuse (Spell::CheckTarget), which would waste its place
        Unit const* self = &ctx.caster;
        ctx.targets.remove_if([self](Unit* unit)
        {
            return unit->GetTypeId() != TYPEID_PLAYER ||
                   (unit != self && unit->HasFlag(UNIT_FIELD_FLAGS,
                                                  UNIT_FLAG_NON_ATTACKABLE | UNIT_FLAG_NOT_SELECTABLE));
        });
        if (healed >= 0 && ctx.targets.size() > uint32(healed))
        {
            ctx.targets.resize(uint32(healed));
        }
        return Outcome::Continue();
    }
}

uint32 Druid::RegisterTranquility(SpellHandlerRegistry& registry)
{
    return RegisterScript<SelectTargetsHook>(registry, TRANQUILITY_PULSE, &PulseTargets) ? 1 : 0;
}
