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

/// Tests of warrior/protection/Sentinel.cpp: the one on-proc row it registers on Sentinel (29144), in the game's table
/// and the golden too; the bonus (the effect's percent of the swing's rage, the fraction cut off: 84 of 169); and that
/// the row answers nothing for an event with a spell (a special attack), for one of the off hand, for a victim that is
/// targeting him, for no victim, at another effect, and for a unit that does not use rage. Scenario 1959 records the
/// rage of a swing at an enemy that is not targeting him, at one that is, and at one that dodges.

#include "TestHarness.h"
#include "SpellHandlerGolden.h"
#include "spells/warrior/WarriorTestHelpers.h"
#include "spells/classes/warrior/protection/Sentinel.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "Creature.h"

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
                m_auras.Holders().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            // His guid, as a unit of the entry and counter carries it.
            void Be(uint32 entry, uint32 counter)
            {
                SetGuidValue(OBJECT_FIELD_GUID, ObjectGuid(HIGHGUID_UNIT, entry, counter));
                SetUInt32Value(OBJECT_FIELD_ENTRY, entry);
            }

            // The unit he has selected, as the update field holds it.
            void Select(ObjectGuid const& guid)
            {
                SetGuidValue(UNIT_FIELD_TARGET, guid);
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

    // The registry's answer to a swing event on `warrior` at `victim`: effect `effect`, the proc flags `procFlag`, and
    // the spell `procSpell` (NULL for a white swing).
    SpellHandlerOutcome<SpellAuraProcResult> SwingEvent(SpellHandlerRegistry const& registry, Unit& warrior,
                                                        Unit* victim, SpellEffectIndex effect, uint32 procFlag,
                                                        SpellEntry const* procSpell)
    {
        SpellRowStorage row;
        HolderStorage storage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(warrior, victim, SpellRow(row, Warrior::SENTINEL), effect, AuraHandle(EmptyHolder(storage)),
                          procSpell, procFlag, PROC_EX_NORMAL_HIT, 100, 50, ObjectGuid(), 0, NULL, cooldowns);
        return registry.Dispatch<OnProcHook>(Warrior::SENTINEL, ctx);
    }
}

TEST(WarriorSentinel_TheFileHoldsAnOnProcRowOnSentinelInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Warrior::RegisterSentinel(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(registry.Find<OnProcHook>(Warrior::SENTINEL) != NULL);
    CHECK(game.Find<OnProcHook>(Warrior::SENTINEL) == registry.Find<OnProcHook>(Warrior::SENTINEL));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), Warrior::SENTINEL)));
}

TEST(WarriorSentinel_TheBonusIsTheEffectsPercentOfTheSwingsRageWithTheFractionCutOff)
{
    // a 2.6 s weapon pays 169 tenths (65 x 2.6, Combat::WhiteSwingRage): half of it, cut, is 84
    CHECK_EQ(Warrior::SentinelBonus(169, 50), uint32(84));
    CHECK_EQ(Warrior::SentinelBonus(253, 50), uint32(126));
    CHECK_EQ(Warrior::SentinelBonus(10, 50), uint32(5));
    CHECK_EQ(Warrior::SentinelBonus(1, 50), uint32(0));
    CHECK_EQ(Warrior::SentinelBonus(169, 100), uint32(169));

    // no swing rage, and an effect that holds no percent, give nothing
    CHECK_EQ(Warrior::SentinelBonus(0, 50), uint32(0));
    CHECK_EQ(Warrior::SentinelBonus(169, 0), uint32(0));
    CHECK_EQ(Warrior::SentinelBonus(169, -50), uint32(0));
}

TEST(WarriorSentinel_TheRowAnswersNothingForAnEventThatIsNotAMainHandWhiteSwingAtAnotherTarget)
{
    SpellHandlerRegistry registry;
    Warrior::RegisterSentinel(registry);
    BareCreature warrior;
    warrior.Be(50249, 63);
    BareCreature victim;
    victim.Be(50249, 64);
    BareCreature other;
    other.Be(50249, 65);
    SpellRowStorage procRow;
    SpellEntry const& special = SpellRow(procRow, 78);

    // a special attack carries its spell
    CHECK(SwingEvent(registry, warrior, &victim, EFFECT_INDEX_1, PROC_FLAG_SUCCESSFUL_MELEE_HIT,
                     &special).IsContinue());

    // the off hand's event carries the main hand's flag too
    CHECK(SwingEvent(registry, warrior, &victim, EFFECT_INDEX_1,
                     PROC_FLAG_SUCCESSFUL_MELEE_HIT | PROC_FLAG_SUCCESSFUL_OFFHAND_HIT, NULL).IsContinue());

    // a victim that is targeting him pays nothing; one with no target, or another, reaches the unit's own power type
    // (a creature of power type mana here), which leaves the event as well
    victim.Select(warrior.GetObjectGuid());
    CHECK(SwingEvent(registry, warrior, &victim, EFFECT_INDEX_1, PROC_FLAG_SUCCESSFUL_MELEE_HIT, NULL).IsContinue());
    victim.Select(other.GetObjectGuid());
    CHECK(SwingEvent(registry, warrior, &victim, EFFECT_INDEX_1, PROC_FLAG_SUCCESSFUL_MELEE_HIT, NULL).IsContinue());
    CHECK_EQ(int(warrior.GetPowerType()), int(POWER_MANA));

    // no victim at all
    CHECK(SwingEvent(registry, warrior, NULL, EFFECT_INDEX_1, PROC_FLAG_SUCCESSFUL_MELEE_HIT, NULL).IsContinue());

    // the other two effects of Sentinel (the stat and the block chance) are not the row's
    for (SpellEffectIndex effect : { EFFECT_INDEX_0, EFFECT_INDEX_2 })
    {
        CHECK(SwingEvent(registry, warrior, &victim, effect, PROC_FLAG_SUCCESSFUL_MELEE_HIT, NULL).IsContinue());
    }
}

TEST(WarriorSentinel_TheIdIsTheClientsSpell)
{
    CHECK_EQ(Warrior::SENTINEL, uint32(29144));
}
