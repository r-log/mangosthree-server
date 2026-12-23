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

/// Tests of spells/classes/shaman/restoration/EarthlivingWeapon.cpp: the one row it registers, in the game's table too,
/// which heal keeps which share of the proc (each heal named), the chance the row rolls (20 percent, Blessing of the
/// Eternals' bonus and the share), the threshold the bonus reads, and what the row answers for each heal and for an
/// event with no spell. Scenarios 1643 and 1735 count the procs of his heals and of a totem's in play.

#include "support/TestHarness.h"
#include "spells/classes/shaman/restoration/EarthlivingWeapon.h"
#include "spells/hooks/AuraHandle.h"
#include "spells/hooks/CheckProcHook.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    /// The heals the row keeps in full: Healing Wave, Healing Surge, Greater Healing Wave, Riptide and Unleash Life.
    uint32 const FULL_HEALS[] = { 331, 8004, 77472, 61295, 73685 };

    /// The heals that keep a quarter of the proc: Chain Heal and Healing Rain.
    uint32 const QUARTER_HEALS[] = { 1064, 73921 };

    /// The heals that never proc it: Ancestral Awakening's (52752), the two ranks of Cleansing Waters (86958, 86961),
    /// Earthliving's own (51945), Healing Stream Totem's (52042), Earth Shield's (379), Spirit Link's (98021) and a
    /// spell that is no heal at all (133, Fireball).
    uint32 const NEVER_HEALS[] = { 52752, 86958, 86961, 51945, 52042, 379, 98021, 133 };
}

TEST(ShamanEarthlivingWeapon_TheFileHoldsItsOneRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterEarthlivingWeapon(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(CheckProcHook::Key), std::size_t(1));
    CHECK(registry.Find<CheckProcHook>(EARTHLIVING_WEAPON_PASSIVE) != NULL);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<CheckProcHook>(EARTHLIVING_WEAPON_PASSIVE) == registry.Find<CheckProcHook>(EARTHLIVING_WEAPON_PASSIVE));
    // The imbue (51730) and the heal over time it triggers (51945) hold no row of the file.
    CHECK(registry.Find<CheckProcHook>(51730) == NULL);
    CHECK(registry.Find<CheckProcHook>(51945) == NULL);
}

TEST(ShamanEarthlivingWeapon_EachHealKeepsItsShareOfTheProc)
{
    for (uint32 spellId : FULL_HEALS)
    {
        CHECK_EQ(Shaman::EarthlivingShare(spellId), uint32(100));
    }
    for (uint32 spellId : QUARTER_HEALS)
    {
        CHECK_EQ(Shaman::EarthlivingShare(spellId), uint32(25));
    }
    for (uint32 spellId : NEVER_HEALS)
    {
        CHECK_EQ(Shaman::EarthlivingShare(spellId), uint32(0));
    }
    CHECK_EQ(Shaman::EarthlivingShare(0), uint32(0));
}

TEST(ShamanEarthlivingWeapon_TheChanceIsTwentyPlusTheBlessingTimesTheShare)
{
    // 20 percent alone, with rank 1 of the Blessing (40) and with rank 2 (80): a full heal rolls 20 / 60 / 100 and a
    // quarter of it 5 / 15 / 25
    CHECK_EQ(Shaman::EarthlivingChance(Shaman::EARTHLIVING_CHANCE, 0, 100), 20.0f);
    CHECK_EQ(Shaman::EarthlivingChance(Shaman::EARTHLIVING_CHANCE, 40, 100), 60.0f);
    CHECK_EQ(Shaman::EarthlivingChance(Shaman::EARTHLIVING_CHANCE, 80, 100), 100.0f);
    CHECK_EQ(Shaman::EarthlivingChance(Shaman::EARTHLIVING_CHANCE, 0, 25), 5.0f);
    CHECK_EQ(Shaman::EarthlivingChance(Shaman::EARTHLIVING_CHANCE, 40, 25), 15.0f);
    CHECK_EQ(Shaman::EarthlivingChance(Shaman::EARTHLIVING_CHANCE, 80, 25), 25.0f);
    // No share, no chance; a sum below 0 is 0
    CHECK_EQ(Shaman::EarthlivingChance(Shaman::EARTHLIVING_CHANCE, 80, 0), 0.0f);
    CHECK_EQ(Shaman::EarthlivingChance(20.0f, -50, 100), 0.0f);
    CHECK_EQ(Shaman::EARTHLIVING_CHANCE, 20.0f);
}

TEST(ShamanEarthlivingWeapon_TheRollIsAskedTheChanceAndOnlyWhereAShareIsAbove0)
{
    // The roll is handed the chance in percent: a full heal 20, a quarter 5; with the Blessing's 80 they are 100 and 25
    float asked = -1.0f;
    int32 rolls = 0;
    auto record = [&asked, &rolls](float percent) { asked = percent; ++rolls; return true; };
    for (uint32 spellId : FULL_HEALS)
    {
        CHECK(Shaman::EarthlivingKeeps(spellId, 0, record));
        CHECK_EQ(asked, 20.0f);
        CHECK(Shaman::EarthlivingKeeps(spellId, 80, record));
        CHECK_EQ(asked, 100.0f);
    }
    for (uint32 spellId : QUARTER_HEALS)
    {
        CHECK(Shaman::EarthlivingKeeps(spellId, 0, record));
        CHECK_EQ(asked, 5.0f);
        CHECK(Shaman::EarthlivingKeeps(spellId, 80, record));
        CHECK_EQ(asked, 25.0f);
    }
    int32 const rolled = rolls;
    CHECK_EQ(rolled, int32(2 * (sizeof(FULL_HEALS) / sizeof(FULL_HEALS[0]) + sizeof(QUARTER_HEALS) / sizeof(QUARTER_HEALS[0]))));

    // A heal that keeps no share asks no roll and never stays, whatever the roll says
    for (uint32 spellId : NEVER_HEALS)
    {
        CHECK(!Shaman::EarthlivingKeeps(spellId, 80, record));
    }
    CHECK_EQ(rolls, rolled);

    // A roll that says no is the answer, and a draw of 0 to 99 below the chance passes as often as the percent: 20 of 100
    int32 kept = 0;
    for (int32 draw = 0; draw < 100; ++draw)
    {
        if (Shaman::EarthlivingKeeps(331, 0, [draw](float percent) { return percent > float(draw); }))
        {
            ++kept;
        }
    }
    CHECK_EQ(kept, int32(20));
    CHECK(!Shaman::EarthlivingKeeps(331, 80, [](float) { return false; }));
}

TEST(ShamanEarthlivingWeapon_TheBlessingReadsTheHealthTheHealMeetsAtUnder35Percent)
{
    // Under 35 percent of the largest health, strictly: 3499 of 10000 is, 3500 is not
    CHECK(Shaman::BelowEternalsThreshold(0, 10000));
    CHECK(Shaman::BelowEternalsThreshold(3499, 10000));
    CHECK(!Shaman::BelowEternalsThreshold(3500, 10000));
    CHECK(!Shaman::BelowEternalsThreshold(10000, 10000));
    // A unit with no largest health is under nothing
    CHECK(!Shaman::BelowEternalsThreshold(0, 0));
    // No overflow at the top of the range
    CHECK(!Shaman::BelowEternalsThreshold(4000000000u, 4000000000u));
    CHECK(Shaman::BelowEternalsThreshold(1000000000u, 4000000000u));
}

TEST(ShamanEarthlivingWeapon_TheRowDropsEveryHealThatKeepsNoShareAndRollsTheRest)
{
    SpellHandlerRegistry registry;
    Shaman::RegisterEarthlivingWeapon(registry);
    BareCreature owner;
    owner.Be(50249, 2);
    BareCreature healed;
    healed.Be(50249, 3);
    HolderStorage storage;
    SpellAuraHolder& holder = EmptyHolder(storage);
    SpellRowStorage passiveStorage;
    SpellEntry const& passive = SpellRow(passiveStorage, EARTHLIVING_WEAPON_PASSIVE);
    SpellRowStorage healStorage;

    // A heal that keeps no share is dropped (Return, false) whatever the roll is; the heal's flags are the aura's own
    // (a successful positive spell).
    for (uint32 spellId : NEVER_HEALS)
    {
        SpellEntry const& heal = SpellRow(healStorage, spellId);
        CheckProcContext ctx(owner, &healed, passive, AuraHandle(holder), &heal, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                             PROC_EX_NORMAL_HIT, 9000);
        SpellHandlerOutcome<bool> outcome = registry.Dispatch<CheckProcHook>(EARTHLIVING_WEAPON_PASSIVE, ctx);
        CHECK(outcome.IsReturn());
        CHECK(!outcome.GetValue());
    }

    // An event with no spell is dropped.
    CheckProcContext melee(owner, &healed, passive, AuraHandle(holder), NULL, PROC_FLAG_SUCCESSFUL_MELEE_HIT,
                           PROC_EX_NORMAL_HIT, 100);
    SpellHandlerOutcome<bool> noSpell = registry.Dispatch<CheckProcHook>(EARTHLIVING_WEAPON_PASSIVE, melee);
    CHECK(noSpell.IsReturn());
    CHECK(!noSpell.GetValue());

    // A cast-end event and a heal of 0 are dropped before any roll, for a heal that keeps a share, every time.
    SpellEntry const& wave = SpellRow(healStorage, 331);
    for (int32 i = 0; i < 200; ++i)
    {
        CheckProcContext castEnd(owner, &healed, passive, AuraHandle(holder), &wave, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                                 PROC_EX_CAST_END, 0);
        SpellHandlerOutcome<bool> ended = registry.Dispatch<CheckProcHook>(EARTHLIVING_WEAPON_PASSIVE, castEnd);
        CHECK(ended.IsReturn());
        CHECK(!ended.GetValue());
        CheckProcContext zero(owner, &healed, passive, AuraHandle(holder), &wave, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                              PROC_EX_NORMAL_HIT, 0);
        SpellHandlerOutcome<bool> none = registry.Dispatch<CheckProcHook>(EARTHLIVING_WEAPON_PASSIVE, zero);
        CHECK(none.IsReturn());
        CHECK(!none.GetValue());
    }

    // A heal that keeps a share rolls: it is sometimes kept and sometimes dropped, and never kept as a Return(true). The
    // victim holds no health here, so no Blessing bonus applies: a full heal rolls 20 percent and Chain Heal 5, and over
    // 1200 events each of both happens (a miss of either is a chance of 0.95 to the 1200th, or 0.8 to the 1200th).
    for (uint32 spellId : { 331u, 73685u, 1064u })
    {
        SpellEntry const& heal = SpellRow(healStorage, spellId);
        int32 kept = 0;
        int32 dropped = 0;
        for (int32 i = 0; i < 1200; ++i)
        {
            CheckProcContext ctx(owner, &healed, passive, AuraHandle(holder), &heal, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                                 PROC_EX_NORMAL_HIT, 9000);
            SpellHandlerOutcome<bool> outcome = registry.Dispatch<CheckProcHook>(EARTHLIVING_WEAPON_PASSIVE, ctx);
            if (outcome.IsContinue())
            {
                ++kept;
            }
            else
            {
                CHECK(outcome.IsReturn());
                CHECK(!outcome.GetValue());
                ++dropped;
            }
        }
        CHECK(kept > 0);
        CHECK(dropped > 0);
        CHECK_EQ(kept + dropped, int32(1200));
        // 20 percent of 1200 is 240, 5 percent is 60: the full heals keep many more than the quarter (a wide margin)
        if (spellId != 1064)
        {
            CHECK(kept > 100);
        }
        else
        {
            CHECK(kept < 200);
        }
    }
}
