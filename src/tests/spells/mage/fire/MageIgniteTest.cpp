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

/// Tests of the mage's Ignite, the script of spells/classes/mage/fire/Ignite.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "TestHarness.h"
#include "combat/SpellBonus.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/fire/Ignite.h"
#include "spells/classes/mage/fire/FireShared.h"
#include "spells/mage/MageTestHelpers.h"
#include "spells/data/SpellTables.h"
#include "spells/PeriodicTiming.h"

using namespace MageTests;

namespace
{
    // Ignite's damage over time (12654) as the client's data holds it: effect 0 a periodic damage aura at the target
    // every 2000 ms, and duration index 35, 4000 ms; so the DoT ticks twice. Put into the spell, effect and duration
    // stores once for the rest of the run; no other test reads them.
    void AddIgniteDot()
    {
        static ServerSpell dot;
        static SpellDurationEntry duration;
        static bool added = false;
        if (added)
        {
            return;
        }
        added = true;
        duration.ID = 35;
        duration.Duration[0] = 4000;
        duration.Duration[1] = 0;
        duration.Duration[2] = 4000;
        sSpellDurationStore.SetEntry(duration.ID, &duration);
        dot.Entry().ID = 12654;
        dot.Entry().DurationIndex = duration.ID;
        dot.effect.SpellID = 12654;
        dot.effect.EffectIndex = EFFECT_INDEX_0;
        dot.effect.Effect = SPELL_EFFECT_APPLY_AURA;
        dot.effect.EffectAura = SPELL_AURA_PERIODIC_DAMAGE;
        dot.effect.EffectAuraPeriod = 2000;
        dot.effect.ImplicitTarget_0 = TARGET_CHAIN_DAMAGE;
        sSpellStore.SetEntry(dot.Entry().ID, &dot.Entry());
        AddSpellEffectEntry(&dot.effect);
    }
}

TEST(MageScripts_IgniteBanksNothingForWhatIsNoDirectFireCritOrBelowATickAPoint)
{
    AddProcEffectRows();
    AddIgniteDot();
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    BareCreature owner;
    BareCreature victim;
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellRowStorage fireballRow;
    SpellEntry const& fireball = SpellRow(fireballRow, 133);

    // The DoT's two ticks come from the client's data as the stores hold it: 4000 ms over a period of 2000.
    SpellEntry const* dot = sSpellStore.LookupEntry(12654);
    CHECK(dot != NULL);
    CHECK_EQ(GetSpellDuration(dot), int32(4000));
    CHECK(dot && dot->GetSpellEffect(EFFECT_INDEX_0) && dot->GetSpellEffect(EFFECT_INDEX_0)->EffectAuraPeriod == 2000);
    CHECK(victim.IsAlive());

    // An effect that is not the dummy (12846 has no effect 1) is left to the proc handler of its own aura type.
    CHECK(Proc(registry, owner, 12846, EFFECT_INDEX_1, holder, &fireball, PROC_EX_CRITICAL_HIT, 40, &victim, 10000).IsContinue());

    // A hit that did not crit is refused.
    SpellHandlerOutcome<SpellAuraProcResult> outcome =
        Proc(registry, owner, 12846, EFFECT_INDEX_0, holder, &fireball, PROC_EX_NORMAL_HIT, 40, &victim, 10000);
    CHECK(outcome.IsReturn());
    CHECK_EQ(int(outcome.GetValue()), int(SPELL_AURA_PROC_FAILED));

    // A crit of Molten Armor's hit, of Living Bomb's explosion, of a Flame Orb hit, of Fire Power's explosion or of a
    // Frostfire Orb hit of either rank is refused, by its id.
    for (uint32 spellId : { 34913u, 44461u, 82739u, 83619u, 95969u, 84721u })
    {
        SpellRowStorage notIgniting;
        outcome = Proc(registry, owner, 12846, EFFECT_INDEX_0, holder, &SpellRow(notIgniting, spellId), PROC_EX_CRITICAL_HIT, 40,
                       &victim, 10000);
        CHECK(outcome.IsReturn());
        CHECK_EQ(int(outcome.GetValue()), int(SPELL_AURA_PROC_FAILED));
    }

    // A crit whose share is below one point a tick is refused: 40% of 1 is 0, and 40% of 4 is 1, below two ticks.
    for (uint32 damage : { 1u, 4u })
    {
        outcome = Proc(registry, owner, 12846, EFFECT_INDEX_0, holder, &fireball, PROC_EX_CRITICAL_HIT, 40, &victim, damage);
        CHECK(outcome.IsReturn());
        CHECK_EQ(int(outcome.GetValue()), int(SPELL_AURA_PROC_FAILED));
    }

    // A crit with no victim is refused, and so is one for an aura whose amount is no percent.
    outcome = Proc(registry, owner, 12846, EFFECT_INDEX_0, holder, &fireball, PROC_EX_CRITICAL_HIT, 40, NULL, 10000);
    CHECK(outcome.IsReturn());
    CHECK_EQ(int(outcome.GetValue()), int(SPELL_AURA_PROC_FAILED));
    outcome = Proc(registry, owner, 12846, EFFECT_INDEX_0, holder, &fireball, PROC_EX_CRITICAL_HIT, 0, &victim, 10000);
    CHECK(outcome.IsReturn());
    CHECK_EQ(int(outcome.GetValue()), int(SPELL_AURA_PROC_FAILED));

    // Nothing was cast: the victim holds no Ignite.
    CHECK(victim.GetSpellAuraHolder(12654) == NULL);
}

TEST(MageScripts_IgniteMunchesACritOfTheUpdateOfItsLastBankBeforeItTicks)
{
    // An Ignite banked in update 5000 with two ticks: a crit of that update, while both ticks are left, replaces the
    // banked share.
    CHECK(Mage::IgniteMunches(5000, 2, 5000, 2));

    // A crit of the next update adds to it, and so does one of the same update after the Ignite has ticked.
    CHECK(!Mage::IgniteMunches(5000, 2, 5050, 2));
    CHECK(!Mage::IgniteMunches(5000, 3, 5000, 2));

    // An Ignite no crit banked in (a copy Impact spread) never munches.
    CHECK(!Mage::IgniteMunches(0, 0, 0, 0));
    CHECK(!Mage::IgniteMunches(5000, 0, 5000, 0));
}

TEST(MageScripts_AMunchedIgniteRollsOverTheLaterShareAndOnlyWhatTheIgniteBeforeTheEarlierHadLeft)
{
    // Ignite's two ticks, and the three of an Ignite that replaces one before its next tick and carries that tick's
    // time.
    uint32 const shareTicks = 2;
    uint32 const refreshed = 3;

    // On a target with no Ignite the earlier crit banks 1000 a tick. A later crit of 1500 a tick in another update
    // rolls both over: (2 x 1500 + 2 x 1000) / 3 = 1666 a tick.
    CHECK_EQ(Spells::RolledOverTick(1500, shareTicks, 1000, shareTicks, refreshed), int32(1666));

    // In the same update the earlier Ignite first carries what was left before it, nothing, so the later one ticks for
    // (2 x 1500) / 3 = 1000: the later share alone.
    int32 const nothingLeft = Mage::IgniteMunchedTick(0, shareTicks);
    CHECK_EQ(nothingLeft, int32(0));
    CHECK_EQ(Spells::RolledOverTick(1500, shareTicks, nothingLeft, shareTicks, refreshed), int32(1000));

    // On a target whose Ignite has one tick of 600 left, the earlier crit's Ignite rolls it over, (2 x 1000 + 600) / 3
    // = 866 a tick, and banks 600 as the leftover. A later crit of 1500 a tick in another update carries all of it:
    // (2 x 1500 + 3 x 866) / 3 = 1866.
    int32 const leftover = 600;
    int32 const earlier = Spells::RolledOverTick(1000, shareTicks, 600, 1, refreshed);
    CHECK_EQ(earlier, int32(866));
    CHECK_EQ(Spells::RolledOverTick(1500, shareTicks, earlier, refreshed, refreshed), int32(1866));

    // In the same update the earlier Ignite first carries 600 / 3 = 200 a tick, so the later one ticks for
    // (2 x 1500 + 3 x 200) / 3 = 1200, what the later crit alone gives on the 600 left.
    int32 const munched = Mage::IgniteMunchedTick(leftover, refreshed);
    CHECK_EQ(munched, int32(200));
    CHECK_EQ(Spells::RolledOverTick(1500, shareTicks, munched, refreshed, refreshed), int32(1200));
    CHECK_EQ(Spells::RolledOverTick(1500, shareTicks, 600, 1, refreshed), int32(1200));

    // A leftover its ticks do not divide drops the remainder: 601 over three is 200. No tick left carries nothing.
    CHECK_EQ(Mage::IgniteMunchedTick(601, refreshed), int32(200));
    CHECK_EQ(Mage::IgniteMunchedTick(600, 0), int32(0));
}

TEST(MageScripts_ASharesHitIsTheDealtDamageOverTheFactorsItsTicksTakeAgain)
{
    // The nearest whole hit before the factor; the damage as it is for a factor of 0 or below.
    CHECK_EQ(Mage::ShareBase(10000, 1.08f), uint32(9259));
    CHECK_EQ(Mage::ShareBase(10000, 0.9f), uint32(11111));
    CHECK_EQ(Mage::ShareBase(10000, 1.0f), uint32(10000));
    CHECK_EQ(Mage::ShareBase(10000, 0.0f), uint32(10000));

    // Ignite's 40% over two ticks of a 10000 crit on a target that takes 8% more: the share is cut from 9259, so a tick
    // is 1851 and the tick that takes the 8% again is 1999; cut from the 10000 dealt it would be 2000 and 2160.
    int32 const tick = Combat::DotShareTick(float(Mage::ShareBase(10000, 1.08f)), 40, 2);
    CHECK_EQ(tick, int32(1851));
    CHECK_EQ(uint32(float(tick) * 1.08f), uint32(1999));
    CHECK_EQ(Combat::DotShareTick(10000.0f, 40, 2), int32(2000));
    CHECK_EQ(uint32(2000 * 1.08f), uint32(2160));

    // The glyph divides by the caster's low-health bonus and the target's taken effects together: a 3240 hit that took
    // 1.12 and 1.08 comes back to 2679, whose 3% over four ticks is 20.
    CHECK_EQ(Mage::ShareBase(3240, 1.12f * 1.08f), uint32(2679));
    CHECK_EQ(Combat::DotShareTick(float(Mage::ShareBase(3240, 1.12f * 1.08f)), 3, 4), int32(20));
}
