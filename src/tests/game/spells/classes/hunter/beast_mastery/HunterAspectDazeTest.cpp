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

/// Tests of hunter/beast_mastery/AspectDaze.cpp: the check-proc rows of Aspect of the Cheetah (5118) and Aspect of the
/// Pack (13159), registered in the game's table and the golden too, and the hit without damage they refuse. Scenario
/// 4105 casts them at a shielded player.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/hunter/beast_mastery/AspectDaze.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/auras/SpellAuras.h"
#include "spells/hooks/CheckProcHook.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AuraHandle.h"
#include "entities/unit/UnitAuras.h"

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

    // A holder's storage without its constructor, every byte 0: it has no aura and is only named by the context.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }
}

TEST(HunterAspectDaze_TheFileHoldsItsRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Hunter::RegisterAspectDaze(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 aspect : { 5118u, 13159u })
    {
        CHECK(game.Find<CheckProcHook>(aspect) == registry.Find<CheckProcHook>(aspect));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), aspect)));
    }
}

TEST(HunterAspectDaze_NoDamageNoDaze)
{
    SpellHandlerRegistry registry;
    Hunter::RegisterAspectDaze(registry);
    BareCreature owner;
    HolderStorage holderStorage;
    SpellRowStorage auraRow;

    for (uint32 aspect : { 5118u, 13159u })
    {
        // a hit the absorbs took whole is refused; a hit that left damage is left to the engine
        CheckProcContext absorbed(owner, NULL, SpellRow(auraRow, aspect), AuraHandle(EmptyHolder(holderStorage)), NULL,
                                  PROC_FLAG_TAKEN_MELEE_HIT, PROC_EX_NORMAL_HIT, 0, 500);
        SpellHandlerOutcome<bool> const refused = registry.Dispatch<CheckProcHook>(aspect, absorbed);
        CHECK(refused.IsReturn());
        CHECK(!refused.GetValue());

        CheckProcContext hurt(owner, NULL, SpellRow(auraRow, aspect), AuraHandle(EmptyHolder(holderStorage)), NULL,
                              PROC_FLAG_TAKEN_MELEE_HIT, PROC_EX_NORMAL_HIT, 100, 0);
        CHECK(!registry.Dispatch<CheckProcHook>(aspect, hurt).IsReturn());
    }
}
