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

/// Tests of spells/classes/shaman/restoration/HealingWave.cpp: the one on-proc row it registers (in the game's table and
/// the golden too), the heal 55533 gets, and what the row answers for a Healing Wave on himself and for the glyph's other
/// effects. A Healing Wave on another casts, which a bare creature cannot take: scenario 1729 records the heal and the
/// refusal on a live unit.

#include "TestHarness.h"
#include "spells/classes/shaman/restoration/HealingWave.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/SpellScriptHooks.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "spells/shaman/ShamanTestHelpers.h"
#include "SpellHandlerGolden.h"

#include <cstddef>
#include <cstdint>
#include <utility>

using namespace ShamanTests;

namespace
{
    uint32 const GLYPH_OF_HEALING_WAVE = 55440;
    uint32 const GLYPH_HEAL = 55533;

    /// What the on-proc row of 55440 answers at effect `eff` for a Healing Wave (331) of `owner` on `victim`: 1 for
    /// Return(OK), 0 for Return(FAILED), -1 for a body that continues.
    int ProcAnswer(SpellHandlerRegistry& registry, BareCreature& owner, Unit* victim, SpellEffectIndex eff)
    {
        SpellRowStorage auraStorage;
        SpellEntry const& aura = SpellRow(auraStorage, GLYPH_OF_HEALING_WAVE);
        SpellRowStorage eventStorage;
        SpellEntry const& event = SpellRow(eventStorage, 331);
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, victim, aura, eff, AuraHandle(EmptyHolder(holderStorage)), &event,
                          PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL, PROC_EX_NORMAL_HIT, 5000, 20, ObjectGuid(), 0, NULL,
                          cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> const outcome = registry.Dispatch<OnProcHook>(GLYPH_OF_HEALING_WAVE, ctx);
        if (!outcome.IsReturn())
        {
            return -1;
        }
        return outcome.GetValue() == SPELL_AURA_PROC_OK ? 1 : 0;
    }
}

TEST(ShamanHealingWave_TheFileHoldsItsOneRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterHealingWave(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    CHECK(registry.Find<OnProcHook>(GLYPH_OF_HEALING_WAVE) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<OnProcHook>(GLYPH_OF_HEALING_WAVE) ==
          registry.Find<OnProcHook>(GLYPH_OF_HEALING_WAVE));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), GLYPH_OF_HEALING_WAVE)));
    // The heal the proc casts holds no row, and the legacy dummy-proc row of the glyph is gone from the game
    CHECK(registry.Find<OnProcHook>(GLYPH_HEAL) == NULL);
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(DummyAuraProcShamanSite::Key), GLYPH_OF_HEALING_WAVE)));
    CHECK(SpellHandlerRegistry::Game().Find<DummyAuraProcShamanSite>(GLYPH_OF_HEALING_WAVE) == NULL);
}

TEST(ShamanHealingWave_TheHealIsTheGlyphsPercentOfTheHealRoundedDown)
{
    CHECK_EQ(Shaman::GlyphOfHealingWaveHeal(20, 10000), int32(2000));
    CHECK_EQ(Shaman::GlyphOfHealingWaveHeal(20, 12345), int32(2469));
    CHECK_EQ(Shaman::GlyphOfHealingWaveHeal(20, 4), int32(0));
    // No percent, no heal; no overflow at the largest heal
    CHECK_EQ(Shaman::GlyphOfHealingWaveHeal(0, 10000), int32(0));
    CHECK_EQ(Shaman::GlyphOfHealingWaveHeal(-20, 10000), int32(0));
    CHECK_EQ(Shaman::GlyphOfHealingWaveHeal(20, 0), int32(0));
    CHECK_EQ(Shaman::GlyphOfHealingWaveHeal(20, 0xFFFFFFFFu), int32(858993459));
    CHECK_EQ(Shaman::GlyphOfHealingWaveHeal(100, 0xFFFFFFFFu), INT32_MAX);
}

TEST(ShamanHealingWave_OnlyAHealOfAnotherUnitProcs)
{
    CHECK(Shaman::GlyphOfHealingWaveProcs(false));
    CHECK(!Shaman::GlyphOfHealingWaveProcs(true));
}

TEST(ShamanHealingWave_AHealOfHimselfIsAFailedProcWithNothingCast)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterHealingWave(registry);
    BareCreature shaman;
    shaman.Be(50249, 10);
    CHECK_EQ(ProcAnswer(registry, shaman, &shaman, EFFECT_INDEX_0), 0);
    CHECK(shaman.GetSpellAuraHolderMap().empty());
}

TEST(ShamanHealingWave_TheGlyphsOtherEffectsAreLeftToTheEngine)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterHealingWave(registry);
    BareCreature shaman;
    shaman.Be(50249, 10);
    BareCreature friendUnit;
    friendUnit.Be(50249, 11);
    // Only effect 0 holds the percent: the row continues for the other two, before it reads who was healed
    CHECK_EQ(ProcAnswer(registry, shaman, &friendUnit, EFFECT_INDEX_1), -1);
    CHECK_EQ(ProcAnswer(registry, shaman, &shaman, EFFECT_INDEX_2), -1);
    CHECK(shaman.GetSpellAuraHolderMap().empty());
}
