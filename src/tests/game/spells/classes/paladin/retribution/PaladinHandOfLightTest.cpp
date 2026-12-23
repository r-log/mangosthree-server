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

/// Tests of spells/classes/paladin/retribution/HandOfLight.cpp: the two rows it registers (check-proc and on-proc of
/// the mastery 76672), in the game's table and the golden too; the hits the check-proc row keeps (a hit of Templar's
/// Verdict, Crusader Strike or Divine Storm that dealt damage or was absorbed, and no other event: Exorcism, a swing, a
/// hit that dealt and lost nothing), through the leaf and through the row; the base points of Hand of Light's hit (the
/// mastery percent of the whole hit, a fractional percent and Inquisition's multiplier, rounded to the nearest point);
/// the on-proc row's refusals before it reads a victim or casts; and the context's absorbed part, which the attacker's
/// event now carries. The hits themselves, with the parents' damage, the absorbed parent and the avoidance the hit
/// never rolls, are scenario 2067's.

#include "support/TestHarness.h"
#include "support/SpellHandlerGolden.h"
#include "spells/classes/paladin/retribution/HandOfLight.h"
#include "spells/SpellCooldownMgr.h"
#include "spells/data/SpellMgr.h"
#include "game/spells/classes/paladin/PaladinTestHelpers.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/hooks/OnProcHook.h"

#include <cstddef>
#include <limits>
#include <utility>

using namespace PaladinTests;

namespace
{
    // The mastery and the three hits it follows (Spell.dbc): Hand of Light, Templar's Verdict, Crusader Strike and
    // Divine Storm; Exorcism and Judgement, which it does not.
    uint32 const kHandOfLight = 76672;
    uint32 const kTemplarsVerdict = 85256;
    uint32 const kDivineStorm = 53385;
    uint32 const kExorcism = 879;

    // The check-proc row's answer for an event of `procSpellId` (0: a swing) that dealt `damage` and lost `absorbed` to
    // the victim's absorbs: Return(true) keeps the holder, Return(false) drops it; false for any other outcome.
    bool KeepsTheHolder(SpellHandlerRegistry& registry, BareCreature& owner, BareCreature& victim, uint32 procSpellId,
                        uint32 damage, uint32 absorbed)
    {
        SpellRowStorage auraStorage;
        SpellRowStorage procStorage;
        SpellEntry const& aura = SpellRow(auraStorage, kHandOfLight);
        SpellEntry const* procSpell = procSpellId ? &SpellRow(procStorage, procSpellId) : NULL;
        HolderStorage holderStorage;
        CheckProcContext ctx(owner, &victim, aura, AuraHandle(EmptyHolder(holderStorage)), procSpell,
                             PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_NORMAL_HIT, damage, absorbed);
        SpellHandlerOutcome<bool> outcome = registry.Dispatch<CheckProcHook>(kHandOfLight, ctx);
        CHECK(outcome.IsReturn());
        return outcome.IsReturn() && outcome.GetValue();
    }

    // Whether the on-proc row, run for the hit of `procSpellId` at effect `eff` (a `victim` that is NULL or a unit),
    // fails the proc (Return with SPELL_AURA_PROC_FAILED) before or at the point it would cast: the bare owner is no
    // player, so the row reckons no mastery and casts nothing.
    bool FailsTheProc(SpellHandlerRegistry& registry, BareCreature& owner, BareCreature* victim, SpellEffectIndex eff,
                      uint32 procSpellId, uint32 damage, uint32 absorbed)
    {
        SpellRowStorage auraStorage;
        SpellRowStorage procStorage;
        SpellEntry const& aura = SpellRow(auraStorage, kHandOfLight);
        SpellEntry const* procSpell = procSpellId ? &SpellRow(procStorage, procSpellId) : NULL;
        HolderStorage holderStorage;
        SpellCooldownMgr cooldowns;
        OnProcContext ctx(owner, victim, aura, eff, AuraHandle(EmptyHolder(holderStorage)), procSpell,
                          PROC_FLAG_SUCCESSFUL_MELEE_SPELL_HIT, PROC_EX_NORMAL_HIT, damage, 210, ObjectGuid(), 0, NULL,
                          cooldowns, NULL, absorbed);
        SpellHandlerOutcome<SpellAuraProcResult> outcome = registry.Dispatch<OnProcHook>(kHandOfLight, ctx);
        return outcome.IsReturn() && outcome.GetValue() == SPELL_AURA_PROC_FAILED;
    }
}

TEST(PaladinHandOfLight_TheFileHoldsItsTwoRowsInTheGameAndTheGolden)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Paladin::RegisterHandOfLight(registry), uint32(2));
    CHECK_EQ(registry.Count(), std::size_t(2));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    CHECK_EQ(registry.CountAt(OnProcHook::Key), std::size_t(1));
    CHECK(registry.Find<CheckProcHook>(kHandOfLight) != NULL);
    CHECK(registry.Find<OnProcHook>(kHandOfLight) != NULL);

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<CheckProcHook>(kHandOfLight) == registry.Find<CheckProcHook>(kHandOfLight));
    CHECK(game.Find<OnProcHook>(kHandOfLight) == registry.Find<OnProcHook>(kHandOfLight));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(CheckProcHook::Key), kHandOfLight)));
    CHECK(SpellHandlerGolden::Holds(std::make_pair(uint32(OnProcHook::Key), kHandOfLight)));

    // Hand of Light's hit and the parents hold none of its rows.
    for (uint32 spellId : { 96172u, kTemplarsVerdict, CRUSADER_STRIKE, kDivineStorm })
    {
        CHECK(registry.Find<CheckProcHook>(spellId) == NULL);
        CHECK(registry.Find<OnProcHook>(spellId) == NULL);
    }
}

TEST(PaladinHandOfLight_ItFollowsTheThreeParentsThatDealtDamageOrWereAbsorbed)
{
    for (uint32 parent : { kTemplarsVerdict, CRUSADER_STRIKE, kDivineStorm })
    {
        CHECK(Paladin::HandOfLightFollows(parent, 1000, 0));
        CHECK(Paladin::HandOfLightFollows(parent, 0, 15614));           // an absorb took the whole hit
        CHECK(Paladin::HandOfLightFollows(parent, 700, 300));           // an absorb took part of it
        CHECK(!Paladin::HandOfLightFollows(parent, 0, 0));              // dodged, missed, immune: nothing dealt or lost
    }

    // Exorcism, Judgement, the seals' strikes, Hand of Light's own hit and a swing (spell 0) are no parent.
    for (uint32 spellId : { kExorcism, JUDGEMENT, SEAL_OF_RIGHTEOUSNESS_STRIKE, 96172u, 24275u, 0u })
    {
        CHECK(!Paladin::HandOfLightFollows(spellId, 1000, 0));
        CHECK(!Paladin::HandOfLightFollows(spellId, 0, 15614));
    }
}

TEST(PaladinHandOfLight_TheCheckProcRowKeepsTheHolderForAParentsHitAndDropsItForEveryOtherEvent)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterHandOfLight(registry);
    BareCreature owner;
    owner.Be(50249, 2);
    BareCreature victim;
    victim.Be(50249, 3);

    for (uint32 parent : { kTemplarsVerdict, CRUSADER_STRIKE, kDivineStorm })
    {
        CHECK(KeepsTheHolder(registry, owner, victim, parent, 1000, 0));
        CHECK(KeepsTheHolder(registry, owner, victim, parent, 0, 15614));
        CHECK(KeepsTheHolder(registry, owner, victim, parent, 700, 300));
        CHECK(!KeepsTheHolder(registry, owner, victim, parent, 0, 0));
    }
    CHECK(!KeepsTheHolder(registry, owner, victim, kExorcism, 1000, 0));
    CHECK(!KeepsTheHolder(registry, owner, victim, JUDGEMENT, 1000, 300));
    CHECK(!KeepsTheHolder(registry, owner, victim, 0, 1000, 0));        // a white swing
}

TEST(PaladinHandOfLight_TheHitIsTheMasteryPercentOfTheWholeHitRoundedToTheNearestPoint)
{
    // 8 points of mastery at 2.1 a point: 16.8 percent of 1000 is 168 (the float's 16.7999992 rounds, never truncates).
    CHECK_EQ(Paladin::HandOfLightDamage(16.8f, 1000, 1.0f), int32(168));
    // A fractional mastery: 2.1 x 8.4 = 17.64 percent of 1234 is 217.7, 218.
    CHECK_EQ(Paladin::HandOfLightDamage(17.64f, 1234, 1.0f), int32(218));
    // Under Inquisition (+30 percent Holy damage): 16.8 x 1000 x 1.3 = 218.4, 218; 16.8 x 1500 x 1.3 = 327.6, 328.
    CHECK_EQ(Paladin::HandOfLightDamage(16.8f, 1000, 1.3f), int32(218));
    CHECK_EQ(Paladin::HandOfLightDamage(16.8f, 1500, 1.3f), int32(328));
    // The whole hit is the damage and the absorbed part: 0 dealt and 15614 absorbed is 15614 x 0.334 (5215).
    CHECK_EQ(Paladin::HandOfLightDamage(33.4f, 0 + 15614, 1.0f), int32(5215));
    // A half point rounds up, a part of a point is none.
    CHECK_EQ(Paladin::HandOfLightDamage(50.0f, 1, 1.0f), int32(1));
    CHECK_EQ(Paladin::HandOfLightDamage(16.8f, 1, 1.0f), int32(0));
    CHECK_EQ(Paladin::HandOfLightDamage(16.8f, 3, 1.0f), int32(1));
}

TEST(PaladinHandOfLight_NoPercentNoHitNoMultiplierGiveNoPointsAndAHugeHitSaturates)
{
    CHECK_EQ(Paladin::HandOfLightDamage(0.0f, 1000, 1.0f), int32(0));
    CHECK_EQ(Paladin::HandOfLightDamage(-5.0f, 1000, 1.0f), int32(0));
    CHECK_EQ(Paladin::HandOfLightDamage(16.8f, 0, 1.0f), int32(0));
    CHECK_EQ(Paladin::HandOfLightDamage(16.8f, 1000, 0.0f), int32(0));
    CHECK_EQ(Paladin::HandOfLightDamage(100.0f, 4000000000u, 1.0f), std::numeric_limits<int32>::max());
}

TEST(PaladinHandOfLight_TheOnProcRowFailsTheDummyEffectAndAHitWithNoVictimOrNoMastery)
{
    SpellHandlerRegistry registry;
    Paladin::RegisterHandOfLight(registry);
    BareCreature owner;
    owner.Be(50249, 2);
    BareCreature victim;
    victim.Be(50249, 3);

    // The dummy (effect 1) and the third effect never cast; a hit with no victim casts none.
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_1, kTemplarsVerdict, 1000, 0));
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_2, kTemplarsVerdict, 1000, 0));
    CHECK(FailsTheProc(registry, owner, NULL, EFFECT_INDEX_0, kTemplarsVerdict, 1000, 0));

    // An owner that is no player has no mastery points: the percent is 0, and no point is a hit to cast.
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_0, kTemplarsVerdict, 1000, 0));
    CHECK(FailsTheProc(registry, owner, &victim, EFFECT_INDEX_0, CRUSADER_STRIKE, 0, 15614));
}

TEST(PaladinHandOfLight_TheProcContextCarriesTheAbsorbedPartOfTheEventsHit)
{
    BareCreature owner;
    owner.Be(50249, 2);
    SpellRowStorage auraStorage;
    SpellEntry const& aura = SpellRow(auraStorage, kHandOfLight);
    HolderStorage holderStorage;
    SpellCooldownMgr cooldowns;

    // Built without the argument (every context of the other classes' tests), it answers 0.
    OnProcContext plain(owner, NULL, aura, EFFECT_INDEX_0, AuraHandle(EmptyHolder(holderStorage)), NULL, 0,
                        PROC_EX_NORMAL_HIT, 100, 0, ObjectGuid(), 0, NULL, cooldowns);
    CHECK_EQ(plain.absorbed, uint32(0));
    CHECK_EQ(plain.damage, uint32(100));

    // Built with it: the hit dealt nothing and an absorb took 15614.
    OnProcContext absorbed(owner, NULL, aura, EFFECT_INDEX_0, AuraHandle(EmptyHolder(holderStorage)), NULL, 0,
                           PROC_EX_NORMAL_HIT, 0, 0, ObjectGuid(), 0, NULL, cooldowns, NULL, 15614);
    CHECK_EQ(absorbed.absorbed, uint32(15614));
    CHECK_EQ(absorbed.damage, uint32(0));
}
