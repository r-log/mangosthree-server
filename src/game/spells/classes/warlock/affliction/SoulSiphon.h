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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SOULSIPHON_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_SOULSIPHON_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file SoulSiphon.h
 * @brief Soul Siphon (17804, 17805): the leaves of SoulSiphon.cpp.
 *
 * The client's text reads "Increases the amount drained by your Drain Life and Drain Soul spells by an additional 3%
 * for each of your Affliction effects on the target, up to a maximum of 9% additional effect" (rank 2: 6% and 18%). The
 * talent's first effect, a dummy effect over Drain Life, holds the step; its second, a class-script aura over Drain Life
 * and Drain Soul (family mask 0x4008), holds the cap. SoulSiphon.cpp registers a damage-done row on Drain Life (689),
 * its Soulburn twin (89420) and Drain Soul (1120): the warlock's own Affliction effects on the victim are counted and
 * the damage the channel's periodic effect is applied with is multiplied by one plus the step for each, up to the cap.
 * The done side of a periodic effect is taken once, when its aura is applied, so the count is the one the drain begins
 * with: an effect that lands during the channel raises no tick of it.
 *
 * The effects counted are the tested 4.2 list: Corruption, Bane of Agony, Bane of Doom, Seed of Corruption, Unstable
 * Affliction, Haunt, Shadow Embrace (once, whichever of its three ranks' debuffs the victim holds), the four curses
 * (Curse of the Elements, Curse of Weakness, Curse of Tongues, Curse of Exhaustion), Fear, Howl of Terror, Death Coil and
 * the Nightmare that a Fear leaves behind it (once, whichever of its two ranks). Each is the warlock's own, one for
 * each spell and not for each stack; another warlock's effect, the drains themselves, Shadowflame and Jinx's two curses
 * are not counted.
 */

namespace Warlock
{
    /// Registers Soul Siphon's rows on `registry`: the damage-done rows of 689, 89420 and 1120; answers 3, the rows
    /// registered.
    uint32 RegisterSoulSiphon(SpellHandlerRegistry& registry);

    /// The Affliction effects Soul Siphon counts, in the order of the list: how many there are, and the spell
    /// `alternative` (0 to 2) of effect `effect` (0 up to the count); 0 for an alternative the effect does not have and
    /// for an effect beyond the list. An effect with several spells is one effect when the victim holds any of them.
    std::size_t SoulSiphonEffectCount();
    uint32 SoulSiphonEffectSpell(std::size_t effect, std::size_t alternative);

    /// How many of the Affliction effects Soul Siphon counts the unit `caster` has on `victim`: each effect once, by
    /// the holder of any of its spells that `caster` cast (UnitAuras::GetSpellAuraHolder).
    uint32 SoulSiphonCount(Unit const& victim, ObjectGuid const& caster);

    /// The rank of Soul Siphon `warlock` holds, the higher of the passive auras 17804 and 17805 he holds (1 or 2); 0 for
    /// neither.
    uint32 SoulSiphonRank(Unit const& warlock);

    /// The percent of damage each effect adds at `rank`: the first effect of the rank's spell in the client's data (3,
    /// 6); 0 for rank 0, a rank above the second and a rank the data lacks.
    int32 SoulSiphonStep(uint32 rank);

    /// The most percent the effects add at `rank`: the second effect of the rank's spell (9, 18); 0 as for the step.
    int32 SoulSiphonCap(uint32 rank);

    /// The percent `count` effects add: `count` x `step`, held to `cap`; 0 for a step or a cap of 0 or less.
    int32 SoulSiphonPercent(uint32 count, int32 step, int32 cap);

    /// Multiplies `doneTotalMod` by (100 + SoulSiphonPercent) / 100 for the effects `warlock` has on `victim`, at the
    /// rank he holds.
    void SoulSiphonRaise(Unit const& warlock, Unit const& victim, float& doneTotalMod);
}

#endif
