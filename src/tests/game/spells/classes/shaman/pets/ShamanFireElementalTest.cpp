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

/// Tests of spells/classes/shaman/elemental/SummonFireElemental.cpp and spells/classes/shaman/pets/FireElemental.cpp: the
/// after-cast row of Fire Elemental Totem (2894), in the game's table too; the AI the file registers by name and the
/// permit it answers the selector; the Fire Elemental's numbers from a given owner; the leave rule (the totem of the
/// slot is another entry, or none); the owner's victim; the cadences of Fire Blast, Fire Nova and Fire Shield and the
/// decisions that start them. The AIs themselves need a world (a Pet, its owner, a map): scenario 1630 records the
/// summon, the numbers read back from the guardian, a Fire Blast and the guardian's end with its totem.

#include "support/TestHarness.h"
#include "ai/CreatureAI.h"
#include "spells/classes/shaman/elemental/SummonFireElemental.h"
#include "spells/classes/shaman/pets/FireElemental.h"
#include "spells/hooks/AfterCastHook.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "game/spells/classes/shaman/ShamanTestHelpers.h"

#include <cstddef>

using namespace ShamanTests;

namespace
{
    uint32 const FIRE_ELEMENTAL_TOTEM = 2894;
    uint32 const EARTH_ELEMENTAL_TOTEM = 2062;
    uint32 const SUMMON_FIRE_ELEMENTAL = 32982;
    uint32 const SUMMON_EARTH_ELEMENTAL = 33663;
    uint32 const GLYPH_OF_FIRE_ELEMENTAL_TOTEM = 55455;
}

TEST(ShamanFireElemental_TheTotemSpellHoldsOneAfterCastRowInTheGame)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterSummonFireElemental(registry), uint32(1));
    CHECK_EQ(registry.Count(), std::size_t(1));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));
    CHECK_EQ(registry.CountAt(AfterCastHook::Key), std::size_t(1));
    CHECK(registry.Find<AfterCastHook>(FIRE_ELEMENTAL_TOTEM) != NULL);

    SpellHandlerRegistry const& game = SpellHandlerRegistry::Game();
    CHECK(game.Find<AfterCastHook>(FIRE_ELEMENTAL_TOTEM) == registry.Find<AfterCastHook>(FIRE_ELEMENTAL_TOTEM));

    // The summon (32982), the glyph (55455), the Earth Elemental Totem's spell and the summon's own are no row of the file.
    for (uint32 spellId : { SUMMON_FIRE_ELEMENTAL, GLYPH_OF_FIRE_ELEMENTAL_TOTEM, EARTH_ELEMENTAL_TOTEM, SUMMON_EARTH_ELEMENTAL })
    {
        CHECK(registry.Find<AfterCastHook>(spellId) == NULL);
    }
    CHECK_EQ(Shaman::FIRE_ELEMENTAL_TOTEM_SPELL, FIRE_ELEMENTAL_TOTEM);
    CHECK_EQ(Shaman::SUMMON_FIRE_ELEMENTAL_SPELL, SUMMON_FIRE_ELEMENTAL);
}

TEST(ShamanFireElemental_TheFileRegistersItsAIByTheNameTheWorldGivesTheCreature)
{
    SpellHandlerRegistry registry;
    CHECK_EQ(Shaman::RegisterFireElemental(registry), uint32(0));
    CHECK_EQ(registry.Count(), std::size_t(0));
    CHECK_EQ(registry.CountDefaults(), std::size_t(0));

    CreatureAIRegistry& ais = CreatureAIRepository::Instance();
    CHECK(ais.HasItem("FireElementalAI"));
    CHECK_STR(Shaman::FIRE_ELEMENTAL_AI, "FireElementalAI");

    // A second registration adds no AI again.
    std::size_t const known = ais.GetRegisteredItems().size();
    SpellHandlerRegistry again;
    CHECK_EQ(Shaman::RegisterFireElemental(again), uint32(0));
    CHECK_EQ(ais.GetRegisteredItems().size(), known);
}

TEST(ShamanFireElemental_TheAIFitsAPetOfItsEntryAndNoOtherCreature)
{
    // A Pet of the guardian's entry is the AI's; a wild summon of the entry (a creature that is no Pet), a Pet of another
    // entry and a guardian of the other elemental's entry keep the selector's other choices.
    uint32 const fire = Shaman::FIRE_ELEMENTAL_ENTRY;
    uint32 const earth = 15352;
    CHECK_EQ(Shaman::AssistGuardianPermit(true, fire, fire), int(PERMIT_BASE_SPECIAL));
    CHECK_EQ(Shaman::AssistGuardianPermit(false, fire, fire), int(PERMIT_BASE_NO));
    CHECK_EQ(Shaman::AssistGuardianPermit(true, earth, fire), int(PERMIT_BASE_NO));
    CHECK_EQ(Shaman::AssistGuardianPermit(true, fire, earth), int(PERMIT_BASE_NO));
    CHECK_EQ(Shaman::AssistGuardianPermit(true, 0, fire), int(PERMIT_BASE_NO));
    CHECK_EQ(fire, uint32(15438));
    CHECK_EQ(Shaman::FIRE_ELEMENTAL_TOTEM_ENTRY, uint32(15439));
}

TEST(ShamanFireElemental_TheNumbersAreTheOwnersSnapshotThroughTheRulings)
{
    // An owner of 1,000 stamina, 500 intellect and 3,000 fire spell power: health 4,643 + 7.5 x 1,000, mana 8,508 + 4.5 x
    // 500, the weapon 427 to 461 at 2.0 s, bonus damage 55 percent of 3,000, no attack power.
    Shaman::GuardianNumbers const numbers = Shaman::FireElementalNumbers(1000, 500, 3000);
    CHECK_EQ(numbers.health, uint32(12143));
    CHECK_EQ(numbers.mana, uint32(10758));
    CHECK_EQ(numbers.weaponMin, 427.0f);
    CHECK_EQ(numbers.weaponMax, 461.0f);
    CHECK_EQ(numbers.swingMs, uint32(2000));
    CHECK_EQ(numbers.bonusDamage, int32(1650));
    CHECK_EQ(numbers.attackPower, int32(0));

    // Each number follows its owner's own: the next point of stamina is 7.5 health (truncated), of intellect 4.5 mana, of
    // spell power 0.55 (truncated).
    CHECK_EQ(Shaman::FireElementalNumbers(1001, 500, 3000).health, uint32(12150));
    CHECK_EQ(Shaman::FireElementalNumbers(1002, 500, 3000).health, uint32(12158));
    CHECK_EQ(Shaman::FireElementalNumbers(1000, 501, 3000).mana, uint32(10762));
    CHECK_EQ(Shaman::FireElementalNumbers(1000, 502, 3000).mana, uint32(10767));
    CHECK_EQ(Shaman::FireElementalNumbers(1000, 500, 3001).bonusDamage, int32(1650));
    CHECK_EQ(Shaman::FireElementalNumbers(1000, 500, 3002).bonusDamage, int32(1651));
    // The weapon takes nothing of the owner.
    CHECK_EQ(Shaman::FireElementalNumbers(0, 0, 0).weaponMin, 427.0f);
    CHECK_EQ(Shaman::FireElementalNumbers(90000, 90000, 90000).weaponMax, 461.0f);

    // An owner with nothing: the base alone, and bonus damage of none; a negative stat or spell power counts as none.
    Shaman::GuardianNumbers const bare = Shaman::FireElementalNumbers(0, 0, 0);
    CHECK_EQ(bare.health, uint32(4643));
    CHECK_EQ(bare.mana, uint32(8508));
    CHECK_EQ(bare.bonusDamage, int32(0));
    Shaman::GuardianNumbers const negative = Shaman::FireElementalNumbers(-5, -9, -400);
    CHECK_EQ(negative.health, uint32(4643));
    CHECK_EQ(negative.mana, uint32(8508));
    CHECK_EQ(negative.bonusDamage, int32(0));

    // A great spell power does not overflow the share.
    CHECK_EQ(Shaman::FireElementalNumbers(0, 0, 2000000000).bonusDamage, int32(1100000000));
}

TEST(ShamanFireElemental_ASwingTakesAFourteenthOfTheAttackPowerForEachSecond)
{
    // No attack power: the weapon alone, at any swing time.
    CHECK_EQ(Shaman::SwingDamage(427.0f, 0, 2000), 427.0f);
    CHECK_EQ(Shaman::SwingDamage(427.0f, -50, 2000), 427.0f);
    // 1,400 attack power at 2.0 s: 1,400 / 14 x 2.
    CHECK_EQ(Shaman::SwingDamage(100.0f, 1400, 2000), 300.0f);
    CHECK_EQ(Shaman::SwingDamage(100.0f, 1400, 1000), 200.0f);
    CHECK_EQ(Shaman::SwingDamage(100.0f, 1400, 0), 100.0f);
}

TEST(ShamanFireElemental_TheElementalStaysWhileItsOwnTotemStandsInTheSlot)
{
    uint32 const own = Shaman::FIRE_ELEMENTAL_TOTEM_ENTRY;
    // Its own totem in the slot: it stays.
    CHECK(Shaman::ElementalStays(own, own));
    // No totem in the slot (the totem ended: its time, Totemic Recall, another summon of the owner's): it leaves.
    CHECK(!Shaman::ElementalStays(0, own));
    // A totem of another entry in the slot (the owner put another fire totem down): it leaves. Searing Totem (2523), Magma
    // Totem (5929), Flametongue Totem (5950) and the earth elemental's totem (15430) are not its own.
    for (uint32 other : { 2523u, 5929u, 5950u, 15430u, 15440u })
    {
        CHECK(!Shaman::ElementalStays(other, own));
    }
    // A guardian that names no totem (entry 0) and finds none does not "stay" through two zeros.
    CHECK(!Shaman::ElementalStays(0, 0));
}

TEST(ShamanFireElemental_TheElementalTakesItsOwnersVictimOnlyWhenItHasNone)
{
    CHECK(Shaman::AssistTakesOwnersVictim(false, true));
    CHECK(!Shaman::AssistTakesOwnersVictim(true, true));
    CHECK(!Shaman::AssistTakesOwnersVictim(false, false));
    CHECK(!Shaman::AssistTakesOwnersVictim(true, false));
}

TEST(ShamanFireElemental_ACadenceIsReadyFromTheStartAndAPeriodAfterACast)
{
    Shaman::Cadence blast(Shaman::FIRE_ELEMENTAL_BLAST_MS);
    CHECK_EQ(blast.PeriodMs(), uint32(6000));
    CHECK(blast.Ready());
    CHECK_EQ(blast.LeftMs(), uint32(0));

    // A cast restarts it: not ready until six seconds have passed, in updates of any length.
    blast.Restart();
    CHECK(!blast.Ready());
    CHECK_EQ(blast.LeftMs(), uint32(6000));
    blast.Tick(100);
    CHECK_EQ(blast.LeftMs(), uint32(5900));
    blast.Tick(5899);
    CHECK_EQ(blast.LeftMs(), uint32(1));
    CHECK(!blast.Ready());
    blast.Tick(1);
    CHECK(blast.Ready());

    // A tick past the end holds at ready, and a ready spell stays ready as time passes.
    blast.Tick(50000);
    CHECK(blast.Ready());
    CHECK_EQ(blast.LeftMs(), uint32(0));

    // Restarted again after being ready for a while: a whole period again, not the rest of the last.
    blast.Restart();
    CHECK_EQ(blast.LeftMs(), uint32(6000));

    // Each spell's own period: Fire Blast 6 s, Fire Nova 30 s, Fire Shield 3 s.
    CHECK_EQ(Shaman::FIRE_ELEMENTAL_BLAST_MS, uint32(6000));
    CHECK_EQ(Shaman::FIRE_ELEMENTAL_NOVA_MS, uint32(30000));
    CHECK_EQ(Shaman::FIRE_ELEMENTAL_SHIELD_MS, uint32(3000));
    Shaman::Cadence nova(Shaman::FIRE_ELEMENTAL_NOVA_MS);
    nova.Restart();
    nova.Tick(29999);
    CHECK(!nova.Ready());
    nova.Tick(1);
    CHECK(nova.Ready());
    Shaman::Cadence shield(Shaman::FIRE_ELEMENTAL_SHIELD_MS);
    shield.Restart();
    shield.Tick(2999);
    CHECK(!shield.Ready());
    shield.Tick(1);
    CHECK(shield.Ready());
}

TEST(ShamanFireElemental_EachSpellStartsWhenItIsDueItsConditionHoldsAndTheElementalCastsNothing)
{
    // casting, the condition (victim in range and sight; an enemy within 10 yards; in combat), ready.
    CHECK(Shaman::CastsFireBlast(false, true, true));
    CHECK(!Shaman::CastsFireBlast(true, true, true));
    CHECK(!Shaman::CastsFireBlast(false, false, true));
    CHECK(!Shaman::CastsFireBlast(false, true, false));

    CHECK(Shaman::CastsFireNova(false, true, true));
    CHECK(!Shaman::CastsFireNova(true, true, true));
    CHECK(!Shaman::CastsFireNova(false, false, true));
    CHECK(!Shaman::CastsFireNova(false, true, false));

    CHECK(Shaman::CastsFireShield(false, true, true));
    CHECK(!Shaman::CastsFireShield(true, true, true));
    CHECK(!Shaman::CastsFireShield(false, false, true));
    CHECK(!Shaman::CastsFireShield(false, true, false));

    // The client's ranges: Fire Blast reaches 20 yards, Fire Nova burns 10.
    CHECK_EQ(Shaman::FIRE_ELEMENTAL_BLAST_RANGE, 20.0f);
    CHECK_EQ(Shaman::FIRE_ELEMENTAL_NOVA_RADIUS, 10.0f);
    CHECK_EQ(Shaman::FIRE_ELEMENTAL_BLAST, uint32(57984));
    CHECK_EQ(Shaman::FIRE_ELEMENTAL_NOVA, uint32(12470));
    CHECK_EQ(Shaman::FIRE_ELEMENTAL_SHIELD, uint32(13376));
}
