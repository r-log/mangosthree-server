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

/// Tests of the rune talents' rows (RunicEmpowerment.cpp, RunicCorruption.cpp, Reaping.cpp, BloodRites.cpp,
/// DeathEater.cpp and ItemSpells.cpp of spells/classes/deathknight): the keys they register and the filters of their
/// check-proc rows, run on a bare creature. What a proc does with a death knight's runes is judged by the scenarios
/// 2230-2235.

#include "support/TestHarness.h"
#include "spells/classes/deathknight/ItemSpells.h"
#include "spells/classes/deathknight/blood/BloodRites.h"
#include "spells/classes/deathknight/blood/DeathEater.h"
#include "spells/classes/deathknight/frost/RunicEmpowerment.h"
#include "spells/classes/deathknight/unholy/Reaping.h"
#include "spells/classes/deathknight/unholy/RunicCorruption.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/data/SpellMgr.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "entities/unit/UnitAuras.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/AuraApplyHook.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>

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

    // A Spell.dbc row with only its id and its AttributesExC, which the context names.
    SpellEntry const& SpellRow(SpellRowStorage& storage, uint32 spellId, uint32 attributesExC = 0)
    {
        for (unsigned char& byte : storage.bytes)
        {
            byte = 0;
        }
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        row->AttributesExC = attributesExC;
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

    // What the check-proc row of `auraSpell` answers an event of `procSpell` with `procEx`: 1 kept, 0 dropped, -1 when
    // the row leaves the event to the engine's own checks.
    int Answer(SpellHandlerRegistry const& registry, uint32 auraSpell, uint32 procSpell, uint32 procEx,
               uint32 attributesExC = 0)
    {
        BareCreature owner;
        HolderStorage holderStorage;
        SpellRowStorage auraRow;
        SpellRowStorage procRow;
        CheckProcContext ctx(owner, NULL, SpellRow(auraRow, auraSpell), AuraHandle(EmptyHolder(holderStorage)),
                             &SpellRow(procRow, procSpell, attributesExC), PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT,
                             procEx, 100);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(auraSpell, ctx);
        return outcome.IsReturn() ? (outcome.GetValue() ? 1 : 0) : -1;
    }
}

TEST(DeathKnightRuneTalents_EachFileRegistersItsRows)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(DeathKnight::RegisterRunicEmpowerment(registry), uint32(2));
    CHECK_EQ(DeathKnight::RegisterRunicCorruption(registry), uint32(0));
    CHECK_EQ(DeathKnight::RegisterReaping(registry), uint32(2));
    CHECK_EQ(DeathKnight::RegisterBloodRites(registry), uint32(2));
    CHECK_EQ(DeathKnight::RegisterDeathEater(registry), uint32(2));
    CHECK_EQ(DeathKnight::RegisterItemSpells(registry), uint32(10));
    CHECK_EQ(registry.Count(), std::size_t(18));
    CHECK(registry.Find<CheckProcHook>(81229) != NULL);
    CHECK(registry.Find<OnProcHook>(81229) != NULL);
    CHECK(registry.Find<CheckProcHook>(56835) != NULL);
    CHECK(registry.Find<OnProcHook>(56835) != NULL);
    CHECK(registry.Find<CheckProcHook>(50034) != NULL);
    CHECK(registry.Find<OnProcHook>(50034) != NULL);
    CHECK(registry.Find<AuraApplyHook>(45529) != NULL);
    CHECK(registry.Find<AuraApplyHook>(51124) != NULL);
    CHECK(registry.Find<CheckProcHook>(70656) != NULL);
}

TEST(DeathKnightRuneTalents_RunicEmpowermentRefusesAnOffHandStrikeOnly)
{
    SpellHandlerRegistry registry;
    DeathKnight::RegisterRunicEmpowerment(registry);

    // Frost Strike 49143 and Rune Strike 56815 go on to the world row; their off-hand strikes are refused.
    CHECK_EQ(Answer(registry, 81229, 49143, PROC_EX_NORMAL_HIT), -1);
    CHECK_EQ(Answer(registry, 81229, 56815, PROC_EX_NORMAL_HIT), -1);
    CHECK_EQ(Answer(registry, 81229, 66196, PROC_EX_NORMAL_HIT, SPELL_ATTR_EX3_REQ_OFFHAND), 0);
    CHECK_EQ(Answer(registry, 81229, 66217, PROC_EX_NORMAL_HIT, SPELL_ATTR_EX3_REQ_OFFHAND), 0);
}

TEST(DeathKnightRuneTalents_ReapingAndBloodRitesAnswerForTheirLandedAbilities)
{
    SpellHandlerRegistry registry;
    DeathKnight::RegisterReaping(registry);
    DeathKnight::RegisterBloodRites(registry);

    for (uint32 spell : { 45902u, 50842u, 85948u })
    {
        CHECK_EQ(Answer(registry, 56835, spell, PROC_EX_NORMAL_HIT), 1);
        CHECK_EQ(Answer(registry, 56835, spell, PROC_EX_CRITICAL_HIT), 1);
        CHECK_EQ(Answer(registry, 56835, spell, PROC_EX_MISS), 0);
        CHECK_EQ(Answer(registry, 56835, spell, PROC_EX_DODGE), 0);
        CHECK_EQ(Answer(registry, 56835, spell, PROC_EX_CAST_END), 0);
        CHECK_EQ(Answer(registry, 50034, spell, PROC_EX_NORMAL_HIT), 0);
    }
    for (uint32 spell : { 49998u, 49020u })
    {
        CHECK_EQ(Answer(registry, 50034, spell, PROC_EX_NORMAL_HIT), 1);
        CHECK_EQ(Answer(registry, 50034, spell, PROC_EX_PARRY), 0);
        CHECK_EQ(Answer(registry, 56835, spell, PROC_EX_NORMAL_HIT), 0);
    }
    // The off-hand strikes of Blood Strike, Death Strike and Obliterate, and Heart Strike, which shares Blood Strike's
    // class mask.
    for (uint32 spell : { 66215u, 66188u, 66198u, 55978u })
    {
        CHECK_EQ(Answer(registry, 56835, spell, PROC_EX_NORMAL_HIT), 0);
        CHECK_EQ(Answer(registry, 50034, spell, PROC_EX_NORMAL_HIT), 0);
    }
}

TEST(DeathKnightRuneTalents_TheSetBonusDropsAUnitWithoutRunes)
{
    SpellHandlerRegistry registry;
    DeathKnight::RegisterItemSpells(registry);
    CHECK_EQ(Answer(registry, 70656, 45477, PROC_EX_NORMAL_HIT), 0);
}

TEST(DeathKnightRuneTalents_RunicCorruptionTakesItsHasteOffTheSwingAgain)
{
    int32 points[MAX_EFFECT_INDEX] = { 7, 7, 7 };
    DeathKnight::RunicCorruptionPoints(100, points);
    CHECK_EQ(points[0], int32(100));
    CHECK_EQ(points[1], int32(-100));
    CHECK_EQ(points[2], int32(0));

    // A death knight without the talent is not quickened.
    BareCreature owner;
    HolderStorage holderStorage;
    SpellRowStorage auraRow;
    SpellCooldownMgr cooldowns;
    OnProcContext ctx(owner, NULL, SpellRow(auraRow, 81229), EFFECT_INDEX_0, AuraHandle(EmptyHolder(holderStorage)),
                      NULL, PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL,
                      cooldowns);
    CHECK(!DeathKnight::QuickenRunes(ctx));
    CHECK(owner.Auras().GetSpellAuraHolderMap().empty());
}

TEST(DeathKnightRuneTalents_ExtendAddsToAHoldersTimeAndMakesTheSumItsWholeDuration)
{
    // A holder of no unit: 3 s whole, 2 s left.
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    holder.SetAuraMaxDuration(3000);
    holder.SetAuraDuration(2000);
    AuraHandle handle(holder);

    handle.Extend(3000);
    CHECK_EQ(holder.GetAuraDuration(), int32(5000));
    CHECK_EQ(holder.GetAuraMaxDuration(), int32(5000));

    // Nothing added, or a negative time: as it was.
    handle.Extend(0);
    handle.Extend(-3000);
    CHECK_EQ(holder.GetAuraDuration(), int32(5000));
    CHECK_EQ(holder.GetAuraMaxDuration(), int32(5000));

    // A holder that does not run out keeps its time.
    HolderStorage lasting;
    SpellAuraHolder& permanent = EmptyHolder(lasting);
    permanent.SetAuraMaxDuration(-1);
    permanent.SetAuraDuration(-1);
    AuraHandle(permanent).Extend(3000);
    CHECK_EQ(permanent.GetAuraDuration(), int32(-1));
    CHECK_EQ(permanent.GetAuraMaxDuration(), int32(-1));
}
