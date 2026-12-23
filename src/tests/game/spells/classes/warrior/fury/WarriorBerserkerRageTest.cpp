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

/// Tests of warrior/fury/BerserkerRage.cpp: the two rows it registers on Berserker Rage (18499), the after-cast row and
/// the cast check, in the game's table too; that a warrior without Glyph of Berserker Rage (58096) gets nothing from
/// the after-cast row (the cast continues and puts no aura on him); that the cast check refuses the cast, with "can't
/// do that right now", only while he holds Enraged Regeneration (55694); and the ids it names. Scenario 1854 records
/// the glyph's 5 rage with it and none without; scenario 1923 records the refusal.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/fury/BerserkerRage.h"
#include "spells/classes/warrior/fury/EnragedRegeneration.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/CheckCastHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "entities/creature/Creature.h"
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

            // His guid, as a unit of the entry and counter carries it.
            void Be(uint32 entry, uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, entry, counter));
                SetUInt32Value(OBJECT_FIELD_ENTRY, entry);
            }

            // Puts `holder` in the holder map under `spellId`; the holder is the test's own storage and leaves the map
            // with the creature.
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

TEST(WarriorBerserkerRage_TheFileHoldsTheAfterCastRowAndTheCheckRowForBerserkerRageInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterBerserkerRage(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(CheckCastHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<AfterCastHook>(Warrior::BERSERKER_RAGE) != NULL);
    CHECK(registry.Find<CheckCastHook>(Warrior::BERSERKER_RAGE) != NULL);
    CHECK(game.Find<AfterCastHook>(Warrior::BERSERKER_RAGE) == registry.Find<AfterCastHook>(Warrior::BERSERKER_RAGE));
    CHECK(game.Find<CheckCastHook>(Warrior::BERSERKER_RAGE) == registry.Find<CheckCastHook>(Warrior::BERSERKER_RAGE));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), Warrior::BERSERKER_RAGE)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckCastHook::Key), Warrior::BERSERKER_RAGE)));

    // The glyph and its energize hold no row of the file.
    for (uint32 spellId : { Warrior::GLYPH_OF_BERSERKER_RAGE, Warrior::BERSERKER_RAGE_ENERGIZE })
    {
        CHECK(registry.Find<AfterCastHook>(spellId) == NULL);
        CHECK(registry.Find<CheckCastHook>(spellId) == NULL);
    }
}

TEST(WarriorBerserkerRage_TheCheckRefusesTheCastOnlyWhileEnragedRegenerationHealsTheCaster)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterBerserkerRage(registry);
    BareCreature warrior;
    warrior.Be(50249, 44);
    SpellRowStorage row;
    HolderStorage regeneration;

    // no Enraged Regeneration: the cast goes on to the engine's own checks
    CheckCastContext unblocked(warrior, NULL, SpellRow(row, Warrior::BERSERKER_RAGE), true);
    SpellHandlerOutcome<SpellCastResult> const allowed = registry.Dispatch<CheckCastHook>(Warrior::BERSERKER_RAGE, unblocked);
    CHECK(allowed.IsContinue());
    CHECK(!allowed.IsReturn());

    // Enraged Regeneration held: refused, can't do that right now, for a strict and a non-strict check alike
    warrior.HoldAura(Warrior::ENRAGED_REGENERATION, EmptyHolder(regeneration));
    CHECK(Warrior::NewEnrageBlocked(warrior));
    for (bool const strict : { true, false })
    {
        CheckCastContext blocked(warrior, NULL, SpellRow(row, Warrior::BERSERKER_RAGE), strict);
        SpellHandlerOutcome<SpellCastResult> const refused = registry.Dispatch<CheckCastHook>(Warrior::BERSERKER_RAGE, blocked);
        CHECK(refused.IsReturn());
        CHECK_EQ(int(refused.GetValue()), int(SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW));
    }
}

TEST(WarriorBerserkerRage_AWarriorWithoutTheGlyphGetsNoEnergize)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterBerserkerRage(registry);
    BareCreature warrior;
    warrior.Be(50249, 43);
    SpellRowStorage row;
    AfterCastContext ctx(warrior, SpellRow(row, Warrior::BERSERKER_RAGE), 0, NULL, false, 0.0f, 0.0f, 0.0f, 0);
    CHECK(!warrior.Auras().HasAura(Warrior::GLYPH_OF_BERSERKER_RAGE));
    SpellHandlerOutcome<void> outcome = registry.Dispatch<AfterCastHook>(Warrior::BERSERKER_RAGE, ctx);
    CHECK(outcome.IsContinue());
    CHECK(!outcome.IsReturn());
    CHECK(warrior.Auras().GetSpellAuraHolderMap().empty());
}

TEST(WarriorBerserkerRage_TheIdsAreTheClientsSpells)
{
    CHECK_EQ(Warrior::BERSERKER_RAGE, uint32(18499));
    CHECK_EQ(Warrior::GLYPH_OF_BERSERKER_RAGE, uint32(58096));
    CHECK_EQ(Warrior::BERSERKER_RAGE_ENERGIZE, uint32(23690));
    CHECK_EQ(Warrior::ENRAGED_REGENERATION, uint32(55694));
}
