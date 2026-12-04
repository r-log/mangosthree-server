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

#ifndef MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_EARTHLIVINGWEAPON_H
#define MANGOSSERVER_SPELLS_CLASSES_SHAMAN_RESTORATION_EARTHLIVINGWEAPON_H

#include "spells/classes/shaman/Shaman.h"

/**
 * @file EarthlivingWeapon.h
 * @brief Earthliving Weapon (51730, equip spell 52007): which heals roll its proc: the leaves of EarthlivingWeapon.cpp.
 *
 * EarthlivingWeapon.cpp registers a check-proc row on 52007. The aura's own proc (spell_proc_event: a 20 percent chance
 * on a successful heal) carries no class mask, so every heal his spells make would roll it; the row lets only his direct
 * heals roll. The 4.3.4 client's text of 51730 reads "each heal has a 20% chance to trigger the Earthliving effect on the
 * target"; patch 4.0.3a gave a single hop of Chain Heal a quarter of the chance, and the Healing Rain's ticks a greatly
 * reduced one (taken as the same quarter); the heals of Ancestral Awakening and Cleansing Waters never proc it, and
 * neither do the Earthliving heal itself (51945) and a totem's heals. Which other heals roll the full chance is not
 * settled by any source: Healing Wave, Healing Surge, Greater Healing Wave, Riptide's direct heal and Unleash Life's
 * heal do here. Earthliving keeps no internal cooldown, and a heal over time's tick never reaches the row (the aura's
 * proc flags name no periodic event).
 *
 * The chance is the row's: the database holds the aura's own chance at 100 (the engine's roll always passes), and the
 * row rolls (20 + the Blessing of the Eternals' bonus) x the heal's share / 100 percent, only where the share is above
 * 0. Blessing of the Eternals (51554, 51555) adds 40 or 80 to the 20 when the healed unit stands below 35 percent of its
 * health: the proc of a heal runs before the heal is dealt (Spell::DoAllEffectOnTarget calls ProcDamageAndSpell, then
 * DealHeal), so the victim's health at the row is the health the heal met.
 */

namespace Shaman
{
    /// The chance of the proc in percent before any bonus: "each heal has a 20% chance to trigger the Earthliving
    /// effect" (51730's text).
    float const EARTHLIVING_CHANCE = 20.0f;

    /// Registers Earthliving Weapon's check-proc row on `registry`; answers 1, the rows registered.
    uint32 RegisterEarthlivingWeapon(SpellHandlerRegistry& registry);

    /// The percent of the proc's own chance that a heal of the spell `healSpellId` keeps: 100 for Healing Wave (331),
    /// Healing Surge (8004), Greater Healing Wave (77472), Riptide (61295) and Unleash Life (73685); 25 for Chain Heal
    /// (1064) and Healing Rain (73921); 0 for every other spell.
    uint32 EarthlivingShare(uint32 healSpellId);

    /// The chance in percent of the proc for a heal that keeps `share` percent of it: (`baseChance` + `eternals`) x
    /// `share` / 100, with `eternals` the Blessing of the Eternals' bonus (0 when none applies); 0 for a negative sum.
    float EarthlivingChance(float baseChance, int32 eternals, uint32 share);

    /// Whether the health `health` of a unit of the largest health `maxHealth` is below 35 percent (Blessing of the
    /// Eternals' threshold, the talent's text): the health under 35 percent of the largest, and false for a largest of
    /// 0.
    bool BelowEternalsThreshold(uint32 health, uint32 maxHealth);

    /// Whether the proc of a heal of the spell `healSpellId` stays, for a shaman whose Blessing of the Eternals gives
    /// `eternals` percent here: a heal that keeps no share is dropped without a roll; any other rolls
    /// `roll(EarthlivingChance(20, eternals, share))`, `roll` taking a chance in percent as roll_chance_f does.
    template <typename Roll>
    bool EarthlivingKeeps(uint32 healSpellId, int32 eternals, Roll roll)
    {
        uint32 const share = EarthlivingShare(healSpellId);
        return share != 0 && roll(EarthlivingChance(EARTHLIVING_CHANCE, eternals, share));
    }
}

#endif
