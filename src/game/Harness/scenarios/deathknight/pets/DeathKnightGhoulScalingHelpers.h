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

#ifndef MANGOS_HARNESS_SCENARIOS_DEATHKNIGHT_PETS_DEATHKNIGHTGHOULSCALINGHELPERS_H
#define MANGOS_HARNESS_SCENARIOS_DEATHKNIGHT_PETS_DEATHKNIGHTGHOULSCALINGHELPERS_H

#include "Harness/scenarios/deathknight/pets/DeathKnightPetHelpers.h"
#include "data/dbc/DBCStores.h"
#include "data/records/CreatureRecords.h"

/**
 * @file DeathKnightGhoulScalingHelpers.h
 * @brief The numbers a ghoul should have, reckoned from the knight's own as read: what the ghoul and Army scenarios
 * share. The shares, the base health and the base strength are typed here: it calls no DeathKnight:: leaf.
 */

namespace Harness
{
    /// The strength share of a ghoul (101%), the stamina share (retail 4.3.4 sniff, build 15595: 65447 - 14921 =
    /// 14 x 3609 of 7543 stamina) and what Glyph of Raise Dead adds to both (58686's 40).
    constexpr double kGhoulStrengthShare = 1.01;
    constexpr double kGhoulStaminaShare = 0.4785;
    constexpr double kRaiseDeadGlyph = 0.40;

    /// The Risen Ghoul's base health and strength at level 85 (pet_levelstats 26125).
    constexpr uint32 kGhoulBaseHealth = 14921;
    constexpr int32 kGhoulBaseStrength = 243;

    /// The Risen Ghoul's weapon at level 85 (creature_template 26125) and its swing time.
    constexpr float kGhoulWeaponMin = 622.43f;
    constexpr float kGhoulWeaponMax = 933.64f;
    constexpr uint32 kGhoulSwingMs = 2000;

    /// The health a ghoul of `knight` should have: the base and 14 a point of its share of his stamina.
    inline uint32 ExpectedGhoulHealth(Player& knight, double glyph)
    {
        int32 const stamina = int32(double(int32(knight.GetStat(STAT_STAMINA))) * (kGhoulStaminaShare + glyph));
        return kGhoulBaseHealth + 14 * uint32(stamina);
    }

    /// The attack power it should have: 2 x its strength - 20.
    inline int32 ExpectedGhoulPower(Player& knight, double glyph)
    {
        int32 const strength = int32(double(int32(knight.GetStat(STAT_STRENGTH))) * (kGhoulStrengthShare + glyph));
        return 2 * (kGhoulBaseStrength + strength) - 20;
    }

    /// The swing a ghoul of a template swinging every `templateMs` should have: by the knight's melee haste.
    inline uint32 ExpectedGhoulSwing(Player& knight, uint32 templateMs)
    {
        float const haste = knight.GetFloatValue(UNIT_FIELD_BASEATTACKTIME) / float(knight.GetAttackTime(BASE_ATTACK));
        return uint32(float(templateMs) * haste + 0.5f);
    }

    /// Whether `ghoul`'s damage is the level 85 weapon and attack power / 14 x the unhasted 2 s swing.
    inline bool GhoulDamageFits(Player& knight, Unit& ghoul, double glyph)
    {
        float const share = float(ExpectedGhoulPower(knight, glyph)) / 14.0f * float(kGhoulSwingMs) / 1000.0f;
        float const least = ghoul.GetFloatValue(UNIT_FIELD_MINDAMAGE) - (kGhoulWeaponMin + share);
        float const most = ghoul.GetFloatValue(UNIT_FIELD_MAXDAMAGE) - (kGhoulWeaponMax + share);
        return least > -1.0f && least < 1.0f && most > -1.0f && most < 1.0f;
    }

    /// Whether `ghoul` has the knight's melee crit (110474's amount).
    inline bool GhoulCritFits(Player& knight, Unit& ghoul)
    {
        return ghoul.Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ALL_CRIT_CHANCE) ==
               int32(knight.GetFloatValue(PLAYER_CRIT_PERCENTAGE));
    }
}

#endif
