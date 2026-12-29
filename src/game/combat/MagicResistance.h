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

#ifndef MANGOSSERVER_COMBAT_MAGICRESISTANCE_H
#define MANGOSSERVER_COMBAT_MAGICRESISTANCE_H

#include "Platform/Define.h"

class Unit;
struct SpellEntry;

/**
 * @file MagicResistance.h
 * @brief The 4.3.4 resistance model as pure functions: the average resistance of a school, the step a damage hit loses
 * to it, the chance that a spell with a non-damage effect is wholly resisted, and which effects count as plain damage.
 *
 * The level constant and the average follow the 4.3.4 client's own resistance sheet (the client data's resistance
 * percentage: R / (R + K), held at 75%). The partial steps are the era's 10% steps around that average. The binary
 * resist chance is a fit to the retail 4.3.4 sniff (build 15595): 12 wholly resisted spells in 540 casts at resistance
 * 85, 97 and 195, which R / (R + K_b) with K_b = 5200 at caster level 85 reproduces (7.2, 0.6 and 4.7 expected).
 */

namespace Combat
{
    /// The binary roll's constant relative to the client's level constant: K_b(L) = K(L) x 5200 / 587.5 (5200 at
    /// level 85).
    constexpr double kBinaryResistLevelFactor = 5200.0 / 587.5;

    /// The most a school's average resistance can reach.
    constexpr float kMaxAverageResistance = 0.75f;

    /// The client's level constant K: a level below 20 counts as 20; 20 to 60: 2.5 x level; above 60:
    /// level^2 - 127.5 x level + 4200 (587.5 at 85, 400 at 80).
    float ResistanceLevelConstant(uint32 casterLevel);

    /// The average share of damage a school's resistance takes: 0 for resistance 0 or less, else R / (R + K), at most
    /// 0.75.
    float AverageResistance(int32 resistance, uint32 casterLevel);

    /// The chance, in hundredths of a percent, that a spell with a non-damage effect is wholly resisted by resistance:
    /// 0 for resistance 0 or less, else 10000 x R / (R + K x kBinaryResistLevelFactor), truncated.
    int32 BinaryResistChance(int32 resistance, uint32 casterLevel);

    /// The step, in tenths (0 to 10), a damage hit loses for a roll of 0 to 9999. Below an average of 0.10 the only
    /// step is one tenth, taken when roll < average x 100000 (the mean stays the average); from 0.10 on, the steps
    /// k/10 whose share 0.5 - 2.5 x |k/10 - average| is above 0, taken in rising order against the roll's cumulative
    /// share.
    uint32 PartialResistTenths(float averageResistance, uint32 roll);

    /// The resistance a hit meets: max(0, base + targetResistanceMod - penetration).
    int32 EffectiveResistance(int32 base, int32 targetResistanceMod, int32 penetration);

    /// True when an effect is plain damage for the resist roll: no effect (0), SCHOOL_DAMAGE (2), HEALTH_LEECH (9), or
    /// an aura effect (6, 35, 65, 119, 128, 129) whose aura is PERIODIC_DAMAGE (3), PERIODIC_LEECH (53) or
    /// PERIODIC_DAMAGE_PERCENT (89). Every other pair (a dummy, a script effect, a trigger spell, any other aura) is
    /// not.
    bool IsDamageOnlyEffect(uint32 effect, uint32 aura);

    /// The resistance `victim` shows a spell of `caster` in the magic schools of `schoolMask`: its lowest resistance
    /// among them, plus the caster's target-resistance auras, less a player caster's spell penetration from items, at least 0
    /// (EffectiveResistance). Defined with UnitCombat::CalculateDamageAbsorbAndResist
    /// (entities/unit/UnitCombatDamage.cpp), whose resist step and the magic hit roll's resist roll both read it.
    int32 ResistanceAgainst(Unit const& victim, Unit const& caster, uint32 schoolMask);

    /// The share of `caster`'s critical hit of `spellProto` on `victim` that is the hit before its bonus (a tick's with
    /// `periodic`): what the hit's partial resist is logged of. Defined beside ResistanceAgainst.
    float ResistShareOfCritical(Unit& caster, SpellEntry const* spellProto, Unit& victim, bool periodic = false);
}

#endif
