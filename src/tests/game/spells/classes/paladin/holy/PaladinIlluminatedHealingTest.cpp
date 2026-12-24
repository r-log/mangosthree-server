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

/// Tests of spells/classes/paladin/holy/IlluminatedHealing.cpp: the three rows it registers (the on-proc and the
/// check-proc row of the mastery 76669 and the after-hit row of Holy Radiance's pulse 86452), in the game's table and
/// the golden too; the five talent heals its check-proc row refuses and no other; the
/// shield a heal leaves (the mastery percent of the whole heal, rounded to the nearest point, with the retail 4.3.4
/// sniff's numbers); what the shield holds after a heal (the sum of the left and the added, at most a third of the
/// paladin's maximum health); and the refusals of both rows before they read a mastery or cast. The shields of two
/// paladins side by side, the cap and the pulses' shields are scenarios 2099 to 2101's.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/holy/IlluminatedHealing.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AfterHitHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <limits>
#include <utility>

using namespace PaladinTests;

namespace
{
    // The mastery, its absorb and Holy Radiance's pulse (Spell.dbc), and Flash of Light, a heal that is no pulse.
    uint32 const kIlluminatedHealing = 76669;
    uint32 const kIlluminatedShield = 86273;
    uint32 const kHolyRadiancePulse = 86452;
    uint32 const kFlashOfLight = 19750;

    /// Puts a holder of `spellId` that holds nothing in `unit`'s holder map, the way an aura he holds stands there.
    void HoldAura(Unit& unit, uint32 spellId, HolderStorage& storage)
    {
        unit.Auras().GetSpellAuraHolderMap().insert(std::make_pair(spellId, &EmptyHolder(storage)));
    }

    // Whether the on-proc row, run for a heal of `damage` at effect `eff` (a `victim` that is NULL or a unit),
    // fails the proc (Return with SPELL_AURA_PROC_FAILED) before or at the point it would cast: the bare owner is no
    // player, so the row reckons no mastery and casts nothing.
    bool FailsTheProc(SpellHandlerRegistry& registry, BareCreature& owner, BareCreature* victim, SpellEffectIndex eff,
                      uint32 damage)
    {
        SpellRowStorage auraStorage;
        SpellRowStorage procStorage;
        SpellEntry const& aura = SpellRow(auraStorage, kIlluminatedHealing);
        SpellEntry const& heal = SpellRow(procStorage, kFlashOfLight);
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, victim, aura, eff, AuraHandle(EmptyHolder(holderStorage)), &heal,
                          PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL, PROC_EX_NORMAL_HIT, damage, 150, ObjectGuid(), 0, NULL,
                          cooldowns);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = registry.Dispatch<OnProcHook>(kIlluminatedHealing, ctx);
        return outcome.IsReturn() && outcome.GetValue() == SPELL_AURA_PROC_FAILED;
    }
}

TEST(PaladinIlluminatedHealing_TheFileHoldsItsThreeRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterIlluminatedHealing(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(AfterHitHook::Key), std::size_t(1));
    CHECK(registry.Find<OnProcHook>(kIlluminatedHealing) != NULL);
    CHECK(registry.Find<CheckProcHook>(kIlluminatedHealing) != NULL);
    CHECK(SpellHandlerRegistry::Game().Find<CheckProcHook>(kIlluminatedHealing) ==
          registry.Find<CheckProcHook>(kIlluminatedHealing));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), kIlluminatedHealing)));
    CHECK(registry.Find<AfterHitHook>(kHolyRadiancePulse) != NULL);

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<OnProcHook>(kIlluminatedHealing) == registry.Find<OnProcHook>(kIlluminatedHealing));
    CHECK(game.Find<AfterHitHook>(kHolyRadiancePulse) == registry.Find<AfterHitHook>(kHolyRadiancePulse));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), kIlluminatedHealing)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AfterHitHook::Key), kHolyRadiancePulse)));

    // The absorb, the heals that start procs of their own and the first heal of Holy Radiance hold none of its rows.
    for (uint32 spellId : { kIlluminatedShield, kFlashOfLight, 82327u })
    {
        CHECK(registry.Find<OnProcHook>(spellId) == NULL);
        CHECK(registry.Find<AfterHitHook>(spellId) == NULL);
    }
}

TEST(PaladinIlluminatedHealing_TheShieldIsTheMasteryPercentOfTheWholeHealRoundedToTheNearestPoint)
{
    // The retail 4.3.4 sniff: 14.04 percent of 6169 is 866 (packets 41460 and 41537).
    CHECK_EQ(Paladin::IlluminatedShield(14.04f, 6169), int32(866));
    // A Lay on Hands: 259326 gives 36406 (packets 98832 and 98881); the percent the sniff names is rounded to two
    // places, the mastery's own is 14.0387 here.
    CHECK_EQ(Paladin::IlluminatedShield(14.0387f, 259326), int32(36406));
    // With a mastery proc running the percent is 23.65 (rounded): 17480 gives 4135 (packet 159417).
    CHECK_EQ(Paladin::IlluminatedShield(23.656f, 17480), int32(4135));
    // The 8 points of the passive: 1.5 a point is 12 percent, whole.
    CHECK_EQ(Paladin::IlluminatedShield(12.0f, 1000), int32(120));
    // A half point rounds up, a part of a point is none.
    CHECK_EQ(Paladin::IlluminatedShield(50.0f, 1), int32(1));
    CHECK_EQ(Paladin::IlluminatedShield(12.0f, 1), int32(0));
    CHECK_EQ(Paladin::IlluminatedShield(12.0f, 5), int32(1));
}

TEST(PaladinIlluminatedHealing_NoPercentNoHealGiveNoPointsAndAHugeHealSaturates)
{
    CHECK_EQ(Paladin::IlluminatedShield(0.0f, 1000), int32(0));
    CHECK_EQ(Paladin::IlluminatedShield(-5.0f, 1000), int32(0));
    CHECK_EQ(Paladin::IlluminatedShield(12.0f, 0), int32(0));
    CHECK_EQ(Paladin::IlluminatedShield(100.0f, 4000000000u), std::numeric_limits<int32>::max());
}

TEST(PaladinIlluminatedHealing_ANewHealAddsToWhatIsLeftAndAThirdOfTheMaximumHealthIsTheMost)
{
    // The retail 4.3.4 sniff: 4135 left and 1863 more make 5998 (packets 80050 and 80952).
    CHECK_EQ(Paladin::IlluminatedShieldKept(4135, 1863, 100000), int32(5998));
    // No shield left: the points added.
    CHECK_EQ(Paladin::IlluminatedShieldKept(0, 866, 100000), int32(866));
    // A third of 100000 is 33333, the least whole point, whatever the sum above it.
    CHECK_EQ(Paladin::IlluminatedShieldKept(30000, 10000, 100000), int32(33333));
    CHECK_EQ(Paladin::IlluminatedShieldKept(0, 80000, 100000), int32(33333));
    // The sum at the cap and one under it.
    CHECK_EQ(Paladin::IlluminatedShieldKept(33000, 333, 100000), int32(33333));
    CHECK_EQ(Paladin::IlluminatedShieldKept(33000, 332, 100000), int32(33332));
    // A shield left over the cap already (his maximum health fell) is brought down to it, whatever is added.
    CHECK_EQ(Paladin::IlluminatedShieldKept(40000, 100, 100000), int32(33333));
    CHECK_EQ(Paladin::IlluminatedShieldKept(40000, 0, 100000), int32(33333));
    // The sum of two large int32 values does not wrap.
    CHECK_EQ(Paladin::IlluminatedShieldKept(std::numeric_limits<int32>::max(), std::numeric_limits<int32>::max(),
                                            100000), int32(33333));
    // No maximum health, no shield.
    CHECK_EQ(Paladin::IlluminatedShieldKept(0, 500, 0), int32(0));
}

TEST(PaladinIlluminatedHealing_TheOnProcRowFailsTheDummyEffectAndAHealWithNoVictimNoPointsOrNoMastery)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterIlluminatedHealing(registry);
    BareCreature owner;
    owner.Be(50249, 2);
    BareCreature victim;
    victim.Be(50249, 3);

    // The dummy (effect 1) and the third effect never cast; an event with no victim or no heal casts none.
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_1, 5000));
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_2, 5000));
    CHECK(FailsTheProc(registry, owner, NULL, EFFECT_INDEX_0, 5000));
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_0, 0));

    // An owner that is no player has no mastery points: the percent is 0, and no point is a shield to cast.
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_0, 5000));
    CHECK(victim.Auras().GetSpellAuraHolderMap().empty());
}

TEST(PaladinIlluminatedHealing_TheAfterHitRowChangesNothingForADamageHitForAHealerWithoutTheMasteryOrWithNoPoints)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterIlluminatedHealing(registry);
    BareCreature paladin;
    paladin.Be(50249, 3);
    BareCreature target;
    target.Be(50249, 2);
    SpellRowStorage storage;
    SpellEntry const& pulse = SpellRow(storage, kHolyRadiancePulse);

    // A hit that is no heal, and a heal of a caster that holds no mastery: the row goes on, and the target holds
    // nothing afterwards.
    {
        AfterHitContext damage(paladin, target, pulse, 5000, false, 0, 0, false);
        CHECK(registry.Dispatch<AfterHitHook>(kHolyRadiancePulse, damage).IsContinue());
    }
    {
        AfterHitContext noMastery(paladin, target, pulse, 5000, false, 0, 0, true);
        CHECK(registry.Dispatch<AfterHitHook>(kHolyRadiancePulse, noMastery).IsContinue());
    }
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());

    // The mastery, on a caster that is no player (no mastery points): no point, no shield.
    HolderStorage masteryStorage;
    HoldAura(paladin, kIlluminatedHealing, masteryStorage);
    {
        AfterHitContext noPoints(paladin, target, pulse, 5000, false, 300, 0, true);
        CHECK(registry.Dispatch<AfterHitHook>(kHolyRadiancePulse, noPoints).IsContinue());
    }
    CHECK(target.Auras().GetSpellAuraHolderMap().empty());
}

TEST(PaladinIlluminatedHealing_TheCheckRowRefusesTheFiveTalentHealsAndLeavesTheRestToTheEngine)
{
    for (uint32 heal : { 87188u, 87189u, 94286u, 94288u, 94289u })
    {
        CHECK(Paladin::IsTalentSelfHeal(heal));
    }
    for (uint32 heal : { 19750u, 635u, 82326u, 25914u, 85673u, 633u, 82327u, 85222u, 53652u, 86452u, 0u })
    {
        CHECK(!Paladin::IsTalentSelfHeal(heal));
    }

    SpellHandlerRegistry registry;
    Paladin::RegisterIlluminatedHealing(registry);
    BareCreature paladin;
    paladin.Be(50249, 2);
    SpellRowStorage masteryStorage;
    SpellRowStorage healStorage;
    HolderStorage holderStorage;
    SpellEntry const& mastery = SpellRow(masteryStorage, kIlluminatedHealing);

    // The five heals are refused (the row answers false); every other heal, on himself too, goes on (the row continues)
    for (uint32 healId : { 87188u, 94289u, 19750u })
    {
        SpellEntry const& heal = SpellRow(healStorage, healId);
        CheckProcContext ctx(paladin, &paladin, mastery, AuraHandle(EmptyHolder(holderStorage)), &heal,
                             PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL, PROC_EX_NORMAL_HIT, 0);
        SpellHandlerOutcome<bool> const outcome = registry.Dispatch<CheckProcHook>(kIlluminatedHealing, ctx);
        if (Paladin::IsTalentSelfHeal(healId))
        {
            CHECK(outcome.IsReturn());
            CHECK(!outcome.GetValue());
        }
        else
        {
            CHECK(!outcome.IsReturn());
        }
    }
}