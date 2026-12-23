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

/// Tests of the mage's Improved Freeze, the script of spells/classes/mage/frost/ImprovedFreeze.cpp:
/// its leaves and its rows at the hooks it registers them on, as the client's data holds the spells
/// they name.

#include "support/TestHarness.h"
#include "spells/classes/mage/Mage.h"
#include "spells/classes/mage/frost/ImprovedFreeze.h"
#include "game/spells/classes/mage/MageTestHelpers.h"
#include "spells/hooks/AfterCastHook.h"
#include "entities/unit/UnitCasting.h"

#include <cstddef>
#include <functional>

using namespace MageTests;

namespace
{
    // Improved Freeze's three ranks (86259, 86260, 86314) as the client's data holds them: effect 0 a dummy aura on the
    // caster of 33, 66 and 100, the chance a Water Elemental's Freeze grants Fingers of Frost. Put into the spell and
    // effect stores once for the rest of the run; no other test reads them.
    void AddImprovedFreezeRanks()
    {
        static ServerSpell ranks[3];
        static bool added = false;
        if (added)
        {
            return;
        }
        added = true;
        uint32 const ids[3] = { 86259, 86260, 86314 };
        int32 const chance[3] = { 33, 66, 100 };
        for (std::size_t i = 0; i < 3; ++i)
        {
            ranks[i].Entry().ID = ids[i];
            ranks[i].effect.SpellID = ids[i];
            ranks[i].effect.EffectIndex = EFFECT_INDEX_0;
            ranks[i].effect.Effect = SPELL_EFFECT_APPLY_AURA;
            ranks[i].effect.EffectAura = SPELL_AURA_DUMMY;
            ranks[i].effect.EffectBasePoints = chance[i];
            ranks[i].effect.ImplicitTarget_0 = TARGET_SELF;
            sSpellStore.SetEntry(ids[i], &ranks[i].Entry());
            AddSpellEffectEntry(&ranks[i].effect);
        }
    }
}

TEST(MageScripts_ImprovedFreezesChanceIsTheRanksEffectValue)
{
    // Rank 1's effect 0 value is 33, rank 2's 66 and rank 3's 100, as the client's data holds them; the chance is read
    // from the store. The Water Elemental's Freeze, Fingers of Frost's buff and no spell are no rank.
    AddImprovedFreezeRanks();
    CHECK_EQ(Mage::ImprovedFreezeChance(86259), int32(33));
    CHECK_EQ(Mage::ImprovedFreezeChance(86260), int32(66));
    CHECK_EQ(Mage::ImprovedFreezeChance(86314), int32(100));
    CHECK_EQ(Mage::ImprovedFreezeChance(33395), int32(0));
    CHECK_EQ(Mage::ImprovedFreezeChance(44544), int32(0));
    CHECK_EQ(Mage::ImprovedFreezeChance(0), int32(0));
}

TEST(MageScripts_ImprovedFreezeRollsOnceForAFreezeThatHitsAnEnemy)
{
    // A roll that answers `pass`, counting the times it is asked and keeping the chance it was last asked with.
    int rolls = 0;
    int32 asked = 0;
    bool pass = true;
    std::function<bool(int32)> const roll = [&rolls, &asked, &pass](int32 chance)
    {
        ++rolls;
        asked = chance;
        return pass;
    };

    // One, two or five enemies hit: one roll for the whole cast, with the rank's chance, and two charges on a pass.
    for (uint32 enemies : { 1u, 2u, 5u })
    {
        rolls = 0;
        CHECK_EQ(Mage::ImprovedFreezeCharges(enemies, 100, roll), uint32(2));
        CHECK_EQ(rolls, 1);
        CHECK_EQ(asked, int32(100));
    }
    for (int32 chance : { 33, 66 })
    {
        rolls = 0;
        CHECK_EQ(Mage::ImprovedFreezeCharges(3, chance, roll), uint32(2));
        CHECK_EQ(rolls, 1);
        CHECK_EQ(asked, chance);
    }

    // A roll that fails: one roll, no charge.
    pass = false;
    rolls = 0;
    CHECK_EQ(Mage::ImprovedFreezeCharges(3, 33, roll), uint32(0));
    CHECK_EQ(rolls, 1);

    // A cast that hit no enemy, and a chance of 0 or less (a mage without the talent): no roll, no charge.
    pass = true;
    rolls = 0;
    CHECK_EQ(Mage::ImprovedFreezeCharges(0, 100, roll), uint32(0));
    CHECK_EQ(Mage::ImprovedFreezeCharges(2, 0, roll), uint32(0));
    CHECK_EQ(Mage::ImprovedFreezeCharges(2, -5, roll), uint32(0));
    CHECK_EQ(rolls, 0);
}

TEST(MageScripts_FreezeRunsOnTheAfterCastHookAndGivesNothingWithoutAnOwner)
{
    // The Water Elemental's Freeze holds an after-cast row, in the game's table too; the talent's ranks, Fingers of
    // Frost's buff and Waterbolt hold none.
    SpellHandlerRegistry registry;
    RegisterMageScripts(registry);
    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CheckRowsInTheGame<AfterCastHook>(registry, WATER_ELEMENTAL_FREEZE_IDS);
    for (uint32 spellId : { 86259u, 86260u, 86314u, 44544u, 31707u })
    {
        CHECK(game.Find<AfterCastHook>(spellId) == NULL);
    }

    // A Freeze that hit two enemies, cast by a pet with no owner: nothing is cast and the pet holds nothing.
    BareCreature pet;
    SpellRowStorage row;
    AfterCastContext twoHit(pet, SpellRow(row, 33395), 2, NULL, true, 10.0f, 20.0f, 5.0f, 0);
    CHECK(registry.Dispatch<AfterCastHook>(33395, twoHit).IsContinue());
    CHECK(pet.Auras().GetSpellAuraHolderMap().empty());
    CHECK(pet.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL) == NULL);
}
