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

/// Tests of the warlock's demon scaling: pets/PetScaling.cpp (the three AuraAmount rows of the scaling passives, in the
/// game's table too; each family's share of its owner's health and mana; the health, mana, attack power, spell damage
/// and crit amounts and Glyph of Voidwalker's total) and the pet side of it that needs no world (a pet with no warlock
/// owner follows nothing; a demon's swing time by its owner's haste). The rows with a warlock owner, the aura updates
/// of Pet::UpdateOwnerScaling and the family tables need a world, a player and the client's data, which no unit test
/// has: scenarios 1302 and 1303 record them. SpellTablesTest holds the table of the six passives and the family rule.

#include "TestHarness.h"
#include "spells/classes/warlock/pets/PetScaling.h"
#include "spells/SpellScriptHooks.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "Creature.h"
#include "DBCStructure.h"
#include "Pet.h"

#include <cstddef>

namespace
{
    uint32 const SCALING_01 = 34947;
    uint32 const SCALING_02 = 34956;
    uint32 const SCALING_03 = 34957;
    uint32 const SCALING_04 = 34958;
    uint32 const SCALING_05 = 61013;
    uint32 const SCALING_06 = 89953;

    uint32 const IMP = 416;
    uint32 const VOIDWALKER = 1860;
    uint32 const SUCCUBUS = 1863;
    uint32 const FELHUNTER = 417;
    uint32 const FELGUARD = 17252;

    // A creature with its update fields allocated and no world, map, template, owner or AI.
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
    };

    // A pet with its update fields allocated and no world, map, template, owner or AI.
    class BarePet : public Pet
    {
        public:
            BarePet()
            {
                _InitValues();
            }

            ~BarePet()
            {
                m_auras.Holders().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    struct SpellRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    // A Spell.dbc row with only its id, which the contexts name; it is not in the spell store.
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
}

TEST(WarlockDemonScaling_TheFileHoldsItsThreeAuraAmountRowsInTheGame)
{
    // Scaling 01, 02 and 06 at the aura-amount hook; no default, no other hook.
    SpellHandlerRegistry registry;
    CHECK_EQ(Warlock::RegisterPetScaling(registry), uint32(3));
    CHECK_EQ(registry.Count(), std::size_t(3));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AuraAmountHook::Key), std::size_t(3));

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    for (uint32 spellId : { SCALING_01, SCALING_02, SCALING_06 })
    {
        CHECK(registry.Find<AuraAmountHook>(spellId) != NULL);
        CHECK(game.Find<AuraAmountHook>(spellId) == registry.Find<AuraAmountHook>(spellId));
    }

    // The other three passives (resistances, mana regeneration, hit, expertise) keep the data's 0: no row.
    for (uint32 spellId : { SCALING_03, SCALING_04, SCALING_05 })
    {
        CHECK(registry.Find<AuraAmountHook>(spellId) == NULL);
        CHECK(game.Find<AuraAmountHook>(spellId) == NULL);
    }
    // The six passives hold no row at any other hook, and Glyph of Voidwalker none at all.
    for (uint32 spellId : { SCALING_01, SCALING_02, SCALING_03, SCALING_04, SCALING_05, SCALING_06, uint32(56247) })
    {
        CHECK(game.Find<AuraApplyHook>(spellId) == NULL);
        CHECK(game.Find<AuraRemoveHook>(spellId) == NULL);
        CHECK(game.Find<PeriodicTickHook>(spellId) == NULL);
        CHECK(game.Find<DummyAuraHook>(spellId) == NULL);
    }
    CHECK(game.Find<AuraAmountHook>(56247) == NULL);
}

TEST(WarlockDemonScaling_EachFamilyTakesItsShareOfItsOwnersHealthAndMana)
{
    // The Felhunter's: 0.6916 of his health and 0.5655 of his mana; the Imp's own pair; the Voidwalker, the Succubus and
    // the Felguard take the Felhunter's.
    CHECK_EQ(Warlock::DemonHealthShare(FELHUNTER), 0.6916);
    CHECK_EQ(Warlock::DemonManaShare(FELHUNTER), 0.5655);
    CHECK_EQ(Warlock::DemonHealthShare(IMP), 0.6450);
    CHECK_EQ(Warlock::DemonManaShare(IMP), 0.6584);
    for (uint32 entry : { VOIDWALKER, SUCCUBUS, FELGUARD })
    {
        CHECK_EQ(Warlock::DemonHealthShare(entry), Warlock::DemonHealthShare(FELHUNTER));
        CHECK_EQ(Warlock::DemonManaShare(entry), Warlock::DemonManaShare(FELHUNTER));
    }

    // Any other creature takes nothing: the Wolf (42716), the Water Elemental (510), an Infernal (89), a Doomguard
    // (11859), the creature of no entry, and the entries beside the five.
    for (uint32 entry : { 42716u, 510u, 89u, 11859u, 0u, 415u, 418u, 1859u, 1861u, 1862u, 1864u, 17251u, 17253u })
    {
        CHECK_EQ(Warlock::DemonHealthShare(entry), 0.0);
        CHECK_EQ(Warlock::DemonManaShare(entry), 0.0);
    }
}

TEST(WarlockDemonScaling_ADemonsHealthAmountIsItsShareOfHisHealthCutToAWholeNumber)
{
    // A Felhunter of base health 5317 beside a warlock of 145906: 0.6916 of his health is 100908.5896, so 100908 on top
    // of the base, 106225 in all.
    CHECK_EQ(Warlock::DemonHealthAmount(FELHUNTER, 5317, 145906, 0), 100908);
    CHECK_EQ(5317 + Warlock::DemonHealthAmount(FELHUNTER, 5317, 145906, 0), 106225);

    // An Imp of base health 3270 beside a warlock of 100001: 0.6450 of it is 64500.645.
    CHECK_EQ(Warlock::DemonHealthAmount(IMP, 3270, 100001, 0), 64500);

    // A Voidwalker, Succubus and Felguard take the Felhunter's share of the same health, whatever their base.
    CHECK_EQ(Warlock::DemonHealthAmount(VOIDWALKER, 8722, 100003, 0), 69162);
    CHECK_EQ(Warlock::DemonHealthAmount(SUCCUBUS, 3954, 100003, 0), 69162);
    CHECK_EQ(Warlock::DemonHealthAmount(FELGUARD, 5317, 100003, 0), 69162);

    // No owner health, no amount; a creature of no family none.
    CHECK_EQ(Warlock::DemonHealthAmount(FELHUNTER, 5317, 0, 0), 0);
    CHECK_EQ(Warlock::DemonHealthAmount(42716, 5317, 145906, 0), 0);
    CHECK_EQ(Warlock::DemonHealthAmount(42716, 5317, 145906, 20), 0);
}

TEST(WarlockDemonScaling_TheGlyphOfVoidwalkerRaisesTheVoidwalkersTotalHealthAndNoOthers)
{
    // A Voidwalker of base health 8722 beside a warlock of 100003: base plus share is 8722 + 69162.0748 = 77884.0748,
    // 20% more is 93460.89, cut to 93460; the amount on top of the base is what leaves the maximum health 93460.
    int32 const plain = Warlock::DemonHealthAmount(VOIDWALKER, 8722, 100003, 0);
    int32 const glyphed = Warlock::DemonHealthAmount(VOIDWALKER, 8722, 100003, 20);
    CHECK_EQ(8722 + plain, 77884);
    CHECK_EQ(8722 + glyphed, 93460);

    // The glyph counts for the Voidwalker alone: a Felhunter, an Imp, a Succubus and a Felguard whose warlock holds it
    // keep their plain amount; a glyph of no percent or a negative one changes nothing.
    for (uint32 entry : { FELHUNTER, IMP, SUCCUBUS, FELGUARD })
    {
        CHECK_EQ(Warlock::DemonHealthAmount(entry, 5317, 100003, 20), Warlock::DemonHealthAmount(entry, 5317, 100003, 0));
    }
    CHECK_EQ(Warlock::DemonHealthAmount(VOIDWALKER, 8722, 100003, 0), plain);
    CHECK_EQ(Warlock::DemonHealthAmount(VOIDWALKER, 8722, 100003, -20), plain);

    // The total is raised by the percent the glyph names, whatever it is.
    CHECK_EQ(8722 + Warlock::DemonHealthAmount(VOIDWALKER, 8722, 100003, 50), 116826);
}

TEST(WarlockDemonScaling_ADemonsManaAmountIsItsShareOfHisManaCutToAWholeNumber)
{
    // A Felhunter beside a warlock of 100001 mana: 0.5655 of it is 56550.5655; an Imp: 0.6584 of it is 65840.6584.
    CHECK_EQ(Warlock::DemonManaAmount(FELHUNTER, 100001), 56550);
    CHECK_EQ(Warlock::DemonManaAmount(IMP, 100001), 65840);
    for (uint32 entry : { VOIDWALKER, SUCCUBUS, FELGUARD })
    {
        CHECK_EQ(Warlock::DemonManaAmount(entry, 100001), 56550);
    }
    CHECK_EQ(Warlock::DemonManaAmount(FELHUNTER, 0), 0);
    CHECK_EQ(Warlock::DemonManaAmount(42716, 100001), 0);
}

TEST(WarlockDemonScaling_ADemonsAttackPowerIsHisSpellPowerAndItsSpellDamageHalfOfIt)
{
    CHECK_EQ(Warlock::DemonAttackPower(3000), 3000);
    CHECK_EQ(Warlock::DemonSpellDamage(3000), 1500);

    // An odd spell power is cut: half of 3001 is 1500.
    CHECK_EQ(Warlock::DemonAttackPower(3001), 3001);
    CHECK_EQ(Warlock::DemonSpellDamage(3001), 1500);
    CHECK_EQ(Warlock::DemonSpellDamage(1), 0);

    // No spell power and a negative one give nothing.
    CHECK_EQ(Warlock::DemonAttackPower(0), 0);
    CHECK_EQ(Warlock::DemonSpellDamage(0), 0);
    CHECK_EQ(Warlock::DemonAttackPower(-250), 0);
    CHECK_EQ(Warlock::DemonSpellDamage(-250), 0);
}

TEST(WarlockDemonScaling_ADemonsCritIsTheHigherOfHisFireAndShadowSpellCritCutToAWholePercent)
{
    CHECK_EQ(Warlock::DemonSpellCrit(7.9f, 8.4f), 8);
    CHECK_EQ(Warlock::DemonSpellCrit(8.4f, 7.9f), 8);
    CHECK_EQ(Warlock::DemonSpellCrit(12.99f, 12.99f), 12);
    CHECK_EQ(Warlock::DemonSpellCrit(0.0f, 0.0f), 0);
    CHECK_EQ(Warlock::DemonSpellCrit(0.9f, 0.4f), 0);

    // A crit below none (a spell crit aura of a negative amount) is cut toward zero.
    CHECK_EQ(Warlock::DemonSpellCrit(-3.5f, -5.0f), -3);
}

TEST(WarlockDemonScaling_TheRowsLeaveTheAmountOfATargetWithNoWarlockOwnerAsItIs)
{
    SpellHandlerRegistry registry;
    Warlock::RegisterPetScaling(registry);
    BareCreature target;
    SpellRowStorage storage;

    // A creature with no owner (a Felhunter cast by hand, a creature given a scaling passive by a command) keeps the
    // amount the engine reckoned, at every effect of each of the three spells.
    for (uint32 spellId : { SCALING_01, SCALING_02, SCALING_06 })
    {
        for (SpellEffectIndex index : { EFFECT_INDEX_0, EFFECT_INDEX_1, EFFECT_INDEX_2 })
        {
            int32 amount = 77;
            AuraAmountContext ctx(NULL, target, SpellRow(storage, spellId), index, amount);
            CHECK(registry.Dispatch<AuraAmountHook>(spellId, ctx).IsContinue());
            CHECK_EQ(amount, 77);
        }
    }
}

TEST(WarlockDemonScaling_ADemonSwingsItsTemplatesTimeByItsOwnersHasteRounded)
{
    // The sniffed Felhunter: 2000 ms at a cast haste of 0.88276 swings every 1766 ms (1765.52 rounded).
    CHECK_EQ(Pet::DemonSwingTime(2000, 0.88276f), uint32(1766));
    CHECK_EQ(Pet::DemonSwingTime(2000, 1.0f), uint32(2000));
    CHECK_EQ(Pet::DemonSwingTime(2000, 0.5f), uint32(1000));
    CHECK_EQ(Pet::DemonSwingTime(1500, 0.8f), uint32(1200));
    CHECK_EQ(Pet::DemonSwingTime(0, 0.8f), uint32(0));
    // Below half a millisecond it rounds down, from it up.
    CHECK_EQ(Pet::DemonSwingTime(2000, 0.88274f), uint32(1765));
    CHECK_EQ(Pet::DemonSwingTime(3, 0.5f), uint32(2));
}

TEST(WarlockDemonScaling_APetWithNoOwnerIsNoWarlocksDemonAndFollowsNothing)
{
    BarePet pet;
    pet.SetFloatValue(UNIT_MOD_CAST_HASTE, 1.0f);
    pet.SetFloatValue(UNIT_MOD_CAST_SPEED, 1.0f);
    pet.SetAttackTime(BASE_ATTACK, 2000);

    CHECK(!pet.IsWarlockDemon());

    // The refresh does nothing for a pet whose owner is not a warlock player: no owner to read, no field changed.
    pet.UpdateOwnerScaling();
    CHECK_EQ(pet.GetFloatValue(UNIT_MOD_CAST_HASTE), 1.0f);
    CHECK_EQ(pet.GetFloatValue(UNIT_MOD_CAST_SPEED), 1.0f);
    CHECK_EQ(pet.GetAttackTime(BASE_ATTACK), uint32(2000));
}
