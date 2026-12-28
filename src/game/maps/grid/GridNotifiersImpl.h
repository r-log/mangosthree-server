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

#ifndef MANGOS_GRIDNOTIFIERSIMPL_H
#define MANGOS_GRIDNOTIFIERSIMPL_H

#include "GridNotifiers.h"
#include "entities/corpse/Corpse.h"
#include "entities/player/Player.h"
#include "entities/creature/Pet.h"
#include "entities/unit/UnitAuras.h"
#include "entities/object/UpdateData.h"
#include "ai/CreatureAI.h"
#include "data/dbc/DBCEnums.h"
#include "data/dbc/DBCStores.h"

template<class T>
inline void MaNGOS::VisibleNotifier::Visit(GridRefManager<T>& m)
{
    for (typename GridRefManager<T>::iterator iter = m.begin(); iter != m.end(); ++iter)
    {
        i_camera.UpdateVisibilityOf(iter->getSource(), i_data, i_visibleNow);
        i_clientGUIDs.erase(iter->getSource()->GetObjectGuid());
    }
}

inline void MaNGOS::ObjectUpdater::Visit(CreatureMapType& m)
{
    // Advance the iterator BEFORE calling Update(). A creature's Update can relocate it
    // across a cell boundary (UpdateSplineMovement -> Map::CreatureRelocation ->
    // RemoveFromGrid/AddToGrid), which unlinks this node from the cell list being iterated
    // and re-links it (head-insert) into the destination cell's list. With a post-increment
    // loop, ++iter would then follow the moved node's NEW next pointer into the wrong list
    // and never reach end() — re-visiting creatures forever (observed: 444M creature updates
    // in one tick from a dense waypoint group shuttling between two adjacent cells, pegging
    // the map-update thread at ~98%). Save-next mirrors the safe pattern in ObjectGridLoader.cpp.
    for (CreatureMapType::iterator iter = m.begin(); iter != m.end(); )
    {
        Creature* c = iter->getSource();
        ++iter;                       // capture successor before Update may relocate c
        WorldObject::UpdateHelper helper(c);
        helper.Update(i_timeDiff);
    }
}

inline void PlayerCreatureRelocationWorker(Player* pl, Creature* c)
{
    // Creature AI reaction
    if (!c->LostControl())
    {
        // Cheap evade + fast-reject checks run BEFORE the expensive IsVisible()/detection call so
        // non-aggroable candidates are skipped early.
        if (c->AI() && !c->IsInEvadeMode() && !c->AI()->CanIgnoreForRelocationNotify(pl) && c->AI()->IsVisible(pl))
        {
            c->AI()->MoveInLineOfSight(pl);
        }
    }
}

/// Whether creatures leave `unit` alone: a player's unit that carries UNIT_FLAG_PASSIVE (a druid's mushroom) is not
/// shown to their AI, and neither is a pet whose actions are off because its master rides a mount. Players and area
/// damage still reach them.
inline bool CreaturesLeaveAlone(Unit const& unit)
{
    if (unit.GetTypeId() == TYPEID_UNIT && static_cast<Creature const&>(unit).IsPet() &&
        (static_cast<Pet const&>(unit).GetModeFlags() & PET_MODE_DISABLE_ACTIONS))
    {
        return true;
    }
    return unit.isPassiveToHostile() && unit.GetOwnerGuid().IsPlayer();
}

/// Whether `observer` passes `unit` by on sight: a player's totem that shoots nothing draws no creature that fights
/// nothing. A creature already fighting, and a totem that shoots, are seen as any unit is.
inline bool PassesTotemBy(Creature const& observer, Creature& unit)
{
    if (observer.IsInCombat() || !unit.IsTotem() || !unit.GetOwnerGuid().IsPlayer())
    {
        return false;
    }
    return !unit.AI() || !unit.AI()->ShootsAUnit();
}

inline void CreatureCreatureRelocationWorker(Creature* c1, Creature* c2)
{
    if (!CreaturesLeaveAlone(*c2) && !PassesTotemBy(*c1, *c2) && !c1->LostControl())
    {
        if (c1->AI() && !c1->IsInEvadeMode() && !c1->AI()->CanIgnoreForRelocationNotify(c2) && c1->AI()->IsVisible(c2))
        {
            c1->AI()->MoveInLineOfSight(c2);
        }
    }

    if (!CreaturesLeaveAlone(*c1) && !PassesTotemBy(*c2, *c1) && !c2->LostControl())
    {
        if (c2->AI() && !c2->IsInEvadeMode() && !c2->AI()->CanIgnoreForRelocationNotify(c1) && c2->AI()->IsVisible(c1))
        {
            c2->AI()->MoveInLineOfSight(c1);
        }
    }
}

inline void MaNGOS::PlayerRelocationNotifier::Visit(CreatureMapType& m)
{
    if (!i_player.IsAlive() || i_player.IsTaxiFlying())
    {
        return;
    }

    for (CreatureMapType::iterator iter = m.begin(); iter != m.end(); ++iter)
    {
        Creature* c = iter->getSource();
        if (c->IsAlive())
        {
            PlayerCreatureRelocationWorker(&i_player, c);
        }
    }
}

template<>
inline void MaNGOS::CreatureRelocationNotifier::Visit(PlayerMapType& m)
{
    if (!i_creature.IsAlive())
    {
        return;
    }

    for (PlayerMapType::iterator iter = m.begin(); iter != m.end(); ++iter)
    {
        Player* player = iter->getSource();
        if (player->IsAlive() && !player->IsTaxiFlying())
        {
            PlayerCreatureRelocationWorker(player, &i_creature);
        }
    }
}

template<>
inline void MaNGOS::CreatureRelocationNotifier::Visit(CreatureMapType& m)
{
    if (!i_creature.IsAlive())
    {
        return;
    }

    for (CreatureMapType::iterator iter = m.begin(); iter != m.end(); ++iter)
    {
        Creature* c = iter->getSource();
        if (c != &i_creature && c->IsAlive())
        {
            CreatureCreatureRelocationWorker(c, &i_creature);
        }
    }
}

template<>
inline void MaNGOS::DynamicObjectUpdater::Visit(CreatureMapType&  m)
{
    for (CreatureMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
    {
        VisitHelper(itr->getSource());
    }
}

template<>
inline void MaNGOS::DynamicObjectUpdater::Visit(PlayerMapType&  m)
{
    for (PlayerMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
    {
        VisitHelper(itr->getSource());
    }
}

inline bool MaNGOS::ExplodeCorpseObjectCheck::operator()(Player* u)
{
    if (u->GetDeathState() != CORPSE || u->IsTaxiFlying() ||
            u->Auras().HasAuraType(SPELL_AURA_GHOST) || (u->GetDisplayId() != u->GetNativeDisplayId()))
        return false;

    return InReach(*i_fobj, *u, i_range);
}

inline bool MaNGOS::FriendlyCCedInRangeCheck::operator()(Unit* u)
{
    if (u->IsAlive() && u->IsInCombat() && !i_obj->IsHostileTo(u) && InReach(*i_obj, *u, i_range) &&
            (u->IsCharmed() || u->Auras().IsFrozen() || u->CannotReact()))
    {
        return true;
    }
    return false;
}

inline bool MaNGOS::FriendlyMissingBuffInRangeCheck::operator()(Unit* u)
{
    if (u->IsAlive() && u->IsInCombat() && !i_obj->IsHostileTo(u) && InReach(*i_obj, *u, i_range) &&
        !(u->Auras().HasAura(i_spell, EFFECT_INDEX_0) || u->Auras().HasAura(i_spell, EFFECT_INDEX_1) || u->Auras().HasAura(i_spell, EFFECT_INDEX_2)))
    {
        return true;
    }
    return false;
}

inline bool MaNGOS::AnyPlayerInObjectRangeWithAuraCheck::operator()(Player* u)
{
    return u->IsAlive()
           && InReach(*i_obj, *u, i_range)
           && u->Auras().HasAura(i_spellId);
}

// SEARCHERS & LIST SEARCHERS & WORKERS

// WorldObject searchers & workers

template<class Check>
void MaNGOS::WorldObjectSearcher<Check>::Visit(GameObjectMapType& m)
{
    // already found
    if (i_object)
    {
        return;
    }

    for (GameObjectMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
    {
        if (!itr->getSource()->InSamePhase(i_phaseMask))
        {
            continue;
        }

        if (i_check(itr->getSource()))
        {
            i_object = itr->getSource();
            return;
        }
    }
}

template<class Check>
void MaNGOS::WorldObjectSearcher<Check>::Visit(PlayerMapType& m)
{
    // already found
    if (i_object)
    {
        return;
    }

    for (PlayerMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
    {
        if (!itr->getSource()->InSamePhase(i_phaseMask))
        {
            continue;
        }

        if (i_check(itr->getSource()))
        {
            i_object = itr->getSource();
            return;
        }
    }
}

template<class Check>
void MaNGOS::WorldObjectSearcher<Check>::Visit(CreatureMapType& m)
{
    // already found
    if (i_object)
    {
        return;
    }

    for (CreatureMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
    {
        if (!itr->getSource()->InSamePhase(i_phaseMask))
        {
            continue;
        }

        if (i_check(itr->getSource()))
        {
            i_object = itr->getSource();
            return;
        }
    }
}

template<class Check>
void MaNGOS::WorldObjectSearcher<Check>::Visit(CorpseMapType& m)
{
    // already found
    if (i_object)
    {
        return;
    }

    for (CorpseMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
    {
        if (!itr->getSource()->InSamePhase(i_phaseMask))
        {
            continue;
        }

        if (i_check(itr->getSource()))
        {
            i_object = itr->getSource();
            return;
        }
    }
}

template<class Check>
void MaNGOS::WorldObjectSearcher<Check>::Visit(DynamicObjectMapType& m)
{
    // already found
    if (i_object)
    {
        return;
    }

    for (DynamicObjectMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
    {
        if (!itr->getSource()->InSamePhase(i_phaseMask))
        {
            continue;
        }

        if (i_check(itr->getSource()))
        {
            i_object = itr->getSource();
            return;
        }
    }
}

template<class Check>
void MaNGOS::WorldObjectLastSearcher<Check>::Visit(GameObjectMapType& m)
{
    for (GameObjectMapType::iterator itr=m.begin(); itr != m.end(); ++itr)
    {
        if (!itr->getSource()->InSamePhase(i_phaseMask))
        {
            continue;
        }

        if (i_check(itr->getSource()))
        {
            i_object = itr->getSource();
            return;
        }
    }
}

template<class Check>
void MaNGOS::WorldObjectLastSearcher<Check>::Visit(PlayerMapType& m)
{
    for (PlayerMapType::iterator itr=m.begin(); itr != m.end(); ++itr)
    {
        if (!itr->getSource()->InSamePhase(i_phaseMask))
        {
            continue;
        }

        if (i_check(itr->getSource()))
        {
            i_object = itr->getSource();
            return;
        }
    }
}

template<class Check>
void MaNGOS::WorldObjectLastSearcher<Check>::Visit(CreatureMapType& m)
{
    for (CreatureMapType::iterator itr=m.begin(); itr != m.end(); ++itr)
    {
        if (!itr->getSource()->InSamePhase(i_phaseMask))
        {
            continue;
        }

        if (i_check(itr->getSource()))
        {
            i_object = itr->getSource();
            return;
        }
    }
}

template<class Check>
void MaNGOS::WorldObjectLastSearcher<Check>::Visit(CorpseMapType& m)
{
    for (CorpseMapType::iterator itr=m.begin(); itr != m.end(); ++itr)
    {
        if (!itr->getSource()->InSamePhase(i_phaseMask))
        {
            continue;
        }

        if (i_check(itr->getSource()))
        {
            i_object = itr->getSource();
            return;
        }
    }
}

template<class Check>
void MaNGOS::WorldObjectLastSearcher<Check>::Visit(DynamicObjectMapType& m)
{
    for (DynamicObjectMapType::iterator itr=m.begin(); itr != m.end(); ++itr)
    {
        if (!itr->getSource()->InSamePhase(i_phaseMask))
        {
            continue;
        }

        if (i_check(itr->getSource()))
        {
            i_object = itr->getSource();
            return;
        }
    }
}

template<class Check>
void MaNGOS::WorldObjectListSearcher<Check>::Visit(PlayerMapType& m)
{
    for (PlayerMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
        if (itr->getSource()->InSamePhase(i_phaseMask))
            if (i_check(itr->getSource()))
            {
                i_objects.push_back(itr->getSource());
            }
}

template<class Check>
void MaNGOS::WorldObjectListSearcher<Check>::Visit(CreatureMapType& m)
{
    for (CreatureMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
        if (itr->getSource()->InSamePhase(i_phaseMask))
            if (i_check(itr->getSource()))
            {
                i_objects.push_back(itr->getSource());
            }
}

template<class Check>
void MaNGOS::WorldObjectListSearcher<Check>::Visit(CorpseMapType& m)
{
    for (CorpseMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
        if (itr->getSource()->InSamePhase(i_phaseMask))
            if (i_check(itr->getSource()))
            {
                i_objects.push_back(itr->getSource());
            }
}

template<class Check>
void MaNGOS::WorldObjectListSearcher<Check>::Visit(GameObjectMapType& m)
{
    for (GameObjectMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
        if (itr->getSource()->InSamePhase(i_phaseMask))
            if (i_check(itr->getSource()))
            {
                i_objects.push_back(itr->getSource());
            }
}

template<class Check>
void MaNGOS::WorldObjectListSearcher<Check>::Visit(DynamicObjectMapType& m)
{
    for (DynamicObjectMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
        if (itr->getSource()->InSamePhase(i_phaseMask))
            if (i_check(itr->getSource()))
            {
                i_objects.push_back(itr->getSource());
            }
}

// Gameobject searchers

template<class Check>
void MaNGOS::GameObjectSearcher<Check>::Visit(GameObjectMapType& m)
{
    // already found
    if (i_object)
    {
        return;
    }

    for (GameObjectMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
    {
        if (!itr->getSource()->InSamePhase(i_phaseMask))
        {
            continue;
        }

        if (i_check(itr->getSource()))
        {
            i_object = itr->getSource();
            return;
        }
    }
}

template<class Check>
void MaNGOS::GameObjectLastSearcher<Check>::Visit(GameObjectMapType& m)
{
    for (GameObjectMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
    {
        if (!itr->getSource()->InSamePhase(i_phaseMask))
        {
            continue;
        }

        if (i_check(itr->getSource()))
        {
            i_object = itr->getSource();
        }
    }
}

template<class Check>
void MaNGOS::GameObjectListSearcher<Check>::Visit(GameObjectMapType& m)
{
    for (GameObjectMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
        if (itr->getSource()->InSamePhase(i_phaseMask))
            if (i_check(itr->getSource()))
            {
                i_objects.push_back(itr->getSource());
            }
}

// Unit searchers

template<class Check>
void MaNGOS::UnitSearcher<Check>::Visit(CreatureMapType& m)
{
    // already found
    if (i_object)
    {
        return;
    }

    for (CreatureMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
    {
        if (!itr->getSource()->InSamePhase(i_phaseMask))
        {
            continue;
        }

        if (i_check(itr->getSource()))
        {
            i_object = itr->getSource();
            return;
        }
    }
}

template<class Check>
void MaNGOS::UnitSearcher<Check>::Visit(PlayerMapType& m)
{
    // already found
    if (i_object)
    {
        return;
    }

    for (PlayerMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
    {
        if (!itr->getSource()->InSamePhase(i_phaseMask))
        {
            continue;
        }

        if (i_check(itr->getSource()))
        {
            i_object = itr->getSource();
            return;
        }
    }
}

template<class Check>
void MaNGOS::UnitLastSearcher<Check>::Visit(CreatureMapType& m)
{
    for (CreatureMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
    {
        if (!itr->getSource()->InSamePhase(i_phaseMask))
        {
            continue;
        }

        if (i_check(itr->getSource()))
        {
            i_object = itr->getSource();
        }
    }
}

template<class Check>
void MaNGOS::UnitLastSearcher<Check>::Visit(PlayerMapType& m)
{
    for (PlayerMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
    {
        if (!itr->getSource()->InSamePhase(i_phaseMask))
        {
            continue;
        }

        if (i_check(itr->getSource()))
        {
            i_object = itr->getSource();
        }
    }
}

template<class Check>
void MaNGOS::UnitListSearcher<Check>::Visit(PlayerMapType& m)
{
    for (PlayerMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
        if (itr->getSource()->InSamePhase(i_phaseMask))
            if (i_check(itr->getSource()))
            {
                i_objects.push_back(itr->getSource());
            }
}

template<class Check>
void MaNGOS::UnitListSearcher<Check>::Visit(CreatureMapType& m)
{
    for (CreatureMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
        if (itr->getSource()->InSamePhase(i_phaseMask))
            if (i_check(itr->getSource()))
            {
                i_objects.push_back(itr->getSource());
            }
}

// Creature searchers

template<class Check>
void MaNGOS::CreatureSearcher<Check>::Visit(CreatureMapType& m)
{
    // already found
    if (i_object)
    {
        return;
    }

    for (CreatureMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
    {
        if (!itr->getSource()->InSamePhase(i_phaseMask))
        {
            continue;
        }

        if (i_check(itr->getSource()))
        {
            i_object = itr->getSource();
            return;
        }
    }
}

template<class Check>
void MaNGOS::CreatureLastSearcher<Check>::Visit(CreatureMapType& m)
{
    for (CreatureMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
    {
        if (!itr->getSource()->InSamePhase(i_phaseMask))
        {
            continue;
        }

        if (i_check(itr->getSource()))
        {
            i_object = itr->getSource();
        }
    }
}

template<class Check>
void MaNGOS::CreatureListSearcher<Check>::Visit(CreatureMapType& m)
{
    for (CreatureMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
        if (itr->getSource()->InSamePhase(i_phaseMask))
            if (i_check(itr->getSource()))
            {
                i_objects.push_back(itr->getSource());
            }
}

template<class Check>
void MaNGOS::PlayerSearcher<Check>::Visit(PlayerMapType& m)
{
    // already found
    if (i_object)
    {
        return;
    }

    for (PlayerMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
    {
        if (!itr->getSource()->InSamePhase(i_phaseMask))
        {
            continue;
        }

        if (i_check(itr->getSource()))
        {
            i_object = itr->getSource();
            return;
        }
    }
}

template<class Check>
void MaNGOS::PlayerListSearcher<Check>::Visit(PlayerMapType& m)
{
    for (PlayerMapType::iterator itr = m.begin(); itr != m.end(); ++itr)
        if (itr->getSource()->InSamePhase(i_phaseMask))
            if (i_check(itr->getSource()))
            {
                i_objects.push_back(itr->getSource());
            }
}

#endif                                                      // MANGOS_GRIDNOTIFIERSIMPL_H
