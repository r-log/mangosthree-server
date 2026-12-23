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

/// Tests of priest/holy/PrayerOfHealing.cpp: the one proc row it registers on Glyph of Prayer of Healing (55680), in
/// the game's table too, the base point of the heal over time it casts (half the glyph's percent of the heal, which
/// the spell spreads over its two ticks) and the event it refuses (no unit healed). The cast needs a map: its landing
/// is a scenario's. The scripts run on bare Creatures (update fields allocated; no world, map, template or AI).

#include "support/TestHarness.h"
#include "spells/classes/priest/holy/PrayerOfHealing.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "game/spells/classes/priest/PriestTestHelpers.h"

#include <cstddef>

using namespace PriestTests;

namespace
{
    uint32 const GLYPH_OF_PRAYER_OF_HEALING = 55680;
}

TEST(PriestPrayerOfHealing_TheFileHoldsOneProcRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Priest::RegisterPrayerOfHealing(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    CHECK(registry.Find<OnProcHook>(GLYPH_OF_PRAYER_OF_HEALING) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<OnProcHook>(GLYPH_OF_PRAYER_OF_HEALING) ==
          registry.Find<OnProcHook>(GLYPH_OF_PRAYER_OF_HEALING));
    CHECK(registry.Find<OnProcHook>(56161) == NULL);
}

TEST(PriestPrayerOfHealing_TheHealOverTimeHoldsHalfTheGlyphsPercentOfTheHeal)
{
    // The glyph's 20 gives a tenth of the heal; the fraction is dropped.
    CHECK_EQ(Priest::GlyphHealPoints(1000, 20), int32(100));
    CHECK_EQ(Priest::GlyphHealPoints(1009, 20), int32(100));
    CHECK_EQ(Priest::GlyphHealPoints(1000, 15), int32(75));
    CHECK_EQ(Priest::GlyphHealPoints(0, 20), int32(0));
}

TEST(PriestPrayerOfHealing_ItRefusesAnEventWithNoUnitHealedAndLeavesOtherEffectsToTheEngine)
{
    AddPriestProcEffectRows();
    SpellHandlerRegistry registry;
    Priest::RegisterPrayerOfHealing(registry);
    BareCreature priest;
    BareCreature healed;
    SpellHandlerOutcome<SpellAuraProcResult> noVictim = DispatchProc(registry, priest, GLYPH_OF_PRAYER_OF_HEALING,
                                                                     EFFECT_INDEX_0, NULL, NULL, 900, 20);
    CHECK(noVictim.IsReturn());
    CHECK_EQ(int(noVictim.GetValue()), int(SPELL_AURA_PROC_FAILED));

    // With a unit healed the store, which lacks 56161, ends the proc (FAILED); nothing lands on either unit.
    SpellHandlerOutcome<SpellAuraProcResult> noStore = DispatchProc(registry, priest, GLYPH_OF_PRAYER_OF_HEALING,
                                                                    EFFECT_INDEX_0, &healed, NULL, 900, 20);
    CHECK(noStore.IsReturn());
    CHECK_EQ(int(noStore.GetValue()), int(SPELL_AURA_PROC_FAILED));
    CHECK(DispatchProc(registry, priest, GLYPH_OF_PRAYER_OF_HEALING, EFFECT_INDEX_1, &healed, NULL, 900, 20)
              .IsContinue());
    CHECK(priest.Auras().GetSpellAuraHolderMap().empty());
    CHECK(healed.Auras().GetSpellAuraHolderMap().empty());
}
