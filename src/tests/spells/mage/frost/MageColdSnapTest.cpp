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

/// Tests of the mage's Cold Snap, the script of spells/classes/mage/frost/ColdSnap.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/frost/ColdSnap.h"

TEST(MageScripts_ColdSnapResetsTheFrostSpellsAndTheFrostfireOrb)
{
    // The client's rows: Frost Nova 122 (frost, 25 s), Ice Block 45438 (frost, 5 min), the Frostfire Orb 92283 (fire
    // in its own row, 60 s), Flame Orb 82731 (fire, 60 s), Cold Snap 11958 (frost, 8 min), Frostbolt 116 (frost, no
    // cooldown), Fire Blast 2136 (fire, 8 s).
    CHECK(Mage::ColdSnapResets(122, SPELLFAMILY_MAGE, SPELL_SCHOOL_MASK_FROST, 25000));
    CHECK(Mage::ColdSnapResets(45438, SPELLFAMILY_MAGE, SPELL_SCHOOL_MASK_FROST, 300000));
    CHECK(Mage::ColdSnapResets(92283, SPELLFAMILY_MAGE, SPELL_SCHOOL_MASK_FIRE, 60000));
    CHECK(!Mage::ColdSnapResets(82731, SPELLFAMILY_MAGE, SPELL_SCHOOL_MASK_FIRE, 60000));
    CHECK(!Mage::ColdSnapResets(11958, SPELLFAMILY_MAGE, SPELL_SCHOOL_MASK_FROST, 480000));
    CHECK(!Mage::ColdSnapResets(116, SPELLFAMILY_MAGE, SPELL_SCHOOL_MASK_FROST, 0));
    CHECK(!Mage::ColdSnapResets(2136, SPELLFAMILY_MAGE, SPELL_SCHOOL_MASK_FIRE, 8000));

    // A mage spell whose mask holds fire and frost counts by its frost (84721, 6 s); a frost spell of another family
    // (the death knight's Mind Freeze 47528, 10 s) and the Frostfire Orb's id under another family do not.
    CHECK(Mage::ColdSnapResets(84721, SPELLFAMILY_MAGE, SPELL_SCHOOL_MASK_FIRE | SPELL_SCHOOL_MASK_FROST, 6000));
    CHECK(!Mage::ColdSnapResets(47528, SPELLFAMILY_DEATHKNIGHT, SPELL_SCHOOL_MASK_FROST, 10000));
    CHECK(!Mage::ColdSnapResets(92283, SPELLFAMILY_GENERIC, SPELL_SCHOOL_MASK_FIRE, 60000));
}
