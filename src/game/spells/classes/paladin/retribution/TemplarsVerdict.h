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

#ifndef MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_TEMPLARSVERDICT_H
#define MANGOSSERVER_SPELLS_CLASSES_PALADIN_RETRIBUTION_TEMPLARSVERDICT_H

#include "spells/classes/paladin/Paladin.h"

/**
 * @file TemplarsVerdict.h
 * @brief Templar's Verdict (85256, Retribution): the leaves of TemplarsVerdict.cpp.
 *
 * TemplarsVerdict.cpp registers an effect-value row on 85256. The spell's one effect is a weapon-percent hit of 30
 * percent; its text reads "Consumes all charges of Holy Power to increase damage dealt: 1 Holy Power: 30% Weapon
 * Damage, 2 Holy Power: 90% Weapon Damage, 3 Holy Power: 235% Weapon Damage". The row gives the effect the percent of
 * the Holy Power the cast spent (EffectValueContext::UsedHolyPower: the power the cost took, 3 under Divine Purpose),
 * read where the weapon effect reckons its value (Spell::EffectWeaponDmg).
 *
 * Templar's Verdict is one of the seven attacks Divine Purpose names and a spender of it: a launch row takes the
 * caster's Divine Purpose off as the cast goes off (Paladin::SpendDivinePurpose; the engine reads the aura when the
 * cost is taken, before the launch, so the cast went free and counted 3), and an after-cast row rolls the talent once
 * for a cast that landed (Paladin::RollDivinePurpose), after the spend.
 */

namespace Paladin
{
    /// Registers Templar's Verdict's effect-value, launch and after-cast rows (all on 85256) on `registry`; answers 3,
    /// the rows registered.
    uint32 RegisterTemplarsVerdict(SpellHandlerRegistry& registry);

    /// The weapon damage percent Templar's Verdict deals after spending `usedHolyPower`: 30, 90 or 235 for 1, 2 or 3
    /// (the 4.3.4 spell text's three values). A spend of 0, which a value read outside a cast reports, and any other
    /// count give `effectValue`, the effect's own.
    int32 TemplarsVerdictPercent(uint32 usedHolyPower, int32 effectValue);
}

#endif
