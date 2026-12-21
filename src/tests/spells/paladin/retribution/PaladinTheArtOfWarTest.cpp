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

/// Tests of spells/classes/paladin/retribution/TheArtOfWar.cpp: the one apply row it registers (the buff 59578), in the
/// game's table and the golden too; the cast list of the buff (the hidden companion 96287 and nothing else); and the
/// row's answer at the two calls of the apply hook. The unit tests' spell store holds neither spell, so a real call
/// casts nothing here; scenario 2071 reads the holders and the free doubled Exorcism.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/classes/paladin/retribution/TheArtOfWar.h"
#include "spells/paladin/PaladinTestHelpers.h"

#include <cstddef>
#include <utility>
#include <vector>

using namespace PaladinTests;

namespace
{
    // The buff and its companion (Spell.dbc), the three ranks of the talent and Exorcism, which the buff changes.
    uint32 const kBuff = 59578;
    uint32 const kCompanion = 96287;
    uint32 const kRanks[3] = { 53486, 53488, 87138 };
    uint32 const kExorcism = 879;
}

TEST(PaladinTheArtOfWar_TheFileHoldsItsOneRowInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterTheArtOfWar(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    CHECK(registry.Find<AuraApplyHook>(kBuff) != NULL);

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AuraApplyHook>(kBuff) == registry.Find<AuraApplyHook>(kBuff));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), kBuff)));

    // The ranks, the companion and Exorcism hold none of its rows: the talent's ranks cast the buff through the
    // client's proc data, and the companion is cast by the buff's row.
    for (uint32 spellId : { kRanks[0], kRanks[1], kRanks[2], kCompanion, kExorcism })
    {
        CHECK(game.Find<AuraApplyHook>(spellId) == NULL);
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), spellId)));
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), spellId)));
    }
}

TEST(PaladinTheArtOfWar_TheBuffCastsItsHiddenCompanionAndNothingElse)
{
    std::vector<uint32> const casts = Paladin::TheArtOfWarCasts();
    CHECK_EQ(casts.size(), std::size_t(1));
    CHECK_EQ(casts[0], kCompanion);

    // Neither the buff nor a rank of the talent is in its own list: the buff's own holder is never recast by its row.
    for (uint32 spellId : { kBuff, kRanks[0], kRanks[1], kRanks[2] })
    {
        for (uint32 cast : casts)
        {
            CHECK(cast != spellId);
        }
    }
}

TEST(PaladinTheArtOfWar_TheApplyRowAnswersContinueAtBothCallsAndLandsNothingWithoutTheSpells)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterTheArtOfWar(registry);

    BareCreature paladin;
    paladin.Be(50249, 2);
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);

    // The call before the stacking checks (the holder is not held yet) casts nothing; the call after it casts the
    // companion, which the unit tests' spell store lacks, so no holder lands.
    for (bool real : { false, true })
    {
        AuraApplyContext ctx(paladin, &paladin, SpellRow(row, kBuff), AuraHandle(holder), real);
        CHECK(registry.Dispatch<AuraApplyHook>(kBuff, ctx).IsContinue());
        CHECK(paladin.GetSpellAuraHolderMap().empty());
    }

    // An aura of a caster that cannot be found is the row's no matter: it reads no caster.
    AuraApplyContext orphan(paladin, NULL, SpellRow(row, kBuff), AuraHandle(holder), true);
    CHECK(registry.Dispatch<AuraApplyHook>(kBuff, orphan).IsContinue());
    CHECK(paladin.GetSpellAuraHolderMap().empty());
}
