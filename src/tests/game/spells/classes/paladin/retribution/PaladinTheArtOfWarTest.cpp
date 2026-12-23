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

/// Tests of spells/classes/paladin/retribution/TheArtOfWar.cpp: the two rows it registers on the buff 59578 (apply and
/// check-proc), in the game's table and the golden too; the cast list of the buff (the hidden companion 96287 and
/// nothing else); the apply row's answer at the two calls of the apply hook; and the check-proc row, which drops an
/// event of a spell with no class options and lets Exorcism and a melee event go on. The unit tests' spell store
/// holds neither buff, so a real call casts nothing here; scenario 2071 reads the holders and the free doubled
/// Exorcism.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "data/dbc/DBCStores.h"
#include "spells/classes/paladin/retribution/TheArtOfWar.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"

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

    // A spell with no class options (Arcane Torrent, the blood elf's racial), and the class options row the test
    // gives Exorcism: the paladin family and the class mask [0, 2, 0], the one 59578's modifiers name.
    uint32 const kArcaneTorrent = 28730;
    uint32 const kExorcismOptions = 94975;
    SpellClassOptionsEntry s_exorcismOptions;

    // Puts Exorcism's class options row into the store once.
    void StoreExorcismOptions()
    {
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        s_exorcismOptions.SpellClassSet = SPELLFAMILY_PALADIN;
        s_exorcismOptions.SpellClassMask = ClassFamilyMask(uint64(2) << 32);
        sSpellClassOptionsStore.SetEntry(kExorcismOptions, &s_exorcismOptions);
    }

    // A bare row of `spellId` whose class options are the row `optionsId` (0: none).
    SpellEntry const& RowWithOptions(SpellRowStorage& storage, uint32 spellId, uint32 optionsId)
    {
        SpellRow(storage, spellId);
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ClassOptionsID = optionsId;
        return *row;
    }

    // The check-proc row's answer for an event of `procSpell` (NULL: a melee event) of the buff's owner: 1 for
    // Return(true), 0 for Return(false), -1 for Continue.
    int CheckProcAnswer(SpellHandlerRegistry& registry, BareCreature& owner, BareCreature& victim,
                        SpellEntry const* procSpell)
    {
        SpellRowStorage buffStorage;
        SpellEntry const& buff = SpellRow(buffStorage, kBuff);
        HolderStorage holderStorage;
        uint32 const flag = procSpell ? uint32(PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT)
                                      : uint32(PROC_FLAG_SUCCESSFUL_MELEE_HIT);
        uint32 const ex = procSpell ? uint32(PROC_EX_CAST_END) : uint32(PROC_EX_NORMAL_HIT);
        CheckProcContext ctx(owner, &victim, buff, AuraHandle(EmptyHolder(holderStorage)), procSpell, flag, ex, 0);
        SpellHandlerOutcome<bool> outcome = registry.Dispatch<CheckProcHook>(kBuff, ctx);
        if (outcome.IsContinue())
        {
            return -1;
        }
        return outcome.IsReturn() && outcome.GetValue() ? 1 : 0;
    }
}

TEST(PaladinTheArtOfWar_TheFileHoldsItsTwoRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterTheArtOfWar(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    CHECK(registry.Find<AuraApplyHook>(kBuff) != NULL);
    CHECK(registry.Find<CheckProcHook>(kBuff) != NULL);

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AuraApplyHook>(kBuff) == registry.Find<AuraApplyHook>(kBuff));
    CHECK(game.Find<CheckProcHook>(kBuff) == registry.Find<CheckProcHook>(kBuff));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), kBuff)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), kBuff)));

    // The ranks, the companion and Exorcism hold none of its rows: the talent's ranks cast the buff through the
    // client's proc data, and the companion is cast by the buff's row.
    for (uint32 spellId : { kRanks[0], kRanks[1], kRanks[2], kCompanion, kExorcism })
    {
        CHECK(game.Find<AuraApplyHook>(spellId) == NULL);
        CHECK(game.Find<CheckProcHook>(spellId) == NULL);
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), spellId)));
        CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), spellId)));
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
        CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
    }

    // An aura of a caster that cannot be found is the row's no matter: it reads no caster.
    AuraApplyContext orphan(paladin, NULL, SpellRow(row, kBuff), AuraHandle(holder), true);
    CHECK(registry.Dispatch<AuraApplyHook>(kBuff, orphan).IsContinue());
    CHECK(paladin.Auras().GetSpellAuraHolderMap().empty());
}

TEST(PaladinTheArtOfWar_TheCheckProcRowKeepsASpellWithNoClassOptionsFromSpendingTheCharge)
{
    StoreExorcismOptions();
    SpellHandlerRegistry registry;
    Paladin::RegisterTheArtOfWar(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    BareCreature camel;
    camel.Be(50249, 3);

    SpellRowStorage exorcismStorage;
    SpellRowStorage racialStorage;
    SpellEntry const& exorcism = RowWithOptions(exorcismStorage, kExorcism, kExorcismOptions);
    SpellEntry const& racial = RowWithOptions(racialStorage, kArcaneTorrent, 0);
    CHECK(exorcism.GetSpellClassOptions() == &s_exorcismOptions);
    CHECK(racial.GetSpellClassOptions() == NULL);

    // The leaf: a spell with class options and a melee event may spend the charge, a spell with none may not.
    CHECK(Paladin::TheArtOfWarSpendsOn(&exorcism));
    CHECK(Paladin::TheArtOfWarSpendsOn(NULL));
    CHECK(!Paladin::TheArtOfWarSpendsOn(&racial));

    // The row: the racial's cast end is dropped (Return(false)); Exorcism's and a melee event go on to the engine's
    // class-mask test (Continue), never kept by the row itself.
    CHECK_EQ(CheckProcAnswer(registry, paladin, camel, &racial), 0);
    CHECK_EQ(CheckProcAnswer(registry, paladin, camel, &exorcism), -1);
    CHECK_EQ(CheckProcAnswer(registry, paladin, camel, NULL), -1);
}
