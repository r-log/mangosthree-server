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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHARED_PROVISIONS_H
#define MANGOSSERVER_SPELLS_CLASSES_SHARED_PROVISIONS_H

#include "spells/classes/shared/Shared.h"
#include "Platform/Define.h"

/**
 * @file Provisions.h
 * @brief The provisions whose effect the server chooses: the feasts and Flask of Battle, which give each character the
 * stat it wants, and the bandage maker's anti-venoms.
 *
 * The client's casts of all are script and dummy effects; which buff a character gets is the server's choice, by
 * class, primary talent tree and, for the flask, bear form.
 */
namespace Shared
{
    /// What a character gets from a provision.
    enum class ProvisionRole { Strength, Agility, Intellect, PlateTank };

    /// The role of `classId` with the primary talent tree `primaryTree` (TalentTab.dbc, 0 for none chosen).
    ProvisionRole ProvisionRoleOf(uint8 classId, uint32 primaryTree);

    /// The food a feast (87763 the Broiled Dragon Feast and 87916 the Goblin Barbecue, which feed the same, or 87806
    /// the Seafood Magnifique Feast) gives `role`: its Well Fed is the role's primary stat, and dodge for a plate tank.
    uint32 FeastFood(uint32 feastSpell, ProvisionRole role);

    /// The flask Flask of Battle gives `role`: Stamina for a plate tank and for a druid in bear form (the flask's own
    /// text), else the role's primary stat.
    uint32 BattleFlask(ProvisionRole role, bool bearForm);

    /// The highest spell level of the poisons an anti-venom (7932, 7933, 23786) cures, from its text; 0 for any other.
    uint32 AntiVenomLevel(uint32 spell);

    /// Registers the provision spells. Returns the rows registered.
    uint32 RegisterProvisions(SpellHandlerRegistry& registry);
}

#endif
