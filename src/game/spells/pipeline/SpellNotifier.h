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
 * @file SpellNotifier.h
 * @brief Grid visitors that collect the units an area spell affects.
 */

#ifndef MANGOS_H_SPELLNOTIFIER
#define MANGOS_H_SPELLNOTIFIER

#include "Utilities/Errors.h"
#include "Log/Log.h"
#include "maps/grid/GridDefines.h"
#include "entities/object/Object.h"
#include "entities/unit/Unit.h"
#include "spells/pipeline/Spell.h"

namespace MaNGOS
{
    struct SpellNotifierPlayer              // Currently unused. When put to use this one requires handling for source-location (smilar to below)
    {
        Spell::UnitList& i_data;
        Spell& i_spell;
        const uint32& i_index;
        float i_radius;
        WorldObject* i_originalCaster;

        SpellNotifierPlayer(Spell& spell, Spell::UnitList& data, const uint32& i, float radius);

        void Visit(PlayerMapType& m);
        template<class SKIP> void Visit(GridRefManager<SKIP>&) {}
    };

    struct SpellNotifierCreatureAndPlayer
    {
        Spell::UnitList* i_data;
        Spell& i_spell;
        SpellNotifyPushType i_push_type;
        float i_radius;
        SpellTargets i_TargetType;
        WorldObject* i_originalCaster;
        WorldObject* i_castingObject;
        bool i_playerControlled;
        float i_centerX;
        float i_centerY;
        float i_centerZ;

        float GetCenterX() const { return i_centerX; }
        float GetCenterY() const { return i_centerY; }

        SpellNotifierCreatureAndPlayer(Spell& spell, Spell::UnitList& data, float radius, SpellNotifyPushType type,
                                       SpellTargets TargetType = SPELL_TARGETS_NOT_FRIENDLY, WorldObject* originalCaster = NULL)
            : i_data(&data), i_spell(spell), i_push_type(type), i_radius(radius), i_TargetType(TargetType),
              i_originalCaster(originalCaster), i_castingObject(i_spell.GetCastingObject()),
              i_centerX(0.0f), i_centerY(0.0f), i_centerZ(0.0f)
        {
            if (!i_originalCaster)
            {
                i_originalCaster = i_spell.GetAffectiveCasterObject();
            }
            i_playerControlled = i_originalCaster  ? i_originalCaster->IsControlledByPlayer() : false;

            switch (i_push_type)
            {
                case PUSH_IN_FRONT:
                case PUSH_IN_FRONT_90:
                case PUSH_IN_FRONT_30:
                case PUSH_IN_FRONT_15:
                case PUSH_IN_BACK:
                case PUSH_SELF_CENTER:
                    if (i_castingObject)
                    {
                        i_centerX = i_castingObject->Where().X();
                        i_centerY = i_castingObject->Where().Y();
                    }
                    break;
                case PUSH_DEST_CENTER:
                    if (i_spell.m_targets.m_targetMask & TARGET_FLAG_SOURCE_LOCATION)
                    {
                        i_spell.m_targets.getSource(i_centerX, i_centerY, i_centerZ);
                    }
                    else
                    {
                        i_spell.m_targets.getDestination(i_centerX, i_centerY, i_centerZ);
                    }
                    break;
                case PUSH_TARGET_CENTER:
                    if (Unit* target = i_spell.m_targets.getUnitTarget())
                    {
                        i_centerX = target->Where().X();
                        i_centerY = target->Where().Y();
                    }
                    break;
                default:
                    sLog.outError("SpellNotifierCreatureAndPlayer: unsupported PUSH_* case %u.", i_push_type);
            }
        }

        template<class T> inline void Visit(GridRefManager<T>&  m)
        {
            MANGOS_ASSERT(i_data);

            if (!i_originalCaster || !i_castingObject)
            {
                return;
            }

            for (typename GridRefManager<T>::iterator itr = m.begin(); itr != m.end(); ++itr)
            {
                // there are still more spells which can be casted on dead, but
                // they are no AOE and don't have such a nice SPELL_ATTR flag
                if ((i_TargetType != SPELL_TARGETS_ALL && !itr->getSource()->IsTargetableForAttack(i_spell.m_spellInfo->HasAttribute(SPELL_ATTR_EX3_CAST_ON_DEAD)))
                    // mostly phase check
                    || !itr->getSource()->Where().ShareFrame(i_originalCaster->Where()))
                    {
                        continue;
                    }

                switch (i_TargetType)
                {
                    case SPELL_TARGETS_HOSTILE:
                        if (!i_originalCaster->IsHostileTo(itr->getSource()))
                        {
                            continue;
                        }
                        break;
                    case SPELL_TARGETS_NOT_FRIENDLY:
                        if (i_originalCaster->IsFriendlyTo(itr->getSource()))
                        {
                            continue;
                        }
                        break;
                    case SPELL_TARGETS_NOT_HOSTILE:
                        if (i_originalCaster->IsHostileTo(itr->getSource()))
                        {
                            continue;
                        }
                        break;
                    case SPELL_TARGETS_FRIENDLY:
                    {
                        if (!i_originalCaster->IsFriendlyTo(itr->getSource()))
                        {
                            continue;
                        }
                        // a player's area spell reaches no one of the other faction, PvP flagged or not
                        Unit const* from = i_originalCaster->isType(TYPEMASK_UNIT) ? static_cast<Unit const*>(i_originalCaster)
                                                                                  : i_spell.GetAffectiveCaster();
                        Player const* viewer = from ? from->GetCharmerOrOwnerPlayerOrPlayerItself() : NULL;
                        if (viewer && !SeesAsFriend(*viewer, *itr->getSource()))
                        {
                            continue;
                        }
                        break;
                    }
                    case SPELL_TARGETS_AOE_DAMAGE:
                    {
                        if (itr->getSource()->IsTotem())
                        {
                            continue;
                        }

                        if (i_playerControlled)
                        {
                            if (i_originalCaster->IsFriendlyTo(itr->getSource()))
                            {
                                continue;
                            }
                        }
                        else
                        {
                            if (!i_originalCaster->IsHostileTo(itr->getSource()))
                            {
                                continue;
                            }
                        }
                    }
                    break;
                    case SPELL_TARGETS_ALL:
                        break;
                    default: continue;
                }

                // we don't need to check InMap here, it's already done some lines above
                switch (i_push_type)
                {
                    case PUSH_IN_FRONT:
                        if (InFrontPhased(*i_castingObject, *((Unit*)(itr->getSource())), i_radius, 2 * M_PI_F / 3))
                        {
                            i_data->push_back(itr->getSource());
                        }
                        break;
                    case PUSH_IN_FRONT_90:
                        if (InFrontPhased(*i_castingObject, *((Unit*)(itr->getSource())), i_radius, M_PI_F / 2))
                        {
                            i_data->push_back(itr->getSource());
                        }
                        break;
                    case PUSH_IN_FRONT_30:
                        if (InFrontPhased(*i_castingObject, *((Unit*)(itr->getSource())), i_radius, M_PI_F / 6))
                        {
                            i_data->push_back(itr->getSource());
                        }
                        break;
                    case PUSH_IN_FRONT_15:
                        if (InFrontPhased(*i_castingObject, *((Unit*)(itr->getSource())), i_radius, M_PI_F / 12))
                        {
                            i_data->push_back(itr->getSource());
                        }
                        break;
                    case PUSH_IN_BACK:
                        if (InBackPhased(*i_castingObject, *((Unit*)(itr->getSource())), i_radius, 2 * M_PI_F / 3))
                        {
                            i_data->push_back(itr->getSource());
                        }
                        break;
                    case PUSH_SELF_CENTER:
                        if (i_castingObject->Where().WithinDist(((Unit*)(itr->getSource()))->Where(), i_radius))
                        {
                            i_data->push_back(itr->getSource());
                        }
                        break;
                    case PUSH_DEST_CENTER:
                        if (itr->getSource()->Where().WithinDist(Geometry::Vector3(i_centerX, i_centerY, i_centerZ), i_radius))
                        {
                            i_data->push_back(itr->getSource());
                        }
                        break;
                    case PUSH_TARGET_CENTER:
                        if (i_spell.m_targets.getUnitTarget() && i_spell.m_targets.getUnitTarget()->Where().WithinDist(((Unit*)(itr->getSource()))->Where(), i_radius))
                        {
                            i_data->push_back(itr->getSource());
                        }
                        break;
                }
            }
        }

#ifdef WIN32
        template<> inline void Visit(CorpseMapType&) {}
        template<> inline void Visit(GameObjectMapType&) {}
        template<> inline void Visit(DynamicObjectMapType&) {}
        template<> inline void Visit(CameraMapType&) {}
#endif
    };

#ifndef WIN32
    template<> inline void SpellNotifierCreatureAndPlayer::Visit(CorpseMapType&) {}
    template<> inline void SpellNotifierCreatureAndPlayer::Visit(GameObjectMapType&) {}
    template<> inline void SpellNotifierCreatureAndPlayer::Visit(DynamicObjectMapType&) {}
    template<> inline void SpellNotifierCreatureAndPlayer::Visit(CameraMapType&) {}
#endif
}

#endif
