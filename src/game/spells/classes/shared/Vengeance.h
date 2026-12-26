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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHARED_VENGEANCE_H
#define MANGOSSERVER_SPELLS_CLASSES_SHARED_VENGEANCE_H

#include "spells/classes/shared/Shared.h"
#include "data/dbc/DBCEnums.h"

class Unit;
struct AuraApplyContext;
struct DamageTakenContext;

/**
 * @file Vengeance.h
 * @brief Vengeance, the attack power the four tanks gain from the damage they take: the leaves of Vengeance.cpp.
 *
 * The four passives (the warrior's 93098, the paladin's 84839, the death knight's 93099 and the druid's 84840) hold a
 * DamageTaken row each, keyed by id: no family is read (93099 carries the warrior's class set in the client data). A
 * hit on a tank (UnitCombat::DealDamageMods, so every path that deals damage: the white swing, the spell hit, the
 * periodic ticks, a proc's damage, the environmental hit) that leaves damage, from a creature or from himself
 * (environmental damage), counts by its size before the absorbs: what is left of it and the part his absorbs took. A
 * hit that leaves no damage (a fully absorbed one: the hotfix of 2011-08-16), a hit by a player or by a unit a player
 * owns or charms (patch 4.3.2) and, for the druid, a hit in any form but Bear Form give nothing.
 *
 * The buff is 76691 (attack power, ranged attack power and a 2 second periodic dummy; dispel type Enrage), which the
 * tank casts at himself with the three amounts at the value's whole part rounded up. The holder's script words keep
 * the rest: word 0 the value in hundredths of an attack power point, word 1 the step an empty 2 second window takes
 * off it (12% of the value at its last gain), word 2 the damage taken since the last update (the window). The first
 * hit gives 33% of itself (the value is capped), a later hit adds 5% of itself to the value at once but shows at the
 * next 2 second tick, where the buff is set to at least 33% of the window, never above the cap (the tank's Stamina and
 * a tenth of his base health). A tick with an empty window takes the step off, and the buff ends at 0 or below, so one
 * hit's Vengeance is gone in about 18 seconds. A dispel of Enrage that takes the buff off casts Tranquilized (84958,
 * 20 seconds) at the tank, which gives no Vengeance while it stands. Entering Cat Form takes the druid's buff off
 * (EndVengeance, which the druid's form rows call).
 *
 * Each rule of the ruling is one named leaf, so that a change of the ruling is a few lines: VengeanceFirst,
 * VengeanceLater, VengeanceStep, VengeanceCap and VengeanceShown, with VengeanceTicked for the update itself.
 */

namespace Shared
{
    /// Registers the rows of Vengeance on `registry`: a DamageTaken row on each of the four passives, a PeriodicTick
    /// row and an AuraRemove row on the buff; answers 6, the rows registered.
    uint32 RegisterVengeance(SpellHandlerRegistry& registry);

    /// The four tanks' passives: the warrior's, the paladin's, the death knight's and the druid's.
    uint32 const VENGEANCE_WARRIOR = 93098;
    uint32 const VENGEANCE_PALADIN = 84839;
    uint32 const VENGEANCE_DEATH_KNIGHT = 93099;
    uint32 const VENGEANCE_DRUID = 84840;

    /// The buff the tank casts at himself (attack power, ranged attack power, a 2000 ms periodic dummy).
    uint32 const VENGEANCE_BUFF = 76691;

    /// What a dispel of the buff casts at the tank: it cannot be regained for 20 seconds.
    uint32 const TRANQUILIZED = 84958;

    /// The effect of the buff that ticks (the periodic dummy); the other two are its attack power auras.
    SpellEffectIndex const VENGEANCE_TICK_EFFECT = EFFECT_INDEX_2;

    /// The script words of the buff's holder (AuraHandle::ScriptWord).
    SpellEffectIndex const VENGEANCE_VALUE_WORD = EFFECT_INDEX_0;   ///< the value, in hundredths of a point
    SpellEffectIndex const VENGEANCE_STEP_WORD = EFFECT_INDEX_1;    ///< what an empty window takes off, in hundredths
    SpellEffectIndex const VENGEANCE_WINDOW_WORD = EFFECT_INDEX_2;  ///< the damage taken since the last update

    /// The three words, as the update reads them: the value and the step in hundredths of an attack power point, and
    /// the window in damage.
    struct VengeanceWords
    {
        int64 value;
        int64 step;
        int64 window;
    };

    /// The cap, in whole attack power points: `stamina` plus a tenth of `baseHealth` (the base health the unit is
    /// created with, not its maximum). A ruling, medium confidence: the notes of patch 4.3.0 base the cap on the
    /// health and the Stamina, and the era guides (2011-01-10) give it as the Stamina plus a tenth of the base health.
    int64 VengeanceCap(uint32 stamina, uint32 baseHealth);

    /// What the first hit gives, in hundredths of a point: 33% of `hit`, the damage left and the part absorbed. The
    /// notes of patch 4.3.0 (at least 33% of the damage taken in the last 2 seconds) and the retail 4.3.4 capture
    /// (2012-05-28): a hit of 12 gave 4 and a hit of 9 gave 3. It is also the least the buff is set to at an update,
    /// from the window's damage.
    int64 VengeanceFirst(uint32 hit);

    /// What a later hit adds to the value, in hundredths of a point: `percent` (the passive's first effect, 5) of
    /// `hit`.
    int64 VengeanceLater(uint32 hit, int32 percent);

    /// What an empty 2 second window takes off a buff whose value at its last gain was `value`, in hundredths of a
    /// point, truncated: 12% of it. Ruling P1: the fit of the two series the retail 4.3.4 capture (2012-05-28) holds
    /// (16 integers), rounding the shown amount up.
    int64 VengeanceStep(int64 value);

    /// The attack power the effects show for `value` (hundredths of a point): its whole part rounded up; 0 for a value
    /// at or below 0.
    int32 VengeanceShown(int64 value);

    /// The words after a 2 second update with `cap` (whole points): a window with damage sets the value to the least
    /// of the cap and the most of the value and VengeanceFirst of the window, the step to VengeanceStep of that and
    /// empties the window; an empty window takes the step off the value (a value at or below 0 is the buff's end).
    VengeanceWords VengeanceTicked(VengeanceWords words, int64 cap);

    /// A hit of `hit` (the damage left and the part absorbed) on `ctx`'s victim that gives `tank` Vengeance (the
    /// victim himself, or the warrior whose Vigilance reaches him: Vigilance's 20% is the `hit` it passes): nothing
    /// for no hit, for a dead tank or while he holds Tranquilized; with no buff of his own, the buff is cast at
    /// himself with VengeanceFirst of the hit (never above the cap), and the new holder's words take the value, its
    /// step and an empty window; with the buff up, the value gains VengeanceLater of the hit and the window the hit,
    /// both shown at the next update.
    void VengeanceGain(DamageTakenContext& ctx, Unit& tank, uint32 hit);

    /// Takes the buff off the target of `ctx` (the passive's text: "Entering Cat Form will cancel this effect").
    void EndVengeance(AuraApplyContext& ctx);
}

#endif
