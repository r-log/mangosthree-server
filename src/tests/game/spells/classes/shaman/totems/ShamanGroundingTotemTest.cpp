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

/// Tests of spells/classes/shaman/totems/GroundingTotem.cpp: the three rows it registers, in the game's table too, which
/// of the totem's two spells it refuses with and without the glyph, what spends the reflect, and the check run on bare
/// creatures (update fields allocated; no world, map, template or AI), which have no owner and so no glyph. Scenario
/// 1616 records the glyphed totem reflecting a Camel's Spark at the Camel and ending, and the totem's two casts.

#include "support/TestHarness.h"
#include "spells/classes/shaman/totems/GroundingTotem.h"
#include "spells/data/SpellMgr.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/hooks/OnProcHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

TEST(ShamanGroundingTotem_TheFileHoldsItsThreeRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterGroundingTotem(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckCastHook::Key), std::size_t(2));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { GROUNDING_MAGNET, GROUNDING_REFLECT })
    {
        CHECK(registry.Find<CheckCastHook>(spellId) != NULL);
        CHECK(game.Find<CheckCastHook>(spellId) == registry.Find<CheckCastHook>(spellId));
    }
    CHECK(registry.Find<OnProcHook>(GROUNDING_REFLECT) != NULL);
    CHECK(game.Find<OnProcHook>(GROUNDING_REFLECT) == registry.Find<OnProcHook>(GROUNDING_REFLECT));
    // The magnet is spent by the engine's own proc (a spell_proc_event row and UnitAuras::HandleSpellMagnetAuraProc): no
    // on-proc row. Grounding Totem's summon (8177) and the glyph hold no row of the file.
    CHECK(registry.Find<OnProcHook>(GROUNDING_MAGNET) == NULL);
    for (uint32 spellId : { 8177u, GLYPH_OF_GROUNDING_TOTEM })
    {
        CHECK(registry.Find<CheckCastHook>(spellId) == NULL);
        CHECK(registry.Find<OnProcHook>(spellId) == NULL);
    }
}

TEST(ShamanGroundingTotem_ATotemCastsTheMagnetWithoutTheGlyphAndTheReflectWithIt)
{
    // Without the glyph the totem redirects: the magnet is cast, the reflect is refused.
    CHECK(!Shaman::GroundingRefused(GROUNDING_MAGNET, GROUNDING_TOTEM_ENTRY, false));
    CHECK(Shaman::GroundingRefused(GROUNDING_REFLECT, GROUNDING_TOTEM_ENTRY, false));
    // With the glyph it reflects: the reflect is cast, the magnet is refused.
    CHECK(Shaman::GroundingRefused(GROUNDING_MAGNET, GROUNDING_TOTEM_ENTRY, true));
    CHECK(!Shaman::GroundingRefused(GROUNDING_REFLECT, GROUNDING_TOTEM_ENTRY, true));
    // No other totem, and no other spell, is refused, with the glyph or without it.
    for (bool glyph : { false, true })
    {
        CHECK(!Shaman::GroundingRefused(GROUNDING_MAGNET, STONECLAW_TOTEM_ENTRY, glyph));
        CHECK(!Shaman::GroundingRefused(GROUNDING_REFLECT, STONECLAW_TOTEM_ENTRY, glyph));
        CHECK(!Shaman::GroundingRefused(GROUNDING_MAGNET, 0, glyph));
        CHECK(!Shaman::GroundingRefused(GROUNDING_REFLECT, 0, glyph));
        CHECK(!Shaman::GroundingRefused(8177, GROUNDING_TOTEM_ENTRY, glyph));
        CHECK(!Shaman::GroundingRefused(0, GROUNDING_TOTEM_ENTRY, glyph));
    }
}

TEST(ShamanGroundingTotem_OnlyAReflectSpendsTheReflect)
{
    CHECK(Shaman::GroundingReflectSpent(PROC_EX_REFLECT));
    CHECK(Shaman::GroundingReflectSpent(PROC_EX_REFLECT | PROC_EX_ABSORB));
    // A hit the reflect did not turn back, a miss and no extra flags spend nothing.
    CHECK(!Shaman::GroundingReflectSpent(PROC_EX_NORMAL_HIT));
    CHECK(!Shaman::GroundingReflectSpent(PROC_EX_CRITICAL_HIT | PROC_EX_ABSORB));
    CHECK(!Shaman::GroundingReflectSpent(PROC_EX_EX_TRIGGER_ALWAYS));
    CHECK(!Shaman::GroundingReflectSpent(PROC_EX_NONE));
}

TEST(ShamanGroundingTotem_TheCheckRunsOnTheCasterTheContextNames)
{
    SpellRowStorage storage;
    SpellEntry const& magnet = SpellRow(storage, GROUNDING_MAGNET);
    SpellRowStorage reflectStorage;
    SpellEntry const& reflect = SpellRow(reflectStorage, GROUNDING_REFLECT);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    // A Grounding Totem with no owner holds no glyph: it casts the magnet and the reflect is refused without a report.
    BareCreature totem;
    totem.Be(GROUNDING_TOTEM_ENTRY, 31);
    CheckCastContext magnetCheck(totem, &totem, magnet, true);
    CHECK(game.Dispatch<CheckCastHook>(GROUNDING_MAGNET, magnetCheck).IsContinue());
    CheckCastContext reflectCheck(totem, &totem, reflect, true);
    SpellHandlerOutcome<SpellCastResult> const refused = game.Dispatch<CheckCastHook>(GROUNDING_REFLECT, reflectCheck);
    CHECK(refused.IsReturn());
    CHECK_EQ(int32(refused.GetValue()), int32(SPELL_FAILED_DONT_REPORT));

    // Any other caster passes both.
    BareCreature other;
    other.Be(STONECLAW_TOTEM_ENTRY, 32);
    CheckCastContext otherMagnet(other, &other, magnet, true);
    CHECK(game.Dispatch<CheckCastHook>(GROUNDING_MAGNET, otherMagnet).IsContinue());
    CheckCastContext otherReflect(other, &other, reflect, true);
    CHECK(game.Dispatch<CheckCastHook>(GROUNDING_REFLECT, otherReflect).IsContinue());
}
