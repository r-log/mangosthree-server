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

/// Tests of warrior/protection/SwordAndBoard.cpp: its one aura-apply row on Sword and Board's buff (50227), in the
/// game's table and the golden too, and the legacy proc-trigger row it replaces (the triggered-spell site's row of
/// 50227, which ended the cooldown of category 1209 that Shield Slam no longer has), in neither; the row run on bare
/// units (pins only: they continue and add nothing); and the ids. The reset
/// itself (the category of Shield Slam, 971 in the client data, ended at the real apply) and the roll for each target
/// need a live world: scenario 1977 records them.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/protection/SwordAndBoard.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AuraApplyHook.h"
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
                Auras().GetSpellAuraHolderMap().clear();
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

    // A holder's storage without its constructor, every byte 0.
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }
}

TEST(WarriorSwordAndBoard_TheFileHoldsOneAuraApplyRowInTheGameAndTheLegacyRowIsGone)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterSwordAndBoard(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraApplyHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AuraApplyHook>(Warrior::SWORD_AND_BOARD_BUFF) != NULL);
    CHECK(game.Find<AuraApplyHook>(Warrior::SWORD_AND_BOARD_BUFF) ==
          registry.Find<AuraApplyHook>(Warrior::SWORD_AND_BOARD_BUFF));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AuraApplyHook::Key), Warrior::SWORD_AND_BOARD_BUFF)));

    // the legacy row of the triggered-spell proc site is gone, in the golden and the game's table
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(ProcTriggerSpellAuraProcTriggeredSite::Key),
                                                    Warrior::SWORD_AND_BOARD_BUFF)));
    CHECK(game.Find<ProcTriggerSpellAuraProcTriggeredSite>(Warrior::SWORD_AND_BOARD_BUFF) == NULL);

    // the talent's three ranks and Shield Slam hold no aura-apply row
    for (uint32 spellId : { 46951u, 46952u, 46953u, Warrior::SHIELD_SLAM })
    {
        CHECK(registry.Find<AuraApplyHook>(spellId) == NULL);
    }

    CHECK_EQ(Warrior::SWORD_AND_BOARD_BUFF, uint32(50227));
    CHECK_EQ(Warrior::SHIELD_SLAM, uint32(23922));
}

TEST(WarriorSwordAndBoard_PinTheRowContinuesAndAddsNothingOnABareUnit)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterSwordAndBoard(registry);
    BareCreature target;
    SpellRowStorage row;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);

    // A pin only: the call before the stacking checks (not real) and the real apply of a unit that is no player both
    // Continue (the holder's boosts go on), with nothing cast and nothing added. The spell store is empty and a bare
    // unit has no cooldowns, so this cannot tell whether the real or the player guard is there; scenario 1977 proves
    // the reset
    for (bool real : { false, true })
    {
        AuraApplyContext ctx(target, &target, SpellRow(row, Warrior::SWORD_AND_BOARD_BUFF), AuraHandle(holder), real);
        SpellHandlerOutcome<void> outcome = registry.Dispatch<AuraApplyHook>(Warrior::SWORD_AND_BOARD_BUFF, ctx);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
        CHECK(target.Auras().GetSpellAuraHolderMap().empty());
    }
}
