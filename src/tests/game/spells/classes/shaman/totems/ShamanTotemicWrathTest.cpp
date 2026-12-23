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

/// Tests of spells/classes/shaman/totems/TotemicWrath.cpp: the two rows it registers, in the game's table too, which of the
/// totem's casts the owner's talent lets through, and the checks run on a bare creature (update fields allocated; no
/// world, map, template or AI), which has no owner and so no talent. Scenario 1692 records the aura on the shaman and his
/// friend under each fire totem, with and without the talent.

#include "support/TestHarness.h"
#include "spells/classes/shaman/totems/TotemicWrath.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const TOTEMIC_WRATH_AURA = 77747;
    uint32 const FLAMETONGUE_TOTEM_AURA = 52109;
    uint32 const SEARING_TOTEM_ENTRY = 2523;
}

TEST(ShamanTotemicWrath_TheFileHoldsItsTwoRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterTotemicWrath(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckCastHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { TOTEMIC_WRATH_AURA, FLAMETONGUE_TOTEM_AURA })
    {
        CHECK(registry.Find<CheckCastHook>(spellId) != NULL);
        CHECK(game.Find<CheckCastHook>(spellId) == registry.Find<CheckCastHook>(spellId));
    }
    // The talent (77746) holds no row of the file.
    CHECK(registry.Find<CheckCastHook>(77746) == NULL);
}

TEST(ShamanTotemicWrath_TheTalentGivesTheTotemsAuraAndTakesFlametonguesOwnAway)
{
    CHECK(Shaman::TotemicWrathCarried(true));
    CHECK(!Shaman::TotemicWrathCarried(false));
    CHECK(!Shaman::FlametongueAuraCast(true));
    CHECK(Shaman::FlametongueAuraCast(false));
}

TEST(ShamanTotemicWrath_ATotemWithNoOwnerCastsItsOwnAuraAndNotTheTalents)
{
    SpellRowStorage wrathStorage;
    SpellEntry const& wrath = SpellRow(wrathStorage, TOTEMIC_WRATH_AURA);
    SpellRowStorage flametongueStorage;
    SpellEntry const& flametongue = SpellRow(flametongueStorage, FLAMETONGUE_TOTEM_AURA);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    BareCreature totem;
    totem.Be(SEARING_TOTEM_ENTRY, 61);
    // No owner holds no talent: Totemic Wrath's aura is refused without a report.
    CheckCastContext wrathCheck(totem, &totem, wrath, true);
    SpellHandlerOutcome<SpellCastResult> const refused = game.Dispatch<CheckCastHook>(TOTEMIC_WRATH_AURA, wrathCheck);
    CHECK(refused.IsReturn());
    CHECK_EQ(int32(refused.GetValue()), int32(SPELL_FAILED_DONT_REPORT));
    // Flametongue Totem's own aura passes.
    CheckCastContext flametongueCheck(totem, &totem, flametongue, true);
    CHECK(game.Dispatch<CheckCastHook>(FLAMETONGUE_TOTEM_AURA, flametongueCheck).IsContinue());
}
