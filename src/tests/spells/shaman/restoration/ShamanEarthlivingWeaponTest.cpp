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
/// which heal keeps which share of the proc (each heal named), the roll of a part, and what the row answers for each
/// heal and for an event with no spell. Scenario 1643 counts the procs of his heals and of a totem's in play.

#include "TestHarness.h"
#include "spells/classes/shaman/restoration/EarthlivingWeapon.h"
#include "spells/SpellScriptHooks.h"
#include "spells/data/SpellMgr.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "spells/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    /// The heals the row keeps in full: Healing Wave, Healing Surge, Greater Healing Wave and Riptide.
    uint32 const FULL_HEALS[] = { 331, 8004, 77472, 61295 };

    /// The heals that keep a quarter of the proc: Chain Heal and Healing Rain.
    uint32 const QUARTER_HEALS[] = { 1064, 73921 };

    /// The heals that never proc it: Ancestral Awakening's (52752), the two ranks of Cleansing Waters (86958, 86961),
    /// Earthliving's own (51945), Healing Stream Totem's (52042), Earth Shield's (379), Spirit Link's (98021), Unleash
    /// Life's (73685) and a spell that is no heal at all (133, Fireball).
    uint32 const NEVER_HEALS[] = { 52752, 86958, 86961, 51945, 52042, 379, 98021, 73685, 133 };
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

TEST(ShamanEarthlivingWeapon_APartOfTheProcStaysAsOftenAsItsPercent)
{
    // A roll that passes when the chance is above its draw, as roll_chance_i does, over each draw of 0 to 99: a quarter
    // stays at 25 draws; a full heal never rolls and a heal with no share never stays.
    for (uint32 spellId : QUARTER_HEALS)
    {
        int32 kept = 0;
        int32 asked = 0;
        for (int32 draw = 0; draw < 100; ++draw)
        {
            if (Shaman::EarthlivingKeeps(spellId, [draw, &asked](int32 percent) { asked = percent; return percent > draw; }))
            {
                ++kept;
            }
        }
        CHECK_EQ(kept, int32(25));
        CHECK_EQ(asked, int32(25));
    }
    int32 rolls = 0;
    auto never = [&rolls](int32) { ++rolls; return false; };
    for (uint32 spellId : FULL_HEALS)
    {
        CHECK(Shaman::EarthlivingKeeps(spellId, never));
    }
    for (uint32 spellId : NEVER_HEALS)
    {
        CHECK(!Shaman::EarthlivingKeeps(spellId, [&rolls](int32) { ++rolls; return true; }));
    }
    CHECK_EQ(rolls, int32(0));
}

TEST(ShamanEarthlivingWeapon_TheRowDropsEveryHealButHisDirectOnes)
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

    // A heal that keeps the whole proc goes on to the aura's other checks (Continue); one that keeps none is dropped
    // (Return, false); the heal's flags are the aura's own (a successful positive spell).
    for (uint32 spellId : FULL_HEALS)
    {
        SpellEntry const& heal = SpellRow(healStorage, spellId);
        CheckProcContext ctx(owner, &healed, passive, AuraHandle(holder), &heal, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
                             PROC_EX_NORMAL_HIT, 9000);
        CHECK(registry.Dispatch<CheckProcHook>(EARTHLIVING_WEAPON_PASSIVE, ctx).IsContinue());
    }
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

    // A heal that keeps a quarter is sometimes kept and sometimes dropped, and never kept as a Return(true): over a few
    // hundred events both happen (a miss of either is a chance of 0.75 to the 400th or 0.25 to the 400th).
    SpellEntry const& chain = SpellRow(healStorage, 1064);
    int32 kept = 0;
    int32 dropped = 0;
    for (int32 i = 0; i < 400; ++i)
    {
        CheckProcContext ctx(owner, &healed, passive, AuraHandle(holder), &chain, PROC_FLAG_SUCCESSFUL_POSITIVE_SPELL,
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
    CHECK_EQ(kept + dropped, int32(400));
}
