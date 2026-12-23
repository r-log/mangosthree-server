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

/// Tests of warrior/arms/GlyphOfHeroicThrow.cpp: the one row it registers at the check-proc hook of Glyph of Heroic
/// Throw (58357), in the game's table too; that an event of Heroic Throw (57755) is let through and that an event of
/// Heroic Strike (78), of another spell, or of no spell is refused. Scenario 1842 records the stacks of Sunder Armor a
/// cast Heroic Throw and a cast Heroic Strike put on the target with the glyph.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/arms/GlyphOfHeroicThrow.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"

#include <cstddef>
#include <utility>

namespace
{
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

    // A Spell.dbc row with only its id, which the context names; it is not in the spell store.
    SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        return *row;
    }

    // A holder's storage without its constructor, every byte 0: the aura handle reads its script words there.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }
}

TEST(WarriorGlyphOfHeroicThrow_TheFileHoldsOneCheckProcRowForTheGlyphInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterGlyphOfHeroicThrow(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<CheckProcHook>(Warrior::GLYPH_OF_HEROIC_THROW) != NULL);
    CHECK(game.Find<CheckProcHook>(Warrior::GLYPH_OF_HEROIC_THROW) ==
          registry.Find<CheckProcHook>(Warrior::GLYPH_OF_HEROIC_THROW));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), Warrior::GLYPH_OF_HEROIC_THROW)));
    CHECK_EQ(Warrior::GLYPH_OF_HEROIC_THROW, uint32(58357));
    CHECK_EQ(Warrior::HEROIC_THROW, uint32(57755));
}

TEST(WarriorGlyphOfHeroicThrow_OnlyAnEventOfHeroicThrowStartsIt)
{
    CHECK(Warrior::GlyphOfHeroicThrowProcsFrom(57755));
    // Heroic Strike (78), Cleave (845), the glyph's own trigger (58567), the glyph itself, and ids no table holds
    for (uint32 spellId : { 78u, 845u, 58567u, 58357u, 12345u, 0u })
    {
        CHECK(!Warrior::GlyphOfHeroicThrowProcsFrom(spellId));
    }
}

TEST(WarriorGlyphOfHeroicThrow_TheRowAnswersTrueForHeroicThrowAndFalseForEveryOtherEvent)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterGlyphOfHeroicThrow(registry);
    BareCreature owner;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellRowStorage glyphRow;
    SpellRowStorage eventRow;

    // an event of Heroic Throw: the glyph proc is let through, past the class-mask test
    {
        SpellEntry const& heroicThrow = SpellRow(eventRow, Warrior::HEROIC_THROW);
        CheckProcContext ctx(owner, NULL, SpellRow(glyphRow, Warrior::GLYPH_OF_HEROIC_THROW), AuraHandle(holder),
                             &heroicThrow, 0x1110, PROC_EX_NORMAL_HIT, 0);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(Warrior::GLYPH_OF_HEROIC_THROW, ctx);
        CHECK(outcome.IsReturn());
        CHECK(outcome.GetValue());
    }

    // an event of Heroic Strike, of Cleave and of a spell the glyph never names: dropped
    for (uint32 spellId : { 78u, 845u, 1752u })
    {
        SpellEntry const& other = SpellRow(eventRow, spellId);
        CheckProcContext ctx(owner, NULL, SpellRow(glyphRow, Warrior::GLYPH_OF_HEROIC_THROW), AuraHandle(holder),
                             &other, 0x1110, PROC_EX_NORMAL_HIT, 0);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(Warrior::GLYPH_OF_HEROIC_THROW, ctx);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());
    }

    // an event with no spell (a white swing): dropped
    CheckProcContext swing(owner, NULL, SpellRow(glyphRow, Warrior::GLYPH_OF_HEROIC_THROW), AuraHandle(holder), NULL,
                           0x1110, PROC_EX_NORMAL_HIT, 0);
    SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(Warrior::GLYPH_OF_HEROIC_THROW, swing);
    CHECK(outcome.IsReturn());
    CHECK(!outcome.GetValue());
}
