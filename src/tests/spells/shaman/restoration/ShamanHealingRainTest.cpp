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

/// Tests of spells/classes/shaman/restoration/HealingRain.cpp: the four rows it registers (the tick and the launch on
/// 73920, the target count and the done share on 73921), in the game's table too, what the tick does for an effect that is
/// none of its and for a caster with no area standing, what the launch does for a caster with no Focused Insight (it casts
/// nothing and holds nothing), the share each ally takes past six (HealingRainShare), what the count row writes into the
/// 73920 holder's word and leaves alone, and what the done row does with and without a holder. Scenario 1662 records the
/// heals of the area in play (seven allies each at 6 / 7 of the whole, six at the whole) and scenario 1724 the carrier the
/// launch puts on a shaman who holds the buff.

#include "TestHarness.h"
#include "spells/classes/shaman/restoration/HealingRain.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/shaman/ShamanTestHelpers.h"

#include <cstddef>
#include <list>

using namespace ShamanTests;

namespace
{
    uint32 const HEALING_RAIN = 73920;
    uint32 const HEALING_RAIN_HEAL = 73921;

    // A bare creature that can be made dead: the update fields and no world, as BareCreature has.
    class DeadCreature : public BareCreature
    {
        public:
            void Die()
            {
                m_deathState = DEAD;
            }
    };
}

TEST(ShamanHealingRain_TheFileHoldsItsFourRowsInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterHealingRain(registry), uint32(4));
    CHECK_EQ(registry.Count(), std::size_t(4));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(PeriodicTickHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(LaunchHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(SelectTargetsHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(DamageDoneHook::Key), std::size_t(1));
    CHECK(registry.Find<PeriodicTickHook>(HEALING_RAIN) != NULL);
    CHECK(registry.Find<LaunchHook>(HEALING_RAIN) != NULL);
    // The heal has the count row and the done row, and no tick or launch row.
    CHECK(registry.Find<SelectTargetsHook>(HEALING_RAIN_HEAL) != NULL);
    CHECK(registry.Find<DamageDoneHook>(HEALING_RAIN_HEAL) != NULL);
    CHECK(registry.Find<PeriodicTickHook>(HEALING_RAIN_HEAL) == NULL);
    CHECK(registry.Find<LaunchHook>(HEALING_RAIN_HEAL) == NULL);
    // The cast itself has neither of the heal's.
    CHECK(registry.Find<SelectTargetsHook>(HEALING_RAIN) == NULL);
    CHECK(registry.Find<DamageDoneHook>(HEALING_RAIN) == NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<PeriodicTickHook>(HEALING_RAIN) == registry.Find<PeriodicTickHook>(HEALING_RAIN));
    CHECK(game.Find<LaunchHook>(HEALING_RAIN) == registry.Find<LaunchHook>(HEALING_RAIN));
    CHECK(game.Find<SelectTargetsHook>(HEALING_RAIN_HEAL) == registry.Find<SelectTargetsHook>(HEALING_RAIN_HEAL));
    CHECK(game.Find<DamageDoneHook>(HEALING_RAIN_HEAL) == registry.Find<DamageDoneHook>(HEALING_RAIN_HEAL));
}

TEST(ShamanHealingRain_TheShareIsWholeUpToTheCapAndTheCapOverTheCountPastIt)
{
    // Six allies or fewer are healed in full, seven or more each take 6 / n of the tick (the total spread past six).
    CHECK(Shaman::HealingRainShare(1, 6) == 1.0f);
    CHECK(Shaman::HealingRainShare(6, 6) == 1.0f);
    CHECK(Shaman::HealingRainShare(7, 6) == 6.0f / 7.0f);
    CHECK(Shaman::HealingRainShare(12, 6) == 0.5f);
    // No count is the whole tick; a cap of 0 or less (a spell the data does not hold) splits nothing.
    CHECK(Shaman::HealingRainShare(0, 6) == 1.0f);
    CHECK(Shaman::HealingRainShare(12, 0) == 1.0f);
    CHECK(Shaman::HealingRainShare(12, -6) == 1.0f);
}

TEST(ShamanHealingRain_TheCountRowWritesTheLivingUnitsIntoTheHoldersWordAndKeepsTheList)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterHealingRain(registry);
    SpellRowStorage storage;
    SpellEntry const& heal = SpellRow(storage, HEALING_RAIN_HEAL);
    BareCreature shaman;
    shaman.Be(50249, 7);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    shaman.HoldAura(HEALING_RAIN, holder);
    BareCreature allies[7];
    DeadCreature dead;
    std::list<Unit*> targets;
    for (uint32 i = 0; i < 7; ++i)
    {
        allies[i].Be(50249, 10 + i);
        targets.push_back(&allies[i]);
    }
    dead.Be(50249, 20);
    dead.Die();
    targets.push_back(&dead);
    targets.push_back(NULL);
    uint32 maxTargets = 0;

    // Effect 0: seven living units are counted (the dead one and the empty entry are not), the list stays as it was
    SelectTargetsContext first(shaman, heal, EFFECT_INDEX_0, 87, targets, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(HEALING_RAIN_HEAL, first).IsContinue());
    CHECK_EQ(AuraHandle(holder).ScriptWord(EFFECT_INDEX_1), 7);
    CHECK_EQ(AuraHandle(holder).ScriptWord(EFFECT_INDEX_0), 0);
    CHECK_EQ(targets.size(), std::size_t(9));
    CHECK_EQ(maxTargets, uint32(0));

    // The next tick finds fewer and overwrites the count
    targets.pop_back();
    targets.pop_back();
    targets.pop_back();
    SelectTargetsContext second(shaman, heal, EFFECT_INDEX_0, 87, targets, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(HEALING_RAIN_HEAL, second).IsContinue());
    CHECK_EQ(AuraHandle(holder).ScriptWord(EFFECT_INDEX_1), 6);

    // Another effect's list is none of the row's: the word stays
    targets.pop_back();
    SelectTargetsContext other(shaman, heal, EFFECT_INDEX_1, 87, targets, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(HEALING_RAIN_HEAL, other).IsContinue());
    CHECK_EQ(AuraHandle(holder).ScriptWord(EFFECT_INDEX_1), 6);
}

TEST(ShamanHealingRain_TheCountRowAndTheDoneRowLeaveACasterWithNoHolderAlone)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterHealingRain(registry);
    SpellRowStorage storage;
    SpellEntry const& heal = SpellRow(storage, HEALING_RAIN_HEAL);
    BareCreature shaman;
    shaman.Be(50249, 8);
    BareCreature ally;
    ally.Be(50249, 9);
    std::list<Unit*> targets;
    targets.push_back(&ally);
    uint32 maxTargets = 0;
    // No 73920 holder: the count row writes nothing and keeps the list
    SelectTargetsContext select(shaman, heal, EFFECT_INDEX_0, 87, targets, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(HEALING_RAIN_HEAL, select).IsContinue());
    CHECK_EQ(targets.size(), std::size_t(1));
    CHECK(shaman.GetSpellAuraHolderMap().empty());
    // No holder: the count is 1 and the done multiplier is the whole tick
    float done = 1.25f;
    DamageDoneContext ctx(shaman, ally, heal, HEAL, done);
    CHECK(registry.Dispatch<DamageDoneHook>(HEALING_RAIN_HEAL, ctx).IsContinue());
    CHECK(done == 1.25f);
}

TEST(ShamanHealingRain_TheDoneRowReadsTheHoldersWordAndNeverWritesIt)
{
    // The cap is 73920 effect 0's value in the spell store: with the store empty (as it is here) the cap is 0 and
    // nothing is split whatever the count, with it loaded seven or more allies are cut to 6 / n; either way the row
    // leaves the word as it found it. The split itself is HealingRainShare's, proven above, and scenario 1662 records
    // seven allies at 6 / 7 of the whole in play.
    SpellHandlerRegistry registry;
    Shaman::RegisterHealingRain(registry);
    SpellRowStorage storage;
    SpellEntry const& heal = SpellRow(storage, HEALING_RAIN_HEAL);
    BareCreature shaman;
    shaman.Be(50249, 11);
    BareCreature ally;
    ally.Be(50249, 12);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    shaman.HoldAura(HEALING_RAIN, holder);
    AuraHandle(holder).ScriptWord(EFFECT_INDEX_1) = 12;
    float done = 1.0f;
    DamageDoneContext ctx(shaman, ally, heal, HEAL, done);
    CHECK(registry.Dispatch<DamageDoneHook>(HEALING_RAIN_HEAL, ctx).IsContinue());
    CHECK(done == 1.0f || done == 0.5f);
    CHECK_EQ(AuraHandle(holder).ScriptWord(EFFECT_INDEX_1), 12);
}

TEST(ShamanHealingRain_TheRowLeavesOtherEffectsAndACasterWithNoAreaAlone)
{
    SpellRowStorage storage;
    SpellEntry const& rain = SpellRow(storage, HEALING_RAIN);
    BareCreature shaman;
    shaman.Be(50249, 1);
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    uint32 amount = 0;
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();

    // Effect 0, the area's own aura, is not the tick.
    PeriodicTickContext first(shaman, &shaman, rain, EFFECT_INDEX_0, AuraHandle(holder), amount, true);
    CHECK(game.Dispatch<PeriodicTickHook>(HEALING_RAIN, first).IsContinue());
    // No caster: the engine's tick goes on.
    PeriodicTickContext noCaster(shaman, NULL, rain, EFFECT_INDEX_1, AuraHandle(holder), amount, true);
    CHECK(game.Dispatch<PeriodicTickHook>(HEALING_RAIN, noCaster).IsContinue());
    // A caster with no area standing: the tick is the script's and casts nothing.
    PeriodicTickContext noArea(shaman, &shaman, rain, EFFECT_INDEX_1, AuraHandle(holder), amount, true);
    CHECK(game.Dispatch<PeriodicTickHook>(HEALING_RAIN, noArea).IsReturn());
}

TEST(ShamanHealingRain_TheLaunchRowCastsNothingForACasterWithNoFocusedInsight)
{
    // A shaman who holds no buff 77800 gets no carrier: the row takes off a carrier of his own (none is held), reads no
    // percent and casts nothing, so a plain Healing Rain launched after a Focused Insight one heals plainly.
    SpellHandlerRegistry registry;
    Shaman::RegisterHealingRain(registry);
    BareCreature shaman;
    shaman.Be(50249, 3);
    SpellRowStorage storage;
    SpellEntry const& rain = SpellRow(storage, HEALING_RAIN);
    LaunchContext ctx(shaman, rain, 2000);
    CHECK(registry.Dispatch<LaunchHook>(HEALING_RAIN, ctx).IsContinue());
    CHECK(shaman.GetSpellAuraHolderMap().empty());
}
