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

/// Tests of the forced proc roll seam (combat/ForcedProcRoll.h): with no source set the roll is its own draw; a chance of
/// 100 or more and a chance of 0 or less answer without asking; with a source set, its answer reaches the caller once per
/// owner and aura, and the roll after it draws again. The source the test sets gives one use per owner and aura, so a second
/// ask, another owner's ask and another aura's ask each find none.

#include "support/TestHarness.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "combat/ForcedProcRoll.h"
#include "Utilities/RNGen.h"
#include "Utilities/Util.h"

#include <cstddef>
#include <vector>

namespace
{
    // One armed answer: the owner and the aura it waits for, and what it answers, once.
    struct Armed
    {
        ObjectGuid owner;
        uint32 aura;
        bool lands;
        bool used;
    };

    std::vector<Armed> g_armed;
    size_t g_asks = 0;

    void Arm(ObjectGuid owner, uint32 aura, bool lands)
    {
        Armed const armed = { owner, aura, lands, false };
        g_armed.push_back(armed);
    }

    // The test's source: counts every ask, and answers with the first unused armed answer of the owner and the aura.
    bool Source(ObjectGuid owner, uint32 aura, bool& lands)
    {
        ++g_asks;
        for (Armed& armed : g_armed)
        {
            if (!armed.used && armed.owner == owner && armed.aura == aura)
            {
                armed.used = true;
                lands = armed.lands;
                return true;
            }
        }
        return false;
    }

    // Puts the seam back to its start-up state, whatever a check did.
    struct SeamReset
    {
        SeamReset()
        {
            g_armed.clear();
            g_asks = 0;
        }
        ~SeamReset()
        {
            Combat::SetForcedProcSource(NULL);
            g_armed.clear();
            g_asks = 0;
        }
    };

    // A chance so low that its own draw all but never lands, and a chance so high that it all but always does
    // (a draw is one in a hundred thousand off).
    float const kRare = 0.001f;
    float const kNearlySure = 99.999f;
    // Taste for Blood rank 2 (the 4.3.4 client data: chance 66) and rank 3, two auras of one owner.
    uint32 const kTasteForBlood = 56637;
    uint32 const kOtherAura = 56638;
}

TEST(WarriorForcedProc_AnUnsetSeamAnswersTheDraw)
{
    SeamReset reset;
    RNG::Seed(20);
    Combat::SetForcedProcSource(NULL);
    ObjectGuid const him = WarriorTests::UnitGuid(50249, 1);
    // the sure and the never chance answer as they are
    CHECK(Combat::ProcChanceLands(him, kTasteForBlood, 100.0f));
    CHECK(Combat::ProcChanceLands(him, kTasteForBlood, 150.0f));
    CHECK(!Combat::ProcChanceLands(him, kTasteForBlood, 0.0f));
    CHECK(!Combat::ProcChanceLands(him, kTasteForBlood, -5.0f));
    // a chance of 66 is drawn: over many rolls it lands and it fails
    uint32 landed = 0;
    uint32 failed = 0;
    for (uint32 i = 0; i < 400; ++i)
    {
        if (Combat::ProcChanceLands(him, kTasteForBlood, 66.0f))
        {
            ++landed;
        }
        else
        {
            ++failed;
        }
    }
    CHECK(landed > 0);
    CHECK(failed > 0);
}

// With no source set, the seam answers every chance as roll_chance_f does and takes the same draws, the sure and the
// never chances included: from one seed, the answers and the next draw after them are the same.
TEST(WarriorForcedProc_AnUnsetSeamTakesTheSameDraws)
{
    SeamReset reset;
    Combat::SetForcedProcSource(NULL);
    ObjectGuid const him = WarriorTests::UnitGuid(50249, 1);
    float const chances[] = { 100.0f, 66.0f, 0.0f, 66.0f, 150.0f, 66.0f, -5.0f, 66.0f };
    std::vector<bool> seam;
    RNG::Seed(21);
    for (float chance : chances)
    {
        seam.push_back(Combat::ProcChanceLands(him, kTasteForBlood, chance));
    }
    uint32 const seamNext = rand32();
    std::vector<bool> drawn;
    RNG::Seed(21);
    for (float chance : chances)
    {
        drawn.push_back(roll_chance_f(chance));
    }
    uint32 const drawnNext = rand32();
    CHECK(seam == drawn);
    CHECK(seamNext == drawnNext);
}

TEST(WarriorForcedProc_ASureChanceAsksNothing)
{
    SeamReset reset;
    RNG::Seed(22);
    ObjectGuid const him = WarriorTests::UnitGuid(50249, 1);
    // an answer armed for him is not spent by a chance of 100 or more, nor by one of 0 or less
    Arm(him, kTasteForBlood, false);
    Combat::SetForcedProcSource(&Source);
    CHECK(Combat::ProcChanceLands(him, kTasteForBlood, 100.0f));
    CHECK(Combat::ProcChanceLands(him, kTasteForBlood, 250.0f));
    CHECK(!Combat::ProcChanceLands(him, kTasteForBlood, 0.0f));
    CHECK(!Combat::ProcChanceLands(him, kTasteForBlood, -1.0f));
    CHECK(g_asks == 0);
    CHECK(!g_armed[0].used);
    // the first roll that is a chance takes it
    CHECK(!Combat::ProcChanceLands(him, kTasteForBlood, kNearlySure));
    CHECK(g_asks == 1);
    CHECK(g_armed[0].used);
}

TEST(WarriorForcedProc_ASetSourceGivesOneAnswerPerOwnerAndAura)
{
    SeamReset reset;
    RNG::Seed(23);
    ObjectGuid const him = WarriorTests::UnitGuid(50249, 1);
    ObjectGuid const other = WarriorTests::UnitGuid(50249, 2);
    Arm(him, kTasteForBlood, true);
    Arm(him, kTasteForBlood, false);
    Combat::SetForcedProcSource(&Source);

    // another owner's roll and another aura's roll of his are untouched: each is asked, declined and drawn
    CHECK(!Combat::ProcChanceLands(other, kTasteForBlood, kRare));
    CHECK(!Combat::ProcChanceLands(him, kOtherAura, kRare));
    CHECK(g_asks == 2);
    CHECK(!g_armed[0].used);
    CHECK(!g_armed[1].used);

    // his rolls of the aura take the two answers in the order they were armed
    CHECK(Combat::ProcChanceLands(him, kTasteForBlood, kRare));
    CHECK(!Combat::ProcChanceLands(him, kTasteForBlood, kNearlySure));
    CHECK(g_asks == 4);

    // the roll after them is asked and declined, then drawn
    CHECK(!Combat::ProcChanceLands(him, kTasteForBlood, kRare));
    CHECK(g_asks == 5);
    CHECK(Combat::ProcChanceLands(him, kTasteForBlood, kNearlySure));
    CHECK(g_asks == 6);

    // unset again: no ask, though an answer is armed
    Arm(him, kTasteForBlood, true);
    Combat::SetForcedProcSource(NULL);
    CHECK(!Combat::ProcChanceLands(him, kTasteForBlood, kRare));
    CHECK(g_asks == 6);
}
