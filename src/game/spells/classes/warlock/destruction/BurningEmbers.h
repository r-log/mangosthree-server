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

#ifndef MANGOSSERVER_SPELLS_CLASSES_WARLOCK_BURNINGEMBERS_H
#define MANGOSSERVER_SPELLS_CLASSES_WARLOCK_BURNINGEMBERS_H

#include "spells/classes/warlock/Warlock.h"

class Unit;

/**
 * @file BurningEmbers.h
 * @brief Burning Embers (91986, 85112): the leaves of BurningEmbers.cpp.
 *
 * The client's text of Burning Embers reads "Your Soul Fire and your Imp's Firebolt cause a Burning Ember
 * damage-over-time effect on the target equal to $s1% of the damage done lasting $85421d. The Burning Ember effect deals
 * up to ${($SP*0.7+$m2)/7} fire damage every $85421t1 sec for $85421d" (rank 2 reads $SP*1.4): the talent's first effect
 * is a dummy aura holding the percent (25 and 50), its second a dummy aura holding the flat part of the cap (its scaled
 * value: 70 and 141 at level 85), and the ember is the spell 85421, a periodic fire damage effect of seven ticks, one a
 * second, with no data of its own (base points 0 and no coefficient). The world's proc row (spell_proc_event, entry
 * 91986, the second rank takes it) names Soul Fire's hit on the first effect, so the engine reaches the first effect's
 * aura once for each hit of Soul Fire and the second's for the same hit with no mask of its own.
 *
 * One ember stands on a target for each warlock, whichever of his two sources puts it there: each hit adds its share
 * (the percent of the hit, over the seven ticks) to the tick the ember holds, up to the cap, and puts the ember back to
 * its whole seven seconds. The ember is cast with the new tick as its base points, and the caster's own cast of a spell he
 * already has on the unit replaces the holder with the new amount, keeping the tick that is due; another warlock's ember
 * stands beside his (StandsPerCaster, UnitAuras.cpp). The tick takes no done bonus a second time: it is the share of a
 * hit that already holds the warlock's. The periodic done step already returns for a spell with no class options, as
 * 85421 is (and the client marks it with no damage modifiers); Spells::DamageTakesNoDoneBonus lists it as a guard. Soul Fire's hit reaches BurningEmbers.cpp's on-proc row, which casts the ember as the talent's own trigger;
 * the Imp's Firebolt is no spell of the warlock, so its hit reaches pets/Imp.cpp's after-hit row, which casts the ember
 * as the warlock himself (his own cast of 85421: the ember is his, his threat and his log, and a cast of the Imp's would
 * make the Imp its caster).
 */

namespace Warlock
{
    /// Registers Burning Embers' row on `registry`: the on-proc row of 91986 and 85112; answers 2, the rows registered.
    uint32 RegisterBurningEmbers(SpellHandlerRegistry& registry);

    /// The spell of the ember a hit of Soul Fire or of the Imp's Firebolt puts on its target.
    uint32 BurningEmberSpell();

    /// The rank of the talent spell `talentSpellId`: 1 for 91986, 2 for 85112, 0 for any other spell.
    uint32 BurningEmbersRank(uint32 talentSpellId);

    /// `warlock`'s own holder of his talent: that of the second rank when he holds it, else that of the first; NULL when
    /// he holds neither. `rank` is set to the rank of the holder found (1 or 2) and left as it was for NULL.
    SpellAuraHolder* BurningEmbersTalentOf(Unit& warlock, uint32& rank);

    /// The most a tick of the ember may be for a warlock of `spellPower` fire spell power holding the talent's `rank` and
    /// its flat part `flatCap` (the talent's second effect): (`spellPower` x 7 / 10 x `rank` + `flatCap`) / 7, the
    /// client's text ($SP*0.7 for rank 1, $SP*1.4 for rank 2, plus the second effect, over the ember's seven ticks). A
    /// spell power below 0 counts as 0 and a flat part below 0 as 0, so the cap is never negative.
    int32 EmberCap(int32 spellPower, uint32 rank, int32 flatCap);

    /// The tick the ember holds after a hit of `damage` (the hit as it was dealt, after the target's reduction and
    /// with a crit in it) while it held `currentTick` (0 for none): `currentTick` plus `damage` x `percent` / 100 / 7
    /// (the seven ticks of the ember), cut as the engine cuts, and no more than EmberCap(`spellPower`, `rank`,
    /// `flatCap`). A cap of 0 (no spell power and no flat part: the talent holds no value to cap by) leaves the tick
    /// uncapped. A hit of 0 or less, or a percent of 0 or less, adds nothing: the answer is the tick the ember holds
    /// (at most the cap), 0 when it holds none.
    int32 BurningEmberTick(int32 damage, int32 percent, uint32 rank, int32 spellPower, int32 flatCap, int32 currentTick);

    /// The tick `warlock`'s ember on `victim` is to hold after a hit of `damage` of Soul Fire or of his Imp's Firebolt,
    /// under his talent of `rank` whose first effect holds `percent` and whose second `flatCap`: BurningEmberTick of the
    /// hit, the warlock's fire spell power (UnitCombat::SpellBaseDamageBonusDone, the figure his demons scale by) and
    /// the tick of his own holder of the ember on `victim` (0 when there is none). 0 when nothing lands.
    int32 EmberTickAfterHit(Unit& warlock, Unit& victim, uint32 damage, uint32 rank, int32 percent, int32 flatCap);
}

#endif
