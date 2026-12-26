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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_ECLIPSE_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_BALANCE_ECLIPSE_H

#include "Platform/Define.h"
#include "spells/classes/druid/Druid.h"

struct AfterHitContext;
struct AuraApplyContext;
struct AuraRemoveContext;
class Unit;

/**
 * @file Eclipse.h
 * @brief The Eclipse bar's energy: what Wrath, Starfire, Starsurge and the Gladiator's Wildhide bonus give, which way
 * the bar travels, and the mechanics that follow the two Eclipses.
 *
 * A marker says which end the bar reached last and so where it travels: 67483 (the lunar end) toward solar, 67484 (the
 * solar end) toward lunar. Without a marker the bar's own side says: below 0 toward lunar, 0 and above toward solar.
 * The markers are put on and taken off by the Eclipse mastery driver's row (EclipsePower.cpp). Solar is the positive
 * side of the bar.
 */

namespace Druid
{
    uint32 const ECLIPSE_MASTERY_DRIVER = 79577;
    uint32 const ECLIPSE_SOLAR = 48517;
    uint32 const ECLIPSE_LUNAR = 48518;
    uint32 const LUNAR_REACHED = 67483;         ///< the marker of the lunar end
    uint32 const SOLAR_REACHED = 67484;         ///< the marker of the solar end

    /// Euphoria doubles no energy once the bar is more than this far toward the next Eclipse: seen on live by two
    /// sources; not in the client data.
    int32 const EUPHORIA_REACH = 35;

    /// 1 toward solar, -1 toward lunar, from the markers held and the bar.
    int32 EclipseWay(bool lunarReached, bool solarReached, int32 bar);
    /// EclipseWay of the druid's own markers and bar.
    int32 EclipseWayOf(Unit const& druid);
    /// Whether he has the bar: he knows Starsurge.
    bool HasEclipseBar(Unit const& druid);
    /// Whether he holds Eclipse (Solar) or Eclipse (Lunar).
    bool HoldsEclipse(Unit const& druid);
    /// Whether Euphoria may double a nuke's energy, with the bar at `bar` and travelling `way`.
    bool EuphoriaMayDouble(bool inEclipse, int32 way, int32 bar);
    /// The rank of Euphoria he holds; 0 for none.
    uint32 EuphoriaOf(Unit const& druid);

    /// Wrath's energy is 13, 13, 14: each third share is one point more.
    struct WrathCount
    {
        int32 extra;                            ///< the points this Wrath gives over its base
        int32 counter;                          ///< the shares left for the next
    };
    WrathCount CountWrath(int32 counter, int32 shares);
    /// The word that keeps the shares, on his holder of the mastery driver; NULL without that holder.
    int32* WrathCounter(Unit const& druid);

    /// The energy of a landed Wrath (`toward` -1) or Starfire (`toward` 1).
    void NukeEnergy(AfterHitContext& ctx, int32 toward);

    /// A mechanic that follows the Eclipses: Eclipse.cpp owns the rows of 48517 and 48518 and hands them to its
    /// WATCHERS. `begins` is called for a real apply, a login's included.
    struct EclipseWatcher
    {
        void (*begins)(AuraApplyContext& ctx, bool solar);
        void (*ends)(AuraRemoveContext& ctx, bool solar);               // either may be NULL
    };

    /// Registers the after-hit rows of Wrath and Starsurge, the apply and remove rows of the two Eclipses and the
    /// proc rows of the Gladiator bonus; answers 8.
    uint32 RegisterEclipse(SpellHandlerRegistry& registry);
}

#endif
