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

#include "support/TestHarness.h"
#include "entities/player/archaeology/ArchaeologyMgr.h"
#include "session/packets/entities/ArchaeologyPackets.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <cmath>
#include <set>
#include <vector>

namespace
{
    ArchaeologyRules::Roll Lowest()
    {
        return [](uint32 min, uint32 /*max*/) { return min; };
    }

    ArchaeologyRules::Roll Highest()
    {
        return [](uint32 /*min*/, uint32 max) { return max; };
    }

    /// Two races; race 1 has one common and one rare project; six sites on map 0, each with two spots.
    ArchaeologyCatalog MakeCatalog()
    {
        ArchaeologyCatalog catalog;
        for (uint32 id = 1; id <= 2; ++id)
        {
            ArchaeologyBranch& branch = catalog.branches[id];
            branch.id = id;
            branch.currency = 380 + id;
            branch.keystoneItem = 5000 + id;
            branch.slot = uint8(id - 1);
        }
        auto add = [&catalog](uint32 id, uint32 branch, bool rare, uint32 minSkill)
        {
            ArchaeologyProject project;
            project.id = id;
            project.branch = branch;
            project.rare = rare;
            project.spell = 1000 + id;
            project.sockets = 1;
            project.fragments = 45;
            project.minSkill = minSkill;
            catalog.AddProject(project);
        };
        add(10, 1, false, 0);
        add(11, 1, false, 0);
        add(12, 1, true, 100);
        add(20, 2, false, 0);
        for (uint32 id = 100; id < 106; ++id)
        {
            ArchaeologySite& site = catalog.sites[id];
            site.id = id;
            site.mapId = 0;
            site.branch = id < 103 ? 1 : 2;
            float const x = float(id - 100) * 100.0f;
            site.outline = { { x, 0.0f }, { x + 50.0f, 0.0f }, { x + 50.0f, 50.0f }, { x, 50.0f } };
            site.spots = { { x + 10.0f, 10.0f, 0.0f }, { x + 20.0f, 20.0f, 0.0f } };
        }
        return catalog;
    }

    ArchaeologyMgr::Choice MakeChoice()
    {
        ArchaeologyMgr::Choice choice;
        choice.skill = 150;
        choice.level = 80;
        return choice;
    }
}

TEST(ArchaeologyRules_Outline)
{
    std::vector<ArchaeologyPoint> const outline = { { 0, 0 }, { 10, 0 }, { 10, 10 }, { 5, 5 }, { 0, 10 } };
    CHECK(ArchaeologyRules::InOutline(outline, 2.0f, 2.0f));
    CHECK(!ArchaeologyRules::InOutline(outline, 5.0f, 8.0f));
    CHECK(!ArchaeologyRules::InOutline(outline, 11.0f, 2.0f));
}

TEST(ArchaeologyRules_SurveyAndFacing)
{
    using ArchaeologyRules::Survey;
    CHECK(ArchaeologyRules::SurveyAt(10.0f, 10, 40, 80) == Survey::Find);
    CHECK(ArchaeologyRules::SurveyAt(40.0f, 10, 40, 80) == Survey::Green);
    CHECK(ArchaeologyRules::SurveyAt(80.0f, 10, 40, 80) == Survey::Yellow);
    CHECK(ArchaeologyRules::SurveyAt(80.5f, 10, 40, 80) == Survey::Red);
    CHECK(std::fabs(ArchaeologyRules::ToolFacing(1.0f, 0.5f, Lowest()) - 0.5f) < 0.001f);
    CHECK(std::fabs(ArchaeologyRules::ToolFacing(1.0f, 0.5f, Highest()) - 1.5f) < 0.001f);
    CHECK(ArchaeologyRules::ToolFacing(0.0f, 0.5f, Lowest()) > 5.7f);
}

TEST(ArchaeologyRules_Fragments)
{
    CHECK_EQ(ArchaeologyRules::FragmentsWithBonus(7, 0), 7u);
    CHECK_EQ(ArchaeologyRules::FragmentsWithBonus(7, 15), 8u);
    CHECK_EQ(ArchaeologyRules::FragmentsWithBonus(5, 15), 6u);
}

TEST(ArchaeologyRules_PickProject)
{
    ArchaeologyCatalog const catalog = MakeCatalog();
    std::set<uint32> solved;
    CHECK_EQ(ArchaeologyRules::PickProject(catalog, 1, 150, solved, 100, Lowest()), 12u);
    CHECK_EQ(ArchaeologyRules::PickProject(catalog, 1, 99, solved, 100, Lowest()), 10u);
    CHECK_EQ(ArchaeologyRules::PickProject(catalog, 1, 150, solved, 0, Highest()), 11u);
    solved.insert(12);
    CHECK_EQ(ArchaeologyRules::PickProject(catalog, 1, 150, solved, 100, Lowest()), 10u);
    CHECK(ArchaeologyRules::AllRaresSolved(catalog, 1, solved));
    CHECK(!ArchaeologyRules::AllRaresSolved(catalog, 2, solved));
}

TEST(ArchaeologyRules_CheckSolve)
{
    ArchaeologyCatalog const catalog = MakeCatalog();
    ArchaeologyRules::Solve solve;
    solve.branch = catalog.Branch(1);
    solve.project = catalog.Project(10);
    solve.currentProject = 10;
    solve.skill = 1;
    solve.payment.currencyId = 381;
    solve.payment.currencyCount = 33;
    solve.payment.keystoneItem = 5001;
    solve.payment.keystoneCount = 1;
    solve.fragmentsHeld = 33;
    solve.keystonesHeld = 1;
    CHECK_EQ(ArchaeologyRules::CheckSolve(solve), SPELL_CAST_OK);

    ArchaeologyRules::Solve other = solve;
    other.fragmentsHeld = 32;
    CHECK_EQ(ArchaeologyRules::CheckSolve(other), SPELL_FAILED_CURRENCY_WEIGHT_NOT_ENOUGH);
    other = solve;
    other.payment.keystoneItem = 5002;
    CHECK_EQ(ArchaeologyRules::CheckSolve(other), SPELL_FAILED_CURRENCY_WEIGHT_MISMATCH);
    other = solve;
    other.payment.keystoneCount = 2;
    CHECK_EQ(ArchaeologyRules::CheckSolve(other), SPELL_FAILED_CURRENCY_WEIGHT_TOO_MUCH);
    other = solve;
    other.currentProject = 11;
    CHECK_EQ(ArchaeologyRules::CheckSolve(other), SPELL_FAILED_CURRENCY_WEIGHT_NOT_ENOUGH);
}

TEST(ArchaeologyMgr_FillsTakesAndSaves)
{
    ArchaeologyCatalog const catalog = MakeCatalog();
    ArchaeologyMgr mgr;
    CHECK(mgr.Fill(catalog, MakeChoice(), Lowest()));
    CHECK_EQ(mgr.Sites().size(), size_t(4));
    CHECK_EQ(mgr.Projects().size(), size_t(2));
    CHECK(!mgr.Fill(catalog, MakeChoice(), Lowest()));

    ArchaeologyChanges changes = mgr.TakeChanges();
    CHECK_EQ(changes.written.sites.size(), size_t(4));
    CHECK_EQ(changes.written.projects.size(), size_t(2));
    CHECK(mgr.TakeChanges().Empty());

    // a relog: what was written is what is held
    ArchaeologyMgr again;
    again.Load(catalog, changes.written);
    CHECK_EQ(again.Sites().size(), size_t(4));
    CHECK_EQ(again.CurrentProject(1), mgr.CurrentProject(1));
    CHECK(again.TakeChanges().Empty());

    CHECK_EQ(mgr.SiteAt(catalog, 0, 25.0f, 25.0f), 100u);
    CHECK_EQ(mgr.SiteAt(catalog, 1, 25.0f, 25.0f), 0u);
    uint8 const first = mgr.Sites().at(100).spot;
    mgr.TakeFind(catalog, 100, MakeChoice(), Lowest());
    CHECK_EQ(mgr.Sites().at(100).finds, 1);
    CHECK(mgr.Sites().at(100).spot != first);
    mgr.TakeFind(catalog, 100, MakeChoice(), Lowest());
    mgr.TakeFind(catalog, 100, MakeChoice(), Lowest());
    CHECK(!mgr.Sites().count(100));
    CHECK_EQ(mgr.Sites().size(), size_t(4));

    changes = mgr.TakeChanges();
    REQUIRE(changes.goneSites.size() == size_t(1));
    CHECK_EQ(changes.goneSites[0], 100);
}

TEST(ArchaeologyMgr_SolveAndUnlearn)
{
    ArchaeologyCatalog const catalog = MakeCatalog();
    ArchaeologyMgr mgr;
    ArchaeologyMgr::Choice choice = MakeChoice();
    choice.rareChance = 100;
    mgr.Fill(catalog, choice, Lowest());
    CHECK_EQ(mgr.CurrentProject(1), 12u);
    CHECK(mgr.IsCurrentProjectSpell(catalog, 1012));
    CHECK(!mgr.IsCurrentProjectSpell(catalog, 1010));

    mgr.RecordSolve(catalog, *catalog.Project(12), 1000, choice, Lowest());
    CHECK_EQ(mgr.CurrentProject(1), 10u);
    mgr.RecordSolve(catalog, *catalog.Project(10), 2000, choice, Lowest());
    mgr.RecordSolve(catalog, *catalog.Project(10), 3000, choice, Lowest());
    CHECK_EQ(mgr.Solved().at(10).count, 2u);
    CHECK_EQ(mgr.Solved().at(10).firstTime, 2000u);

    mgr.TakeChanges();
    mgr.Clear();
    CHECK(mgr.Sites().empty());
    CHECK(mgr.Projects().empty());
    CHECK_EQ(mgr.Solved().size(), size_t(2));
    ArchaeologyChanges const changes = mgr.TakeChanges();
    CHECK_EQ(changes.goneSites.size(), size_t(4));
    CHECK_EQ(changes.goneProjects.size(), size_t(2));
    CHECK(changes.written.history.empty());
}

TEST(Archaeology_HistoryPacket)
{
    WorldPacket packet;
    BuildResearchHistoryPacket(packet, { { 12, 2, 1000 } });
    CHECK_EQ(packet.GetOpcode(), SMSG_SETUP_RESEARCH_HISTORY);
    REQUIRE(packet.size() == size_t(15));
    CHECK_EQ(packet.ReadBits(22), 1u);
    uint32 project;
    uint32 count;
    uint32 first;
    packet >> project >> count >> first;
    CHECK_EQ(project, 12u);
    CHECK_EQ(count, 2u);
    CHECK_EQ(first, 1000u);
}

TEST(ArchaeologyRules_CountSolved)
{
    ArchaeologyCatalog const catalog = MakeCatalog();
    std::set<uint32> const solved = { 10, 12, 20 };
    CHECK_EQ(ArchaeologyRules::CountSolved(catalog, solved, -1, 0), 3u);
    CHECK_EQ(ArchaeologyRules::CountSolved(catalog, solved, 0, 0), 2u);
    CHECK_EQ(ArchaeologyRules::CountSolved(catalog, solved, 1, 0), 1u);
    CHECK_EQ(ArchaeologyRules::CountSolved(catalog, solved, -1, 2), 1u);
}
