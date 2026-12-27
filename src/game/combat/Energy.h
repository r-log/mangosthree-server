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

#ifndef MANGOSSERVER_COMBAT_ENERGY_H
#define MANGOSSERVER_COMBAT_ENERGY_H

#include "Platform/Define.h"

class Player;
class Unit;

/**
 * @file Energy.h
 * @brief Energy and focus: how fast they come back, and what an avoided energy ability costs.
 *
 * Energy comes back at 10 a second times melee haste (patch 4.0.1; Player::MeleeHasteSpeed, so attack-speed-only auras
 * do not count). The server pays it at its 2 s tick; an energy ability cast within 500 ms of a tick is paid the time
 * since that tick at the cast (Spell::CheckPower), so that what the client's bar shows can be spent.
 *
 * The client runs that bar itself: it reckons (10 + the flat regeneration modifier) / PLAYER_FIELD_MOD_HASTE_REGEN
 * (Wow.exe 15595, CGUnit_C::GetPowerRegen), and the retail 4.3.4 captures hold 1 / haste speed in that field. The
 * server writes the field and nothing into the flat modifier of energy.
 *
 * Focus comes back at 5 a second times ranged haste, attack-speed-only auras left out again, in and out of combat, and
 * is paid like energy. The client reckons its bar the same way, from a base of 5, and applies no aura to it: the
 * server writes what the focus auras change (the passive 77442 takes a fifth) into the flat modifiers of focus.
 */

namespace Combat
{
    /// The energy a second of energy regeneration gives without haste, the client's own base.
    float const ENERGY_PER_SECOND = 10.0f;

    /// The focus a second of regeneration gives without haste, the client's own base.
    float const FOCUS_PER_SECOND = 5.0f;

    /// The time between two payments of a hunter's pet's focus. It comes back at 5 a second plus its flat field, in and out
    /// of combat, and haste does not speed it (retail 4.3.4 captures: 4.97 to 6.56 a second over 31 runs of 11 pets).
    uint32 const PET_FOCUS_STEP_MS = 400;

    /// What the client must add to its base: FOCUS_PER_SECOND x `rate` x `product`, the product of the focus auras,
    /// less FOCUS_PER_SECOND.
    float FocusRegenModifier(float rate, float product);

    /// The same with the product of `unit`'s focus auras of type SPELL_AURA_MOD_POWER_REGEN_PERCENT. -1 for a hunter
    /// (77442) at rate 1.
    float FocusRegenModifier(Unit const& unit, float rate);

    /// Writes `modifier` into both regeneration fields at focus's index, when it changed. True when it wrote.
    bool WriteFocusRegen(Unit& unit, float modifier);

    /// The whole energy `ms` milliseconds give at `perSecond`; the fraction stays in `carry` for the next payment.
    uint32 EnergyGained(float perSecond, uint32 ms, float& carry);

    /// What an energy ability of `cost` that missed or was dodged or parried still costs: a fifth, the 80% given back
    /// truncated off, as rage (Combat::RageSpentOnAvoidedCost). Only for a spell with
    /// SPELL_ATTR_EX_DISCOUNT_POWER_ON_MISS.
    uint32 EnergySpentOnAvoidedCost(uint32 cost);

    /// Writes `player`'s PLAYER_FIELD_MOD_HASTE_REGEN, 1 / the haste speed of his bar, and for a player with focus
    /// his focus modifier (Rate.Focus in it), when one changed, and pays the power of the time since the tick at the old
    /// values first. The bar is focus with ranged haste for a player who has focus, else energy with melee haste. It is
    /// defined with his regeneration (PlayerRegen.cpp).
    void WriteHasteRegen(Player& player);
}

#endif
