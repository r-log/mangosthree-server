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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DEATHSEMBRACE_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_DEATHSEMBRACE_H

#include "spells/classes/warlock/Warlock.h"

/**
 * @file DeathsEmbrace.h
 * @brief Death's Embrace (47198, 47199, 47200): the leaves of DeathsEmbrace.cpp.
 *
 * The client's text reads "While at or below 25% health, your Drain Life heals an additional 1% of your total health.
 * Increases the damage done by your Shadow Spells by 4% when your target is at or below 25% health" (the ranks give 1,
 * 2 and 3 and 4, 8 and 12). The talent's first effect, a dummy effect over Drain Life, holds the heal; its second, a
 * class-script aura over the warlock's Shadow spells (family mask 0x00082483 / 0x00059913), holds the damage; its third
 * holds the 25 on the first rank. The retail 4.3.4 sniff (build 15595, 2012-05-28) shows a Corruption ticking 2,399,
 * 2,398 and 2,399 with its target at 30%, 25.3% and 16% of its health (packets 154883, 155498 and 156116) and an
 * Unstable Affliction 2,161 and 2,161 at 26.8% and 16% (packets 155434 and 156085): a damage over time keeps the
 * amount it had when it was applied, with no step as its target crosses 25%.
 *
 * DeathsEmbrace.cpp registers a damage-done row on each warlock or demon Shadow damage spell the second effect's mask
 * names in the client's data (the creature copies the mask also names are not keyed): Shadow Bolt, Corruption, Bane of Agony, Bane of Doom, Death Coil, Shadowburn, Seed of Corruption and
 * its two detonations, Unstable Affliction, Shadowfury, Shadowflame's hit, Haunt, and the Succubus's Lash of Pain
 * (7814, a demon's spell read through its owner's talent). The done side of a direct hit is reckoned at the hit and
 * that of a periodic effect once, when its aura is applied (or refreshed), so the victim's health is read then; the
 * victim at or below the percent of the first rank's third effect raises the damage by the rank's second effect.
 * Drain Life's heal is DrainLife.cpp's, which asks DeathsEmbraceRank and DeathsEmbraceHealExtra of the warlock's own
 * health. Drain Life and Drain Soul are not in the mask.
 */

namespace Warlock
{
    /// Registers Death's Embrace's rows on `registry`: a damage-done row on each of the spells of DeathsEmbraceSpellIds;
    /// answers their number.
    uint32 RegisterDeathsEmbrace(SpellHandlerRegistry& registry);

    /// The spells whose damage Death's Embrace raises, in ascending order, and how many.
    uint32 const* DeathsEmbraceSpellIds();
    std::size_t DeathsEmbraceSpellIdCount();

    /// The rank of Death's Embrace `warlock` holds, the highest of the passive auras 47198, 47199 and 47200 he holds
    /// (1 to 3); 0 for none.
    uint32 DeathsEmbraceRank(Unit const& warlock);

    /// Whether `health` of `maxHealth` is at or below `percent` of it (`health` x 100 <= `maxHealth` x `percent`, exact:
    /// 2500 of 10000 is at 25, 2501 is not); false for a maximum of 0 and for a percent below 0.
    bool AtOrBelowPercent(uint32 health, uint32 maxHealth, int32 percent);

    /// The percent of health at or below which Death's Embrace acts: the third effect of its first rank in the client's
    /// data (25); 0 when the data lacks it.
    int32 DeathsEmbraceThreshold();

    /// The percent `rank` raises the damage by: the second effect of the rank's spell in the client's data (4, 8, 12);
    /// 0 for rank 0, a rank above the third and a rank the data lacks.
    int32 DeathsEmbraceDamagePercent(uint32 rank);

    /// The percent of his health `rank` adds to Drain Life's heal: the first effect of the rank's spell (1, 2, 3); 0 for
    /// rank 0, a rank above the third and a rank the data lacks.
    int32 DeathsEmbraceHealPercent(uint32 rank);

    /// The factor `rank` puts on the damage done to a victim with `victimHealth` of `victimMaxHealth`:
    /// (100 + DeathsEmbraceDamagePercent) / 100 when the victim is at or below DeathsEmbraceThreshold of its health, 1
    /// for rank 0 and above it.
    float DeathsEmbraceFactor(uint32 rank, uint32 victimHealth, uint32 victimMaxHealth);

    /// The percent `rank` adds to Drain Life's heal of a warlock with `health` of `maxHealth`: DeathsEmbraceHealPercent
    /// while he himself is at or below DeathsEmbraceThreshold of his health, else 0.
    int32 DeathsEmbraceHealExtra(uint32 rank, uint32 health, uint32 maxHealth);

    /// Multiplies `doneTotalMod` by DeathsEmbraceFactor of the rank held by `caster`, or by `caster`'s owner when he has
    /// one (a demon's spells take its owner's talents), for a victim of `victim`'s health.
    void DeathsEmbraceRaise(Unit const& caster, Unit const& victim, float& doneTotalMod);
}

#endif
