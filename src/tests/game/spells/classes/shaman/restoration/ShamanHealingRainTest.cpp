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

#include "support/TestHarness.h"
#include "spells/classes/shaman/restoration/HealingRain.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/DamageDoneHook.h"
#include "spells/hooks/LaunchHook.h"
#include "spells/hooks/PeriodicTickHook.h"
#include "spells/hooks/SelectTargetsHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"
#include "data/dbc/DBCStores.h"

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

TEST(ShamanHealingRain_TheCountRowCountsTheCasterAndRefusesWhatTheEngineWouldNotHeal)
{
    // The row counts what the engine will heal: the dead, an empty entry and a unit the caster cannot see (a unit that is
    // in no world has no sight line to him) are not counted, the caster himself always is (CheckTarget never tests him);
    // the count goes to the caster's own 73920 holder, effect 1's word, and the list stays as it was. A count of seven
    // allies in sight is scenario 1662's (a unit test builds no map for a sight line).
    SpellHandlerRegistry registry;
    Shaman::RegisterHealingRain(registry);
    SpellRowStorage storage;
    SpellEntry const& heal = SpellRow(storage, HEALING_RAIN_HEAL);
    BareCreature shaman;
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    shaman.HoldAura(HEALING_RAIN, holder);
    BareCreature allies[7];
    DeadCreature dead;
    std::list<Unit*> targets;
    for (uint32 i = 0; i < 7; ++i)
    {
        targets.push_back(&allies[i]);
    }
    targets.push_back(&dead);
    dead.Die();
    targets.push_back(NULL);
    targets.push_back(&shaman);
    uint32 maxTargets = 0;

    SelectTargetsContext first(shaman, heal, EFFECT_INDEX_0, 87, targets, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(HEALING_RAIN_HEAL, first).IsContinue());
    CHECK_EQ(AuraHandle(holder).ScriptWord(EFFECT_INDEX_1), 1);
    CHECK_EQ(AuraHandle(holder).ScriptWord(EFFECT_INDEX_0), 0);
    CHECK_EQ(targets.size(), std::size_t(10));
    CHECK_EQ(maxTargets, uint32(0));

    // The next tick finds nobody in sight but the dead and the empty entry: the count is overwritten with 0
    targets.pop_back();
    SelectTargetsContext second(shaman, heal, EFFECT_INDEX_0, 87, targets, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(HEALING_RAIN_HEAL, second).IsContinue());
    CHECK_EQ(AuraHandle(holder).ScriptWord(EFFECT_INDEX_1), 0);

    // Another effect's list is none of the row's: the word stays
    AuraHandle(holder).ScriptWord(EFFECT_INDEX_1) = 5;
    SelectTargetsContext other(shaman, heal, EFFECT_INDEX_1, 87, targets, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(HEALING_RAIN_HEAL, other).IsContinue());
    CHECK_EQ(AuraHandle(holder).ScriptWord(EFFECT_INDEX_1), 5);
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
    targets.push_back(&shaman);
    uint32 maxTargets = 0;
    // No 73920 holder: the count row writes nothing and keeps the list
    SelectTargetsContext select(shaman, heal, EFFECT_INDEX_0, 87, targets, maxTargets);
    CHECK(registry.Dispatch<SelectTargetsHook>(HEALING_RAIN_HEAL, select).IsContinue());
    CHECK_EQ(targets.size(), std::size_t(1));
    CHECK(shaman.Auras().GetSpellAuraHolderMap().empty());
    // No holder: the count is 1 and the done multiplier is the whole tick
    float done = 1.25f;
    DamageDoneContext ctx(shaman, ally, heal, HEAL, done);
    CHECK(registry.Dispatch<DamageDoneHook>(HEALING_RAIN_HEAL, ctx).IsContinue());
    CHECK(done == 1.25f);
}

TEST(ShamanHealingRain_TheHolderShareReadsTheCastersOwnHoldersWordAndNeverWritesIt)
{
    // The count in the holder's effect 1 word against the cap: 12 allies past a cap of 6 take a half, 6 take the whole,
    // a word of 0 is a count of 1; a holder another caster cast is not his.
    BareCreature shaman;
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    shaman.HoldAura(HEALING_RAIN, holder);
    AuraHandle(holder).ScriptWord(EFFECT_INDEX_1) = 12;
    CHECK(Shaman::HealingRainHolderShare(shaman, 6) == 0.5f);
    AuraHandle(holder).ScriptWord(EFFECT_INDEX_1) = 6;
    CHECK(Shaman::HealingRainHolderShare(shaman, 6) == 1.0f);
    AuraHandle(holder).ScriptWord(EFFECT_INDEX_1) = 0;
    CHECK(Shaman::HealingRainHolderShare(shaman, 6) == 1.0f);
    AuraHandle(holder).ScriptWord(EFFECT_INDEX_1) = 12;
    CHECK(Shaman::HealingRainHolderShare(shaman, 0) == 1.0f);
    CHECK_EQ(AuraHandle(holder).ScriptWord(EFFECT_INDEX_1), 12);

    // A caster whose guid is not the holder's caster finds no holder: the count is 1
    BareCreature other;
    other.Be(50249, 13);
    other.HoldAura(HEALING_RAIN, holder);
    CHECK(Shaman::HealingRainHolderShare(other, 6) == 1.0f);
}

TEST(ShamanHealingRain_TheDoneRowSplitsWhenTheDataHoldsTheCap)
{
    // The cap is 73920 effect 0's value in the spell store: with the store empty (as here) the cap is 0 and nothing is
    // split whatever the count; with it loaded 12 allies are cut to a half. The row's multiplier is that, exactly.
    SpellHandlerRegistry registry;
    Shaman::RegisterHealingRain(registry);
    SpellRowStorage storage;
    SpellEntry const& heal = SpellRow(storage, HEALING_RAIN_HEAL);
    BareCreature shaman;
    BareCreature ally;
    HolderStorage holderStorage;
    SpellAuraHolder& holder = EmptyHolder(holderStorage);
    shaman.HoldAura(HEALING_RAIN, holder);
    AuraHandle(holder).ScriptWord(EFFECT_INDEX_1) = 12;
    float done = 1.0f;
    DamageDoneContext ctx(shaman, ally, heal, HEAL, done);
    CHECK(registry.Dispatch<DamageDoneHook>(HEALING_RAIN_HEAL, ctx).IsContinue());
    SpellEntry const* rain = sSpellStore.LookupEntry(HEALING_RAIN);
    int32 const cap = rain ? rain->CalculateSimpleValue(EFFECT_INDEX_0) : 0;
    CHECK(done == (cap > 0 ? 0.5f : 1.0f));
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
    CHECK(shaman.Auras().GetSpellAuraHolderMap().empty());
}
