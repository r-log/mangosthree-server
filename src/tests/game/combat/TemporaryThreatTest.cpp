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

// The threat moved to a unit for a time only, and the redirect that moves it: how long each part stays, what a change
// of threat takes from it, and the wait for the attack that starts a redirect.

#include "support/TestHarness.h"

#include "combat/HostileRefManager.h"
#include "combat/TemporaryThreat.h"

#include <vector>

namespace
{
    ObjectGuid const FIRST(HIGHGUID_PLAYER, uint32(1));
    ObjectGuid const SECOND(HIGHGUID_PLAYER, uint32(2));
}

TEST(TemporaryThreat_APartStaysItsTimeAndNoLonger)
{
    Combat::TemporaryThreat threat;
    CHECK(threat.Empty());
    threat.Add(FIRST, 100.0f, 30000);
    CHECK(!threat.Empty());

    CHECK(threat.Pass(29999).empty());
    std::vector<Combat::TemporaryThreat::Part> const over = threat.Pass(1);
    CHECK_EQ(over.size(), std::size_t(1));
    CHECK(over[0].holder == FIRST);
    CHECK_EQ(over[0].amount, 100.0f);
    CHECK(threat.Empty());
}

TEST(TemporaryThreat_PartsOfOneHolderJoinOnlyWithTheSameTimeLeft)
{
    Combat::TemporaryThreat threat;
    threat.Add(FIRST, 100.0f, 30000);
    threat.Add(SECOND, 10.0f, 30000);
    threat.Add(FIRST, 50.0f, 30000);                        // the same tick: one part
    CHECK(threat.Pass(1000).empty());
    threat.Add(FIRST, 25.0f, 30000);                        // a second later: a part of its own

    std::vector<Combat::TemporaryThreat::Part> over = threat.Pass(29000);
    CHECK_EQ(over.size(), std::size_t(2));
    CHECK(over[0].holder == FIRST);
    CHECK_EQ(over[0].amount, 150.0f);
    CHECK(over[1].holder == SECOND);
    CHECK_EQ(over[1].amount, 10.0f);

    CHECK(threat.Pass(999).empty());
    over = threat.Pass(1);
    CHECK_EQ(over.size(), std::size_t(1));
    CHECK_EQ(over[0].amount, 25.0f);
}

TEST(TemporaryThreat_AChangeByPercentTakesItsShareOfTheHoldersParts)
{
    Combat::TemporaryThreat threat;
    threat.Add(FIRST, 100.0f, 30000);
    threat.Add(SECOND, 100.0f, 30000);
    threat.Scale(FIRST, -50);
    std::vector<Combat::TemporaryThreat::Part> over = threat.Pass(30000);
    CHECK_EQ(over.size(), std::size_t(2));
    CHECK_EQ(over[0].amount, 50.0f);
    CHECK_EQ(over[1].amount, 100.0f);

    threat.Add(FIRST, 100.0f, 30000);
    threat.Add(SECOND, 100.0f, 30000);
    threat.Scale(FIRST, -100);                              // a wipe: the holder does not pay twice
    over = threat.Pass(30000);
    CHECK_EQ(over.size(), std::size_t(1));
    CHECK(over[0].holder == SECOND);
}

TEST(TemporaryThreat_AForgottenHolderAndAClearedListHaveNothingLeft)
{
    Combat::TemporaryThreat threat;
    threat.Add(FIRST, 100.0f, 30000);
    threat.Add(SECOND, 100.0f, 30000);
    threat.Forget(FIRST);
    std::vector<Combat::TemporaryThreat::Part> const over = threat.Pass(30000);
    CHECK_EQ(over.size(), std::size_t(1));
    CHECK(over[0].holder == SECOND);

    threat.Add(FIRST, 100.0f, 30000);
    threat.Clear();
    CHECK(threat.Empty());
    CHECK(threat.Pass(30000).empty());
}

TEST(ThreatRedirection_AWaitingRedirectMovesNothingUntilItStarts)
{
    HostileRefManager redirect(NULL);
    redirect.SetThreatRedirection(FIRST, 100, 30000, true);
    CHECK(redirect.ThreatRedirectionWaits());
    CHECK_EQ(redirect.GetThreatRedirectionMod(), 0.0f);
    CHECK_EQ(redirect.GetThreatRedirectionFadeMs(), uint32(30000));

    redirect.StartThreatRedirection();
    CHECK(!redirect.ThreatRedirectionWaits());
    CHECK_EQ(redirect.GetThreatRedirectionMod(), 1.0f);

    redirect.ResetThreatRedirection();
    CHECK_EQ(redirect.GetThreatRedirectionMod(), 0.0f);
    CHECK_EQ(redirect.GetThreatRedirectionFadeMs(), uint32(0));

    redirect.SetThreatRedirection(FIRST, 10);               // no fade and no wait: it moves at once and for good
    CHECK(!redirect.ThreatRedirectionWaits());
    CHECK_EQ(redirect.GetThreatRedirectionMod(), 0.1f);
    CHECK_EQ(redirect.GetThreatRedirectionFadeMs(), uint32(0));
}
