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

/// Tests of warrior/arms/Retaliation.cpp: its two rows, the OnProc row and the after-cast row of Retaliation (20230),
/// in the game's table too; that an attacker in front is answered and one behind is not (the proc fails, so the aura
/// keeps its charge), and that a proc with no attacker or at another effect is left alone; and the ids of the file.
/// Scenario 1852 records the counterattack 20240 from the front and none from behind.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/arms/Retaliation.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/OnProcHook.h"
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

            // He stands in map 0's world frame at (x, y, 0), facing the positive x axis, in no world.
            void StandAt(float x, float y)
            {
                Place().EnterFrame(Geometry::Frame::World(0, 0), Geometry::Vector3(x, y, 0.0f), 0.0f);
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

    // The registry's answer to a Retaliation proc at effect `effect` on `warrior` for a melee hit of `attacker`.
    SpellHandlerOutcome<SpellAuraProcResult> RetaliationProc(SpellHandlerRegistry const& registry, Unit& warrior,
                                                             Unit* attacker, SpellEffectIndex effect)
    {
        SpellRowStorage row;
        HolderStorage storage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(warrior, attacker, SpellRow(row, Warrior::RETALIATION), effect,
                          AuraHandle(EmptyHolder(storage)), NULL, 0x8, PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0,
                          NULL, cooldowns);
        return registry.Dispatch<OnProcHook>(Warrior::RETALIATION, ctx);
    }
}

TEST(WarriorRetaliation_TheFileHoldsAnOnProcRowAndAnAfterCastRowForRetaliationInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterRetaliation(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<OnProcHook>(Warrior::RETALIATION) != NULL);
    CHECK(game.Find<OnProcHook>(Warrior::RETALIATION) == registry.Find<OnProcHook>(Warrior::RETALIATION));
    CHECK(registry.Find<AfterCastHook>(Warrior::RETALIATION) != NULL);
    CHECK(game.Find<AfterCastHook>(Warrior::RETALIATION) == registry.Find<AfterCastHook>(Warrior::RETALIATION));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), Warrior::RETALIATION)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterCastHook::Key), Warrior::RETALIATION)));

    // The counterattack holds no row of the file.
    CHECK(registry.Find<OnProcHook>(Warrior::RETALIATION_STRIKE) == NULL);
    CHECK(registry.Find<AfterCastHook>(Warrior::RETALIATION_STRIKE) == NULL);
}

TEST(WarriorRetaliation_AnAttackerInFrontIsAnsweredAndOneBehindIsNot)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterRetaliation(registry);
    BareCreature warrior;
    warrior.Be(50249, 31);
    warrior.StandAt(0.0f, 0.0f);
    BareCreature front;
    front.Be(50249, 32);
    front.StandAt(5.0f, 0.0f);
    BareCreature behind;
    behind.Be(50249, 33);
    behind.StandAt(-5.0f, 0.0f);

    // In front: the row ends the proc with OK (it casts 20240, which the test's empty spell store lacks, so the cast
    // itself does nothing).
    SpellHandlerOutcome<SpellAuraProcResult> answered = RetaliationProc(registry, warrior, &front, EFFECT_INDEX_0);
    CHECK(answered.IsReturn());
    CHECK_EQ(int(answered.GetValue()), int(SPELL_AURA_PROC_OK));

    // Behind: the proc fails, so the engine drops no charge.
    SpellHandlerOutcome<SpellAuraProcResult> unanswered = RetaliationProc(registry, warrior, &behind, EFFECT_INDEX_0);
    CHECK(unanswered.IsReturn());
    CHECK_EQ(int(unanswered.GetValue()), int(SPELL_AURA_PROC_FAILED));
    CHECK(front.Auras().GetSpellAuraHolderMap().empty());
    CHECK(behind.Auras().GetSpellAuraHolderMap().empty());
}

TEST(WarriorRetaliation_AProcWithNoAttackerFailsAndAnotherEffectIsLeftAlone)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterRetaliation(registry);
    BareCreature warrior;
    warrior.Be(50249, 34);
    warrior.StandAt(0.0f, 0.0f);
    BareCreature front;
    front.Be(50249, 35);
    front.StandAt(5.0f, 0.0f);

    SpellHandlerOutcome<SpellAuraProcResult> none = RetaliationProc(registry, warrior, NULL, EFFECT_INDEX_0);
    CHECK(none.IsReturn());
    CHECK_EQ(int(none.GetValue()), int(SPELL_AURA_PROC_FAILED));

    // Only the effect that holds the aura's dummy proc is the row's.
    for (SpellEffectIndex effect : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        CHECK(RetaliationProc(registry, warrior, &front, effect).IsContinue());
    }
}

TEST(WarriorRetaliation_TheIdsAreTheClientsSpells)
{
    CHECK_EQ(Warrior::RETALIATION, uint32(20230));
    CHECK_EQ(Warrior::RETALIATION_STRIKE, uint32(20240));
    CHECK_EQ(Warrior::DISCIPLINES_EXCLUDED, uint32(98836));
}
