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

/// Tests of warrior/arms/LambsToTheSlaughter.cpp: the three on-proc rows (one per rank, in the game's table and the
/// golden too) and that a proc of a victim who holds no Rend of the warrior's (none at all, or one of another caster),
/// of no victim and of another effect goes on to the handler untouched. A victim that holds the warrior's Rend is
/// refreshed through AuraHandle::Refresh, which scenario 1895 records on a cast Rend.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/arms/LambsToTheSlaughter.h"
#include "spells/classes/warrior/arms/Rend.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/data/SpellMgr.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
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

    // A bare creature that a unit guid of its own names.
    class NamedCreature : public BareCreature
    {
        public:
            explicit NamedCreature(uint32 low)
            {
                Object::_Create(low, 50249, HIGHGUID_UNIT);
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

    // A holder's storage without its constructor, every byte 0 (its caster guid is the empty one).
    SpellAuraHolder& EmptyHolder(HolderStorage& storage)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        return *reinterpret_cast<SpellAuraHolder*>(storage.bytes);
    }
}

TEST(WarriorLambsToTheSlaughter_TheFileHoldsOneOnProcRowForEachRankInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterLambsToTheSlaughter(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(3));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 rank : { 84583u, 84587u, 84588u })
    {
        CHECK(registry.Find<OnProcHook>(rank) != NULL);
        CHECK(game.Find<OnProcHook>(rank) == registry.Find<OnProcHook>(rank));
        CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), rank)));
    }
    CHECK_EQ(Warrior::LAMBS_TO_THE_SLAUGHTER_RANK_1, uint32(84583));
    CHECK_EQ(Warrior::LAMBS_TO_THE_SLAUGHTER_RANK_2, uint32(84587));
    CHECK_EQ(Warrior::LAMBS_TO_THE_SLAUGHTER_RANK_3, uint32(84588));

    // The stacking buffs the ranks trigger hold no row of this file.
    for (uint32 other : { 84584u, 84585u, 84586u, 12294u })
    {
        CHECK(registry.Find<OnProcHook>(other) == NULL);
    }
}

TEST(WarriorLambsToTheSlaughter_AProcWithNoRendToRefreshGoesOnToTheHandler)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterLambsToTheSlaughter(registry);
    BareCreature warrior;
    BareCreature victim;
    SpellCooldownMgr cooldowns;
    SpellRowStorage auraRow;
    SpellRowStorage eventRow;
    HolderStorage storage;
    SpellEntry const& mortalStrike = SpellRow(eventRow, 12294);

    // the victim holds no Rend of his, or no Rend at all: Continue, and the victim is left as it is
    for (uint32 rank : { 84583u, 84587u, 84588u })
    {
        OnProcContext ctx(warrior, &victim, SpellRow(auraRow, rank), EFFECT_INDEX_0, AuraHandle(EmptyHolder(storage)),
                          &mortalStrike, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_NORMAL_HIT, 100, 1,
                          ObjectGuid(), 0, NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> const outcome = registry.Dispatch<OnProcHook>(rank, ctx);
        CHECK(outcome.IsContinue());
        CHECK(victim.Auras().GetSpellAuraHolderMap().empty());
    }

    // no victim, and an effect other than the first: Continue as well
    {
        OnProcContext noVictim(warrior, NULL, SpellRow(auraRow, 84588), EFFECT_INDEX_0, AuraHandle(EmptyHolder(storage)),
                               &mortalStrike, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_NORMAL_HIT, 100, 1,
                               ObjectGuid(), 0, NULL, cooldowns);
        CHECK(registry.Dispatch<OnProcHook>(84588, noVictim).IsContinue());
        OnProcContext second(warrior, &victim, SpellRow(auraRow, 84588), EFFECT_INDEX_1, AuraHandle(EmptyHolder(storage)),
                             &mortalStrike, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_NORMAL_HIT, 100, 1,
                             ObjectGuid(), 0, NULL, cooldowns);
        CHECK(registry.Dispatch<OnProcHook>(84588, second).IsContinue());
    }
}

TEST(WarriorLambsToTheSlaughter_ARendOfAnotherCasterIsLeftAlone)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterLambsToTheSlaughter(registry);
    NamedCreature warrior(7001);
    BareCreature victim;
    SpellCooldownMgr cooldowns;
    SpellRowStorage auraRow;
    SpellRowStorage eventRow;
    HolderStorage storage;
    HolderStorage rendStorage;
    SpellEntry const& mortalStrike = SpellRow(eventRow, 12294);

    // the victim holds a Rend, but its caster guid is the empty one, not the warrior's: the lookup by the warrior's
    // guid finds nothing, nothing is refreshed, and the proc goes on to the handler
    SpellAuraHolder& otherRend = EmptyHolder(rendStorage);
    CHECK(otherRend.GetCasterGuid() != warrior.GetObjectGuid());
    victim.HoldAura(Warrior::REND_BLEED, otherRend);
    CHECK(victim.Auras().GetSpellAuraHolder(Warrior::REND_BLEED, warrior.GetObjectGuid()) == NULL);
    for (uint32 rank : { 84583u, 84587u, 84588u })
    {
        OnProcContext ctx(warrior, &victim, SpellRow(auraRow, rank), EFFECT_INDEX_0, AuraHandle(EmptyHolder(storage)),
                          &mortalStrike, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_NORMAL_HIT, 100, 1,
                          ObjectGuid(), 0, NULL, cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> const outcome = registry.Dispatch<OnProcHook>(rank, ctx);
        CHECK(outcome.IsContinue());
    }
    CHECK_EQ(victim.Auras().GetSpellAuraHolderMap().size(), std::size_t(1));
}
