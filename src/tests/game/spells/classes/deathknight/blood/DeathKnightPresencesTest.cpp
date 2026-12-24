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

/// Tests of deathknight/blood/Presences.cpp: the rows it registers (in the game's table and the golden too) and
/// CompanionsOf, the hidden auras it sets beside each presence. The rows' bodies cast and remove auras on a unit with
/// spells in the store, which these tests do not hold: the presence scenarios judge them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/deathknight/blood/Presences.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraRemoveHook.h"

#include <cstddef>
#include <utility>

namespace
{
    int32 const NONE[3] = { 0, 0, 0 };
    int32 const BLOOD_TALENT[3] = { 4, -6, 20 };

    void CheckThree(int32 const (&got)[3], int32 first, int32 second, int32 third)
    {
        CHECK_EQ(got[0], first);
        CHECK_EQ(got[1], second);
        CHECK_EQ(got[2], third);
    }
}

TEST(DeathKnightPresences_TheFileHoldsAnApplyAndARemoveRowForEachPresenceAndTalentRank)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterPresences(registry), uint32(18));
    CHECK_EQ(registry.Count(), std::size_t(18));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(9));
    CHECK_EQ(registry.CountAt(AuraRemoveHook::Key), std::size_t(9));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { 48263u, 48265u, 48266u, 50365u, 50371u, 50384u, 50385u, 50391u, 50392u })
    {
        CHECK(registry.Find<AuraApplyHook>(spellId) != NULL);
        CHECK(game.Find<AuraApplyHook>(spellId) == registry.Find<AuraApplyHook>(spellId));
        CHECK(game.Find<AuraRemoveHook>(spellId) == registry.Find<AuraRemoveHook>(spellId));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), spellId)));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraRemoveHook::Key), spellId)));
    }
    // the three presences share a body, the six ranks another
    CHECK(registry.Find<AuraApplyHook>(48263) == registry.Find<AuraApplyHook>(48266));
    CHECK(registry.Find<AuraApplyHook>(50365) == registry.Find<AuraApplyHook>(50392));
    CHECK(registry.Find<AuraApplyHook>(48263) != registry.Find<AuraApplyHook>(50365));
}

TEST(DeathKnightPresences_WithoutATalentNothingButBloodsOwnAuraStandsBeside)
{
    for (uint32 presence : { 48263u, 48265u, 48266u })
    {
        DeathKnight::Companions const beside = DeathKnight::CompanionsOf(presence, NONE, 0, 0);
        CheckThree(beside.taken, 0, 0, 0);
        CheckThree(beside.runeSpeed, 0, 0, 0);
        CheckThree(beside.power, 0, 0, 0);
        CheckThree(beside.speed, 0, 0, 0);
    }
}

TEST(DeathKnightPresences_BloodPresenceTakesTheCritReductionAndTheRuneSpeed)
{
    DeathKnight::Companions const beside = DeathKnight::CompanionsOf(48263, BLOOD_TALENT, 4, 15);
    CheckThree(beside.taken, 0, -6, 0);         // the client's own damage reduction stays
    CheckThree(beside.runeSpeed, 20, -20, 0);
    CheckThree(beside.power, 4, 4, 0);
    CheckThree(beside.speed, 15, 0, 0);
}

TEST(DeathKnightPresences_FrostPresenceKeepsTheDamageReductionAndTheMovement)
{
    DeathKnight::Companions const beside = DeathKnight::CompanionsOf(48266, BLOOD_TALENT, 4, 15);
    CheckThree(beside.taken, -4, 0, 0);
    CheckThree(beside.runeSpeed, 0, 0, 0);
    CheckThree(beside.power, 0, 0, 0);          // Frost Presence has its own
    CheckThree(beside.speed, 15, 0, 0);
}

TEST(DeathKnightPresences_UnholyPresenceKeepsTheDamageReductionAndTheRunicPower)
{
    DeathKnight::Companions const beside = DeathKnight::CompanionsOf(48265, BLOOD_TALENT, 4, 15);
    CheckThree(beside.taken, -4, 0, 0);
    CheckThree(beside.runeSpeed, 0, 0, 0);
    CheckThree(beside.power, 4, 4, 0);
    CheckThree(beside.speed, 0, 0, 0);          // Unholy Presence has its own
}
