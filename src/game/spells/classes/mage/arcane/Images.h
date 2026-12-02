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

#ifndef MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_IMAGES_H
#define MANGOSSERVER_SPELLS_CLASSES_MAGE_ARCANE_IMAGES_H

#include "spells/classes/mage/Mage.h"

#include <cstddef>
#include <functional>

/**
 * @file Images.h
 * @brief The leaves Images.cpp defines for the files and tests that call them.
 */

namespace Mage
{
    /// Registers Mirror Image's, Clone Me!'s and Initialize Images' scripts and the images' creature AI, whose factory
    /// is added to the creature AI registry once. Returns the rows registered.
    uint32 RegisterImages(SpellHandlerRegistry& registry);

    /// The images one summon of Mirror Image makes: their creature, the spell that summons the three of them, the spell
    /// they cast and the one they cast whenever its cooldown is over.
    struct ImageRow
    {
        uint32 creature;            ///< the image (31216)
        uint32 summonSpell;         ///< the summon of the three images (58832)
        uint32 spell;               ///< the spell the image casts (59638)
        uint32 fireBlast;           ///< the spell it casts whenever its cooldown is over (59637); 0 for none
    };

    /// The row of the image `creatureEntry`: the images without the glyph (31216), the Arcane images (47243) and the
    /// Fire images (47244); NULL for any other creature. Defined in Images.cpp.
    ImageRow const* ImageRowFor(uint32 creatureEntry);

    /// Whether a unit of `creatureEntry` whose owner is `imageOwner` is one of the images of `caster`: an image of the
    /// table (ImageRowFor) that he owns. Never for a caster of no guid. Defined in Images.cpp.
    bool IsOwnImage(uint32 creatureEntry, ObjectGuid const& imageOwner, ObjectGuid const& caster);

    /// The summon Mirror Image's dummy effect casts: with Glyph of Mirror Image (`glyphed`), the Arcane images' (88091)
    /// for a mage whose primary talent tree `primaryTree` is Arcane (799) and the Fire images' (88092) for one whose
    /// tree is Fire (851); else the images' without the glyph (58832). Defined in Images.cpp.
    uint32 ImageSummonSpell(bool glyphed, uint32 primaryTree);

    /// Whether the `count` glyph slots `glyphs` hold `glyphId` (GlyphProperties.dbc); never for 0, an empty slot's.
    /// Defined in Images.cpp.
    bool HoldsGlyph(uint32 const* glyphs, size_t count, uint32 glyphId);

    /// The spell power an image's spell takes from its mage: 75% of `spellPower`, his spell power of the spell's
    /// school when the image starts, truncated; 0 for none or less. Defined in Images.cpp.
    int32 ImageBonusDamage(int32 spellPower);

    /// The spell an image of `row` casts next: its Fire Blast when it has one and the Fire Blast's cooldown is over
    /// (`fireBlastLeftMs` at or below 0), else its spell. Defined in Images.cpp.
    uint32 ImageSpellToCast(ImageRow const& row, int32 fireBlastLeftMs);

    /// Whether an image may start a cast at a unit: one it may attack (`attackable`), not friendly to it (`friendly`),
    /// and not held by a crowd control that any damage breaks at once (`damageBreaks`,
    /// Spells::HeldByControlDamageBreaks). Defined in Images.cpp.
    bool ImageMayStrike(bool attackable, bool friendly, bool damageBreaks);

    /// Whether an image interrupts the cast it has under way: one aimed at a unit (`castsAtUnit`) that a crowd control
    /// any damage breaks at once now holds (`damageBreaks`, Spells::HeldByControlDamageBreaks), the rule
    /// ImageMayStrike applies before a cast starts. Defined in Images.cpp.
    bool ImageStopsCast(bool castsAtUnit, bool damageBreaks);

    /// The unit an image casts at: of its mage's victim, his selection and the unit that attacks him, in that order,
    /// the first `mayStrike` accepts; NULL when none does. Defined in Images.cpp.
    Unit* ImageTarget(Unit* victim, Unit* selection, Unit* attacker, std::function<bool(Unit&)> const& mayStrike);
}

#endif
