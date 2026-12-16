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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_ANCESTRALHEALING_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_ANCESTRALHEALING_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file AncestralHealing.h
 * @brief Ancestral Healing (16176, 16235): the two effects of its proc row, Ancestral Fortitude on a critical heal and
 * Ancestral Vigor on a heal: the leaves of AncestralHealing.cpp.
 *
 * The talent's effect 0 triggers Ancestral Fortitude (16177, 16236: physical damage taken down by 5 or 10 percent for
 * 15 s) on the ally a critical heal of the shaman's lands on; effect 1 holds 5 or 10 (the percent of the heal) for
 * Ancestral Vigor (105284: the ally's maximum health up by that amount for 15 s), "up to a maximum of 10% of their
 * health" (the talent's text). The database widens the proc row to hit and crit and to the heals the two effects name
 * (the masks decide which heal reaches which effect); the engine's trigger handler would give Fortitude on every hit,
 * so the on-proc row answers both effects itself: Fortitude on a critical heal only, Vigor for a heal that is not a
 * proc's. The event's damage is the whole heal, overheal included; each heal adds its share to the Vigor the ally
 * holds, up to the cap.
 */

namespace Shaman
{
    /// Registers Ancestral Healing's on-proc rows (16176, 16235) on `registry`; answers 2, the rows registered.
    uint32 RegisterAncestralHealing(SpellHandlerRegistry& registry);

    /// The amount of the ally's maximum health the Vigor gives after a heal of `heal`: `current` (the amount of the
    /// Vigor the ally holds of the shaman's, 0 for none) plus `rankPercent` of the heal, the share held to 10 percent
    /// of `maxHealth` and the sum held to the same cap (the talent's text). It adds: the retail 4.3.4 sniff (build
    /// 15595) shows 19 of 19 steps adding 10.0% of the heal. 0 for a heal or a maximum of 0 with no Vigor held.
    int32 AncestralVigorAmount(int32 rankPercent, uint32 heal, uint32 maxHealth, int32 current);

    /// Whether a heal of `spellId` gives Ancestral Vigor: false for the procs and the totem (Earth Shield's heal 379,
    /// Earthliving's heal 51945, Ancestral Awakening's heal 52752, Healing Stream's heal 52042 and its aura 5672) and for
    /// Cleansing Waters' heals (86958, 86961: "does not apply to heals from procs", and the retail captures gave their
    /// targets none); true for any other spell.
    bool AncestralHealingVigorHeal(uint32 spellId);
}

#endif
