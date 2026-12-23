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

/// Tests of spells/classes/shaman/elemental/Thunderstorm.cpp: the two rows it registers, in the game's table too; the two
/// leaves that read the glyph; and what the rows do for a shaman with and without the glyph and for a heal. Scenario 1683 records
/// the knock-back, the slow and the mana of Thunderstorm with and without the glyph in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/elemental/Thunderstorm.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/PreHitHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const THUNDERSTORM = 51490;
    uint32 const THUNDERSTORM_SLOW = 100955;
    uint32 const THUNDERSTORM_GLYPH = 62132;
    uint32 const ALL_THREE = (1u << EFFECT_INDEX_0) | (1u << EFFECT_INDEX_1) | (1u << EFFECT_INDEX_2);

    /// The effect mask a unit's hit keeps after the pre-hit row of 51490, cast by `shaman`, starting from all three.
    uint32 HitEffectsAfterRow(BareCreature& shaman, BareCreature& hit)
    {
        SpellRowStorage spellStorage;
        SpellEntry const& storm = SpellRow(spellStorage, THUNDERSTORM);
        uint32 effects = ALL_THREE;
        PreHitContext ctx(shaman, hit, storm, NULL, &effects);
        CHECK(SpellHandlerRegistry::Game().Dispatch<PreHitHook>(THUNDERSTORM, ctx).IsContinue());
        return effects;
    }
}

TEST(ShamanThunderstorm_TheFileHoldsItsTwoRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterThunderstorm(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(1));
    CHECK(registry.Find<AfterHitHook>(THUNDERSTORM) != NULL);
    CHECK(registry.Find<PreHitHook>(THUNDERSTORM) != NULL);
    // No target row: effect 2 shares effect 0's list, which a target row of effect 2 never reaches.
    CHECK(registry.Find<SelectTargetsHook>(THUNDERSTORM) == NULL);
    // The slow is a spell the rows cast, not one they are keyed on.
    CHECK(registry.Find<AfterHitHook>(THUNDERSTORM_SLOW) == NULL);
    CHECK(registry.Find<PreHitHook>(THUNDERSTORM_SLOW) == NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AfterHitHook>(THUNDERSTORM) == registry.Find<AfterHitHook>(THUNDERSTORM));
    CHECK(game.Find<PreHitHook>(THUNDERSTORM) == registry.Find<PreHitHook>(THUNDERSTORM));
}

TEST(ShamanThunderstorm_TheGlyphTakesBothTheSlowAndTheKnockBack)
{
    // Without the glyph the cast slows and knocks back; with it, neither.
    CHECK(Shaman::ThunderstormSlows(false));
    CHECK(Shaman::ThunderstormKnocks(false));
    CHECK(!Shaman::ThunderstormSlows(true));
    CHECK(!Shaman::ThunderstormKnocks(true));
}

TEST(ShamanThunderstorm_TheRowsLeaveEveryEffectAloneForAShamanWithoutTheGlyph)
{
    SpellRowStorage spellStorage;
    SpellEntry const& storm = SpellRow(spellStorage, THUNDERSTORM);
    BareCreature shaman;
    shaman.Be(50249, 1);
    BareCreature a;
    a.Be(50249, 2);

    // He holds no glyph: each unit's hit keeps the damage, the energize and the knock-back.
    CHECK_EQ(HitEffectsAfterRow(shaman, a), ALL_THREE);

    // A heal of the spell's id casts no slow: the row answers at once.
    AfterHitContext heal(shaman, a, storm, 100, false, 0, 0, true);
    CHECK(SpellHandlerRegistry::Game().Dispatch<AfterHitHook>(THUNDERSTORM, heal).IsContinue());
}

TEST(ShamanThunderstorm_WithTheGlyphEachHitLosesTheKnockBackAndKeepsTheDamageAndTheMana)
{
    BareCreature shaman;
    shaman.Be(50249, 1);
    HolderStorage glyphStorage;
    shaman.HoldAura(THUNDERSTORM_GLYPH, EmptyHolder(glyphStorage));
    BareCreature a;
    a.Be(50249, 2);
    BareCreature b;
    b.Be(50249, 3);

    // Every enemy hit loses effect 2 (the knock-back) and keeps effect 0 (the damage); his own hit (the energize) keeps
    // effect 1.
    uint32 const kept = (1u << EFFECT_INDEX_0) | (1u << EFFECT_INDEX_1);
    CHECK_EQ(HitEffectsAfterRow(shaman, a), kept);
    CHECK_EQ(HitEffectsAfterRow(shaman, b), kept);
    CHECK_EQ(HitEffectsAfterRow(shaman, shaman), kept);
}
