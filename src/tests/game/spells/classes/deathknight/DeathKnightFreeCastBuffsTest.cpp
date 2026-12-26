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

/// Tests of deathknight/FreeCastBuffs.cpp: the four check-proc rows it registers (in the game's table and the golden
/// too), the leaf and the rows' answer: a spell with no class options and one with no cost are refused, a spell that
/// has both and a melee event go on to the engine.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "data/dbc/DBCStores.h"
#include "spells/classes/deathknight/FreeCastBuffs.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"

#include <cstddef>
#include <utility>

namespace
{
    // Freezing Fog, Sudden Doom, Crimson Scourge and Will of the Necropolis' free Rune Tap.
    uint32 const kBuffs[4] = { 59052, 81340, 81141, 96171 };

    // Rune Tap, whose class options row the test gives it (the death knight family, mask word 0 0x08000000), and
    // Arcane Torrent, the death knight's blood elf racial, which has none.
    uint32 const kRuneTap = 48982;
    uint32 const kArcaneTorrent = 50613;
    uint32 const kRuneTapOptions = 96001;
    SpellClassOptionsEntry s_runeTapOptions;

    // A creature with its update fields allocated and no world, map, template or AI.
    class BareCreature : public Creature
    {
        public:
            BareCreature()
            {
                _InitValues();
            }

            ~BareCreature()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];
    };

    // A bare Spell.dbc row of `spellId` whose class options are the row `optionsId`, whose power row is `powerId` and
    // whose rune cost row is `runeCostId` (0: none); it is not in the store.
    SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId, uint32 optionsId = 0, uint32 powerId = 0,
                               uint32 runeCostId = 0)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        row->ClassOptionsID = optionsId;
        row->PowerDisplayID = powerId;
        row->RuneCostID = runeCostId;
        return *row;
    }

    // A holder's storage without its constructor, every byte 0: it has no aura and is only named by the context.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }

    // Puts Rune Tap's class options row into the store once.
    void StoreRuneTapOptions()
    {
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        s_runeTapOptions.SpellClassSet = SPELLFAMILY_DEATHKNIGHT;
        s_runeTapOptions.SpellClassMask = ClassFamilyMask(uint64(0x08000000));
        sSpellClassOptionsStore.SetEntry(kRuneTapOptions, &s_runeTapOptions);
    }
}

TEST(DeathKnightFreeCastBuffs_TheFileHoldsOneCheckProcRowForEachBuffInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterFreeCastBuffs(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(4));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 buff : kBuffs)
    {
        CHECK(registry.Find<CheckProcHook>(buff) != NULL);
        CHECK(game.Find<CheckProcHook>(buff) == registry.Find<CheckProcHook>(buff));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), buff)));
    }
}

TEST(DeathKnightFreeCastBuffs_ACastWithNoClassOptionsSpendsNoCharge)
{
    StoreRuneTapOptions();
    SpellHandlerRegistry registry;
    DeathKnight::RegisterFreeCastBuffs(registry);
    BareCreature owner;
    HolderStorage holderStorage;
    SpellRowStorage auraStorage;
    SpellRowStorage tapStorage;
    SpellRowStorage racialStorage;
    SpellEntry const& tap = SpellRow(tapStorage, kRuneTap, kRuneTapOptions, 0, 581);
    SpellEntry const& racial = SpellRow(racialStorage, kArcaneTorrent);

    CHECK(DeathKnight::FreeCastSpendsOn(&tap));
    CHECK(DeathKnight::FreeCastSpendsOn(NULL));
    CHECK(!DeathKnight::FreeCastSpendsOn(&racial));

    for (uint32 buff : kBuffs)
    {
        SpellEntry const& held = SpellRow(auraStorage, buff);
        for (SpellEntry const* procSpell : { &racial, &tap, static_cast<SpellEntry const*>(NULL) })
        {
            CheckProcContext ctx(owner, NULL, held, AuraHandle(EmptyHolder(holderStorage)), procSpell,
                                 PROC_FLAG_SUCCESSFUL_NEGATIVE_SPELL_HIT, PROC_EX_CAST_END, 0);
            SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(buff, ctx);
            if (procSpell == &racial)
            {
                CHECK(outcome.IsReturn());
                CHECK(!outcome.GetValue());
            }
            else
            {
                CHECK(outcome.IsContinue());
            }
        }
    }
}

TEST(DeathKnightFreeCastBuffs_ASpellWithNoCostSpendsNoCharge)
{
    StoreRuneTapOptions();
    SpellRowStorage storage;
    // Death Coil, which has a power row, and its bolts 47632 and 47633, which have Death Coil's class mask and no
    // cost.
    CHECK(DeathKnight::FreeCastSpendsOn(&SpellRow(storage, 47541, kRuneTapOptions, 2194)));
    CHECK(!DeathKnight::FreeCastSpendsOn(&SpellRow(storage, 47632, kRuneTapOptions)));
    CHECK(!DeathKnight::FreeCastSpendsOn(&SpellRow(storage, 47633, kRuneTapOptions)));
    CHECK(!DeathKnight::FreeCastSpendsOn(&SpellRow(storage, 53365)));
    // Howling Blast, Icy Touch, Blood Boil and Rune Tap, which the other buffs serve, each have a rune cost.
    CHECK(DeathKnight::FreeCastSpendsOn(&SpellRow(storage, 49184, kRuneTapOptions, 0, 647)));
    CHECK(DeathKnight::FreeCastSpendsOn(&SpellRow(storage, 45477, kRuneTapOptions, 0, 241)));
    CHECK(DeathKnight::FreeCastSpendsOn(&SpellRow(storage, 48721, kRuneTapOptions, 0, 523)));
    CHECK(DeathKnight::FreeCastSpendsOn(&SpellRow(storage, kRuneTap, kRuneTapOptions, 0, 581)));
}
