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

#ifndef MANGOS_SKILLENCHANTMENTS_H
#define MANGOS_SKILLENCHANTMENTS_H

#include "Platform/Define.h"

#include <set>
#include <utility>

class Item;
class Player;
struct SpellItemEnchantmentEntry;

/**
 * @brief The worn enchantments that ask for a profession skill (SpellItemEnchantment's required skill and rank).
 *
 * One does nothing while its wearer lacks the skill, and only what was put in effect is taken off again, whatever the
 * skill is by then. A gem in an added socket also asks what the socket asks for.
 */
class SkillEnchantments
{
    public:
        /// Whether `player` has what the enchantment in the item's slot asks for.
        static bool Meets(Player const& player, Item const& item, uint8 slot, SpellItemEnchantmentEntry const& enchant);
        /// Whether Player::ApplyEnchantment goes on to apply, or to take off, the slot's enchantment; notes which are
        /// in effect.
        bool Admit(Player const& player, Item const& item, uint8 slot,
                   SpellItemEnchantmentEntry const& enchant, bool apply);
        /// Puts in effect, or takes out of it, the worn enchantments that ask for `skill`, after its value changed.
        void Refresh(Player& player, uint32 skill);
        /// From here to Release the skills may change without any enchantment following: every bonus the player has is
        /// being taken off and given again.
        void Hold() { m_held = true; }
        /// Ends the hold; each worn enchantment then follows its skill as it stands.
        void Release(Player& player);

    private:
        /// Refresh for one skill, or for every one with 0.
        void Follow(Player& player, uint32 skill);

        bool m_held = false;
        std::set<std::pair<uint32, uint8> > m_inEffect;     ///< item guid low and slot
};

#endif
