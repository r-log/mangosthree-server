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

/// Tests of warrior/protection/ShieldSpecialization.cpp: the one on-proc row it registers on Spell Reflection (23920),
/// in the game's table and the golden too; the rage a reflected spell pays (four times the block's: 200, 400 and 600
/// over 50, 100 and 150); the rank the row picks (the highest held); that the row leaves the event to the engine
/// (Continue: the charge is the engine's) for an event that is no reflect, at another effect, and for a warrior with no
/// rank; and the ids it names. Scenario 1956 records the block, the dodge, the parry and the reflect, rank 3 and rank
/// 1.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/protection/ShieldSpecialization.h"
#include "spells/SpellCooldownMgr.h"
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

    // The registry's answer to an event of Spell Reflection's effect `effect` on `warrior`, with the extra flags
    // `procEx`.
    SpellHandlerOutcome<SpellAuraProcResult> ReflectEvent(SpellHandlerRegistry const& registry, Unit& warrior,
                                                          Unit* caster, SpellEffectIndex effect, uint32 procEx)
    {
        SpellRowStorage row;
        SpellRowStorage procRow;
        HolderStorage storage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(warrior, caster, SpellRow(row, Warrior::SPELL_REFLECTION), effect,
                          AuraHandle(EmptyHolder(storage)), &SpellRow(procRow, 32110),
                          PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT, procEx, 1, 0, ObjectGuid(), 0, NULL, cooldowns);
        return registry.Dispatch<OnProcHook>(Warrior::SPELL_REFLECTION, ctx);
    }
}

TEST(WarriorShieldSpecialization_TheFileHoldsAnOnProcRowOnSpellReflectionInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterShieldSpecialization(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<OnProcHook>(Warrior::SPELL_REFLECTION) != NULL);
    CHECK(game.Find<OnProcHook>(Warrior::SPELL_REFLECTION) == registry.Find<OnProcHook>(Warrior::SPELL_REFLECTION));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), Warrior::SPELL_REFLECTION)));

    // The ranks hold no row of the file: the block half is the aura's own.
    for (uint32 rank : { Warrior::SHIELD_SPECIALIZATION_RANK_1, Warrior::SHIELD_SPECIALIZATION_RANK_2,
                         Warrior::SHIELD_SPECIALIZATION_RANK_3 })
    {
        CHECK(registry.Find<OnProcHook>(rank) == NULL);
    }
}

TEST(WarriorShieldSpecialization_AReflectedSpellPaysFourTimesTheBlocksRage)
{
    // the texts' 20, 40 and 60 rage over the block's 5, 10 and 15 (the energizes' 50, 100 and 150 tenths)
    CHECK_EQ(Warrior::ShieldSpecializationReflect(50), int32(200));
    CHECK_EQ(Warrior::ShieldSpecializationReflect(100), int32(400));
    CHECK_EQ(Warrior::ShieldSpecializationReflect(150), int32(600));
    CHECK_EQ(Warrior::ShieldSpecializationReflect(0), int32(0));
    CHECK_EQ(Warrior::SHIELD_SPECIALIZATION_REFLECT_FACTOR, int32(4));
}

TEST(WarriorShieldSpecialization_TheRankPickedIsTheHighestHeld)
{
    CHECK_EQ(Warrior::ShieldSpecializationRank(true, true, true), Warrior::SHIELD_SPECIALIZATION_RANK_3);
    CHECK_EQ(Warrior::ShieldSpecializationRank(true, true, false), Warrior::SHIELD_SPECIALIZATION_RANK_2);
    CHECK_EQ(Warrior::ShieldSpecializationRank(true, false, false), Warrior::SHIELD_SPECIALIZATION_RANK_1);
    CHECK_EQ(Warrior::ShieldSpecializationRank(false, false, true), Warrior::SHIELD_SPECIALIZATION_RANK_3);
    CHECK_EQ(Warrior::ShieldSpecializationRank(false, true, false), Warrior::SHIELD_SPECIALIZATION_RANK_2);
    CHECK_EQ(Warrior::ShieldSpecializationRank(false, false, false), uint32(0));
}

TEST(WarriorShieldSpecialization_TheRowLeavesTheEventAndTheChargeToTheEngine)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterShieldSpecialization(registry);
    BareCreature warrior;
    warrior.Be(50249, 61);
    BareCreature caster;
    caster.Be(50249, 62);

    // a reflect with no rank held: nothing is cast, and the engine's handler spends the charge
    CHECK(ReflectEvent(registry, warrior, &caster, EFFECT_INDEX_0, PROC_EX_REFLECT).IsContinue());

    // an event that is no reflect (a hit, a resist, nothing at all) is left alone
    for (uint32 procEx : { uint32(PROC_EX_NORMAL_HIT), uint32(PROC_EX_RESIST), uint32(0) })
    {
        CHECK(ReflectEvent(registry, warrior, &caster, EFFECT_INDEX_0, procEx).IsContinue());
    }

    // Spell Reflection holds one effect; another index is not the row's
    for (SpellEffectIndex effect : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        CHECK(ReflectEvent(registry, warrior, &caster, effect, PROC_EX_REFLECT).IsContinue());
    }
}

TEST(WarriorShieldSpecialization_TheIdsAreTheClientsSpells)
{
    CHECK_EQ(Warrior::SPELL_REFLECTION, uint32(23920));
    CHECK_EQ(Warrior::SHIELD_SPECIALIZATION_RANK_1, uint32(12298));
    CHECK_EQ(Warrior::SHIELD_SPECIALIZATION_RANK_2, uint32(12724));
    CHECK_EQ(Warrior::SHIELD_SPECIALIZATION_RANK_3, uint32(12725));
}
