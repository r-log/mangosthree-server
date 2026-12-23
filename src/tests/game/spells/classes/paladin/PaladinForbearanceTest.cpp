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

/// Tests of Forbearance's placing: the two casts Paladin::PlaceForbearance makes, in their order (Forbearance 25771,
/// then its companion aura 61988), and the three pre-hit rows that call it (Divine Shield 642, Hand of Protection
/// 1022 and Lay on Hands 633), in the game's table and the golden too, none on Divine Protection (498), Avenging Wrath
/// (31884) or Hand of Reckoning (62124). The test's spell store holds neither aura, so a row's casts land nothing
/// here; scenario 2030 reads the holders land.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/holy/LayOnHands.h"
#include "spells/classes/paladin/protection/DivineShield.h"
#include "spells/classes/paladin/protection/HandOfProtection.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/PreHitHook.h"

#include <cstddef>
#include <iterator>
#include <utility>

using namespace PaladinTests;

namespace
{
    // The spells of the three rows (Spell.dbc): Divine Shield, Hand of Protection and Lay on Hands.
    uint32 const kDivineShield = 642;
    uint32 const kHandOfProtection = 1022;
    uint32 const kLayOnHands = 633;

    // The spells that place nothing: Divine Protection, Avenging Wrath and Hand of Reckoning.
    uint32 const kDivineProtection = 498;
    uint32 const kAvengingWrath = 31884;
    uint32 const kHandOfReckoning = 62124;

    // The pre-hit rows of the three spells, as the files register them.
    uint32 const kRows[] = { kDivineShield, kHandOfProtection, kLayOnHands };
}

TEST(PaladinForbearance_PlaceForbearanceCastsForbearanceThenItsCompanionAura)
{
    CHECK_EQ(Paladin::FORBEARANCE, uint32(25771));
    CHECK_EQ(Paladin::FORBEARANCE_MARKER, uint32(61988));
    CHECK_EQ(std::size(Paladin::FORBEARANCE_CASTS), std::size_t(2));
    CHECK_EQ(Paladin::FORBEARANCE_CASTS[0], Paladin::FORBEARANCE);
    CHECK_EQ(Paladin::FORBEARANCE_CASTS[1], Paladin::FORBEARANCE_MARKER);

    // The body runs both casts at the hit unit and answers nothing to the engine: the unit tests' spell store holds
    // neither spell, so no holder lands on either unit.
    BareCreature paladin;
    paladin.Be(50249, 3);
    BareCreature target;
    target.Be(50249, 2);
    SpellRowStorage row;
    PreHitContext hit(paladin, target, SpellRow(row, kDivineShield), NULL);
    Paladin::PlaceForbearance(hit);
    CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}

TEST(PaladinForbearance_TheThreeSpellsEachHoldOnePreHitRowInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterDivineShield(registry), uint32(1));
    CHECK_EQ(Paladin::RegisterHandOfProtection(registry), uint32(1));
    // Lay on Hands holds a second row, Glyph of Divinity's after-cast row (PaladinLayOnHandsTest)
    CHECK_EQ(Paladin::RegisterLayOnHands(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PreHitHook::Key), std::size_t(3));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : kRows)
    {
        CHECK(registry.Find<PreHitHook>(spellId) != NULL);
        CHECK(game.Find<PreHitHook>(spellId) == registry.Find<PreHitHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), spellId)));
    }
    CHECK_EQ(game.CountAt(PreHitHook::Key), SpellHandlerGolden::CountAt(PreHitHook::Key));

    // Divine Protection, Avenging Wrath and Hand of Reckoning place nothing, and Forbearance and its companion aura
    // hold no row.
    for (uint32 spellId : { kDivineProtection, kAvengingWrath, kHandOfReckoning, Paladin::FORBEARANCE,
                            Paladin::FORBEARANCE_MARKER })
    {
        CHECK(registry.Find<PreHitHook>(spellId) == NULL);
        CHECK(game.Find<PreHitHook>(spellId) == NULL);
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(PreHitHook::Key), spellId)));
    }
}

TEST(PaladinForbearance_EachRowAnswersContinueAtItsHitAndAnySpellElseIsAMiss)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterDivineShield(registry);
    Paladin::RegisterHandOfProtection(registry);
    Paladin::RegisterLayOnHands(registry);

    BareCreature paladin;
    paladin.Be(50249, 3);
    BareCreature friendUnit;
    friendUnit.Be(50249, 2);
    SpellRowStorage row;
    for (uint32 spellId : kRows)
    {
        // The hit unit is a friend or the paladin himself: the row casts at whichever the spell hit.
        PreHitContext atFriend(paladin, friendUnit, SpellRow(row, spellId), NULL);
        CHECK(registry.Dispatch<PreHitHook>(spellId, atFriend).IsContinue());
        PreHitContext atSelf(paladin, paladin, SpellRow(row, spellId), NULL);
        CHECK(registry.Dispatch<PreHitHook>(spellId, atSelf).IsContinue());
    }
    for (uint32 spellId : { kDivineProtection, kAvengingWrath, kHandOfReckoning })
    {
        PreHitContext other(paladin, friendUnit, SpellRow(row, spellId), NULL);
        CHECK(registry.Dispatch<PreHitHook>(spellId, other).IsMiss());
    }
    CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
    CHECK(friendUnit.Auras().GetSpellAuraHolderMap().empty());
}
