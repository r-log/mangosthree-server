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

#include "support/TestHarness.h"

#include "Auth/BigNumber.h"
#include "entities/creature/Creature.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/Player.h"
#include "session/WorldSession.h"
#include "data/stores/ServerSpellStore.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/tables/SummonPetTables.h"
#include "entities/unit/UnitDefines.h"

#include <algorithm>
#include <cstddef>
#include <vector>

TEST(SpellTables_TheShadowfiendTheRuneWeaponTheBloodwormAndTheRetributionGuardianAssist)
{
    // The Shadowfiend's summon, Dancing Rune Weapon, the bloodworm's summon and the Retribution form of Guardian of
    // Ancient Kings.
    for (uint32 spellId : { 34433u, 49028u, 50452u, 86698u })
    {
        CHECK(Spells::SummonedPetAssists(spellId));
    }

    // The other pets' summons keep Defensive: the water elemental (31687), the warlock's imp (688), voidwalker (697),
    // succubus (712), felhunter (691) and felguard (30146), Inferno (1122), and the other two forms of Guardian of
    // Ancient Kings (Protection's 86659, Holy's 86669), Guardian of Ancient Kings itself (86150) and an id no table
    // holds.
    for (uint32 spellId : { 31687u, 688u, 697u, 712u, 691u, 30146u, 1122u, 86659u, 86669u, 86150u, 12345u, 0u })
    {
        CHECK(!Spells::SummonedPetAssists(spellId));
    }

    // The table holds exactly its four rows.
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::SummonedPetAssists(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(4));
}

TEST(SpellTables_TheThreeFormsOfGuardianOfAncientKingsSummonInFrontOfTheirCaster)
{
    // Protection's, Holy's and Retribution's forms, which the dispatch of Guardian of Ancient Kings casts at the
    // paladin.
    for (uint32 spellId : { 86659u, 86669u, 86698u })
    {
        CHECK(Spells::SummonsBeforeCaster(spellId));
    }

    // Guardian of Ancient Kings itself (a dummy, not a summon), Dancing Rune Weapon (49028), which keeps its victim
    // first, the Shadowfiend's summon (34433) and an id no table holds are not.
    for (uint32 spellId : { 86150u, 49028u, 34433u, 12345u, 0u })
    {
        CHECK(!Spells::SummonsBeforeCaster(spellId));
    }

    // The table holds exactly its three rows.
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::SummonsBeforeCaster(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(3));
}

TEST(SpellTables_TheHunterWarlockGhoulAndMageScalingPassivesAreTheOnlyPetScalingPassives)
{
    for (uint32 spellId : { 34947u, 34956u, 34957u, 34958u, 61013u, 89953u, 51996u, 54566u, 61697u, 110474u,
                            34902u, 34903u, 34904u, 61017u, 89446u, 89764u })
    {
        CHECK(Spells::PetScalingPassive(spellId));
    }

    // Kindred Spirits (88680), the
    // demons' two shared passives (35695, 35697), Glyph of Voidwalker (56247), the ids beside the ten and an id no
    // table holds are none.
    for (uint32 spellId : { 88680u, 35695u, 35697u, 56247u, 34901u, 34905u, 34946u, 34948u, 34955u, 34959u,
                            61012u, 61014u, 61018u, 89445u, 89952u, 89954u, 51995u, 54567u, 61696u, 110473u, 12345u,
                            0u })
    {
        CHECK(!Spells::PetScalingPassive(spellId));
    }

    // The table holds exactly its sixteen rows.
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::PetScalingPassive(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(16));
}

TEST(SpellTables_TheFifteenPassivesAHuntersModifiersFillAreTheOnlyOnesTheTableNames)
{
    // The Tamed Pet Passives 01 to 14 but 00, and Kindred Spirits' passive.
    for (uint32 spellId : { 8875u, 19580u, 19581u, 19582u, 19589u, 19591u, 20784u, 34666u, 34667u, 34675u, 55566u,
                            83408u, 83727u, 88680u, 94003u })
    {
        CHECK(Spells::HunterModifiedPassive(spellId));
    }

    // 20782 has amounts of its own, 17208 is a family's passive, the demons' Tamed Pet Passives and the scaling
    // passives are other tables'.
    for (uint32 spellId : { 20782u, 17208u, 18727u, 34902u, 88679u, 12345u, 0u })
    {
        CHECK(!Spells::HunterModifiedPassive(spellId));
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::HunterModifiedPassive(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(16));
}

TEST(SpellTables_TheFiveTamedPetPassivesOfTheDemonsAreTheOnlyDemonMasteryPassives)
{
    // The Voidwalker's 18727, the Imp's 18728, the Succubus' 18729, the Felhunter's 18730 and the Felguard's 30147.
    for (uint32 spellId : { 18727u, 18728u, 18729u, 18730u, 30147u })
    {
        CHECK(Spells::DemonMasteryPassive(spellId));
    }

    // The guardians' Tamed Pet Passives (96100, 96101: a guardian keeps the amount it was cast with), the Felguard's other
    // family passives (30148, 30149), the two passives every demon shares (35695, 35697), the six scaling passives
    // (34947, 89953), Master Demonologist (77219), Summon Felguard (30146), the ids beside the five and an id no table
    // holds are none.
    for (uint32 spellId : { 96100u, 96101u, 30148u, 30149u, 35695u, 35697u, 34947u, 89953u, 77219u, 30146u, 18726u,
                            18731u, 30145u, 30150u, 12345u, 0u })
    {
        CHECK(!Spells::DemonMasteryPassive(spellId));
    }

    // The table holds exactly its five rows.
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::DemonMasteryPassive(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(5));
}

TEST(SpellTables_TheTenPetSpellsAreTheOnlyOnesThatStartOnAutocast)
{
    // Shadow Bite 54049, Spell Lock 19647, Torment 3716, Blood Pact 6307, Fel Intelligence 54424 and the Felguard's
    // Legion Strike 30213, the death knight ghoul's Claw 47468, and a hunter pet's Claw 16827, Bite 17253 and
    // Smack 49966.
    for (uint32 spellId : { 3716u, 6307u, 16827u, 17253u, 19647u, 30213u, 47468u, 49966u, 54049u, 54424u })
    {
        CHECK(Spells::PetSpellStartsOnAutocast(spellId));
    }

    // Devour Magic (19505) and its heal (19658) stay off, as do the other demons' spells (Firebolt 3110, Lash of Pain
    // 7814, Seduction 6358, Sacrifice 7812, Suffering 17735), the Felguard's other spells (Pursuit 30151, Axe Toss
    // 89766, Felstorm 89751), a hunter pet's Growl (2649), the Water Elemental's Waterbolt (31707), ids beside the
    // table's and one no table holds.
    for (uint32 spellId : { 19505u, 19658u, 3110u, 7814u, 6358u, 7812u, 17735u, 30151u, 89766u, 89751u, 2649u, 31707u,
                            3715u, 3717u, 6306u, 6308u, 19646u, 19648u, 30212u, 30214u, 47467u, 47469u,
                            54048u, 54050u, 54423u, 54425u, 12345u, 0u })
    {
        CHECK(!Spells::PetSpellStartsOnAutocast(spellId));
    }

    // The table holds exactly its ten rows.
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 100000; ++spellId)
    {
        if (Spells::PetSpellStartsOnAutocast(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(10));
}

TEST(SpellTables_EnslaveDemonIsTheOnlyCharmWhoseCreatureRunsThePetBarsAI)
{
    // Enslave Demon 1098.
    CHECK(Spells::CharmRunsPetAI(1098));

    // Mind Control 605 and 21835 (the charm of scenario 938) keep the creature's own AI, as do the
    // warlock's Seduction 6358 and Fear 5782, the ids beside 1098 and ids no table holds.
    for (uint32 spellId : { 605u, 21835u, 6358u, 5782u, 1097u, 1099u, 12345u, 0u })
    {
        CHECK(!Spells::CharmRunsPetAI(spellId));
    }

    // The table holds exactly its one row.
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 100000; ++spellId)
    {
        if (Spells::CharmRunsPetAI(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(1));

    // The table by index: its one charm, then none; and each one it lists runs the pet bar's AI.
    CHECK_EQ(Spells::PetBarCharmAt(0), uint32(1098));
    CHECK_EQ(Spells::PetBarCharmAt(1), uint32(0));
    CHECK_EQ(Spells::PetBarCharmAt(100), uint32(0));
    CHECK(Spells::CharmRunsPetAI(Spells::PetBarCharmAt(0)));
}

TEST(SpellTables_AFamilyLearnsASkillLineSpellWithTheFourPassiveBitsOrANamedScalingPassive)
{
    uint32 const ability = 0x10;
    uint32 const passive = 0x40;
    uint32 const unk7 = 0x80;
    uint32 const unk8 = 0x100;
    uint32 const all = ability | passive | unk7 | unk8;

    // The family passives as they are today: the four bits, whatever else the attributes hold, whichever the spell.
    CHECK(Spells::LearnedAsFamilyPassive(all, 12345));
    CHECK(Spells::LearnedAsFamilyPassive(all | 0x10000000, 12345));
    CHECK(Spells::LearnedAsFamilyPassive(all, 34902));

    // A spell short of any one bit is no passive of a family: a family's own actives (no passive bit), a spell with
    // three of the four, and the mage's scaling passive and Kindred Spirits, which the scaling table does not name.
    CHECK(!Spells::LearnedAsFamilyPassive(0, 12345));
    CHECK(!Spells::LearnedAsFamilyPassive(all & ~ability, 12345));
    CHECK(!Spells::LearnedAsFamilyPassive(all & ~passive, 12345));
    CHECK(!Spells::LearnedAsFamilyPassive(all & ~unk7, 12345));
    CHECK(!Spells::LearnedAsFamilyPassive(all & ~unk8, 12345));
    CHECK(!Spells::LearnedAsFamilyPassive(0x1c0, 89764));
    CHECK(!Spells::LearnedAsFamilyPassive(0x1c0, 88680));

    // The six warlock scaling passives, whose attributes in the client's data are 0x140 (34947) and 0x1c0 (the other
    // five), lack the ability bit: the table names them, and takes no other spell of the same attributes.
    for (uint32 spellId : { 34947u, 34956u, 34957u, 34958u, 61013u, 89953u })
    {
        CHECK(Spells::LearnedAsFamilyPassive(spellId == 34947u ? 0x140 : 0x1c0, spellId));
    }

    // The death knight ghoul's four, by the same table.
    for (uint32 spellId : { 51996u, 54566u, 61697u, 110474u })
    {
        CHECK(Spells::LearnedAsFamilyPassive(0x1c0, spellId));
    }

    // The hunter pet's five.
    for (uint32 spellId : { 34902u, 34903u, 34904u, 61017u, 89446u, 89764u })
    {
        CHECK(Spells::LearnedAsFamilyPassive(0x1c0, spellId));
    }
}

TEST(SpellTables_TheGhoulsEightStrikesAreNotItsSpellsToLearn)
{
    for (uint32 spellId : { 91776u, 91778u, 91797u, 91800u, 91802u, 91809u, 91837u, 91838u })
    {
        CHECK(Spells::GhoulStrike(spellId));
    }
    // The abilities that cast them, the ghoul's scaling passive and the ids beside the rows.
    for (uint32 spellId : { 47468u, 47481u, 47482u, 47484u, 54566u, 91775u, 91777u, 91839u, 0u })
    {
        CHECK(!Spells::GhoulStrike(spellId));
    }
}

TEST(SpellTables_AGuardianStartsOnTheStanceOfItsSummonAndAssistsByDefault)
{
    for (uint32 spellId : { 32982u, 33663u, 57879u })
    {
        CHECK_EQ(uint32(Spells::GuardianSummonStance(spellId)), uint32(REACT_AGGRESSIVE));
    }
    for (uint32 spellId : { 1122u, 60478u })
    {
        CHECK_EQ(uint32(Spells::GuardianSummonStance(spellId)), uint32(REACT_DEFENSIVE));
    }
    for (uint32 spellId : { 86659u, 86669u })
    {
        CHECK_EQ(uint32(Spells::GuardianSummonStance(spellId)), uint32(REACT_PASSIVE));
    }
    // Force of Nature, Raise Dead, Gargoyle, Feral Spirit, the rune weapon and an id no table holds
    for (uint32 spellId : { 33831u, 46585u, 49206u, 51533u, 49028u, 12345u })
    {
        CHECK_EQ(uint32(Spells::GuardianSummonStance(spellId)), uint32(REACT_ASSIST));
    }

    CHECK(Spells::StaysOnItsTarget(34433));
    CHECK(Spells::StaysOnItsTarget(49206));
    CHECK(!Spells::StaysOnItsTarget(51533));
}
