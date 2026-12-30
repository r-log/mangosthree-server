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

/// Tests of warrior/arms/Bladestorm.cpp: the one row it registers, at the periodic-tick hook of Bladestorm (46924), in
/// the game's table too; the leaves that end the aura at the tick of a warrior who holds a disarm (never at another
/// effect's tick, never for a warrior who holds none) and name the two casts of a tick; that a tick's two casts count
/// as one for Sweeping Strikes' tick copy. Scenarios 1890 to 1892 record the seven ticks, the procs a tick starts and
/// the disarm that ends the aura at its next tick.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/arms/ArmsShared.h"
#include "spells/classes/warrior/arms/Bladestorm.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/PeriodicTickHook.h"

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

TEST(WarriorBladestorm_TheFileHoldsTheTickRowOfTheAuraAndTheOffHandsValueRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterBladestorm(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<PeriodicTickHook>(Warrior::BLADESTORM) != NULL);
    CHECK(game.Find<PeriodicTickHook>(Warrior::BLADESTORM) == registry.Find<PeriodicTickHook>(Warrior::BLADESTORM));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(PeriodicTickHook::Key), Warrior::BLADESTORM)));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK(registry.Find<EffectValueHook>(Warrior::BLADESTORM_WHIRLWIND_OFF_HAND) != NULL);
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), Warrior::BLADESTORM_WHIRLWIND_OFF_HAND)));
    CHECK_EQ(Warrior::BLADESTORM, uint32(46924));
    CHECK_EQ(Warrior::BLADESTORM_WHIRLWIND, uint32(50622));
    CHECK_EQ(Warrior::BLADESTORM_WHIRLWIND_OFF_HAND, uint32(95738));
}

TEST(WarriorBladestorm_TheOffHandsPercentIsDoubledAgainstTheHalfTheWeaponDamageStepTakes)
{
    // 75 in the client's row, half of the main hand's 150; the step halves the off hand's weapon damage itself
    CHECK_EQ(Warrior::BladestormOffHandPercent(75), int32(150));

    SpellHandlerRegistry registry;
    Warrior::RegisterBladestorm(registry);
    BareCreature warrior;
    SpellRowStorage row;
    SpellEntry const& offHand = SpellRow(row, Warrior::BLADESTORM_WHIRLWIND_OFF_HAND);
    int32 percent = 75;
    EffectValueContext weapon(warrior, NULL, offHand, EFFECT_INDEX_1, percent);
    registry.Dispatch<EffectValueHook>(Warrior::BLADESTORM_WHIRLWIND_OFF_HAND, weapon);
    CHECK_EQ(percent, int32(150));

    // its normalized weapon damage effect (effect 0, no fixed part) is left alone
    int32 fixedPart = 7;
    EffectValueContext normalized(warrior, NULL, offHand, EFFECT_INDEX_0, fixedPart);
    registry.Dispatch<EffectValueHook>(Warrior::BLADESTORM_WHIRLWIND_OFF_HAND, normalized);
    CHECK_EQ(fixedPart, int32(7));
}

TEST(WarriorBladestorm_ATickEndsTheAuraOnlyForTheTriggerEffectOfADisarmedWarrior)
{
    CHECK(Warrior::BladestormTickEnds(EFFECT_INDEX_0, true));
    CHECK(!Warrior::BladestormTickEnds(EFFECT_INDEX_0, false));
    CHECK(!Warrior::BladestormTickEnds(EFFECT_INDEX_1, true));
    CHECK(!Warrior::BladestormTickEnds(EFFECT_INDEX_2, true));
}

TEST(WarriorBladestorm_TheTwoCastsOfATickAreTheTicksAndNoOtherSpellIs)
{
    CHECK(Warrior::IsBladestormTick(50622));
    CHECK(Warrior::IsBladestormTick(95738));
    // Bladestorm itself (46924), Whirlwind (1680) and its off-hand hit (44949), the copies (26654, 12723), and ids no
    // table holds
    for (uint32 spellId : { 46924u, 1680u, 44949u, 26654u, 12723u, 12345u, 0u })
    {
        CHECK(!Warrior::IsBladestormTick(spellId));
    }
}

TEST(WarriorBladestorm_ARowRunsTheTickOfAWarriorWhoHoldsNoDisarm)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterBladestorm(registry);
    BareCreature warrior;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellRowStorage auraRow;
    uint32 amount = 0;

    // no disarm on him: the tick goes on to cast its whirlwind, and the holder is not touched
    PeriodicTickContext ctx(warrior, NULL, SpellRow(auraRow, Warrior::BLADESTORM), EFFECT_INDEX_0, AuraHandle(holder),
                            amount, true);
    SpellHandlerOutcome<void> const outcome = registry.Dispatch<PeriodicTickHook>(Warrior::BLADESTORM, ctx);
    CHECK(outcome.IsContinue());
}

TEST(WarriorBladestorm_FirstOfCastKeyedUnderTheWhirlwindCountsATicksTwoCastsAsOne)
{
    // the counter Sweeping Strikes' tick branch calls (the branch itself takes the proc context's aura words and casts,
    // so scenario 1891 reads it): it keys the whirlwind (50622) and the off-hand's one (95738) under the whirlwind: the
    // first event of a tick copies, every later event of it, either cast, does not, and the next tick copies again
    int32 spell = 0;
    int32 update = 0;
    CHECK(Warrior::FirstOfCast(spell, update, Warrior::BLADESTORM_WHIRLWIND, 3000));
    CHECK(!Warrior::FirstOfCast(spell, update, Warrior::BLADESTORM_WHIRLWIND, 3000));
    CHECK(!Warrior::FirstOfCast(spell, update, Warrior::BLADESTORM_WHIRLWIND, 3000));
    CHECK(Warrior::FirstOfCast(spell, update, Warrior::BLADESTORM_WHIRLWIND, 4000));
    CHECK(!Warrior::FirstOfCast(spell, update, Warrior::BLADESTORM_WHIRLWIND, 4000));

    // a white swing between them keeps nothing and is always first
    CHECK(Warrior::FirstOfCast(spell, update, 0, 4000));
    CHECK(!Warrior::FirstOfCast(spell, update, Warrior::BLADESTORM_WHIRLWIND, 4000));
}
