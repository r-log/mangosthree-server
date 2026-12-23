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

#include "spells/classes/paladin/holy/Consecration.h"
#include "entities/creature/Creature.h"
#include "entities/unit/Unit.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "maps/grid/CellImpl.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/Register.h"
#include "spells/hooks/SelectTargetsHook.h"

#include <list>

namespace
{
    uint32 const CONSECRATION = 26573;
    /// The tick: the damage to the enemies within 8 yards of a point.
    uint32 const CONSECRATION_TICK = 81297;
    /// The ground: the creature 82366 summons.
    uint32 const CONSECRATION_GROUND = 43499;

    /// The yards from the paladin the search for his ground goes to: the ground stays where it was made while he
    /// moves on, and the aura lasts 12 s at most.
    float const GROUND_SEARCH_RANGE = 150.0f;

    /// The paladin's ground: the creature of 43499 in the grid he stands in that he summoned, standing; NULL when he
    /// is in no world or none is found.
    Creature* GroundOf(Unit& paladin)
    {
        if (!paladin.IsInWorld() || !paladin.FindMap())
        {
            return NULL;
        }
        std::list<Creature*> found;
        MaNGOS::AllCreaturesOfEntryInRangeCheck check(&paladin, CONSECRATION_GROUND, GROUND_SEARCH_RANGE);
        MaNGOS::CreatureListSearcher<MaNGOS::AllCreaturesOfEntryInRangeCheck> searcher(found, check);
        Cell::VisitAllObjects(&paladin, searcher, GROUND_SEARCH_RANGE);
        for (std::list<Creature*>::const_iterator i = found.begin(); i != found.end(); ++i)
        {
            if (Paladin::IsConsecrationGround((*i)->GetEntry(), (*i)->IsAlive(), (*i)->GetSummonerGuid(),
                                              paladin.GetObjectGuid()))
            {
                return *i;
            }
        }
        return NULL;
    }

    /// 26573 effect 1's targets: the caster alone. The effect names the caster (its first target type) and the enemies
    /// within 8 yards of the cast (its second, which fills every enemy around the destination for an aura: the list is
    /// the two calls' units together), and retail's cast lists the caster as its only target. The units the area adds
    /// are taken out, so no holder of the aura, with its debuff and the combat it starts, lands on an enemy; the caster
    /// stays. Effect 2 (the trigger of the summon) has a list of its own and is not touched.
    SpellHandlerOutcome<void> ConsecrationTargets(SelectTargetsContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        Unit* const paladin = &ctx.caster;
        ctx.targets.remove_if([paladin](Unit* unit) { return unit != paladin; });
        return SpellHandlerOutcome<void>::Continue();
    }

    /// 26573 effect 1, every second: the paladin casts the tick at the point of his ground, triggered, with no
    /// triggering aura. With no ground standing nothing is cast. The tick of this effect is the script's whole: it ends
    /// here, and so does the tick of a holder on any unit but the paladin (the target row leaves none: a second line of
    /// defence): only the paladin's own holder casts, once a second.
    SpellHandlerOutcome<void> ConsecrationTick(PeriodicTickContext& ctx)
    {
        if (ctx.effIndex != EFFECT_INDEX_1 || !ctx.caster)
        {
            return SpellHandlerOutcome<void>::Continue();
        }
        if (!Paladin::IsConsecrationOwnHolder(ctx.target.GetObjectGuid(), ctx.caster->GetObjectGuid()))
        {
            return SpellHandlerOutcome<void>::Return();
        }
        if (Creature* ground = GroundOf(*ctx.caster))
        {
            ctx.CastTriggeredAt(ground->Where().X(), ground->Where().Y(), ground->Where().Z(), CONSECRATION_TICK);
        }
        return SpellHandlerOutcome<void>::Return();
    }
}

uint32 Paladin::RegisterConsecration(SpellHandlerRegistry& registry)
{
    uint32 rows = RegisterScript<SelectTargetsHook>(registry, CONSECRATION, &ConsecrationTargets) ? 1 : 0;
    rows += RegisterScript<PeriodicTickHook>(registry, CONSECRATION, &ConsecrationTick) ? 1 : 0;
    return rows;
}

bool Paladin::IsConsecrationGround(uint32 entry, bool alive, ObjectGuid const& summoner, ObjectGuid const& paladin)
{
    return entry == CONSECRATION_GROUND && alive && !paladin.IsEmpty() && summoner == paladin;
}

bool Paladin::IsConsecrationOwnHolder(ObjectGuid const& holderUnit, ObjectGuid const& caster)
{
    return !caster.IsEmpty() && holderUnit == caster;
}
