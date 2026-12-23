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

/// Tests of warrior/fury/Bloodthirst.cpp: its four rows (the effect-value and dummy-effect rows of Bloodthirst 23881,
/// the check-proc and on-proc rows of its buff 23885, in the game's table and the golden too) and the two legacy rows
/// they replace (the warrior dummy-effect row of 23881 and the triggered-spell proc row of 23880, in neither); the
/// damage (the percent of attack power), the heal of one charge (the amount over 100000 of the maximum health), the
/// check that refuses the buff's own Bloodthirst, and the rows run on bare units: the value row at attack power 10000
/// and 1234.5, the dummy row's second effect, the proc row's first. The buff's and the heal's casts need a live world
/// (the test's spell store holds neither): scenarios 1911 to 1914 record the hit, the three heals and their modifiers.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "game/spells/classes/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/fury/Bloodthirst.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/handlers/SpellEffectDummyHandlers.h"
#include "spells/handlers/UnitAuraProcHandlerHandlers.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/data/SpellMgr.h"
#include "spells/auras/SpellAuras.h"
#include "entities/creature/Creature.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/DummyEffectHook.h"
#include "spells/hooks/EffectValueHook.h"
#include "spells/hooks/OnProcHook.h"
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
    struct HolderStorage
    {
        alignas(SpellAuraHolder) unsigned char bytes[sizeof(SpellAuraHolder)];

        HolderStorage()
        {
            for (unsigned char& byte : bytes)
            {
                byte = 0;
            }
        }

        SpellAuraHolder& Holder()
        {
            return *reinterpret_cast<SpellAuraHolder*>(bytes);
        }
    };
}

TEST(WarriorBloodthirst_TheFileHoldsFourRowsInTheGameAndTheTwoLegacyRowsAreGone)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterBloodthirst(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(EffectValueHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(DummyEffectHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    // Bloodthirst holds the damage and the dummy row, its buff the proc rows.
    CHECK(registry.Find<EffectValueHook>(Warrior::BLOODTHIRST) != NULL);
    CHECK(registry.Find<DummyEffectHook>(Warrior::BLOODTHIRST) != NULL);
    CHECK(registry.Find<CheckProcHook>(Warrior::BLOODTHIRST_BUFF) != NULL);
    CHECK(registry.Find<OnProcHook>(Warrior::BLOODTHIRST_BUFF) != NULL);
    CHECK(game.Find<EffectValueHook>(Warrior::BLOODTHIRST) == registry.Find<EffectValueHook>(Warrior::BLOODTHIRST));
    CHECK(game.Find<DummyEffectHook>(Warrior::BLOODTHIRST) == registry.Find<DummyEffectHook>(Warrior::BLOODTHIRST));
    CHECK(game.Find<CheckProcHook>(Warrior::BLOODTHIRST_BUFF) ==
          registry.Find<CheckProcHook>(Warrior::BLOODTHIRST_BUFF));
    CHECK(game.Find<OnProcHook>(Warrior::BLOODTHIRST_BUFF) == registry.Find<OnProcHook>(Warrior::BLOODTHIRST_BUFF));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(EffectValueHook::Key), Warrior::BLOODTHIRST)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(DummyEffectHook::Key), Warrior::BLOODTHIRST)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), Warrior::BLOODTHIRST_BUFF)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), Warrior::BLOODTHIRST_BUFF)));

    // The buff holds no damage or dummy row, Bloodthirst no proc row, and the heal no row of this file.
    CHECK(registry.Find<EffectValueHook>(Warrior::BLOODTHIRST_BUFF) == NULL);
    CHECK(registry.Find<DummyEffectHook>(Warrior::BLOODTHIRST_BUFF) == NULL);
    CHECK(registry.Find<CheckProcHook>(Warrior::BLOODTHIRST) == NULL);
    CHECK(registry.Find<OnProcHook>(Warrior::BLOODTHIRST) == NULL);
    CHECK(registry.Find<OnProcHook>(Warrior::BLOODTHIRST_HEAL) == NULL);
    CHECK(registry.Find<EffectValueHook>(Warrior::BLOODTHIRST_HEAL) == NULL);

    // The warrior dummy-effect row of 23881 and the triggered-spell proc row of 23880 are gone, in the golden and the
    // game's table.
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(SpellEffectDummyGenericSite::Key), Warrior::BLOODTHIRST)));
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(ProcTriggerSpellAuraProcTriggeredSite::Key),
                                                    Warrior::BLOODTHIRST_HEAL)));
    CHECK(game.Find<SpellEffectDummyGenericSite>(Warrior::BLOODTHIRST) == NULL);
    CHECK(game.Find<ProcTriggerSpellAuraProcTriggeredSite>(Warrior::BLOODTHIRST_HEAL) == NULL);

    CHECK_EQ(Warrior::BLOODTHIRST, uint32(23881));
    CHECK_EQ(Warrior::BLOODTHIRST_BUFF, uint32(23885));
    CHECK_EQ(Warrior::BLOODTHIRST_HEAL, uint32(23880));
}

TEST(WarriorBloodthirst_TheValueIsThePercentOfAttackPower)
{
    // the first effect's 80 at level 85 (43 and 0.529 a level from 10 to 80) over a hundred of attack power
    CHECK_EQ(Warrior::BloodthirstValue(80, 10000.0f), int32(8000));
    CHECK_EQ(Warrior::BloodthirstValue(80, 100.0f), int32(80));
    // the fraction is cut off: 987.6
    CHECK_EQ(Warrior::BloodthirstValue(80, 1234.5f), int32(987));
    // no percent or no attack power: nothing
    CHECK_EQ(Warrior::BloodthirstValue(0, 10000.0f), int32(0));
    CHECK_EQ(Warrior::BloodthirstValue(-80, 10000.0f), int32(0));
    CHECK_EQ(Warrior::BloodthirstValue(80, 0.0f), int32(0));
    CHECK_EQ(Warrior::BloodthirstValue(80, -5.0f), int32(0));
}

TEST(WarriorBloodthirst_TheHealIsTheAmountOverOneHundredThousandOfTheMaximumHealth)
{
    CHECK_EQ(Warrior::BLOODTHIRST_HEAL_DIVISOR, uint32(100000));
    // 0.5 percent of 150000, and 0.7 percent with Glyph of Bloody Healing
    CHECK_EQ(Warrior::BloodthirstHeal(150000, 500), int32(750));
    CHECK_EQ(Warrior::BloodthirstHeal(150000, 700), int32(1050));
    // the fraction is cut off: 0.5 percent of 12345 is 61.7
    CHECK_EQ(Warrior::BloodthirstHeal(12345, 500), int32(61));
    // no health, no amount, a negative amount: nothing
    CHECK_EQ(Warrior::BloodthirstHeal(0, 500), int32(0));
    CHECK_EQ(Warrior::BloodthirstHeal(150000, 0), int32(0));
    CHECK_EQ(Warrior::BloodthirstHeal(150000, -500), int32(0));
    // a maximum health that overflows the product's 32 bits is still reckoned whole
    CHECK_EQ(Warrior::BloodthirstHeal(4000000000u, 700), int32(28000000));
}

TEST(WarriorBloodthirst_TheBuffTakesNoEventOfBloodthirstItself)
{
    CHECK(!Warrior::BloodthirstBuffProcsFrom(23881));
    // Slam's hit, Heroic Strike, Raging Blow's two hits, the buff's own heal and a white swing (no spell: 0)
    for (uint32 spellId : { 50782u, 78u, 96103u, 85384u, 23880u, 0u })
    {
        CHECK(Warrior::BloodthirstBuffProcsFrom(spellId));
    }
}

TEST(WarriorBloodthirst_TheCheckRowRefusesBloodthirstAndLeavesEveryOtherEventToTheEngine)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterBloodthirst(registry);
    BareCreature owner;
    HolderStorage storage;
    SpellAuraHolder& holder = storage.Holder();
    SpellRowStorage buffRow;
    SpellRowStorage eventRow;
    uint32 const flags = PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT;

    // an event of Bloodthirst: refused, whatever the hit
    SpellEntry const& bloodthirst = SpellRow(eventRow, Warrior::BLOODTHIRST);
    CheckProcContext own(owner, NULL, SpellRow(buffRow, Warrior::BLOODTHIRST_BUFF), AuraHandle(holder), &bloodthirst,
                         flags, PROC_EX_NORMAL_HIT, 8000);
    SpellHandlerOutcome<bool> const refused = registry.Dispatch<CheckProcHook>(Warrior::BLOODTHIRST_BUFF, own);
    CHECK(refused.IsReturn());
    CHECK(!refused.GetValue());

    // an event of Slam's hit or of Heroic Strike: Continue, so the engine's own mask and hit-kind tests decide
    for (uint32 spellId : { 50782u, 78u })
    {
        SpellEntry const& other = SpellRow(eventRow, spellId);
        CheckProcContext ctx(owner, NULL, SpellRow(buffRow, Warrior::BLOODTHIRST_BUFF), AuraHandle(holder), &other,
                             flags, PROC_EX_NORMAL_HIT, 8000);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(Warrior::BLOODTHIRST_BUFF, ctx);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
    }

    // a white swing has no spell: Continue
    CheckProcContext swing(owner, NULL, SpellRow(buffRow, Warrior::BLOODTHIRST_BUFF), AuraHandle(holder), NULL,
                           PROC_FLAG_SUCCESSFUL_MELEE_HIT, PROC_EX_NORMAL_HIT, 8000);
    SpellHandlerOutcome<bool> const white = registry.Dispatch<CheckProcHook>(Warrior::BLOODTHIRST_BUFF, swing);
    CHECK(white.IsContinue());
    CHECK(!white.IsReturn());
}

TEST(WarriorBloodthirst_TheValueRowSetsTheFirstEffectFromAttackPowerAndLeavesTheOthers)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterBloodthirst(registry);
    BareCreature caster;
    BareCreature target;
    SpellRowStorage row;

    for (int32 attackPower : { 10000, 100 })
    {
        caster.SetInt32Value(UNIT_FIELD_ATTACK_POWER, attackPower);
        int32 value = 80;
        EffectValueContext first(caster, &target, SpellRow(row, Warrior::BLOODTHIRST), EFFECT_INDEX_0, value);
        SpellHandlerOutcome<void> outcome = registry.Dispatch<EffectValueHook>(Warrior::BLOODTHIRST, first);
        CHECK(outcome.IsContinue());
        CHECK_EQ(value, int32(80 * attackPower / 100));
    }

    // the dummy effect's 500 (700 with the glyph) is the buff's amount, not a percent of attack power
    caster.SetInt32Value(UNIT_FIELD_ATTACK_POWER, 10000);
    for (SpellEffectIndex effect : { EFFECT_INDEX_1, EFFECT_INDEX_2 })
    {
        int32 other = 500;
        EffectValueContext context(caster, &target, SpellRow(row, Warrior::BLOODTHIRST), effect, other);
        registry.Dispatch<EffectValueHook>(Warrior::BLOODTHIRST, context);
        CHECK_EQ(other, int32(500));
    }
}

TEST(WarriorBloodthirst_TheDummyRowEndsTheSecondEffectAndLeavesTheOthersAlone)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterBloodthirst(registry);
    BareCreature caster;
    BareCreature target;
    SpellRowStorage row;
    int32 value = 700;
    int32 word = 3;

    // the first and third effects are not the dummy: Continue, nothing changed
    for (SpellEffectIndex effect : { EFFECT_INDEX_0, EFFECT_INDEX_2 })
    {
        DummyEffectContext other(caster, &target, NULL, NULL, SpellRow(row, Warrior::BLOODTHIRST), effect, value,
                                 ObjectGuid(), &target, word);
        SpellHandlerOutcome<void> outcome = registry.Dispatch<DummyEffectHook>(Warrior::BLOODTHIRST, other);
        CHECK(outcome.IsContinue());
        CHECK(!outcome.IsReturn());
    }

    // the second effect ends the effect; the test store holds neither spell, so nothing lands on either unit
    DummyEffectContext second(caster, &target, NULL, NULL, SpellRow(row, Warrior::BLOODTHIRST), EFFECT_INDEX_1, value,
                              ObjectGuid(), &target, word);
    SpellHandlerOutcome<void> outcome = registry.Dispatch<DummyEffectHook>(Warrior::BLOODTHIRST, second);
    CHECK(outcome.IsReturn());
    CHECK_EQ(value, int32(700));
    CHECK_EQ(word, int32(3));
    CHECK(caster.Auras().GetSpellAuraHolderMap().empty());
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}

TEST(WarriorBloodthirst_TheProcRowEndsTheProcAsDoneAndLeavesTheSecondEffectAlone)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterBloodthirst(registry);
    BareCreature warrior;
    BareCreature victim;
    warrior.SetInt32Value(UNIT_FIELD_MAXHEALTH, 150000);
    HolderStorage storage;
    SpellAuraHolder& holder = storage.Holder();
    SpellRowStorage row;
    SpellCooldownMgr cooldowns;
    uint32 const flags = PROC_FLAG_SUCCESSFUL_MELEE_HIT;

    // the amounts the buff holds: 500, 700 with the glyph, and 0 (nothing to heal); the heal's cast needs the world
    // (the test's store holds no 23880), so each leaves nothing on the unit; the proc is done in every case, which
    // makes the engine drop the charge and keeps the aura's generic trigger from casting 23880 with its own 30
    for (int32 amount : { 500, 700, 0 })
    {
        OnProcContext first(warrior, &victim, SpellRow(row, Warrior::BLOODTHIRST_BUFF), EFFECT_INDEX_0,
                            AuraHandle(holder), NULL, flags, PROC_EX_NORMAL_HIT, 100, amount, ObjectGuid(), 0, NULL,
                            cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> const done = registry.Dispatch<OnProcHook>(Warrior::BLOODTHIRST_BUFF,
                                                                                            first);
        CHECK(done.IsReturn());
        CHECK_EQ(int(done.GetValue()), int(SPELL_AURA_PROC_OK));
        CHECK(warrior.Auras().GetSpellAuraHolderMap().empty());
    }

    // the second effect is not the proc's: Continue
    OnProcContext second(warrior, &victim, SpellRow(row, Warrior::BLOODTHIRST_BUFF), EFFECT_INDEX_1, AuraHandle(holder),
                         NULL, flags, PROC_EX_NORMAL_HIT, 100, 500, ObjectGuid(), 0, NULL, cooldowns);
    CHECK(registry.Dispatch<OnProcHook>(Warrior::BLOODTHIRST_BUFF, second).IsContinue());
}
