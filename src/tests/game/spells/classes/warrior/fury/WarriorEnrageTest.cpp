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

/// Tests of warrior/fury/Enrage.cpp and warrior/fury/EnragedRegeneration.h: the three check-proc rows of the Enrage
/// talent's ranks (12317, 13045, 13046), in the game's table and the golden too; the leaf that says when the talent may
/// proc (neither Death Wish nor Enraged Regeneration held); the rows run on a bare unit, which they refuse while it
/// holds Death Wish or Enraged Regeneration and let through with Continue otherwise; and the ids they name. Scenarios
/// 1921 and 1923 record the talent's proc and its refusals on a live world.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/fury/Enrage.h"
#include "spells/classes/warrior/fury/DeathWish.h"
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

    uint32 const RANKS[] = { Warrior::ENRAGE_RANK_1, Warrior::ENRAGE_RANK_2, Warrior::ENRAGE_RANK_3 };
}

TEST(WarriorEnrage_TheFileHoldsOneCheckProcRowOnEachRankInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterEnrage(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(3));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : RANKS)
    {
        CHECK(registry.Find<CheckProcHook>(rank) != NULL);
        CHECK(game.Find<CheckProcHook>(rank) == registry.Find<CheckProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), rank)));
    }
    // the three ranks share one body
    CHECK(registry.Find<CheckProcHook>(Warrior::ENRAGE_RANK_1) == registry.Find<CheckProcHook>(Warrior::ENRAGE_RANK_3));

    // the buffs the ranks trigger hold no row of the file
    for (uint32 buff : { Warrior::ENRAGE_BUFF_RANK_1, Warrior::ENRAGE_BUFF_RANK_2, Warrior::ENRAGE_BUFF_RANK_3 })
    {
        CHECK(registry.Find<CheckProcHook>(buff) == NULL);
    }
}

TEST(WarriorEnrage_TheTalentMayProcWhileNeitherDeathWishNorEnragedRegenerationIsHeld)
{
    CHECK(Warrior::EnrageProcAllowed(false, false));
    CHECK(!Warrior::EnrageProcAllowed(true, false));
    CHECK(!Warrior::EnrageProcAllowed(false, true));
    CHECK(!Warrior::EnrageProcAllowed(true, true));
}

TEST(WarriorEnrage_TheRowRefusesTheProcWhileDeathWishOrEnragedRegenerationIsHeldAndOtherwiseContinues)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterEnrage(registry);
    BareCreature owner;
    SpellRowStorage talentRow;
    HolderStorage holderStorage;
    HolderStorage deathWish;
    HolderStorage regeneration;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    uint32 const flags = PROC_FLAG_SUCCESSFUL_MELEE_HIT;

    // holding neither: Continue, so the engine's own mask and hit-kind tests decide, at every rank
    for (uint32 rank : RANKS)
    {
        CheckProcContext ctx(owner, NULL, SpellRow(talentRow, rank), AuraHandle(holder), NULL, flags, PROC_EX_NORMAL_HIT, 5000);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(rank, ctx);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
    }

    // Death Wish held: refused, at every rank
    owner.HoldAura(Warrior::DEATH_WISH, EmptyHolder(deathWish));
    CHECK(!Warrior::NewEnrageBlocked(owner));
    for (uint32 rank : RANKS)
    {
        CheckProcContext ctx(owner, NULL, SpellRow(talentRow, rank), AuraHandle(holder), NULL, flags, PROC_EX_NORMAL_HIT, 5000);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(rank, ctx);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());
    }

    // Enraged Regeneration held as well: still refused
    owner.HoldAura(Warrior::ENRAGED_REGENERATION, EmptyHolder(regeneration));
    CHECK(Warrior::NewEnrageBlocked(owner));
    CheckProcContext both(owner, NULL, SpellRow(talentRow, Warrior::ENRAGE_RANK_3), AuraHandle(holder), NULL, flags,
                          PROC_EX_NORMAL_HIT, 5000);
    SpellHandlerOutcome<bool> const refused = registry.Dispatch<CheckProcHook>(Warrior::ENRAGE_RANK_3, both);
    CHECK(refused.IsReturn());
    CHECK(!refused.GetValue());
}

TEST(WarriorEnrage_TheRowRefusesTheProcWhileEnragedRegenerationAloneIsHeld)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterEnrage(registry);
    BareCreature owner;
    SpellRowStorage talentRow;
    SpellRowStorage eventRow;
    HolderStorage holderStorage;
    HolderStorage regeneration;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    owner.HoldAura(Warrior::ENRAGED_REGENERATION, EmptyHolder(regeneration));

    // a white swing and a melee special (Bloodthirst, 23881): both refused
    CheckProcContext swing(owner, NULL, SpellRow(talentRow, Warrior::ENRAGE_RANK_2), AuraHandle(holder), NULL,
                           PROC_FLAG_SUCCESSFUL_MELEE_HIT, PROC_EX_NORMAL_HIT, 5000);
    SpellHandlerOutcome<bool> const white = registry.Dispatch<CheckProcHook>(Warrior::ENRAGE_RANK_2, swing);
    CHECK(white.IsReturn());
    CHECK(!white.GetValue());

    SpellEntry const& bloodthirst = SpellRow(eventRow, 23881);
    CheckProcContext special(owner, NULL, SpellRow(talentRow, Warrior::ENRAGE_RANK_2), AuraHandle(holder), &bloodthirst,
                             PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_NORMAL_HIT, 8000);
    SpellHandlerOutcome<bool> const spell = registry.Dispatch<CheckProcHook>(Warrior::ENRAGE_RANK_2, special);
    CHECK(spell.IsReturn());
    CHECK(!spell.GetValue());
}

TEST(WarriorEnrage_TheIdsAreTheClientsSpells)
{
    CHECK_EQ(Warrior::ENRAGE_RANK_1, uint32(12317));
    CHECK_EQ(Warrior::ENRAGE_RANK_2, uint32(13045));
    CHECK_EQ(Warrior::ENRAGE_RANK_3, uint32(13046));
    CHECK_EQ(Warrior::ENRAGE_BUFF_RANK_1, uint32(12880));
    CHECK_EQ(Warrior::ENRAGE_BUFF_RANK_2, uint32(14201));
    CHECK_EQ(Warrior::ENRAGE_BUFF_RANK_3, uint32(14202));
    CHECK_EQ(Warrior::DEATH_WISH, uint32(12292));
    CHECK_EQ(Warrior::ENRAGED_REGENERATION, uint32(55694));
}
