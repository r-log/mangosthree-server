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

#ifndef MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_FERALSETS_H
#define MANGOSSERVER_SPELLS_CLASSES_DRUID_FERAL_FERALSETS_H

#include "spells/classes/druid/Druid.h"

struct AfterCastContext;
struct AuraRemoveContext;

/**
 * @file FeralSets.h
 * @brief The Feral set bonuses: tier 8's two pieces (64752), tier 11's four (90165), tier 12's two (99001) and four
 * (99009).
 */

namespace Druid
{
    /// One tick of the burn tier 12 leaves: `percent` of the `dealt` damage without the target's own damage-taken
    /// multiplier `taken` (the burn's ticks take it again), over `ticks` ticks (Combat::DotShareTick). A `taken` of 0
    /// or less counts as none.
    int32 FieryClawsTick(uint32 dealt, float taken, uint32 percent, uint32 ticks);

    /// The chance of a finishing move to lengthen Berserk: `perPoint` for each combo point, at most 100.
    int32 FinisherChance(float perPoint, uint32 comboPoints);

    /// Tier 12, four pieces: a finishing move of `ctx.caster` may lengthen his Berserk (both of its auras). A finisher
    /// that hit no enemy gives nothing; Savage Roar, cast on himself, always counts. The points are those the cast
    /// was made with (AfterCastContext::UsedComboPoints): a target it killed no longer leaves them on him.
    void FinisherLanded(AfterCastContext& ctx);

    /// Tier 12, four pieces: a Barkskin that ran out, not one taken off, leaves Smokescreen (99011).
    void BarkskinRanOut(AuraRemoveContext& ctx);

    /// The proc and after-cast rows of the set bonuses; answers 8.
    uint32 RegisterFeralSets(SpellHandlerRegistry& registry);
}

#endif
