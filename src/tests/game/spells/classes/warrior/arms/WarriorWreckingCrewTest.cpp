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

/// Tests of warrior/arms/WreckingCrew.cpp: the two check-proc rows of Wrecking Crew's ranks (46867, 56611), in the
/// game's table and the golden too; the rows run on a bare unit, which they refuse while it holds Enraged Regeneration
/// (55694) and let through with Continue otherwise; and the ids they name. Scenario 1896 records the Enrage a Mortal
/// Strike critical hit starts; scenario 1924 records the refusal while Enraged Regeneration heals him.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/arms/WreckingCrew.h"
#include "spells/classes/warrior/fury/EnragedRegeneration.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "entities/unit/UnitAuras.h"

#include <cstddef>
#include <utility>

namespace
{
    // A creature with its update fields allocated and no world, map, template or AI. The holders HoldAura put in the
    // holder map are the test's own storage and leave the map first.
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

            // Puts `holder` in the holder map under `spellId`.
            void HoldAura(uint32 spellId, SpellAuraHolder& holder)
            {
                Auras().AddHolder(spellId, &holder);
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

    uint32 const RANKS[] = { Warrior::WRECKING_CREW_RANK_1, Warrior::WRECKING_CREW_RANK_2 };
}

TEST(WarriorWreckingCrew_TheFileHoldsOneCheckProcRowOnEachRankInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterWreckingCrew(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(2));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : RANKS)
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(game.Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
    }

    // the two Enrages the ranks trigger hold no row of the file
    for (uint32 buff : { Warrior::WRECKING_CREW_BUFF_RANK_1, Warrior::WRECKING_CREW_BUFF_RANK_2 })
    {
        CHECK(registry.Find<CheckProcHook>(buff) == NULL);
    }
}

TEST(WarriorWreckingCrew_TheRowRefusesTheProcOnlyWhileEnragedRegenerationHealsTheOwner)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterWreckingCrew(registry);
    BareCreature owner;
    SpellRowStorage talentRow;
    SpellRowStorage eventRow;
    HolderStorage holderStorage;
    HolderStorage regeneration;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    SpellEntry const& mortalStrike = SpellRow(eventRow, 12294);
    uint32 const flags = PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT;

    // no Enraged Regeneration: Continue, so the rows' own mask and hit kind (a Mortal Strike critical hit) decide
    for (uint32 rank : RANKS)
    {
        CheckProcContext ctx(owner, NULL, SpellRow(talentRow, rank), AuraHandle(holder), &mortalStrike, flags,
                             PROC_EX_CRITICAL_HIT, 12000);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(rank, ctx);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
    }

    // Enraged Regeneration held: refused, at both ranks
    owner.HoldAura(Warrior::ENRAGED_REGENERATION, EmptyHolder(regeneration));
    CHECK(Warrior::NewEnrageBlocked(owner));
    for (uint32 rank : RANKS)
    {
        CheckProcContext ctx(owner, NULL, SpellRow(talentRow, rank), AuraHandle(holder), &mortalStrike, flags,
                             PROC_EX_CRITICAL_HIT, 12000);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(rank, ctx);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());
    }
}

TEST(WarriorWreckingCrew_TheIdsAreTheClientsSpells)
{
    CHECK_EQ(Warrior::WRECKING_CREW_RANK_1, uint32(46867));
    CHECK_EQ(Warrior::WRECKING_CREW_RANK_2, uint32(56611));
    CHECK_EQ(Warrior::WRECKING_CREW_BUFF_RANK_1, uint32(57518));
    CHECK_EQ(Warrior::WRECKING_CREW_BUFF_RANK_2, uint32(57519));
    CHECK_EQ(Warrior::ENRAGED_REGENERATION, uint32(55694));
}
