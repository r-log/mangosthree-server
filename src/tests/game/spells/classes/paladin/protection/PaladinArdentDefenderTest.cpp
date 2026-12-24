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

/// Tests of Ardent Defender (31850): the absorb row that takes the 20% off every hit (one row, in the game's table and
/// the golden), the cut (the percent of the remaining damage, rounded down, with its bounds), what the row does with a
/// hit (it cuts a fifth of it and always answers Return, so the aura is never spent), the
/// death-prevention row that holds the save (the client's second effect holds the 15, the heal 66235 is read from its
/// first effect), and that no other death-prevention aura has an absorb row, so the engine's new call changes nothing
/// for them. The client numbers are pinned here as constants: the unit tests hold no spell store. Scenarios 2190 to
/// 2192 read the whole cut and the save on a staged paladin.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/protection/ArdentDefender.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "combat/DeathPrevention.h"
#include "spells/data/tables/DamageTables.h"
#include "spells/hooks/AbsorbHook.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/auras/SpellAuras.h"
#include "data/dbc/DBCStores.h"
#include "data/stores/ServerSpellStore.h"

#include <cstddef>
#include <cstdint>
#include <utility>

using namespace PaladinTests;

namespace
{
    // Ardent Defender (Spell.dbc): effect 0 an absorb of every school (aura 69, mask 127) holding 20; effect 1 a dummy
    // holding 15. Its heal, 66235: effect 0 a heal of 30 on the caster, damage class none.
    uint32 const kArdentDefender = 31850;
    uint32 const kArdentDefenderHeal = 66235;
    int32 const kCutEffect = 0;
    int32 const kHealthEffect = 1;
    int32 const kCutPercent = 20;
    int32 const kHealthPercent = 15;
    int32 const kHealEffect = 0;

    // The other death-prevention auras: Cheat Death's three ranks, Guardian Spirit and Cauterize's two.
    uint32 const kOtherSaves[] = { 31228, 31229, 31230, 47788, 86948, 86949 };

    // A spell of the test's own (no client row) with Ardent Defender's first effect: an aura holding 20.
    uint32 const kTestDefender = 94969;
    ServerSpell s_testDefender;
    SpellEffectEntry s_testDefenderEffect;

    void StoreTestDefender()
    {
        static bool stored = false;
        s_testDefender.Entry().ID = kTestDefender;
        sSpellStore.SetEntry(kTestDefender, &s_testDefender.Entry());
        if (stored)
        {
            return;
        }
        stored = true;
        s_testDefenderEffect = SpellEffectEntry();
        s_testDefenderEffect.SpellID = kTestDefender;
        s_testDefenderEffect.EffectIndex = EFFECT_INDEX_0;
        s_testDefenderEffect.Effect = SPELL_EFFECT_APPLY_AURA;
        s_testDefenderEffect.EffectAura = SPELL_AURA_DUMMY;
        s_testDefenderEffect.ImplicitTarget_0 = TARGET_SELF;
        s_testDefenderEffect.EffectBasePoints = kCutPercent;
        AddSpellEffectEntry(&s_testDefenderEffect);
    }
}

TEST(PaladinArdentDefender_TheFileHoldsItsOneAbsorbRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterArdentDefender(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AbsorbHook::Key), std::size_t(1));
    CHECK(registry.Find<AbsorbHook>(kArdentDefender) != NULL);

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AbsorbHook>(kArdentDefender) == registry.Find<AbsorbHook>(kArdentDefender));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(AbsorbHook::Key), kArdentDefender)));

    // The heal it casts holds no row
    CHECK(registry.Find<AbsorbHook>(kArdentDefenderHeal) == NULL);
    CHECK(!SpellHandlerGolden::Holds(std::make_pair(uint32(AbsorbHook::Key), kArdentDefenderHeal)));
}

TEST(PaladinArdentDefender_TheCutIsThePercentOfTheRemainingDamageRoundedDown)
{
    // 20 percent of a hit of 10,000 is 2,000
    CHECK_EQ(Paladin::ArdentDefenderCut(10000, kCutPercent), int32(2000));
    // Rounded down: 20 percent of 1,239 is 247 and of 4 is 0
    CHECK_EQ(Paladin::ArdentDefenderCut(1239, kCutPercent), int32(247));
    CHECK_EQ(Paladin::ArdentDefenderCut(4, kCutPercent), int32(0));
    // The least that is cut: 20 percent of 5 is 1
    CHECK_EQ(Paladin::ArdentDefenderCut(5, kCutPercent), int32(1));
    CHECK_EQ(Paladin::ArdentDefenderCut(1, 1), int32(0));
    CHECK_EQ(Paladin::ArdentDefenderCut(100, 99), int32(99));
}

TEST(PaladinArdentDefender_TheCutHasItsBoundsAndNeverOverflows)
{
    // Nothing from no damage, a negative remainder or no percent
    CHECK_EQ(Paladin::ArdentDefenderCut(0, kCutPercent), int32(0));
    CHECK_EQ(Paladin::ArdentDefenderCut(-5, kCutPercent), int32(0));
    CHECK_EQ(Paladin::ArdentDefenderCut(10000, 0), int32(0));
    CHECK_EQ(Paladin::ArdentDefenderCut(10000, -20), int32(0));
    // A percent of 100 or more takes the whole hit and never more
    CHECK_EQ(Paladin::ArdentDefenderCut(10000, 100), int32(10000));
    CHECK_EQ(Paladin::ArdentDefenderCut(10000, 250), int32(10000));
    // No overflow at the largest hit
    CHECK_EQ(Paladin::ArdentDefenderCut(INT32_MAX, kCutPercent), int32(429496729));
}

TEST(PaladinArdentDefender_TheRowCutsAFifthOfTheHitAnswersReturnAndLeavesTheAurasAmountAlone)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterArdentDefender(registry);
    BareCreature paladin;
    paladin.Be(50249, 7);
    BareCreature attacker;
    attacker.Be(50249, 8);

    // A holder of a spell of the test's own whose effect 0 holds the client's 20, as Ardent Defender's does
    StoreTestDefender();
    SpellAuraHolder* holder = new SpellAuraHolder(&s_testDefender.Entry(), &paladin, NULL, NULL, NULL);
    int32 basePoints = kCutPercent;
    holder->AddAura(CreateAura(&s_testDefender.Entry(), EFFECT_INDEX_0, &basePoints, holder, &paladin), EFFECT_INDEX_0);
    CHECK_EQ(AuraHandle(*holder).Amount(EFFECT_INDEX_0), kCutPercent);

    int32 remaining = 8000;
    int32 pool = 20;
    uint32 reflectSpell = 0;
    int32 reflectDamage = 0;
    Aura* reflectAura = NULL;
    AbsorbContext ctx(paladin, attacker, s_testDefender.Entry(), EFFECT_INDEX_0, AuraHandle(*holder), remaining, pool,
                      false, reflectSpell, reflectDamage, reflectAura);
    // Return: the engine skips the pool's spending; a fifth of the hit is cut, the pool and the aura are untouched
    CHECK(registry.Dispatch<AbsorbHook>(kArdentDefender, ctx).IsReturn());
    CHECK_EQ(remaining, int32(6400));
    CHECK_EQ(pool, int32(20));
    CHECK_EQ(AuraHandle(*holder).Amount(EFFECT_INDEX_0), kCutPercent);
    CHECK_EQ(reflectSpell, uint32(0));

    // An aura with no amount (an empty holder) cuts nothing
    SpellRowStorage spellStorage;
    SpellEntry const& spell = SpellRow(spellStorage, kArdentDefender);
    HolderStorage holderStorage;
    remaining = 8000;
    AbsorbContext bare(paladin, attacker, spell, EFFECT_INDEX_0, AuraHandle(EmptyHolder(holderStorage)), remaining,
                       pool, false, reflectSpell, reflectDamage, reflectAura);
    CHECK(registry.Dispatch<AbsorbHook>(kArdentDefender, bare).IsReturn());
    CHECK_EQ(remaining, int32(8000));

    delete holder;
    s_testDefender.Entry().ID = 0;
    sSpellStore.SetEntry(kTestDefender, NULL);
}
TEST(PaladinArdentDefender_TheSaveIsADeathPreventionRowThatLeavesExactlyTheClientsHealthPercent)
{
    DeathPreventionRow const* row = DeathPreventionFor(kArdentDefender);
    CHECK(row != NULL);
    if (!row)
    {
        return;
    }
    // Always saves; the percent is the second effect's 15; 66235 heals through its first effect; no lockout; the
    // save uses the aura up
    CHECK_EQ(row->spellId, kArdentDefender);
    CHECK_EQ(int32(row->chanceEffect), int32(-1));
    CHECK_EQ(int32(row->percentEffect), kHealthEffect);
    CHECK(row->shape == DEATH_PREVENTION_FLOOR_AND_HEAL);
    CHECK_EQ(row->followUpSpell, kArdentDefenderHeal);
    CHECK_EQ(int32(row->healEffect), kHealEffect);
    CHECK_EQ(row->lockoutSeconds, uint32(0));
    CHECK(row->consumed);
    CHECK(kCutEffect != kHealthEffect);

    // From above 15 percent the save keeps the damage that leaves 15 percent of 100000: a 50000-health paladin keeps
    // 35000 of the blow, no heal
    Combat::DeathPreventionOutcome above =
        Combat::SaveFromKillingBlow(row->shape, 50000, 100000, uint32(kHealthPercent));
    CHECK_EQ(above.damageKept, int32(35000));
    CHECK_EQ(above.heal, int32(0));
    // From below it nothing is kept and the heal brings him to 15000: a 10000-health paladin is healed 5000, which
    // is a heal of the hit's size the follow-up must be handed even when it is 0 (exactly at the floor)
    Combat::DeathPreventionOutcome below =
        Combat::SaveFromKillingBlow(row->shape, 10000, 100000, uint32(kHealthPercent));
    CHECK_EQ(below.damageKept, int32(0));
    CHECK_EQ(below.heal, int32(5000));
    Combat::DeathPreventionOutcome atFloor =
        Combat::SaveFromKillingBlow(row->shape, 15000, 100000, uint32(kHealthPercent));
    CHECK_EQ(atFloor.damageKept, int32(0));
    CHECK_EQ(atFloor.heal, int32(0));
}

TEST(PaladinArdentDefender_NoOtherDeathPreventionAuraHoldsAnAbsorbRow)
{
    // The engine now asks a death-prevention aura's absorb row too; these hold none, so nothing changes for them
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : kOtherSaves)
    {
        CHECK(DeathPreventionFor(spellId) != NULL);
        CHECK(game.Find<AbsorbHook>(spellId) == NULL);
    }
    // Ardent Defender's is the only death-prevention row with one
    uint32 withRow = 0;
    for (uint32 spellId = 0; spellId < 100000; ++spellId)
    {
        if (DeathPreventionFor(spellId) && game.Find<AbsorbHook>(spellId))
        {
            ++withRow;
        }
    }
    CHECK_EQ(withRow, uint32(1));
}
