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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_FELHUNTER_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_FELHUNTER_H

#include "spells/classes/warlock/Warlock.h"

#include <cstddef>

/**
 * @file Felhunter.h
 * @brief The Felhunter's Shadow Bite (54049) and Devour Magic (19505 and the heal 19658), with Glyph of Felhunter
 * (56249): the leaves of Felhunter.cpp.
 *
 * The 4.3.4 client data's text of Shadow Bite reads "Bite the enemy, causing ${$M1+(1.228*($SP*0.5))} Shadow damage plus
 * an additional $s3% damage for each of your damage over time effects on the target": the third effect holds the 30. The
 * percent is taken of the whole hit, its base and its spell power share together. The 3.3.5 rule the engine ran before
 * added it to the base roll before the spell power. The retail 4.3.4 sniff (build 15595, 2012-05-28) holds hits of 4566
 * to 5196 with no effect of the owner's on the target and of 5880 and 6373 with three, a rise below the ninety percent
 * the whole-hit reading gives; Felhunter.cpp registers a done row on 54049 that multiplies the whole hit by one plus
 * that percent for each of the owner's effects (ShadowBiteFactor, OwnDamageOverTimeCount).
 *
 * Devour Magic's text reads "If an effect is devoured, the Felhunter$?s56249[ and Warlock][] will be healed for
 * ${$19658m1+(($SP*0.5)*0.3)}": the heal 19658 holds the amount in its own first effect, a value that scales with the
 * level of whoever casts it (1,283 at level 85, 1,149 at 80), and a spell power coefficient of 0.3 on the demon's spell
 * power (half its owner's). 19658 is a heal of damage class none, which takes no spell power, so Felhunter.cpp
 * registers an effect-value row on it that adds the coefficient's share (DevourMagicHeal), and an after-hit row that
 * casts the heal again at the owner when the owner holds Glyph of Felhunter and the heal was the demon's own.
 */

namespace Warlock
{
    /// Registers the Felhunter's rows on `registry`: the damage-done row of 54049, the effect-value row and the after-hit
    /// row of 19658; answers 3, the rows registered.
    uint32 RegisterFelhunter(SpellHandlerRegistry& registry);

    /// The warlock spells whose holders count as damage over time effects for Shadow Bite, each a spell of the client's
    /// data of the warlock's skill lines with a periodic damage effect on its target, by spell id, ascending: Corruption
    /// (172), Immolate (348), Bane of Doom (603), Drain Life (689), Bane of Agony (980), Drain Soul (1120), Seed of
    /// Corruption (27243), Unstable Affliction (30108), Shadowflame (47960) and Drain Life under Soulburn (89420); and
    /// Burning Embers (85421), Soul Fire's talent effect over time, which has no spell family or skill line in the
    /// client's data (the 3.3.5 rule counted it too). Hellfire and Rain of Fire damage around their caster or a place
    /// and put no effect on a target.
    uint32 const* OwnDamageOverTimeIds();

    /// How many ids OwnDamageOverTimeIds lists.
    std::size_t OwnDamageOverTimeIdCount();

    /// How many of `victim`'s holders of the spells OwnDamageOverTimeIds lists were cast by `owner`: one for each
    /// spell, whatever its stacks and effects.
    uint32 OwnDamageOverTimeCount(Unit const& victim, ObjectGuid const& owner);

    /// What Shadow Bite's done multiplier is for `count` damage over time effects of its owner on the target, when
    /// `percent` (the spell's third effect, 30) is the share each adds: 1 + percent x count / 100.
    float ShadowBiteFactor(uint32 count, int32 percent);

    /// The heal Devour Magic gives for a first effect of `scaled` (19658's own value at the demon's level) by a demon
    /// of `spellPower` for a spell power coefficient of `coefficient` (the heal's first effect, 0.3): the value and the
    /// coefficient's share of the spell power, the fraction cut off; the value alone for a spell power or a
    /// coefficient of 0 or less.
    int32 DevourMagicHeal(int32 scaled, float coefficient, int32 spellPower);

    /// Whether a heal of Devour Magic that went through is cast again at the warlock: the heal was the demon's own (it
    /// healed the demon itself, `healedSelf`) and the warlock holds Glyph of Felhunter (`ownerHoldsGlyph`).
    bool DevourMagicHealsOwner(bool healedSelf, bool ownerHoldsGlyph);
}

#endif
