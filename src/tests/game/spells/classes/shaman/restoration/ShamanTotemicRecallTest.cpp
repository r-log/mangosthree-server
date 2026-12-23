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

/// Tests of spells/classes/shaman/restoration/TotemicRecall.cpp and of the cost a totem keeps (Totem::SummonCost) and the
/// refund Totemic Recall gives for it (Totem::RecallRefund, which Spell::EffectDestroyAllTotems reads): the row it
/// registers, in the game's table too, the share (25, and 75 with Glyph of Totemic Recall), the cost kept and the
/// refund of totems that cost something and one that cost nothing. The row runs on a bare creature (update fields
/// allocated; no world, map, template or AI), which holds no glyph. Scenario 1619 records the refund of four totems put
/// down by their casts, with Totemic Focus, and with the glyph.

#include "support/TestHarness.h"
#include "spells/classes/shaman/restoration/TotemicRecall.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"
#include "entities/creature/Totem.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <cstdint>

using namespace ShamanTests;

namespace
{
    /// A Totem with its update fields allocated and no world, map, template or AI.
    class BareTotem : public Totem
    {
        public:
            BareTotem()
            {
                _InitValues();
            }

            ~BareTotem()
            {
                Auras().GetSpellAuraHolderMap().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };
}

TEST(ShamanTotemicRecall_TheFileHoldsItsOneRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterTotemicRecall(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK(registry.Find<EffectValueHook>(TOTEMIC_RECALL) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<EffectValueHook>(TOTEMIC_RECALL) == registry.Find<EffectValueHook>(TOTEMIC_RECALL));
    // The energize spell (39104) and the glyph (55438) hold no row of the file.
    for (uint32 spellId : { 39104u, GLYPH_OF_TOTEMIC_RECALL })
    {
        CHECK(registry.Find<EffectValueHook>(spellId) == NULL);
    }
}

TEST(ShamanTotemicRecall_TheShareIs25AndTheGlyphAddsFifty)
{
    CHECK_EQ(Shaman::TotemicRecallShare(25, 0), int32(25));
    CHECK_EQ(Shaman::TotemicRecallShare(25, 50), int32(75));
    // The amount the glyph holds is added, whatever it is; no overflow.
    CHECK_EQ(Shaman::TotemicRecallShare(25, -10), int32(15));
    CHECK_EQ(Shaman::TotemicRecallShare(INT32_MAX, 50), INT32_MAX);
    CHECK_EQ(Shaman::TotemicRecallShare(INT32_MIN, -50), INT32_MIN);
}

TEST(ShamanTotemicRecall_TheRowKeepsTheShareOfAShamanWithNoGlyphAndLeavesOtherEffects)
{
    SpellRowStorage storage;
    SpellEntry const& recall = SpellRow(storage, TOTEMIC_RECALL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    BareCreature shaman;
    shaman.Be(50249, 61);
    // No glyph on him: effect 0's own 25.
    int32 value = 25;
    EffectValueContext first(shaman, NULL, recall, EFFECT_INDEX_0, value);
    CHECK(game.Dispatch<EffectValueHook>(TOTEMIC_RECALL, first).IsContinue());
    CHECK_EQ(value, int32(25));
    // Another effect: the value stays.
    value = 7;
    EffectValueContext second(shaman, NULL, recall, EFFECT_INDEX_1, value);
    CHECK(game.Dispatch<EffectValueHook>(TOTEMIC_RECALL, second).IsContinue());
    CHECK_EQ(value, int32(7));
}

TEST(ShamanTotemicRecall_ATotemKeepsTheCostOfItsSummon)
{
    BareTotem none;
    CHECK_EQ(none.SummonCost(), uint32(0));
    BareTotem paid;
    paid.SetSummonCost(1803);
    CHECK_EQ(paid.SummonCost(), uint32(1803));
    // One totem's cost is its own.
    CHECK_EQ(none.SummonCost(), uint32(0));
    paid.SetSummonCost(0);
    CHECK_EQ(paid.SummonCost(), uint32(0));
}

TEST(ShamanTotemicRecall_TheRefundIsTheShareOfWhatTheTotemCostRoundedToTheNearestPointAndNothingForNoCost)
{
    struct Vector
    {
        uint32 cost;
        int32 share;
        uint32 refund;
    };
    Vector const vectors[] =
    {
        // 25 and, with Glyph of Totemic Recall, 75 percent; the division rounds to the nearest point, a half up.
        { 2577, 25, 644 }, { 2577, 75, 1933 }, { 1803, 25, 451 }, { 1803, 75, 1352 }, { 937, 25, 234 }, { 937, 75, 703 },
        // The retail log's Mana Spring: 163.75 is 164 (it was 163 when the division truncated); 1640 gives 410 exactly.
        { 655, 25, 164 }, { 1640, 25, 410 }, { 655, 75, 491 },
        // A half rounds up, a quarter down.
        { 2, 25, 1 }, { 4, 25, 1 }, { 1, 25, 0 }, { 3, 25, 1 },
        // A totem that cost nothing (a triggered summon) refunds nothing, at either share.
        { 0, 25, 0 }, { 0, 75, 0 },
        // No share, or less, refunds nothing.
        { 2577, 0, 0 }, { 2577, -25, 0 },
        // No overflow at the largest cost.
        { UINT32_MAX, 75, 3221225471u },
    };
    for (Vector const& v : vectors)
    {
        CHECK_EQ(Totem::RecallRefund(v.cost, v.share), v.refund);
    }
}
