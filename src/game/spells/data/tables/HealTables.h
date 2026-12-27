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

#ifndef MANGOSSERVER_SPELLS_DATA_TABLES_HEALTABLES_H
#define MANGOSSERVER_SPELLS_DATA_TABLES_HEALTABLES_H

#include "Platform/Define.h"

/**
 * @file HealTables.h
 * @brief How a heal is counted: the bonus it takes, the damage class its rule reads, the damage and heal spells a
 *        spell casts in its place (Penance).
 */

/// The damage and the heal a spell casts on an enemy or a friend in its place.
struct SpellHurtHeal
{
    uint32 hurt;
    uint32 heal;
};

/// Penance's damage and heal spells; NULL for any other spell.
SpellHurtHeal const* FindPenanceSpells(uint32 spellId);

namespace Spells
{
    /// Whether a heal of `spellId` takes none of its caster's healing-done bonus (UnitCombat::SpellHealingBonusDone):
    /// the amount it was cast with heals, before the target's taken side and a crit. Glyph of Power Word: Shield's heal
    /// (56160), whose retail heals are a fifth of the shield and twice that on a crit, and Divine Touch's heal (63544),
    /// cast for a share of a Renew tick that already holds the done bonus, and Light of the Ancient Kings (86678), the
    /// Holy guardian's copy of a heal: its amount holds the paladin's healing-done percents (Avenging Wrath, Divinity,
    /// Conviction) already, and the guardian, whose heal it is, adds nothing of its own. Lifebloom's bloom (33778): the
    /// amount it is cast with holds the druid's spell power and bonuses (Lifebloom.cpp).
    bool HealTakesNoDoneBonus(uint32 spellId);

    /// Whether a heal of a percent of health (SPELL_EFFECT_HEAL_PCT) of `spellId` rolls a critical: Chimera Shot's
    /// (53353), whose retail heals are 5% of the hunter's health and twice that.
    bool PercentHealCrits(uint32 spellId);

    /// Whether a heal of `spellId` whose damage class is none acts as a spell heal, as HealRuleDamageClass takes it:
    ///  - it takes its caster's healing-done bonus (UnitCombat::SpellHealingBonusDone): its spell power at its
    ///    coefficient, his healing-done percent and his spell modifiers;
    ///  - it takes the healed unit's taken bonuses (UnitCombat::SpellHealingBonusTaken): its taken spell power and the
    ///    healing-received auras its caster put on the unit (Grace);
    ///  - it rolls its crit as a magic heal (UnitCombat::IsSpellCrit): its caster's crit, the unit's crit-from-caster
    ///    auras.
    /// Divine Hymn's heal (64844, coefficient 0.429 in the client's data) and Lightwell's Renew (7001), whose
    /// DefenseType is 0 while Grace's class mask names both and Holy Word: Serenity's names 64844, and Unleash Life's
    /// heal (73685, coefficient 0.201 in the client's data, DefenseType 0 while Resurgence's text names its crits and
    /// Nature's Blessing's mask names it) and Cleansing Waters' two heals (86958 and 86961, coefficients 0.282 and 0.141
    /// in the client's data, a crit named by Ancestral Healing's mask), Light of Dawn (85222, coefficient 0.132 in the
    /// client's data, a heal that takes Glyph of Light of Dawn's percent), Enlightened Judgements' two heals (87188,
    /// 87189, coefficients 0.101 and 0.202) and Protector of the Innocent's three (94286, 94288, 94289, coefficients
    /// 0.0182, 0.0357 and 0.0539) and Lifebloom's bloom (33778), none with a "cannot crit" attribute, alone; every
    /// other heal of damage class none
    /// does none of these.
    bool HealActsAsSpellHeal(uint32 spellId);

    /// The damage class the heal rules take a spell of `spellId` whose client damage class is `damageClass` as:
    /// SPELL_DAMAGE_CLASS_MAGIC for a class-none heal HealActsAsSpellHeal names, `damageClass` for any other spell.
    /// UnitCombat::SpellHealingBonusDone, UnitCombat::SpellHealingBonusTaken and UnitCombat::IsSpellCrit switch on it.
    uint32 HealRuleDamageClass(uint32 spellId, uint32 damageClass);

    /// Whether a heal of `spellId` ignores the healed unit's healing-taken percent (SPELL_AURA_MOD_HEALING_PCT, read
    /// by UnitCombat::SpellHealingBonusTaken). Echo of Light's heal over time (77489), whose retail ticks keep their
    /// amount while Guardian Spirit's +60% is on the unit they heal alone, and Light of the Ancient Kings (86678), the
    /// Holy guardian's copy of a paladin's heal: the amount it is cast with is the heal as the first healed unit took
    /// it, with its taken percent in it already, so the copy does not take it a second time. The tenth the allies
    /// around that unit get ignores each ally's own percent too (no client text settles it).
    bool HealIgnoresTakenPercent(uint32 spellId);

    /// How many halves of its points Beacon of Light's holder is healed for after a heal of spellId on another
    /// unit: 2 for Holy Light (all of it), 1 for Flash of Light, Holy Shock's heal, Divine Light, Light of Dawn and
    /// Word of Glory (half of it), 0 for every other heal.
    uint32 BeaconShares(uint32 spellId);

    /// Beacon of Light's aura (53563), the one a paladin gives his holder: the heal prediction finds its holder by
    /// it, and Tower of Radiance asks for it on the healed unit.
    uint32 BeaconAura();
}

#endif
