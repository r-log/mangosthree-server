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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARRIOR_BLOODFRENZY_H
#define MANGOSSERVER_SPELLS_CLASSES_WARRIOR_BLOODFRENZY_H

#include "entities/unit/Unit.h"
#include "entities/unit/UnitAuras.h"
#include "spells/classes/warrior/arms/DeepWounds.h"
#include "spells/classes/warrior/arms/Rend.h"
#include "spells/hooks/AuraRemoveHook.h"

/**
 * @file BloodFrenzy.h
 * @brief What ends Blood Frenzy's debuff: header only, called by the removal rows of Rend.cpp and DeepWounds.cpp.
 *
 * Blood Frenzy (29836, 29859) puts its physical-damage debuff (30069, 30070) on a target the warrior strikes; the
 * debuff stays while the warrior's bleeds do. When one of the warrior's two bleeds, Rend's (94009) or Deep Wounds'
 * (12721), is taken off a unit and the warrior holds neither on it any more, the debuff he put on that unit goes with
 * it. Trauma (46856, 46857) is not touched: it runs its own 60 s (the 15595 data). The rows of the two bleeds sit in
 * their own files (a handler key is one file's); both call EndBloodFrenzyAfterLastBleed.
 */

namespace Warrior
{
    /// Blood Frenzy's two debuffs, the first and the second rank's: 30069 and 30070.
    uint32 const BLOOD_FRENZY_DEBUFF_RANK_1 = 30069;
    uint32 const BLOOD_FRENZY_DEBUFF_RANK_2 = 30070;

    /// Whether the debuffs end: the warrior holds neither of his bleeds on the unit any more.
    inline bool BloodFrenzyEnds(bool rendHeld, bool deepWoundsHeld)
    {
        return !rendHeld && !deepWoundsHeld;
    }

    /// The removal row of a bleed (`ctx` names the holder just taken off the target, whose caster is the warrior): when
    /// the warrior's other bleed is not on the target either, takes the warrior's two Blood Frenzy debuffs off it. The
    /// removed holder is already off the unit when the row runs, so a bleed of the same spell that stands is another
    /// holder of the warrior's. Another warrior's debuffs stay.
    inline void EndBloodFrenzyAfterLastBleed(AuraRemoveContext& ctx)
    {
        ObjectGuid const warrior = ctx.aura.CasterGuid();
        if (!BloodFrenzyEnds(ctx.target.Auras().GetSpellAuraHolder(REND_BLEED, warrior) != NULL,
                             ctx.target.Auras().GetSpellAuraHolder(DEEP_WOUNDS_BLEED, warrior) != NULL))
        {
            return;
        }
        ctx.RemoveAuraOfCaster(ctx.target, BLOOD_FRENZY_DEBUFF_RANK_1);
        ctx.RemoveAuraOfCaster(ctx.target, BLOOD_FRENZY_DEBUFF_RANK_2);
    }
}

#endif
