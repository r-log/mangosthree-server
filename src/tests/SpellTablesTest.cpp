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

#include "TestHarness.h"

#include "Auth/BigNumber.h"
#include "entities/Creature.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/Player.h"
#include "session/WorldSession.h"
#include "data/ServerSpellStore.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "spells/data/SpellTables.h"

#include <algorithm>
#include <cstddef>
#include <vector>

TEST(SpellTables_TheGooberSpellsAnswerTheirReplacementsAndAnyOtherIdItself)
{
    CHECK_EQ(GetGooberCastSpell(34448), uint32(26566));
    CHECK_EQ(GetGooberCastSpell(34452), uint32(26572));
    CHECK_EQ(GetGooberCastSpell(37639), uint32(36326));
    CHECK_EQ(GetGooberCastSpell(45367), uint32(45371));
    CHECK_EQ(GetGooberCastSpell(45370), uint32(45368));
    CHECK_EQ(GetGooberCastSpell(12345), uint32(12345));
    CHECK_EQ(GetGooberCastSpell(0), uint32(0));
}

TEST(SpellTables_FerociousInspirationAnswersItsPetAuraAndNothingElse)
{
    CHECK_EQ(GetFerociousInspirationPetAura(34460), uint32(75447));
    // The two lower ranks are not 4.3.4 spells: no player knows them.
    CHECK_EQ(GetFerociousInspirationPetAura(34455), uint32(0));
    CHECK_EQ(GetFerociousInspirationPetAura(34459), uint32(0));
    CHECK_EQ(GetFerociousInspirationPetAura(12345), uint32(0));
}

TEST(SpellTables_TheTwoCoreHandledMasteryProcsAreTheSetAndNoOther)
{
    for (uint32 spellId : { 76659u, 76669u })
    {
        CHECK(IsCoreHandledMasteryProc(spellId));
    }
    // Strikes of Opportunity (76838) is a warrior script's: its check-proc row decides the events the proc test skips;
    // so is Hand of Light's (76672), whose check-proc row answers true for the hits it procs on
    for (uint32 spellId : { 0u, 76658u, 76671u, 76672u, 77222u, 77223u, 12345u, 76838u })
    {
        CHECK(!IsCoreHandledMasteryProc(spellId));
    }
}

TEST(SpellTables_SoulstoneAnswersItsResurrectionAndNothingElse)
{
    CHECK_EQ(GetSoulstoneResurrectionSpell(20707), uint32(3026));
    // The higher ranks are not 4.3.4 spells: no player carries their aura.
    for (uint32 spellId : { 20762u, 20763u, 20764u, 20765u, 27239u, 47883u, 12345u })
    {
        CHECK_EQ(GetSoulstoneResurrectionSpell(spellId), uint32(0));
    }
}

namespace
{
    // The max-targets switch's labels, grouped by the amount each group set.
    uint32 const MAX_TARGETS_1[] =
    {
        802, 804, 23138, 28560, 30541, 30572, 30769, 30835, 31347, 32312, 33711, 37388, 38794, 39338, 39342, 40834,
        41537, 44869, 45391, 45785, 45863, 45892, 45976, 46372, 47669, 48278, 50742, 50988, 51003, 51146, 52438,
        52449, 53457, 54148, 55479, 56140, 57578, 59870, 62016, 62042, 62166, 62301, 62374, 62488, 62577, 62603,
        62797, 62978, 63018, 63024, 63545, 63744, 63745, 63747, 63795, 63820, 63830, 64218, 64234, 64402, 64425,
        64465, 64543, 64623, 65121, 65301, 65872, 65950, 66001, 66152, 66153, 66332, 66336, 66339, 67077, 67281,
        67282, 67283, 67296, 67297, 67298, 68912, 68950, 68987, 69048, 69057, 72088, 73142, 73144, 69140, 69674,
        70450, 70837, 70882, 70920, 71224, 71445, 71471, 71837, 71861, 72091, 72254, 73022, 73023
    };
    uint32 const MAX_TARGETS_2[] =
    {
        10258, 28542, 62476, 63802, 66013, 67755, 67756, 68509, 69055, 69278, 70341, 71336, 71390
    };
    uint32 const MAX_TARGETS_2_TO_3[] =
    {
        61916
    };
    uint32 const MAX_TARGETS_3[] =
    {
        28796, 29213, 30004, 31298, 39341, 39344, 39992, 40869, 41303, 41376, 51904, 54522, 60936, 61693, 62477,
        63981, 64598, 64620, 70814, 72095, 72089, 70826, 73143, 73145
    };
    uint32 const MAX_TARGETS_3_TO_5[] =
    {
        46771
    };
    uint32 const MAX_TARGETS_3_TO_6[] =
    {
        63482
    };
    uint32 const MAX_TARGETS_4[] =
    {
        37676, 38028, 46650, 67757, 71221
    };
    uint32 const MAX_TARGETS_5[] =
    {
        30843, 40243, 42005, 45641, 55665, 58917, 64604, 67076, 67078, 67700, 68510
    };
    uint32 const MAX_TARGETS_7[] =
    {
        61694
    };
    uint32 const MAX_TARGETS_8[] =
    {
        38054
    };
    uint32 const MAX_TARGETS_10[] =
    {
        54098, 54835
    };
    uint32 const MAX_TARGETS_15[] =
    {
        25991
    };
}

TEST(SpellTables_EveryMaxTargetsRowAnswersWhatItsSwitchGroupSet)
{
    for (uint32 spellId : MAX_TARGETS_1)
    {
        SpellMaxTargetsRange const* range = FindSpellMaxTargets(spellId);
        REQUIRE(range != NULL);
        CHECK_EQ(range->lo, uint32(1));
        CHECK_EQ(range->hi, uint32(1));
    }
    for (uint32 spellId : MAX_TARGETS_2)
    {
        SpellMaxTargetsRange const* range = FindSpellMaxTargets(spellId);
        REQUIRE(range != NULL);
        CHECK_EQ(range->lo, uint32(2));
        CHECK_EQ(range->hi, uint32(2));
    }
    for (uint32 spellId : MAX_TARGETS_2_TO_3)
    {
        SpellMaxTargetsRange const* range = FindSpellMaxTargets(spellId);
        REQUIRE(range != NULL);
        CHECK_EQ(range->lo, uint32(2));
        CHECK_EQ(range->hi, uint32(3));
    }
    for (uint32 spellId : MAX_TARGETS_3)
    {
        SpellMaxTargetsRange const* range = FindSpellMaxTargets(spellId);
        REQUIRE(range != NULL);
        CHECK_EQ(range->lo, uint32(3));
        CHECK_EQ(range->hi, uint32(3));
    }
    for (uint32 spellId : MAX_TARGETS_3_TO_5)
    {
        SpellMaxTargetsRange const* range = FindSpellMaxTargets(spellId);
        REQUIRE(range != NULL);
        CHECK_EQ(range->lo, uint32(3));
        CHECK_EQ(range->hi, uint32(5));
    }
    for (uint32 spellId : MAX_TARGETS_3_TO_6)
    {
        SpellMaxTargetsRange const* range = FindSpellMaxTargets(spellId);
        REQUIRE(range != NULL);
        CHECK_EQ(range->lo, uint32(3));
        CHECK_EQ(range->hi, uint32(6));
    }
    for (uint32 spellId : MAX_TARGETS_4)
    {
        SpellMaxTargetsRange const* range = FindSpellMaxTargets(spellId);
        REQUIRE(range != NULL);
        CHECK_EQ(range->lo, uint32(4));
        CHECK_EQ(range->hi, uint32(4));
    }
    for (uint32 spellId : MAX_TARGETS_5)
    {
        SpellMaxTargetsRange const* range = FindSpellMaxTargets(spellId);
        REQUIRE(range != NULL);
        CHECK_EQ(range->lo, uint32(5));
        CHECK_EQ(range->hi, uint32(5));
    }
    for (uint32 spellId : MAX_TARGETS_7)
    {
        SpellMaxTargetsRange const* range = FindSpellMaxTargets(spellId);
        REQUIRE(range != NULL);
        CHECK_EQ(range->lo, uint32(7));
        CHECK_EQ(range->hi, uint32(7));
    }
    for (uint32 spellId : MAX_TARGETS_8)
    {
        SpellMaxTargetsRange const* range = FindSpellMaxTargets(spellId);
        REQUIRE(range != NULL);
        CHECK_EQ(range->lo, uint32(8));
        CHECK_EQ(range->hi, uint32(8));
    }
    for (uint32 spellId : MAX_TARGETS_10)
    {
        SpellMaxTargetsRange const* range = FindSpellMaxTargets(spellId);
        REQUIRE(range != NULL);
        CHECK_EQ(range->lo, uint32(10));
        CHECK_EQ(range->hi, uint32(10));
    }
    for (uint32 spellId : MAX_TARGETS_15)
    {
        SpellMaxTargetsRange const* range = FindSpellMaxTargets(spellId);
        REQUIRE(range != NULL);
        CHECK_EQ(range->lo, uint32(15));
        CHECK_EQ(range->hi, uint32(15));
    }

    // The labels the registry and the family switches hold, and an id no switch held, fix nothing here.
    for (uint32 spellId : { 74452u, 38194u, 12345u, 0u })
    {
        CHECK(FindSpellMaxTargets(spellId) == NULL);
    }
}

TEST(SpellTables_TheFixedRadiiAreTheSwitchesLabelsAndNoOthers)
{
    uint32 const instanceVisibility[] =
    {
        69057, 70826, 72088, 72089, 73142, 73143, 73144, 73145, 72350, 72351, 72706, 72830
    };
    for (uint32 spellId : instanceVisibility)
    {
        CHECK(HasInstanceVisibilityRadius(spellId));
        CHECK(!HasContactRadius(spellId));
    }
    CHECK(HasContactRadius(49376));
    CHECK(!HasInstanceVisibilityRadius(49376));

    // The radius bodies the registry holds, and an id no switch held, take no fixed radius.
    for (uint32 spellId : { 24811u, 28241u, 56438u, 66881u, 12345u })
    {
        CHECK(!HasInstanceVisibilityRadius(spellId));
        CHECK(!HasContactRadius(spellId));
    }
}

TEST(SpellTables_TheFiveFlagSetsHoldTheirSwitchesLiveLabelsAndNoOthers)
{
    for (uint32 spellId : { 17941u, 22008u, 34936u, 47283u, 51124u, 57761u, 64823u })
    {
        CHECK(IsOneChargeModifierAura(spellId));
    }
    for (uint32 spellId : { 60430u, 64193u, 65737u })
    {
        CHECK(IsHealthToMaxAura(spellId));
    }
    for (uint32 spellId : { 24575u, 24659u, 24662u, 26464u, 62519u, 63050u, 64455u, 65294u, 71564u })
    {
        CHECK(IsMaxStackAtCreateAura(spellId));
    }
    for (uint32 spellId : { 45284u, 45297u, 77451u, 88148u })
    {
        CHECK(IsOverloadIgnoringCastTime(spellId));
    }
    for (uint32 spellId : { 36573u, 42316u, 42385u })
    {
        CHECK(MayTargetTaxiFlyer(spellId));
    }

    // The switches' ids that are not 4.3.4 spells are in no set, and neither is an id no switch held. Hot Streak's
    // buff (48108) is in none: in 4.3.4 it holds no modifier effect and no charge. Nor is 54741, a Firestarter buff
    // that no 4.3.4 talent or spell casts.
    for (uint32 spellId : { 31834u, 34754u, 44401u, 48108u, 54741u, 12345u })
    {
        CHECK(!IsOneChargeModifierAura(spellId));
    }
    for (uint32 spellId : { 34027u, 55166u, 58914u, 74396u, 12345u })
    {
        CHECK(!IsMaxStackAtCreateAura(spellId));
    }
    for (uint32 spellId : { 45286u, 45296u, 49239u, 49240u, 45298u, 45302u, 49268u, 49269u, 2120u, 12345u })
    {
        CHECK(!IsOverloadIgnoringCastTime(spellId));
    }
    CHECK(!IsHealthToMaxAura(12345));
    CHECK(!MayTargetTaxiFlyer(12345));
}

TEST(SpellTables_TheAuraTargetLimitsAreTheTablesRowsAndNoOther)
{
    // Living Bomb: "Limit 3 targets."
    CHECK_EQ(AuraTargetLimit(44457), uint32(3));

    // Its explosion's three is how many enemies the explosion hits, not a limit on the caster's auras; Pyroblast, Focus
    // Magic ("Limit 1 target", a single-target spell) and an id no table holds have none.
    for (uint32 spellId : { 44461u, 11366u, 54646u, 12345u, 0u })
    {
        CHECK_EQ(AuraTargetLimit(spellId), uint32(0));
    }
}

TEST(SpellTables_TheChillsLivingBombsExplosionMoltenArmorsHitTheTwoPriestHitsAndTheWarlocksTicksAreTheTriggeredCastsThatStartProcs)
{
    // Ice Shards' Chilled at both ranks and Piercing Chill's chill, which the talents' auras cast, Living Bomb's
    // explosion, which the bomb's aura casts when it runs out, Molten Armor's hit, Divine Touch's heal, which the
    // talent's aura casts at the target of the priest's Renew, Improved Devouring Plague's hit, which the talent's
    // aura casts at the target of his Devouring Plague, Hellfire's tick (5857) and Rain of Fire's tick (42223), which
    // the channels' auras cast at each unit around the warlock or in the fire, and Seed of Corruption's detonation
    // (27285), and the shaman's Lightning Bolt and Chain Lightning overload copies (45284, 45297), which the Mastery
    // aura casts, the warrior's Bladestorm whirlwind (50622), which Bladestorm's aura casts each second at his own
    // place, and his Opportunity Strike (76858), which Strikes of Opportunity's aura casts and the retail sniff shows
    // starting Sudden Death
    for (uint32 spellId : { 12484u, 12485u, 83154u, 44461u, 34913u, 63544u, 63675u, 5857u, 42223u, 27285u, 45284u, 45297u,
                            50622u, 76858u })
    {
        CHECK(TriggeredCastStartsProcs(spellId));
    }

    // Frost Armor's Chilled, which shares Ice Shards' Chilled's class bit, Shattered Barrier's freeze, Living Bomb
    // itself, Ignite's DoT, Fire Power's explosion, Flame Orb's hit, Lava Burst's overload copy (77451) and an id no table
    // holds do not; nor do Bladestorm itself (46924), Whirlwind (1680) and the off-hand's whirlwinds (44949, 95738), which
    // a cast of the warrior's own starts procs of without a row
    for (uint32 spellId : { 7321u, 83073u, 44457u, 12654u, 83619u, 82739u, 30482u, 12345u, 0u, 77451u, 46924u, 1680u,
                            44949u, 95738u })
    {
        CHECK(!TriggeredCastStartsProcs(spellId));
    }

    // Divine Touch's talent ranks (63534, 63542) and Renew (139) do not, nor do Improved Devouring Plague's ranks (63625,
    // 63626) and the plague (2944)
    for (uint32 spellId : { 63534u, 63542u, 139u, 63625u, 63626u, 2944u })
    {
        CHECK(!TriggeredCastStartsProcs(spellId));
    }

    // The channels of Rain of Fire (5740) and Hellfire (1949, and its Destruction copy 85403), which the warlock casts
    // himself, and the Seed (27243, 32865) do not; nor do the other family spells the old mask of the warlock's case
    // caught: the creatures' Hellfire Effect (30860), Void Drain (33915) and Immolation (98598)
    for (uint32 spellId : { 5740u, 1949u, 85403u, 27243u, 32865u, 30860u, 33915u, 98598u })
    {
        CHECK(!TriggeredCastStartsProcs(spellId));
    }

    // The table holds exactly its fourteen rows
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (TriggeredCastStartsProcs(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(14));
}

TEST(SpellTables_TheMagesPriestsAndPaladinsTriggeredCastsStartProcsWhenAnAuraOrAnItemCastsThem)
{
    // Arcane Missiles' and Blizzard's ids (the old mask 0x200080), Clearcasting's triggers and the family's other spells
    // of that mask (0x200000000 or the third word 0x8) and Replenish Mana (0x10000000000), each rank
    const uint32 blizzards[] = { 10, 7268, 27618, 30539, 30744, 31751, 32224, 32366, 36119, 37014, 37063, 39893, 42208, 44178,
                                 46195, 97069, 105040 };
    const uint32 clearcastings[] = { 130, 133, 543, 1459, 1463, 11129, 11366, 11426, 12042, 12043, 12051, 12472, 12536, 12654,
                                     31643, 32612, 36032, 44413, 44457, 44544, 44614, 45438, 46989, 47000, 54646, 54648,
                                     57529, 57531, 57761, 69608, 71023, 73910, 76027, 79057, 79058, 79579, 82886, 83853,
                                     87098, 92315, 95917, 96243, 98864, 107082 };
    const uint32 replenishes[] = { 5405, 10052, 10057, 10058, 27103, 42987, 42988, 54408 };
    for (uint32 spellId : blizzards)
    {
        CHECK(Spells::TriggeredOrItemCastStartsProcs(spellId));
    }
    for (uint32 spellId : clearcastings)
    {
        CHECK(Spells::TriggeredOrItemCastStartsProcs(spellId));
    }
    for (uint32 spellId : replenishes)
    {
        CHECK(Spells::TriggeredOrItemCastStartsProcs(spellId));
    }

    // The priest's: Mind Flay, Pain and Suffering, Penance's bolts, Holy Word: Serenity and the creatures' Mind Flays,
    // Mind Sears and beams the masks 0x1800000800000 and the third word 0x40 matched (139 ids; not the Mind Sear
    // tick 49821)
    const uint32 PRIEST_TRIGGERED[] = { 15407, 16568, 17165, 22203, 22205, 22313, 22800, 22802, 23642, 23953,
                                        26044, 26143, 27286, 27640, 28309, 28310, 28516, 29420, 29570, 31806,
                                        31902, 32000, 32024, 32417, 32445, 32638, 32862, 32930, 33628, 34209,
                                        34211, 34212, 34223, 34224, 34225, 34226, 34227, 34228, 34303, 34373,
                                        34374, 34375, 34376, 34380, 34381, 34398, 34399, 34401, 34402, 34403,
                                        34404, 34430, 35424, 35427, 35460, 35493, 35507, 35839, 35919, 35960,
                                        35961, 35962, 36000, 36314, 36384, 36415, 36416, 36417, 36447, 36452,
                                        36457, 36458, 36475, 36508, 36580, 36692, 36859, 36924, 36927, 36929,
                                        37199, 37216, 37276, 37330, 37372, 37621, 37654, 37986, 38015, 38034,
                                        38243, 38444, 38482, 38632, 38821, 38822, 38880, 38985, 38987, 38988,
                                        38989, 38990, 39017, 39021, 39538, 40225, 40842, 40954, 41264, 42396,
                                        43512, 47581, 47666, 47750, 47757, 52292, 52778, 53638, 57941, 59166,
                                        59367, 59974, 60181, 60472, 61978, 61998, 74402, 78751, 79094, 79541,
                                        79711, 80819, 82664, 83657, 86572, 88684, 89032, 91134, 103024};
    for (uint32 spellId : PRIEST_TRIGGERED)
    {
        CHECK(Spells::TriggeredOrItemCastStartsProcs(spellId));
    }

    // Penance itself, Devouring Plague, Shadow Word: Pain, Mind Blast, Shadow Word: Death, Mind Spike and Holy Word:
    // Chastise are of the family but not of the masks
    for (uint32 spellId : { 47540u, 2944u, 589u, 8092u, 32379u, 73510u, 88625u })
    {
        CHECK(!Spells::TriggeredOrItemCastStartsProcs(spellId));
    }

    // Ice Shards' Chilled (12484, 12485) has a table of its own, Molten Armor, Frost's Chilled (7321), Blink, and an id no
    // table holds do not
    for (uint32 spellId : { 12484u, 12485u, 30482u, 7321u, 1953u, 0u, 12345u })
    {
        CHECK(!Spells::TriggeredOrItemCastStartsProcs(spellId));
    }

    // The two tables are distinct: Replenish Mana is cast from a gem, which TriggeredCastStartsProcs does not cover
    CHECK(!TriggeredCastStartsProcs(5405));

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::TriggeredOrItemCastStartsProcs(spellId))
        {
            ++rows;
        }
    }
    // 208 mage, priest and creature rows and the 19 paladin ids (PaladinJudgementTest names them)
    CHECK_EQ(rows, uint32(227));
}

TEST(SpellTables_MoltenArmorsHitAndTheChillsStartOnlyTheProcsOfAurasThatCanProcFromProcs)
{
    // Molten Armor's hit, Ice Shards' Chilled and Piercing Chill's chill start an aura's procs only when the aura
    // carries the bit, as Fingers of Frost (44543, Ex3 0x04000000) does; no other cast is held back
    for (uint32 spellId : { 34913u, 12484u, 12485u, 83154u })
    {
        CHECK(TriggeredCastStartsProcsOf(spellId, SPELL_ATTR_EX3_CAN_PROC_FROM_PROCS));
        CHECK(TriggeredCastStartsProcsOf(spellId, SPELL_ATTR_EX3_CAN_PROC_FROM_PROCS | 0x1));
        CHECK(!TriggeredCastStartsProcsOf(spellId, 0));
        CHECK(!TriggeredCastStartsProcsOf(spellId, ~uint32(SPELL_ATTR_EX3_CAN_PROC_FROM_PROCS)));
    }
    CHECK_EQ(uint32(SPELL_ATTR_EX3_CAN_PROC_FROM_PROCS), uint32(0x04000000));
    CHECK(TriggeredCastStartsProcsOf(83154, 0x04000000));
    // Brain Freeze's Ex3 (44546: 0x04080000) holds the bit too
    CHECK(TriggeredCastStartsProcsOf(12485, 0x04080000));
    for (uint32 spellId : { 44461u, 63544u, 63675u, 5857u, 42223u, 27285u, 7321u, 83073u, 82739u, 30482u, 12345u, 0u })
    {
        CHECK(TriggeredCastStartsProcsOf(spellId, 0));
        CHECK(TriggeredCastStartsProcsOf(spellId, SPELL_ATTR_EX3_CAN_PROC_FROM_PROCS));
    }
}

TEST(SpellTables_DamageOfAReactiveDamageProcDoesNotBreakAuras)
{
    CHECK(!DamageBreaksAuras(SPELL_ATTR_EX4_REACTIVE_DAMAGE_PROC));
    CHECK(!DamageBreaksAuras(0xc080));
    CHECK(DamageBreaksAuras(0));
    CHECK(DamageBreaksAuras(0x8080));
    CHECK(DamageBreaksAuras(~uint32(SPELL_ATTR_EX4_REACTIVE_DAMAGE_PROC)));
}

namespace
{
    // the aura interrupt flags of Polymorph (118), Wyvern Sting (19386) and Ring of Frost (82691), SpellInterrupts.dbc
    const uint32 kPolymorphFlags = 0x08080000;
    const uint32 kWyvernStingFlags = 0x00480002;
    const uint32 kRingOfFrostFlags = 0x08480000;
    // the Ex4 attributes of Molten Armor's hit (34913), Spell.dbc
    const uint32 kMoltenArmorHitEx4 = 0xc080;
}

TEST(SpellTables_PolymorphBreaksOnAnyDamageThatGetsThrough)
{
    // a direct hit or a periodic tick that deals damage
    CHECK(BreaksOnDamageProc(1, true, 0, false, 0, kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));
    CHECK(BreaksOnDamageProc(355, true, 0, false, 0, kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));

    // a hit whose Ex4 attributes hold bits other than SPELL_ATTR_EX4_REACTIVE_DAMAGE_PROC
    CHECK(BreaksOnDamageProc(355, true, 0, false, 0x8080, kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));

    // a hit the absorbs take whole, or one that deals nothing
    CHECK(!BreaksOnDamageProc(0, true, 0, false, 0, kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));
    CHECK(!BreaksOnDamageProc(0, false, 0, false, 0, kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));

    // a heal is not damage taken, whatever its amount
    CHECK(!BreaksOnDamageProc(5000, false, 0, false, 0, kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));

    // Molten Armor's hit and any other reactive damage proc
    CHECK(!BreaksOnDamageProc(244, true, 0, false, kMoltenArmorHitEx4, kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));
    CHECK(!BreaksOnDamageProc(244, true, 0, false, SPELL_ATTR_EX4_REACTIVE_DAMAGE_PROC, kPolymorphFlags,
                              SPELL_AURA_MOD_CONFUSE));

    // the aura's own spell
    CHECK(!BreaksOnDamageProc(500, true, 0, true, 0, kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));
}

TEST(SpellTables_AConfuseWithChargesKeepsItsChargeModel)
{
    // Dragon's Breath (one charge): the charge goes on the hit, not this rule
    CHECK(!BreaksOnDamageProc(500, true, 1, false, 0, 0, SPELL_AURA_MOD_CONFUSE));
    CHECK(!BreaksOnDamageProc(500, true, 2, false, 0, kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));
}

TEST(SpellTables_AStunBreaksOnDamageOnlyWhenItsInterruptFlagsSaySo)
{
    // Wyvern Sting: "Any damage will cancel the effect"
    CHECK(BreaksOnDamageProc(500, true, 0, false, 0, kWyvernStingFlags, SPELL_AURA_MOD_STUN));
    CHECK(BreaksOnDamageProc(500, true, 0, false, 0, AURA_INTERRUPT_FLAG_DAMAGE, SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnDamageProc(0, true, 0, false, 0, kWyvernStingFlags, SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnDamageProc(500, true, 0, false, kMoltenArmorHitEx4, kWyvernStingFlags, SPELL_AURA_MOD_STUN));

    // Ring of Frost (no AURA_INTERRUPT_FLAG_DAMAGE, no charges: it breaks by a chance, CountsPreventedDamage) and a
    // stun with no flags at all
    CHECK(!BreaksOnDamageProc(500, true, 0, false, 0, kRingOfFrostFlags, SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnDamageProc(500, true, 0, false, 0, 0, SPELL_AURA_MOD_STUN));

    // Gouge and Repentance (one charge) keep their charge
    CHECK(!BreaksOnDamageProc(500, true, 1, false, 0, AURA_INTERRUPT_FLAG_DAMAGE, SPELL_AURA_MOD_STUN));
}

TEST(SpellTables_NoOtherAuraTypeBreaksOnAnyDamage)
{
    // Polymorph's and Hex's transform, Hex's pacify-silence, a fear and a root: none breaks through this rule
    for (uint32 auraType : { uint32(SPELL_AURA_TRANSFORM), uint32(SPELL_AURA_MOD_PACIFY_SILENCE),
                             uint32(SPELL_AURA_MOD_FEAR), uint32(SPELL_AURA_MOD_ROOT), uint32(SPELL_AURA_MOD_PACIFY),
                             uint32(SPELL_AURA_NONE) })
    {
        CHECK(!BreaksOnDamageProc(500, true, 0, false, 0, kPolymorphFlags, auraType));
        CHECK(!BreaksOnDamageProc(500, true, 0, false, 0, kWyvernStingFlags, auraType));
    }
}

namespace
{
    // the aura interrupt flags of Dragon's Breath (31661), Sap (6770), Hammer of Justice (853) and Frost Nova (122),
    // SpellInterrupts.dbc
    const uint32 kDragonsBreathFlags = 0x00480000;
    const uint32 kSapFlags = 0x00480002;
    const uint32 kHammerOfJusticeFlags = 0x00480000;
    const uint32 kFrostNovaFlags = 0x00480000;
}

TEST(SpellTables_AnyDamageBreaksAConfuseAndAStunWhoseFlagsSaySoAtOnce)
{
    // Polymorph's and Dragon's Breath's confuse, whose flags hold no AURA_INTERRUPT_FLAG_DAMAGE
    CHECK(BreaksOnAnyDamage(kPolymorphFlags, SPELL_AURA_MOD_CONFUSE));
    CHECK(BreaksOnAnyDamage(kDragonsBreathFlags, SPELL_AURA_MOD_CONFUSE));

    // a stun with AURA_INTERRUPT_FLAG_DAMAGE (Sap, Wyvern Sting) and one without it (Hammer of Justice, Ring of Frost)
    CHECK(BreaksOnAnyDamage(kSapFlags, SPELL_AURA_MOD_STUN));
    CHECK(BreaksOnAnyDamage(kWyvernStingFlags, SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnAnyDamage(kHammerOfJusticeFlags, SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnAnyDamage(kRingOfFrostFlags, SPELL_AURA_MOD_STUN));

    // Frost Nova's root, Polymorph's transform and Fear's fear, whatever their flags
    CHECK(!BreaksOnAnyDamage(kFrostNovaFlags, SPELL_AURA_MOD_ROOT));
    CHECK(!BreaksOnAnyDamage(kSapFlags, SPELL_AURA_MOD_ROOT));
    CHECK(!BreaksOnAnyDamage(kPolymorphFlags, SPELL_AURA_TRANSFORM));
    CHECK(!BreaksOnAnyDamage(kSapFlags, SPELL_AURA_MOD_FEAR));

    // the same answer BreaksOnDamageProc gives a hit of another spell that gets through, on a holder with no charges
    for (uint32 flags : { kPolymorphFlags, kDragonsBreathFlags, kSapFlags, kHammerOfJusticeFlags, kRingOfFrostFlags })
    {
        for (uint32 auraType : { uint32(SPELL_AURA_MOD_CONFUSE), uint32(SPELL_AURA_MOD_STUN),
                                 uint32(SPELL_AURA_MOD_ROOT) })
        {
            CHECK(BreaksOnAnyDamage(flags, auraType) == BreaksOnDamageProc(500, true, 0, false, 0, flags, auraType));
        }
    }
}

namespace
{
    // the aura interrupt flags of Gouge (1776) and Repentance (20066), SpellInterrupts.dbc; the proc flags of Gouge,
    // Repentance, Dragon's Breath (31661), Polymorph (118) and Ring of Frost (82691), SpellAuraOptions.dbc, whose proc
    // charges are 1, 1, 1, 0 and 0
    const uint32 kGougeFlags = 0x08000000;
    const uint32 kRepentanceFlags = 0x08000000;
    const uint32 kGougeProcFlags = 0x000A22A8;
    const uint32 kRepentanceProcFlags = 0x000AAAA8;
    const uint32 kDragonsBreathProcFlags = 0x000222A8;
    const uint32 kPolymorphProcFlags = 0x000AAAA8;
    const uint32 kRingOfFrostProcFlags = 0x000A2AA8;
}

TEST(SpellTables_AStunWhoseOneChargeEveryDamageSpendsBreaksOnTheFirst)
{
    // Gouge's and Repentance's stun: one charge, and every kind of damage taken among their proc flags; their aura
    // interrupt flags (AURA_INTERRUPT_FLAG_DAMAGE2 alone) do not say so
    CHECK(BreaksOnFirstDamageByCharge(1, kGougeProcFlags, SPELL_AURA_MOD_STUN));
    CHECK(BreaksOnFirstDamageByCharge(1, kRepentanceProcFlags, SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnAnyDamage(kGougeFlags, SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnAnyDamage(kRepentanceFlags, SPELL_AURA_MOD_STUN));

    // the same flags on a holder with no charge left, or with two
    CHECK(!BreaksOnFirstDamageByCharge(0, kGougeProcFlags, SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnFirstDamageByCharge(2, kRepentanceProcFlags, SPELL_AURA_MOD_STUN));

    // Polymorph and Ring of Frost hold no charge; Dragon's Breath holds one, but no periodic damage among its flags
    // (its confuse breaks on any damage by BreaksOnAnyDamage)
    CHECK(!BreaksOnFirstDamageByCharge(0, kPolymorphProcFlags, SPELL_AURA_MOD_CONFUSE));
    CHECK(!BreaksOnFirstDamageByCharge(0, kRingOfFrostProcFlags, SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnFirstDamageByCharge(1, kDragonsBreathProcFlags, SPELL_AURA_MOD_CONFUSE));
    CHECK(BreaksOnAnyDamage(kDragonsBreathFlags, SPELL_AURA_MOD_CONFUSE));

    // one charge on a confuse whose flags take every damage, and Gouge's flags short of a melee swing or a harmful
    // spell hit
    CHECK(BreaksOnFirstDamageByCharge(1, kGougeProcFlags, SPELL_AURA_MOD_CONFUSE));
    CHECK(!BreaksOnFirstDamageByCharge(1, kGougeProcFlags & ~uint32(PROC_FLAG_TAKEN_MELEE_HIT), SPELL_AURA_MOD_STUN));
    CHECK(!BreaksOnFirstDamageByCharge(1, kGougeProcFlags & ~uint32(PROC_FLAG_TAKEN_NEGATIVE_SPELL_HIT),
                                       SPELL_AURA_MOD_STUN));

    // Gouge's charge and flags on a fear, a root, a transform or a pacify-silence
    for (uint32 auraType : { uint32(SPELL_AURA_MOD_FEAR), uint32(SPELL_AURA_MOD_ROOT), uint32(SPELL_AURA_TRANSFORM),
                             uint32(SPELL_AURA_MOD_PACIFY_SILENCE) })
    {
        CHECK(!BreaksOnFirstDamageByCharge(1, kGougeProcFlags, auraType));
    }
}

TEST(SpellTables_TheThresholdEffectsAreFearRootAndPacifySilenceAndNoOther)
{
    // Fear, Entangling Roots and Frost Nova, and Hex's pacify-silence, whatever their flags and charges
    for (uint32 auraType : { uint32(SPELL_AURA_MOD_FEAR), uint32(SPELL_AURA_MOD_ROOT),
                             uint32(SPELL_AURA_MOD_PACIFY_SILENCE) })
    {
        CHECK(CountsPreventedDamage(auraType, 0, 0));
        CHECK(CountsPreventedDamage(auraType, kWyvernStingFlags, 0));
        CHECK(CountsPreventedDamage(auraType, kRingOfFrostFlags, 1));
    }

    // Polymorph's confuse (whose flags hold AURA_INTERRUPT_FLAG_DAMAGE2 alone too) and transform, a pacify and no aura
    for (uint32 auraType : { uint32(SPELL_AURA_MOD_CONFUSE), uint32(SPELL_AURA_TRANSFORM),
                             uint32(SPELL_AURA_MOD_PACIFY), uint32(SPELL_AURA_NONE) })
    {
        CHECK(!CountsPreventedDamage(auraType, kPolymorphFlags, 0));
        CHECK(!CountsPreventedDamage(auraType, kRingOfFrostFlags, 0));
    }
}

TEST(SpellTables_AStunWhoseFlagsHoldOnlyTheSecondDamageFlagIsAThresholdEffect)
{
    // Ring of Frost's freeze: AURA_INTERRUPT_FLAG_DAMAGE2 and not AURA_INTERRUPT_FLAG_DAMAGE, no charges
    CHECK(CountsPreventedDamage(SPELL_AURA_MOD_STUN, kRingOfFrostFlags, 0));
    CHECK(CountsPreventedDamage(SPELL_AURA_MOD_STUN, AURA_INTERRUPT_FLAG_DAMAGE2, 0));

    // the same stun on a holder with charges spends them; Wyvern Sting's stun and a stun that holds both flags break
    // on any damage (BreaksOnDamageProc); a stun with neither flag never breaks on damage
    CHECK(!CountsPreventedDamage(SPELL_AURA_MOD_STUN, kRingOfFrostFlags, 1));
    CHECK(!CountsPreventedDamage(SPELL_AURA_MOD_STUN, kWyvernStingFlags, 0));
    CHECK(!CountsPreventedDamage(SPELL_AURA_MOD_STUN, AURA_INTERRUPT_FLAG_DAMAGE | AURA_INTERRUPT_FLAG_DAMAGE2, 0));
    CHECK(!CountsPreventedDamage(SPELL_AURA_MOD_STUN, 0, 0));
}

TEST(SpellTables_ABreakOnDamageChanceIsTheHitOverEightPercentOfTheHoldersHealthAfterHalfASecond)
{
    auto closeTo = [](float got, float want) { return got > want - 0.01f && got < want + 0.01f; };

    // 2000 on a 150000-health holder past the window: one time in six
    CHECK(closeTo(BreakOnDamageChance(2000, 150000, 600), 16.67f));
    CHECK(closeTo(BreakOnDamageChance(2000, 150000, 500), 16.67f));

    // no hit breaks inside the first half second, whatever its size
    CHECK(closeTo(BreakOnDamageChance(20000, 150000, 400), 0.0f));
    CHECK(closeTo(BreakOnDamageChance(20000, 150000, 499), 0.0f));

    // 8% of the maximum health or more breaks for certain, a point less does not
    CHECK(closeTo(BreakOnDamageChance(12000, 150000, 600), 100.0f));
    CHECK(closeTo(BreakOnDamageChance(11999, 150000, 600), 99.99f));

    // no maximum health, or no damage, never breaks
    CHECK(closeTo(BreakOnDamageChance(5000, 0, 600), 0.0f));
    CHECK(closeTo(BreakOnDamageChance(0, 150000, 600), 0.0f));
}

TEST(SpellTables_AThresholdEffectCountsTheDamageAbsorbsAndReductionEffectsTook)
{
    // no absorb and no reduction effect: the damage that got through
    CHECK_EQ(ThresholdDamage(500, 0, 1.0f), 500u);
    CHECK_EQ(ThresholdDamage(0, 0, 1.0f), 0u);

    // a shield that took the hit whole, and one that took part of it
    CHECK_EQ(ThresholdDamage(0, 3518, 1.0f), 3518u);
    CHECK_EQ(ThresholdDamage(1518, 2000, 1.0f), 3518u);

    // Pain Suppression (-40%), and Pain Suppression with Shield Wall (-40%, -40%), after a shield
    CHECK_EQ(ThresholdDamage(600, 0, 0.6f), 1000u);
    CHECK_EQ(ThresholdDamage(160, 200, 0.6f * 0.6f), 1000u);

    // a multiplier that is no reduction, or that left nothing to take back, counts the sum
    CHECK_EQ(ThresholdDamage(500, 200, 1.0f), 700u);
    CHECK_EQ(ThresholdDamage(500, 200, 1.25f), 700u);
    CHECK_EQ(ThresholdDamage(500, 200, 0.0f), 700u);

    // a count past the largest uint32 stops there
    CHECK_EQ(ThresholdDamage(4294967295u, 4294967295u, 0.5f), 4294967295u);
}

TEST(SpellTables_TheProcRankTablesAnswerTheirSwitchesLiveRowsAndNoOthers)
{
    CHECK_EQ(GetArcanePotencyProcSpell(31571), uint32(57529));
    CHECK_EQ(GetArcanePotencyProcSpell(31572), uint32(57531));
    CHECK_EQ(GetArcanePotencyHiddenAura(57529), uint32(33421));
    CHECK_EQ(GetArcanePotencyHiddenAura(57531), uint32(33713));
    CHECK_EQ(GetRapidRecuperationProcSpell(53228), uint32(56654));
    CHECK_EQ(GetRapidRecuperationProcSpell(53232), uint32(58882));
    CHECK_EQ(GetBlessedRecoveryProcSpell(27811), uint32(27813));
    CHECK_EQ(GetBlessedRecoveryProcSpell(27815), uint32(27817));
    CHECK_EQ(GetBlessedRecoveryProcSpell(27816), uint32(27818));
    CHECK_EQ(GetThreatOfThassarianOffHandSpell(49020), uint32(66198));
    CHECK_EQ(GetThreatOfThassarianOffHandSpell(49143), uint32(66196));
    CHECK_EQ(GetThreatOfThassarianOffHandSpell(45462), uint32(66216));
    CHECK_EQ(GetThreatOfThassarianOffHandSpell(49998), uint32(66188));
    CHECK_EQ(GetThreatOfThassarianOffHandSpell(56815), uint32(66217));
    CHECK_EQ(GetThreatOfThassarianOffHandSpell(45902), uint32(66215));
    CHECK_EQ(GetHolyShockOfHeal(25914), uint32(20473));
    CHECK(IsBlazingSpeedRank(31641));
    CHECK(IsBlazingSpeedRank(31642));

    // Ranks that are not 4.3.4 spells answer nothing, and neither does an id no switch held.
    CHECK_EQ(GetThreatOfThassarianOffHandSpell(51423), uint32(0));
    CHECK_EQ(GetHolyShockOfHeal(25913), uint32(0));

    // The hidden Arcane Potency auras answer for the buffs alone: not for the talent's ranks, the channels, or the
    // hidden auras themselves.
    for (uint32 spellId : { 31571u, 31572u, 5143u, 10u, 33421u, 33713u })
    {
        CHECK_EQ(GetArcanePotencyHiddenAura(spellId), uint32(0));
    }
    for (uint32 spellId : { 0u, 12345u })
    {
        CHECK_EQ(GetArcanePotencyProcSpell(spellId), uint32(0));
        CHECK_EQ(GetArcanePotencyHiddenAura(spellId), uint32(0));
        CHECK_EQ(GetRapidRecuperationProcSpell(spellId), uint32(0));
        CHECK_EQ(GetBlessedRecoveryProcSpell(spellId), uint32(0));
        CHECK(!IsBlazingSpeedRank(spellId));
    }
}

TEST(SpellTables_IncantersAbsorptionCountsManaShieldAndMageWardAlone)
{
    CHECK(CountsForIncantersAbsorption(543));
    CHECK(CountsForIncantersAbsorption(1463));

    // Ice Barrier (11426), the creatures' Mana Shields (17740, 17741, 56778), Incanter's Absorption's own buff (44413)
    // and any other id count nothing.
    for (uint32 spellId : { 11426u, 17740u, 17741u, 56778u, 44413u, 0u, 12345u })
    {
        CHECK(!CountsForIncantersAbsorption(spellId));
    }
}

TEST(SpellTables_DivineAegisIsTheShieldAHitSpendsFirst)
{
    CHECK_EQ(Spells::AbsorbSpendOrder(47753), uint32(0));

    // Power Word: Shield (17), Ice Barrier (11426), Mage Ward (543), Mana Shield (1463) and any other id share the
    // place after it.
    for (uint32 spellId : { 17u, 11426u, 543u, 1463u, 0u, 12345u })
    {
        CHECK_EQ(Spells::AbsorbSpendOrder(spellId), uint32(1));
    }

    // Sorted stably by it, the shields a unit holds in the order they were applied put Divine Aegis first, however
    // late it came, and keep the rest in their order.
    std::vector<uint32> held = { 17, 11426, 47753, 543 };
    std::stable_sort(held.begin(), held.end(), [](uint32 first, uint32 second)
    {
        return Spells::AbsorbSpendOrder(first) < Spells::AbsorbSpendOrder(second);
    });
    const std::vector<uint32> spent = { 47753, 17, 11426, 543 };
    CHECK(held == spent);
}

TEST(SpellTables_EachHasteSpellAnswersItsOwnLockoutAndNoOtherSpellAnswersOne)
{
    // The four pairs, as the haste spells' texts name them: Bloodlust's Sated, Heroism's Exhaustion, Time Warp's
    // Temporal Displacement, Ancient Hysteria's Insanity.
    CHECK_EQ(LustLockoutOf(2825), uint32(57724));
    CHECK_EQ(LustLockoutOf(32182), uint32(57723));
    CHECK_EQ(LustLockoutOf(80353), uint32(80354));
    CHECK_EQ(LustLockoutOf(90355), uint32(95809));

    // Frostbolt (116), the lockouts themselves and any other id answer none.
    for (uint32 spellId : { 116u, 57724u, 57723u, 80354u, 95809u, 0u, 12345u })
    {
        CHECK_EQ(LustLockoutOf(spellId), uint32(0));
    }

    // The table's haste spells by ascending id, then 0 past its end.
    CHECK_EQ(LustSpellAt(0), uint32(2825));
    CHECK_EQ(LustSpellAt(1), uint32(32182));
    CHECK_EQ(LustSpellAt(2), uint32(80353));
    CHECK_EQ(LustSpellAt(3), uint32(90355));
    CHECK_EQ(LustSpellAt(4), uint32(0));
    CHECK_EQ(LustSpellAt(1000), uint32(0));
}

TEST(SpellTables_TheLockoutsAreTheLustTablesAnswersAndNoOtherSpell)
{
    // Sated, Exhaustion, Temporal Displacement and Insanity are lockouts.
    for (uint32 spellId : { 57724u, 57723u, 80354u, 95809u })
    {
        CHECK(IsLustLockout(spellId));
    }

    // The haste spells themselves, Frostbolt (116) and any other id are none.
    for (uint32 spellId : { 2825u, 32182u, 80353u, 90355u, 116u, 0u, 12345u })
    {
        CHECK(!IsLustLockout(spellId));
    }
}

TEST(SpellTables_TheDeathPreventionRowsAreCheatDeathGuardianSpiritAndCauterize)
{
    // Cauterize: effect 0 holds the chance (50/100), effect 1 the health percent (40); 87023 heals through its effect 1;
    // "once per minute"
    DeathPreventionRow const* cauterize = DeathPreventionFor(86949);
    CHECK(cauterize != NULL);
    if (cauterize)
    {
        CHECK_EQ(int32(cauterize->chanceEffect), int32(0));
        CHECK_EQ(int32(cauterize->percentEffect), int32(1));
        CHECK(cauterize->shape == DEATH_PREVENTION_FLOOR_AND_HEAL);
        CHECK_EQ(cauterize->followUpSpell, uint32(87023));
        CHECK_EQ(int32(cauterize->healEffect), int32(1));
        CHECK_EQ(cauterize->lockoutSeconds, uint32(60));
        CHECK(!cauterize->consumed);
    }
    DeathPreventionRow const* cauterizeRank1 = DeathPreventionFor(86948);
    CHECK(cauterizeRank1 != NULL);
    if (cauterizeRank1)
    {
        CHECK_EQ(int32(cauterizeRank1->chanceEffect), int32(0));
    }

    // Cheat Death: effect 0 holds the chance (33/66/100), the floor is 10%; "once per 90 seconds"
    DeathPreventionRow const* cheatDeath = DeathPreventionFor(31230);
    CHECK(cheatDeath != NULL);
    if (cheatDeath)
    {
        CHECK_EQ(int32(cheatDeath->percentEffect), int32(-1));
        CHECK_EQ(cheatDeath->percent, uint32(10));
        CHECK(cheatDeath->shape == DEATH_PREVENTION_FLOOR);
        CHECK_EQ(cheatDeath->followUpSpell, uint32(31231));
        CHECK_EQ(int32(cheatDeath->healEffect), int32(-1));
        CHECK_EQ(cheatDeath->lockoutSeconds, uint32(90));
        CHECK(!cheatDeath->consumed);
    }

    // Guardian Spirit: always saves, effect 1 holds the percent (50), 48153 heals through its effect 0, and the save
    // uses the aura up
    DeathPreventionRow const* guardianSpirit = DeathPreventionFor(47788);
    CHECK(guardianSpirit != NULL);
    if (guardianSpirit)
    {
        CHECK_EQ(int32(guardianSpirit->chanceEffect), int32(-1));
        CHECK_EQ(int32(guardianSpirit->percentEffect), int32(1));
        CHECK(guardianSpirit->shape == DEATH_PREVENTION_HEAL_PERCENT);
        CHECK_EQ(guardianSpirit->followUpSpell, uint32(48153));
        CHECK_EQ(int32(guardianSpirit->healEffect), int32(0));
        CHECK_EQ(guardianSpirit->lockoutSeconds, uint32(0));
        CHECK(guardianSpirit->consumed);
    }

    // The follow-ups, Ignite's DoT and an id no table holds have no row
    for (uint32 spellId : { 87023u, 31231u, 48153u, 12654u, 12345u, 0u })
    {
        CHECK(DeathPreventionFor(spellId) == NULL);
    }

    // The table holds exactly its six rows
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (DeathPreventionFor(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(6));
    for (uint32 spellId : { 31228u, 31229u, 31230u, 47788u, 86948u, 86949u })
    {
        DeathPreventionRow const* row = DeathPreventionFor(spellId);
        CHECK(row != NULL && row->spellId == spellId);
    }
}

TEST(SpellTables_TheEffectCastAuraAndPacketTablesAnswerTheirSwitchesLiveRows)
{
    SpellHurtHeal const* penance = FindPenanceSpells(47540);
    REQUIRE(penance != NULL);
    CHECK_EQ(penance->hurt, uint32(47758));
    CHECK_EQ(penance->heal, uint32(47757));
    SpellHurtHeal const* holyShock = FindHolyShockSpells(20473);
    REQUIRE(holyShock != NULL);
    CHECK_EQ(holyShock->hurt, uint32(25912));
    CHECK_EQ(holyShock->heal, uint32(25914));
    CHECK_EQ(GetStarfallStarSpell(50286), uint32(50288));
    CHECK_EQ(GetDisengageSpell(57635), uint32(57636));
    CHECK_EQ(GetDisengageSpell(61507), uint32(61508));
    CHECK_EQ(GetWyvernStingDotSpell(19386), uint32(24131));
    CHECK_EQ(GetSpellRequiredAreaId(41617), uint32(3905));
    CHECK_EQ(GetSpellRequiredAreaId(41619), uint32(3905));
    CHECK_EQ(GetSpellRequiredAreaId(41618), uint32(3842));
    CHECK_EQ(GetSpellRequiredAreaId(41620), uint32(3842));
    CHECK_EQ(GetSpellRequiredAreaId(45373), uint32(4075));

    // Ranks that are not 4.3.4 spells answer nothing, and neither does an id no switch held.
    CHECK(FindPenanceSpells(53005) == NULL);
    CHECK(FindHolyShockSpells(20929) == NULL);
    CHECK_EQ(GetStarfallStarSpell(53196), uint32(0));
    CHECK_EQ(GetWyvernStingDotSpell(24132), uint32(0));
    CHECK_EQ(GetSpellRequiredAreaId(12345), uint32(0));
    CHECK_EQ(GetDisengageSpell(12345), uint32(0));
}

namespace
{
    // Spells no client row holds, each with the effects of the client spell its name gives, so that the rule reads them
    // as it reads that spell.
    uint32 const kBacklashShape = 990811;           // 31117: school damage at 25, a silence aura (27) at 25
    uint32 const kApparitionShape = 990812;         // 87532, 69607: school damage at 25 alone
    uint32 const kBTargetShape = 990813;            // school damage whose second target is 25
    uint32 const kDarkIntentShape = 990814;         // 85767: an aura (193) at 25
    uint32 const kCharmShape = 990815;              // 21835: a charm aura (6) at 25
    uint32 const kChainDamageShape = 990816;        // school damage at 6 (chain damage)
    uint32 const kSelfDamageShape = 990817;         // school damage at 1 (the caster)

    struct ShapedSpell
    {
        ServerSpell spell;
        SpellEffectEntry second;
    };

    ShapedSpell s_shapes[7];

    /// `shape` made the spell `id` whose effect `index` is `effectId` (and `aura`) at `targetA` and `targetB`; each
    /// effect is registered once.
    void Shape(ShapedSpell& shape, uint32 id, SpellEffectIndex index, uint32 effectId, uint32 aura, uint32 targetA,
               uint32 targetB = 0)
    {
        SpellEffectEntry& effect = index == EFFECT_INDEX_0 ? shape.spell.effect : shape.second;
        effect = SpellEffectEntry();
        effect.SpellID = id;
        effect.EffectIndex = index;
        effect.Effect = effectId;
        effect.EffectAura = aura;
        effect.ImplicitTarget_0 = targetA;
        effect.ImplicitTarget_1 = targetB;
        shape.spell.Entry().ID = id;
        AddSpellEffectEntry(&effect);
    }
}

TEST(SpellTables_SchoolDamageAimedAtTargetType25IsHarmfulAndNoOtherSpellChanges)
{
    Shape(s_shapes[0], kBacklashShape, EFFECT_INDEX_0, SPELL_EFFECT_SCHOOL_DAMAGE, 0, TARGET_DUELVSPLAYER);
    Shape(s_shapes[0], kBacklashShape, EFFECT_INDEX_1, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_SILENCE, TARGET_DUELVSPLAYER);
    Shape(s_shapes[1], kApparitionShape, EFFECT_INDEX_0, SPELL_EFFECT_SCHOOL_DAMAGE, 0, TARGET_DUELVSPLAYER);
    Shape(s_shapes[2], kBTargetShape, EFFECT_INDEX_0, SPELL_EFFECT_SCHOOL_DAMAGE, 0, TARGET_SELF, TARGET_DUELVSPLAYER);
    Shape(s_shapes[3], kDarkIntentShape, EFFECT_INDEX_0, SPELL_EFFECT_APPLY_AURA, 193, TARGET_DUELVSPLAYER);
    Shape(s_shapes[4], kCharmShape, EFFECT_INDEX_0, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_CHARM, TARGET_DUELVSPLAYER);
    Shape(s_shapes[5], kChainDamageShape, EFFECT_INDEX_0, SPELL_EFFECT_SCHOOL_DAMAGE, 0, TARGET_CHAIN_DAMAGE);
    Shape(s_shapes[6], kSelfDamageShape, EFFECT_INDEX_0, SPELL_EFFECT_SCHOOL_DAMAGE, 0, TARGET_SELF);

    // The damage effect of the backlash (31117), of Shadowy Apparition's hit (87532) and of Shadow Bolt (69607) is
    // harmful, and so is a damage effect whose second target is 25; the backlash is harmful as a whole.
    CHECK(!IsPositiveEffect(&s_shapes[0].spell.Entry(), EFFECT_INDEX_0));
    CHECK(!IsPositiveEffect(&s_shapes[1].spell.Entry(), EFFECT_INDEX_0));
    CHECK(!IsPositiveEffect(&s_shapes[2].spell.Entry(), EFFECT_INDEX_0));
    CHECK(!IsPositiveSpell(&s_shapes[0].spell.Entry()));
    CHECK(!IsPositiveSpell(&s_shapes[1].spell.Entry()));
    CHECK(!IsPositiveSpell(&s_shapes[2].spell.Entry()));

    // Dark Intent (85767) and a charm (21835) put an aura on their target at type 25 and stay positive; so does damage
    // aimed at the caster, and damage at chain damage stays harmful.
    CHECK(IsPositiveSpell(&s_shapes[3].spell.Entry()));
    CHECK(IsPositiveSpell(&s_shapes[4].spell.Entry()));
    CHECK(IsPositiveSpell(&s_shapes[6].spell.Entry()));
    CHECK(!IsPositiveSpell(&s_shapes[5].spell.Entry()));
}

TEST(SpellTables_IsPositiveEffectsSetsHoldTheirSwitchesLabelsAndNoOthers)
{
    for (uint32 spellId : { 10258u, 18153u, 32312u, 37388u, 45863u, 49634u, 54530u, 56099u, 58533u, 58552u, 62105u, 63745u, 63747u, 64402u })
    {
        CHECK(HasPositiveDummyEffect(spellId));
        CHECK(!HasNegativeDummyEffect(spellId));
    }
    for (uint32 spellId : { 28441u })
    {
        CHECK(HasNegativeDummyEffect(spellId));
        CHECK(!HasPositiveDummyEffect(spellId));
    }
    for (uint32 spellId : { 42436u, 42492u, 46650u, 62488u, 64503u })
    {
        CHECK(HasPositiveScriptEffect(spellId));
    }
    for (uint32 spellId : { 27184u, 27190u, 27191u, 27201u, 27202u, 27203u, 47669u, 64996u })
    {
        CHECK(HasPositiveDummyAura(spellId));
        CHECK(!HasNegativeDummyAura(spellId));
    }
    for (uint32 spellId : { 11196u, 13139u, 23182u, 23445u, 25040u, 35679u, 37695u, 38637u, 38638u, 38639u, 44689u, 58600u })
    {
        CHECK(HasNegativeDummyAura(spellId));
        CHECK(!HasPositiveDummyAura(spellId));
    }
    for (uint32 spellId : { 24740u, 47585u })
    {
        CHECK(HasPositivePacifySilenceAura(spellId));
    }
    for (uint32 spellId : { 36897u, 36899u, 37097u })
    {
        CHECK(HasNegativeTransformAura(spellId));
    }
    for (uint32 spellId : { 802u, 38449u, 50312u })
    {
        CHECK(HasPositiveScaleAura(spellId));
        CHECK(!HasNegativeScaleAura(spellId));
    }
    for (uint32 spellId : { 36893u, 36895u, 36900u, 36901u })
    {
        CHECK(HasNegativeScaleAura(spellId));
        CHECK(!HasPositiveScaleAura(spellId));
    }
    for (uint32 spellId : { 38449u })
    {
        CHECK(HasPositiveMeleeHasteAura(spellId));
    }
    for (uint32 spellId : { 42792u, 46221u })
    {
        CHECK(HasNegativeForceReactionAura(spellId));
    }
    for (uint32 spellId : { 57508u, 57509u, 57510u, 57511u, 57512u })
    {
        CHECK(HasNegativePhaseAura(spellId));
    }
    for (uint32 spellId : { 0u, 12345u })
    {
        CHECK(!HasPositiveDummyEffect(spellId));
        CHECK(!HasNegativeDummyEffect(spellId));
        CHECK(!HasPositiveScriptEffect(spellId));
        CHECK(!HasPositiveDummyAura(spellId));
        CHECK(!HasNegativeDummyAura(spellId));
        CHECK(!HasPositivePacifySilenceAura(spellId));
        CHECK(!HasNegativeTransformAura(spellId));
        CHECK(!HasPositiveScaleAura(spellId));
        CHECK(!HasNegativeScaleAura(spellId));
        CHECK(!HasPositiveMeleeHasteAura(spellId));
        CHECK(!HasNegativeForceReactionAura(spellId));
        CHECK(!HasNegativePhaseAura(spellId));
    }
}

// The speed-buff marker. The queries read Spell.dbc rows built as the loader builds them, each with only its id and
// its SpellAuraRestrictions row id, beside SpellAuraRestrictions rows put into their store: the client's rows of the
// fourteen spells whose ExcludeCasterAuraSpell is 96223, of Invisibility (81) and of Divine Shield (6), and a row of
// the test's own that names 96223 in every spell column but ExcludeCasterAuraSpell. The holder arm runs on a bare
// Creature (update fields allocated; no map, template or AI): its holders are made through their constructor with no
// aura, on rows put into the spell store, and put in its holder map as Unit::AddSpellAuraHolder files them, so no add
// runs the arm; each leaves through Unit::RemoveSpellAuraHolder, which runs SpellAuraHolder::HandleSpellSpecificBoosts.
namespace
{
    const uint32 kRunSpeedMarker = 96223;

    struct MarkerRowStorage
    {
        alignas(SpellEntry) unsigned char bytes[sizeof(SpellEntry)];
    };

    /// The Spell.dbc row in `storage`, with only its id and its SpellAuraRestrictions row id.
    SpellEntry& RestrictedSpell(MarkerRowStorage& storage, uint32 spellId, uint32 restrictionsId)
    {
        SpellEntry* row = reinterpret_cast<SpellEntry*>(storage.bytes);
        row->ID = spellId;
        row->AuraRestrictionsID = restrictionsId;
        return *row;
    }

    /// A spell of the client's data whose SpellAuraRestrictions row excludes its caster on the marker.
    struct MarkerCarrier
    {
        uint32 spellId;
        uint32 restrictionsId;
        uint32 casterAuraSpell;     ///< the aura its row asks of the caster (a druid form); 0 for none
    };

    MarkerCarrier const MARKER_CARRIERS[] =
    {
        { 1850, 1094, 768 },        // Dash, in Cat Form
        { 2983, 1180, 0 },          // Sprint
        { 8892, 1373, 0 },          // Goblin Rocket Boots
        { 13141, 1371, 0 },         // Gnomish Rocket Boots
        { 23451, 1376, 0 },         // Speed
        { 46989, 1368, 0 },         // Improved Blink, the second rank's buff
        { 47000, 1369, 0 },         // Improved Blink, the first rank's buff
        { 51582, 1374, 0 },         // Rocket Boots Engaged
        { 55004, 1372, 0 },         // Nitro Boosts
        { 64128, 1375, 0 },         // Body and Soul
        { 68992, 1179, 0 },         // Darkflight
        { 77761, 1367, 5487 },      // Stampeding Roar, in Bear Form
        { 77764, 1366, 768 },       // Stampeding Roar, in Cat Form
        { 87833, 1370, 0 },         // Invisibility Speed
    };
    constexpr std::size_t kMarkerCarriers = sizeof(MARKER_CARRIERS) / sizeof(MARKER_CARRIERS[0]);

    // SpellAuraRestrictions.dbc rows: { CasterAuraState, TargetAuraState, ExcludeCasterAuraState,
    // ExcludeTargetAuraState, CasterAuraSpell, TargetAuraSpell, ExcludeCasterAuraSpell, ExcludeTargetAuraSpell }.
    SpellAuraRestrictionsEntry s_carrierRestrictions[kMarkerCarriers] = {};
    SpellAuraRestrictionsEntry s_invisibilityRestrictions = { 0, 0, 12, 0, 0, 0, 0, 0 };
    SpellAuraRestrictionsEntry s_divineShieldRestrictions = { 0, 0, 0, 0, 0, 0, 61988, 0 };
    SpellAuraRestrictionsEntry s_otherColumnsRestrictions = { 0, 0, 0, 0, 96223, 96223, 0, 96223 };
    const uint32 kInvisibilityRestrictions = 81;
    const uint32 kDivineShieldRestrictions = 6;
    const uint32 kOtherColumnsRestrictions = 94330;
    const uint32 kMissingRestrictions = 94331;      // a row id the store never holds

    /// Puts the restriction rows into their store once: each carrier's as the client has it, and the three others.
    void StoreMarkerRestrictions()
    {
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        for (std::size_t i = 0; i < kMarkerCarriers; ++i)
        {
            s_carrierRestrictions[i].CasterAuraSpell = MARKER_CARRIERS[i].casterAuraSpell;
            s_carrierRestrictions[i].ExcludeCasterAuraSpell = kRunSpeedMarker;
            sSpellAuraRestrictionsStore.SetEntry(MARKER_CARRIERS[i].restrictionsId, &s_carrierRestrictions[i]);
        }
        sSpellAuraRestrictionsStore.SetEntry(kInvisibilityRestrictions, &s_invisibilityRestrictions);
        sSpellAuraRestrictionsStore.SetEntry(kDivineShieldRestrictions, &s_divineShieldRestrictions);
        sSpellAuraRestrictionsStore.SetEntry(kOtherColumnsRestrictions, &s_otherColumnsRestrictions);
    }

    const uint32 kCarrierSpell = 94332;             // a speed buff on Sprint's row (1180)
    const uint32 kOtherCarrierSpell = 94333;        // another, on Stampeding Roar's row (1366)
    const uint32 kNonCarrierSpell = 94334;          // a buff on Divine Shield's row (6)

    MarkerRowStorage s_markerRow = {};
    MarkerRowStorage s_carrierRow = {};
    MarkerRowStorage s_otherCarrierRow = {};
    MarkerRowStorage s_nonCarrierRow = {};

    /// Puts the marker, the two carriers and the buff that carries none into the spell store once.
    void StoreHolderSpells()
    {
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        StoreMarkerRestrictions();
        sSpellStore.SetEntry(kRunSpeedMarker, &RestrictedSpell(s_markerRow, kRunSpeedMarker, 0));
        sSpellStore.SetEntry(kCarrierSpell, &RestrictedSpell(s_carrierRow, kCarrierSpell, 1180));
        sSpellStore.SetEntry(kOtherCarrierSpell, &RestrictedSpell(s_otherCarrierRow, kOtherCarrierSpell, 1366));
        sSpellStore.SetEntry(kNonCarrierSpell,
                             &RestrictedSpell(s_nonCarrierRow, kNonCarrierSpell, kDivineShieldRestrictions));
    }

    /// A creature with its update fields allocated and no world, map, template or AI.
    class MarkerBearer : public Creature
    {
        public:
            MarkerBearer()
            {
                _InitValues();
            }

            // Unit::CleanupsBeforeDelete tears down an in-world unit only while the update fields exist; a holder still
            // in the map is the test's own and leaves the map first.
            ~MarkerBearer()
            {
                m_auras.Holders().clear();
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            /// A holder of the stored spell `spellId` on this creature, made through its constructor with no aura and
            /// put in the holder map as Unit::AddSpellAuraHolder files it. Its caster is this creature, whose guid is
            /// empty, so its removal looks up no other unit.
            SpellAuraHolder* Hold(uint32 spellId)
            {
                SpellAuraHolder* holder = new SpellAuraHolder(sSpellStore.LookupEntry(spellId), this, NULL, NULL, NULL);
                m_auras.AddHolder(spellId, holder);
                return holder;
            }
    };
}

TEST(SpellTables_TheSpeedBuffMarkerIsTheRunSpeedMarker)
{
    CHECK_EQ(SpeedBuffMarker(), kRunSpeedMarker);
}

TEST(SpellTables_EverySpellWhoseRestrictionsExcludeItsCasterOnTheMarkerCarriesIt)
{
    StoreMarkerRestrictions();
    MarkerRowStorage rows[kMarkerCarriers] = {};
    for (std::size_t i = 0; i < kMarkerCarriers; ++i)
    {
        MarkerCarrier const& carrier = MARKER_CARRIERS[i];
        CHECK(CarriesSpeedBuffMarker(RestrictedSpell(rows[i], carrier.spellId, carrier.restrictionsId)));
    }
    CHECK_EQ(kMarkerCarriers, std::size_t(14));

    // The row decides, not the id: Sprint's id on no restrictions row carries nothing.
    MarkerRowStorage bare = {};
    CHECK(!CarriesSpeedBuffMarker(RestrictedSpell(bare, 2983, 0)));

    // Body and Soul's second rank alone carries it by its id, on no restrictions row, as retail marks its holders.
    MarkerRowStorage bodyAndSoul = {};
    CHECK(CarriesSpeedBuffMarker(RestrictedSpell(bodyAndSoul, 65081, 0)));
}

TEST(SpellTables_ASpellCarriesNoMarkerWhenItsRestrictionsDoNotExcludeItsCasterOnIt)
{
    StoreMarkerRestrictions();
    MarkerRowStorage blink = {};
    MarkerRowStorage invisibility = {};
    MarkerRowStorage divineShield = {};
    MarkerRowStorage otherColumns = {};
    MarkerRowStorage missing = {};

    // Blink has no restrictions row; Invisibility's excludes a caster aura state; Divine Shield's excludes its caster
    // on another aura (61988).
    CHECK(!CarriesSpeedBuffMarker(RestrictedSpell(blink, 1953, 0)));
    CHECK(!CarriesSpeedBuffMarker(RestrictedSpell(invisibility, 32612, kInvisibilityRestrictions)));
    CHECK(!CarriesSpeedBuffMarker(RestrictedSpell(divineShield, 642, kDivineShieldRestrictions)));

    // The marker in every other spell column of the row, and a row the store does not hold.
    CHECK(!CarriesSpeedBuffMarker(RestrictedSpell(otherColumns, 94335, kOtherColumnsRestrictions)));
    CHECK(!CarriesSpeedBuffMarker(RestrictedSpell(missing, 94336, kMissingRestrictions)));
}

TEST(SpellTables_ABuffThatCarriesTheMarkerTakesItAwayHoweverItEnds)
{
    StoreHolderSpells();
    // AURA_REMOVE_BY_STACK is a same-caster re-application's removal of the holder it replaces.
    for (AuraRemoveMode mode : { AURA_REMOVE_BY_EXPIRE, AURA_REMOVE_BY_CANCEL, AURA_REMOVE_BY_DISPEL,
                                 AURA_REMOVE_BY_DEATH, AURA_REMOVE_BY_STACK, AURA_REMOVE_BY_DEFAULT })
    {
        MarkerBearer unit;
        SpellAuraHolder* marker = unit.Hold(kRunSpeedMarker);
        SpellAuraHolder* buff = unit.Hold(kCarrierSpell);
        CHECK(unit.GetSpellAuraHolder(kRunSpeedMarker) == marker);
        unit.RemoveSpellAuraHolder(buff, mode);
        CHECK(unit.GetSpellAuraHolder(kCarrierSpell) == NULL);
        CHECK(unit.GetSpellAuraHolder(kRunSpeedMarker) == NULL);
        CHECK(unit.GetSpellAuraHolderMap().empty());
    }
}

TEST(SpellTables_TheMarkerStaysWhileAnotherBuffThatCarriesItStands)
{
    StoreHolderSpells();
    MarkerBearer unit;
    SpellAuraHolder* marker = unit.Hold(kRunSpeedMarker);
    SpellAuraHolder* first = unit.Hold(kCarrierSpell);
    SpellAuraHolder* second = unit.Hold(kOtherCarrierSpell);

    unit.RemoveSpellAuraHolder(first, AURA_REMOVE_BY_EXPIRE);
    CHECK(unit.GetSpellAuraHolder(kRunSpeedMarker) == marker);
    CHECK(unit.GetSpellAuraHolder(kOtherCarrierSpell) == second);

    unit.RemoveSpellAuraHolder(second, AURA_REMOVE_BY_EXPIRE);
    CHECK(unit.GetSpellAuraHolder(kRunSpeedMarker) == NULL);
    CHECK(unit.GetSpellAuraHolderMap().empty());
}

TEST(SpellTables_ABuffThatCarriesNoMarkerLeavesIt)
{
    StoreHolderSpells();
    MarkerBearer unit;
    SpellAuraHolder* marker = unit.Hold(kRunSpeedMarker);
    SpellAuraHolder* other = unit.Hold(kNonCarrierSpell);

    unit.RemoveSpellAuraHolder(other, AURA_REMOVE_BY_EXPIRE);
    CHECK(unit.GetSpellAuraHolder(kRunSpeedMarker) == marker);

    // The marker's own end takes nothing else with it.
    unit.RemoveSpellAuraHolder(marker, AURA_REMOVE_BY_EXPIRE);
    CHECK(unit.GetSpellAuraHolderMap().empty());
}

// A shield whose points ran out leaves through RemoveDepletedShield, which takes that holder alone: another caster's
// holder of the same spell stays, where the removal by spell id takes both. The holders are made as the marker tests
// make theirs, on a spell row of the test's own put into the spell store; the second caster is a creature guid that
// the bare creature, never in a world, looks up as no unit.
namespace
{
    const uint32 kShieldSpell = 94337;

    MarkerRowStorage s_shieldRow = {};

    void StoreShieldSpell()
    {
        static bool stored = false;
        if (stored)
        {
            return;
        }
        stored = true;
        sSpellStore.SetEntry(kShieldSpell, &RestrictedSpell(s_shieldRow, kShieldSpell, 0));
    }
}

TEST(SpellTables_ADepletedShieldLeavesAndTheOtherCastersHolderStays)
{
    StoreShieldSpell();
    const ObjectGuid otherCaster(HIGHGUID_UNIT, uint32(50249), uint32(7));

    MarkerBearer unit;
    SpellAuraHolder* own = unit.Hold(kShieldSpell);
    SpellAuraHolder* other = unit.Hold(kShieldSpell);
    other->SetCasterGuid(otherCaster);
    CHECK_EQ(unit.GetSpellAuraHolderMap().size(), size_t(2));

    RemoveDepletedShield(own);
    CHECK_EQ(unit.GetSpellAuraHolderMap().size(), size_t(1));
    CHECK(unit.GetSpellAuraHolder(kShieldSpell) == other);
    CHECK(unit.GetSpellAuraHolder(kShieldSpell, otherCaster) == other);

    unit.RemoveSpellAuraHolder(other, AURA_REMOVE_BY_EXPIRE);
    CHECK(unit.GetSpellAuraHolderMap().empty());
}

TEST(SpellTables_TheRemovalBySpellIdTakesEveryCastersShield)
{
    StoreShieldSpell();
    MarkerBearer unit;
    unit.Hold(kShieldSpell);
    SpellAuraHolder* other = unit.Hold(kShieldSpell);
    other->SetCasterGuid(ObjectGuid(HIGHGUID_UNIT, uint32(50249), uint32(7)));

    unit.RemoveAurasDueToSpell(kShieldSpell, NULL, AURA_REMOVE_BY_SHIELD_BREAK);
    CHECK(unit.GetSpellAuraHolderMap().empty());
}

// Divine Aegis and Power Word: Shield stand together. The rows are the client's shapes, built in the stores: each a
// priest spell (class set 6) whose one effect applies a school absorb of every school (6/69/127), Power Word: Shield
// on mask 0x1 and icon 566, Divine Aegis on mask 0x1 << 56 and icon 2820, beside a third priest absorb of that shape,
// which the generic rule (same class set, same effects) keeps from standing beside either. The test takes the spell
// rows out of the spell store again; the effects stay with the static rows they point at.
namespace
{
    const uint32 kPowerWordShield = 17;
    const uint32 kDivineAegis = 47753;
    const uint32 kOtherPriestAbsorb = 94338;
    const uint32 kOptionsPowerWordShield = 94460;
    const uint32 kOptionsDivineAegis = 94461;
    const uint32 kOptionsOtherAbsorb = 94462;

    SpellClassOptionsEntry s_optionsPowerWordShield;
    SpellClassOptionsEntry s_optionsDivineAegis;
    SpellClassOptionsEntry s_optionsOtherAbsorb;
    ServerSpell s_priestAbsorbRows[3];

    /// Puts the three priest absorbs into the spell store, their class options into theirs and their effects beside
    /// them; the class options and the effects once.
    void StorePriestAbsorbs()
    {
        static bool stored = false;
        struct Row
        {
            uint32 spellId;
            uint32 icon;
            uint32 options;
            SpellClassOptionsEntry* optionsRow;
            uint64 mask;
        };
        Row const rows[3] =
        {
            { kPowerWordShield, 566, kOptionsPowerWordShield, &s_optionsPowerWordShield, UI64LIT(0x1) },
            { kDivineAegis, 2820, kOptionsDivineAegis, &s_optionsDivineAegis, UI64LIT(0x1) << 56 },
            { kOtherPriestAbsorb, 0, kOptionsOtherAbsorb, &s_optionsOtherAbsorb, UI64LIT(0x2) },
        };
        for (std::size_t i = 0; i < 3; ++i)
        {
            SpellEntry& row = s_priestAbsorbRows[i].Entry();
            row.ID = rows[i].spellId;
            row.SpellIconID = rows[i].icon;
            row.ClassOptionsID = rows[i].options;
            sSpellStore.SetEntry(rows[i].spellId, &row);
            if (stored)
            {
                continue;
            }
            rows[i].optionsRow->SpellClassSet = SPELLFAMILY_PRIEST;
            rows[i].optionsRow->SpellClassMask = ClassFamilyMask(rows[i].mask);
            sSpellClassOptionsStore.SetEntry(rows[i].options, rows[i].optionsRow);
            SpellEffectEntry& effect = s_priestAbsorbRows[i].effect;
            effect.SpellID = rows[i].spellId;
            effect.EffectIndex = EFFECT_INDEX_0;
            effect.Effect = SPELL_EFFECT_APPLY_AURA;
            effect.EffectAura = SPELL_AURA_SCHOOL_ABSORB;
            effect.EffectMiscValue_0 = SPELL_SCHOOL_MASK_ALL;
            AddSpellEffectEntry(&effect);
        }
        stored = true;
    }

    /// Takes the three priest absorbs out of the spell store.
    void ForgetPriestAbsorbs()
    {
        for (uint32 spellId : { kPowerWordShield, kDivineAegis, kOtherPriestAbsorb })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }
}

TEST(SpellTables_DivineAegisAndPowerWordShieldStandTogetherInEitherOrder)
{
    StorePriestAbsorbs();

    // Either arriving beside the other keeps it.
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kDivineAegis, kPowerWordShield));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kPowerWordShield, kDivineAegis));

    // The generic rule stands for every other priest absorb of their shape, against each of them both ways.
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherPriestAbsorb, kPowerWordShield));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kPowerWordShield, kOtherPriestAbsorb));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherPriestAbsorb, kDivineAegis));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kDivineAegis, kOtherPriestAbsorb));

    ForgetPriestAbsorbs();
    CHECK(sSpellStore.LookupEntry(kDivineAegis) == NULL);
}

// Strength of Soul's immunities and Weakened Soul stand together. The rows are the client's shapes, built in the
// stores: each a priest spell (class set 6) of icon 177, Weakened Soul (6788) on mask 0x20000000, the two immunities
// (96266, 96267) on mask 0, beside a third priest aura of that icon and mask, which the generic same-icon rule keeps
// from standing beside any of them. The rows hold no effect: the rule reads the effects only for a spell modifier,
// which none of the client's three holds. The test takes the spell rows out of the spell store again.
namespace
{
    const uint32 kWeakenedSoul = 6788;
    const uint32 kSoulImmunities[] = { 96266, 96267 };
    const uint32 kOtherSoulIconAura = 94339;
    const uint32 kOptionsWeakenedSoul = 94463;
    const uint32 kOptionsSoulImmunity = 94464;

    SpellClassOptionsEntry s_optionsWeakenedSoul;
    SpellClassOptionsEntry s_optionsSoulImmunity;
    ServerSpell s_soulIconRows[4];

    /// Puts Weakened Soul, the two immunities and the third aura into the spell store and their class options into
    /// theirs; the class options once.
    void StoreSoulIconRows()
    {
        static bool stored = false;
        if (!stored)
        {
            stored = true;
            s_optionsWeakenedSoul.SpellClassSet = SPELLFAMILY_PRIEST;
            s_optionsWeakenedSoul.SpellClassMask = ClassFamilyMask(UI64LIT(0x20000000));
            s_optionsSoulImmunity.SpellClassSet = SPELLFAMILY_PRIEST;
            s_optionsSoulImmunity.SpellClassMask = ClassFamilyMask(UI64LIT(0));
            sSpellClassOptionsStore.SetEntry(kOptionsWeakenedSoul, &s_optionsWeakenedSoul);
            sSpellClassOptionsStore.SetEntry(kOptionsSoulImmunity, &s_optionsSoulImmunity);
        }
        uint32 const ids[4] = { kWeakenedSoul, kSoulImmunities[0], kSoulImmunities[1], kOtherSoulIconAura };
        for (std::size_t i = 0; i < 4; ++i)
        {
            SpellEntry& row = s_soulIconRows[i].Entry();
            row.ID = ids[i];
            row.SpellIconID = 177;
            row.ClassOptionsID = ids[i] == kWeakenedSoul ? kOptionsWeakenedSoul : kOptionsSoulImmunity;
            sSpellStore.SetEntry(ids[i], &row);
        }
    }

    /// Takes them out of the spell store.
    void ForgetSoulIconRows()
    {
        for (uint32 spellId : { kWeakenedSoul, kSoulImmunities[0], kSoulImmunities[1], kOtherSoulIconAura })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }
}

TEST(SpellTables_StrengthOfSoulsImmunitiesAndWeakenedSoulStandTogetherInEitherOrder)
{
    StoreSoulIconRows();

    // Either immunity arriving beside Weakened Soul keeps it, and Weakened Soul arriving beside either keeps it.
    for (uint32 immunity : kSoulImmunities)
    {
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(immunity, kWeakenedSoul));
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kWeakenedSoul, immunity));
    }

    // The generic rule stands for the icon's other pairs: the third aura against each of them both ways, and the two
    // immunities against each other.
    for (uint32 spellId : { kWeakenedSoul, kSoulImmunities[0], kSoulImmunities[1] })
    {
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherSoulIconAura, spellId));
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(spellId, kOtherSoulIconAura));
    }
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kSoulImmunities[0], kSoulImmunities[1]));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kSoulImmunities[1], kSoulImmunities[0]));

    // Divine Aegis and Power Word: Shield still stand together beside them, and the generic rule still keeps the third
    // priest absorb from either.
    StorePriestAbsorbs();
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kDivineAegis, kPowerWordShield));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kPowerWordShield, kDivineAegis));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherPriestAbsorb, kPowerWordShield));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherPriestAbsorb, kDivineAegis));
    ForgetPriestAbsorbs();

    ForgetSoulIconRows();
    CHECK(sSpellStore.LookupEntry(kWeakenedSoul) == NULL);
}

TEST(SpellTables_DivineHymnsHealLightwellsRenewUnleashLifeAndCleansingWatersAreTheClassNoneHealsThatActAsSpellHeals)
{
    // Divine Hymn's heal (64844), Lightwell's Renew (7001), Unleash Life's heal (73685) and the two heals of Cleansing
    // Waters (86958, 86961), whose damage class is none in the client's data
    CHECK(Spells::HealActsAsSpellHeal(64844));
    CHECK(Spells::HealActsAsSpellHeal(7001));
    CHECK(Spells::HealActsAsSpellHeal(73685));
    CHECK(Spells::HealActsAsSpellHeal(86958));
    CHECK(Spells::HealActsAsSpellHeal(86961));

    // Divine Hymn's channel (64843), Glyph of Power Word: Shield's heal (56160), Echo of Light's heal over time
    // (77489), Flash Heal (2061), Renew (139), Unleash Elements (73680), the Earth Shield heal (379), Healing Stream's
    // heal (52042), Cleanse Spirit (51886) and an id no table holds do not
    for (uint32 spellId : { 64843u, 56160u, 77489u, 2061u, 139u, 73680u, 379u, 52042u, 51886u, 12345u, 0u })
    {
        CHECK(!Spells::HealActsAsSpellHeal(spellId));
    }

    // No heal is both made a spell heal and kept from the done bonus
    for (uint32 spellId : { 64844u, 7001u, 73685u, 86958u, 86961u, 56160u })
    {
        CHECK(!(Spells::HealActsAsSpellHeal(spellId) && Spells::HealTakesNoDoneBonus(spellId)));
    }

    // The table holds exactly its five rows
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::HealActsAsSpellHeal(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(5));
}

TEST(SpellTables_TheHealRulesTakeTheFiveSpellHealsAsMagicAndEveryOtherSpellAsItsOwnClass)
{
    // Class none in the client's data: the five heals are taken as magic, Echo of Light's heal and any other spell as
    // none
    CHECK_EQ(Spells::HealRuleDamageClass(64844, SPELL_DAMAGE_CLASS_NONE), uint32(SPELL_DAMAGE_CLASS_MAGIC));
    CHECK_EQ(Spells::HealRuleDamageClass(7001, SPELL_DAMAGE_CLASS_NONE), uint32(SPELL_DAMAGE_CLASS_MAGIC));
    CHECK_EQ(Spells::HealRuleDamageClass(73685, SPELL_DAMAGE_CLASS_NONE), uint32(SPELL_DAMAGE_CLASS_MAGIC));
    CHECK_EQ(Spells::HealRuleDamageClass(86958, SPELL_DAMAGE_CLASS_NONE), uint32(SPELL_DAMAGE_CLASS_MAGIC));
    CHECK_EQ(Spells::HealRuleDamageClass(86961, SPELL_DAMAGE_CLASS_NONE), uint32(SPELL_DAMAGE_CLASS_MAGIC));
    for (uint32 spellId : { 77489u, 56160u, 12345u, 0u })
    {
        CHECK_EQ(Spells::HealRuleDamageClass(spellId, SPELL_DAMAGE_CLASS_NONE), uint32(SPELL_DAMAGE_CLASS_NONE));
    }

    // Any other class stays as it is, for the five heals too
    for (uint32 damageClass : { uint32(SPELL_DAMAGE_CLASS_MAGIC), uint32(SPELL_DAMAGE_CLASS_MELEE),
                                uint32(SPELL_DAMAGE_CLASS_RANGED) })
    {
        for (uint32 spellId : { 64844u, 7001u, 73685u, 86958u, 86961u, 2061u, 12345u })
        {
            CHECK_EQ(Spells::HealRuleDamageClass(spellId, damageClass), damageClass);
        }
    }
}

// The two effects of the spell-heal table past the done bonus, on units: a heal stored as Divine Hymn's (64844), of
// damage class none, beside a class-none heal of the test's own that no table names, both of the priest family with
// Divine Hymn's class bit (C 0x4), and two auras of the test's own whose effect masks name that bit, standing for Grace
// (aura 283, 8%) and Holy Word: Serenity's crit aura (aura 308). The healer is a player, so his crit rolls, with the
// sheet of his holy crit set by call; the healed unit and the other caster are bare creatures (update fields
// allocated; no map, template or AI) with guids of their own. The auras are made through their constructors on rows
// put into the spell store, their holders naming their caster by guid, and put in the healed unit's list of their
// type.
namespace
{
    const uint32 kSpellHymnHeal = 64844;
    const uint32 kOtherClassNoneHeal = 94540;
    const uint32 kGraceLike = 94541;
    const uint32 kSerenityLike = 94542;
    const uint32 kOptionsHymnBit = 94543;
    const uint32 kOptionsPriestAura = 94544;

    SpellClassOptionsEntry s_optionsHymnBit;
    SpellClassOptionsEntry s_optionsPriestAura;
    ServerSpell s_healRuleRows[4];

    /// Puts the two heals and the two auras into the spell store, their class options into theirs and their effects
    /// beside them; the class options and the effects once.
    void StoreHealRuleRows()
    {
        static bool stored = false;
        struct Row
        {
            uint32 spellId;
            uint32 options;
            uint32 effect;
            uint32 aura;
            int32 points;
        };
        Row const rows[4] =
        {
            { kSpellHymnHeal, kOptionsHymnBit, SPELL_EFFECT_HEAL, 0, 1000 },
            { kOtherClassNoneHeal, kOptionsHymnBit, SPELL_EFFECT_HEAL, 0, 1000 },
            { kGraceLike, kOptionsPriestAura, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_HEALING_RECEIVED, 8 },
            { kSerenityLike, kOptionsPriestAura, SPELL_EFFECT_APPLY_AURA, SPELL_AURA_MOD_CRIT_FROM_CASTER, 100 },
        };
        for (std::size_t i = 0; i < 4; ++i)
        {
            SpellEntry& row = s_healRuleRows[i].Entry();
            row.ID = rows[i].spellId;
            row.ClassOptionsID = rows[i].options;
            row.SchoolMask = SPELL_SCHOOL_MASK_HOLY;
            sSpellStore.SetEntry(rows[i].spellId, &row);
            if (stored)
            {
                continue;
            }
            SpellEffectEntry& effect = s_healRuleRows[i].effect;
            effect.SpellID = rows[i].spellId;
            effect.EffectIndex = EFFECT_INDEX_0;
            effect.Effect = rows[i].effect;
            effect.EffectAura = rows[i].aura;
            effect.EffectBasePoints = rows[i].points;
            effect.EffectSpellClassMask = rows[i].aura ? ClassFamilyMask(0, 0x4) : ClassFamilyMask();
            AddSpellEffectEntry(&effect);
        }
        if (!stored)
        {
            s_optionsHymnBit.SpellClassSet = SPELLFAMILY_PRIEST;
            s_optionsHymnBit.SpellClassMask = ClassFamilyMask(0, 0x4);
            s_optionsPriestAura.SpellClassSet = SPELLFAMILY_PRIEST;
            sSpellClassOptionsStore.SetEntry(kOptionsHymnBit, &s_optionsHymnBit);
            sSpellClassOptionsStore.SetEntry(kOptionsPriestAura, &s_optionsPriestAura);
        }
        stored = true;
    }

    /// Takes the four rows out of the spell store.
    void ForgetHealRuleRows()
    {
        for (uint32 spellId : { kSpellHymnHeal, kOtherClassNoneHeal, kGraceLike, kSerenityLike })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }

    /// A creature of guid `guidLow` with its update fields allocated and no world, map, template or AI.
    class HealRuleUnit : public Creature
    {
        public:
            explicit HealRuleUnit(uint32 guidLow)
            {
                Object::_Create(guidLow, 50249, HIGHGUID_UNIT);
            }

            // The lists ListAura filled are emptied before the unit goes; their auras are the test's own.
            ~HealRuleUnit()
            {
                for (AuraType type : m_listedTypes)
                {
                    m_auras.ByType(type).clear();
                }
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }

            /// Puts `aura` in the list of `type`, so the unit's reads of that aura type read it.
            void ListAura(AuraType type, Aura* aura)
            {
                m_auras.ByType(type).push_back(aura);
                m_listedTypes.push_back(type);
            }

            /// Empties the list of `type`.
            void Unlist(AuraType type)
            {
                m_auras.ByType(type).clear();
            }

        private:
            std::vector<AuraType> m_listedTypes;
    };

    /// A player of guid `guidLow`, never in a world.
    class HealRulePlayer : public Player
    {
        public:
            HealRulePlayer(WorldSession& session, uint32 guidLow) : Player(&session)
            {
                Object::_Create(guidLow, 0, HIGHGUID_PLAYER);
            }

            ~HealRulePlayer()
            {
                delete[] m_uint32Values;
                m_uint32Values = NULL;
            }
    };

    /// An aura of the stored spell `spellId` at `points` on `healed`, whose holder names `caster` as its caster, put
    /// in the healed unit's list of `type`; its holder, which the caller deletes.
    SpellAuraHolder* ListedAura(HealRuleUnit& healed, uint32 spellId, AuraType type, int32 points, ObjectGuid caster)
    {
        SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
        SpellAuraHolder* holder = new SpellAuraHolder(spell, &healed, NULL, NULL, NULL);
        holder->SetCasterGuid(caster);
        holder->AddAura(CreateAura(spell, EFFECT_INDEX_0, &points, holder, &healed), EFFECT_INDEX_0);
        healed.ListAura(type, holder->GetAuraByEffectIndex(EFFECT_INDEX_0));
        return holder;
    }
}

TEST(SpellTables_DivineHymnsHealTakesItsHealersGraceAsASpellHealDoesAndAnotherClassNoneHealDoesNot)
{
    StoreHealRuleRows();
    {
        WorldSession session(1, "heal", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
        HealRulePlayer healer(session, 1);
        HealRuleUnit other(2);
        HealRuleUnit healed(3);
        SpellEntry const* hymn = sSpellStore.LookupEntry(kSpellHymnHeal);
        SpellEntry const* otherHeal = sSpellStore.LookupEntry(kOtherClassNoneHeal);
        REQUIRE(hymn != NULL && otherHeal != NULL);
        CHECK_EQ(hymn->GetDmgClass(), uint32(SPELL_DAMAGE_CLASS_NONE));
        CHECK_EQ(otherHeal->GetDmgClass(), uint32(SPELL_DAMAGE_CLASS_NONE));
        CHECK(healer.GetObjectGuid() != other.GetObjectGuid());

        // No aura on the healed unit: 1000 of either heal is taken as 1000.
        CHECK_EQ(healed.SpellHealingBonusTaken(&healer, hymn, 1000, HEAL, 1), uint32(1000));
        CHECK_EQ(healed.SpellHealingBonusTaken(&healer, otherHeal, 1000, HEAL, 1), uint32(1000));

        // His Grace, 8%: the Hymn's heal from him, and its tick, take it; from the other caster they do not; the other
        // class-none heal, though Grace's mask names its class bit, returns before it.
        SpellAuraHolder* grace = ListedAura(healed, kGraceLike, SPELL_AURA_MOD_HEALING_RECEIVED, 8,
                                            healer.GetObjectGuid());
        CHECK_EQ(healed.SpellHealingBonusTaken(&healer, hymn, 1000, HEAL, 1), uint32(1080));
        CHECK_EQ(healed.SpellHealingBonusTaken(&healer, hymn, 1000, DOT, 1), uint32(1080));
        CHECK_EQ(healed.SpellHealingBonusTaken(&other, hymn, 1000, HEAL, 1), uint32(1000));
        CHECK_EQ(healed.SpellHealingBonusTaken(&healer, otherHeal, 1000, HEAL, 1), uint32(1000));
        healed.Unlist(SPELL_AURA_MOD_HEALING_RECEIVED);
        delete grace;
    }
    ForgetHealRuleRows();
    CHECK(sSpellStore.LookupEntry(kSpellHymnHeal) == NULL);
}

TEST(SpellTables_DivineHymnsHealRollsItsCritAsAMagicHealDoesAndAnotherClassNoneHealNever)
{
    StoreHealRuleRows();
    {
        WorldSession session(1, "heal", nullptr, nullptr, SEC_PLAYER, EXPANSION_CATA, 0, LOCALE_enUS, BigNumber());
        HealRulePlayer healer(session, 1);
        HealRuleUnit other(2);
        HealRuleUnit healed(3);
        SpellEntry const* hymn = sSpellStore.LookupEntry(kSpellHymnHeal);
        SpellEntry const* otherHeal = sSpellStore.LookupEntry(kOtherClassNoneHeal);
        REQUIRE(hymn != NULL && otherHeal != NULL);
        uint16 const holySheet = uint16(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_HOLY);

        // His holy crit at 100: the Hymn's heal crits; the other class-none heal never rolls.
        healer.SetFloatValue(holySheet, 100.0f);
        CHECK(healer.IsSpellCrit(&healed, hymn, SPELL_SCHOOL_MASK_HOLY, BASE_ATTACK, HEAL));
        CHECK(!healer.IsSpellCrit(&healed, otherHeal, SPELL_SCHOOL_MASK_HOLY, BASE_ATTACK, HEAL));

        // At 0, nothing crits.
        healer.SetFloatValue(holySheet, 0.0f);
        CHECK(!healer.IsSpellCrit(&healed, hymn, SPELL_SCHOOL_MASK_HOLY, BASE_ATTACK, HEAL));

        // His crit-from-caster aura at 100 on the healed unit, its mask naming the class bit: the Hymn's heal crits;
        // the other class-none heal still never rolls; the mask decides, not the kind of hit, so the same spell read
        // as a hit takes the aura too.
        SpellAuraHolder* own = ListedAura(healed, kSerenityLike, SPELL_AURA_MOD_CRIT_FROM_CASTER, 100,
                                          healer.GetObjectGuid());
        CHECK(healer.IsSpellCrit(&healed, hymn, SPELL_SCHOOL_MASK_HOLY, BASE_ATTACK, HEAL));
        CHECK(!healer.IsSpellCrit(&healed, otherHeal, SPELL_SCHOOL_MASK_HOLY, BASE_ATTACK, HEAL));
        CHECK(healer.IsSpellCrit(&healed, hymn, SPELL_SCHOOL_MASK_HOLY, BASE_ATTACK, SPELL_DIRECT_DAMAGE));
        healed.Unlist(SPELL_AURA_MOD_CRIT_FROM_CASTER);
        delete own;

        // The other caster's: nothing crits.
        SpellAuraHolder* others = ListedAura(healed, kSerenityLike, SPELL_AURA_MOD_CRIT_FROM_CASTER, 100,
                                             other.GetObjectGuid());
        CHECK(!healer.IsSpellCrit(&healed, hymn, SPELL_SCHOOL_MASK_HOLY, BASE_ATTACK, HEAL));
        healed.Unlist(SPELL_AURA_MOD_CRIT_FROM_CASTER);
        delete others;
    }
    ForgetHealRuleRows();
    CHECK(sSpellStore.LookupEntry(kSpellHymnHeal) == NULL);
}

TEST(SpellTables_EchoOfLightsHealIsTheHealThatIgnoresTheHealingTakenPercent)
{
    CHECK(Spells::HealIgnoresTakenPercent(77489));

    // Echo of Light's mastery (77485), Divine Hymn's heal (64844), Lightwell's Renew (7001), Guardian Spirit (47788),
    // Flash Heal (2061) and an id no table holds do not
    for (uint32 spellId : { 77485u, 64844u, 7001u, 47788u, 2061u, 12345u, 0u })
    {
        CHECK(!Spells::HealIgnoresTakenPercent(spellId));
    }

    // The table holds exactly its one row
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::HealIgnoresTakenPercent(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(1));
}

// Echo of Light's heal (77489) and Divine Plea (54428) stand together. The rows are the client's shapes, built in the
// stores: both of icon 2821, the heal a spell of no class options whose effect 0 is a periodic heal, Divine Plea a
// paladin spell (class set 10, mask 0 / 0x1) whose effect 0 restores mana over time and whose effect 1 is a percent
// spell modifier, at an index the heal has no effect at, so the generic same-icon rule would keep them apart; beside a
// third aura of that icon and the heal's shape (the encounters' Fountain of Light and Twilight Renewal are such
// auras), which the rule keeps from standing beside either. The test takes the spell rows out of the spell store
// again; the class options and the effects stay with the static rows they point at.
namespace
{
    const uint32 kEchoOfLightHeal = 77489;
    const uint32 kDivinePlea = 54428;
    const uint32 kOtherEchoIconAura = 94345;
    const uint32 kOptionsDivinePlea = 94466;
    const uint32 kEchoIcon = 2821;

    SpellClassOptionsEntry s_optionsDivinePlea;
    ServerSpell s_echoIconRows[3];
    SpellEffectEntry s_divinePleaModifier;

    /// Puts the heal, Divine Plea and the third aura into the spell store, Divine Plea's class options into theirs and
    /// the effects beside them; the class options and the effects once.
    void StoreEchoIconRows()
    {
        static bool stored = false;
        uint32 const ids[3] = { kEchoOfLightHeal, kDivinePlea, kOtherEchoIconAura };
        for (std::size_t i = 0; i < 3; ++i)
        {
            SpellEntry& row = s_echoIconRows[i].Entry();
            row.ID = ids[i];
            row.SpellIconID = kEchoIcon;
            row.ClassOptionsID = ids[i] == kDivinePlea ? kOptionsDivinePlea : 0;
            sSpellStore.SetEntry(ids[i], &row);
            if (stored)
            {
                continue;
            }
            SpellEffectEntry& effect = s_echoIconRows[i].effect;
            effect.SpellID = ids[i];
            effect.EffectIndex = EFFECT_INDEX_0;
            effect.Effect = SPELL_EFFECT_APPLY_AURA;
            effect.EffectAura = ids[i] == kDivinePlea ? SPELL_AURA_OBS_MOD_MANA : SPELL_AURA_PERIODIC_HEAL;
            AddSpellEffectEntry(&effect);
        }
        if (!stored)
        {
            s_optionsDivinePlea.SpellClassSet = SPELLFAMILY_PALADIN;
            s_optionsDivinePlea.SpellClassMask = ClassFamilyMask(UI64LIT(0), 0x1);
            sSpellClassOptionsStore.SetEntry(kOptionsDivinePlea, &s_optionsDivinePlea);
            s_divinePleaModifier.SpellID = kDivinePlea;
            s_divinePleaModifier.EffectIndex = EFFECT_INDEX_1;
            s_divinePleaModifier.Effect = SPELL_EFFECT_APPLY_AURA;
            s_divinePleaModifier.EffectAura = SPELL_AURA_ADD_PCT_MODIFIER;
            AddSpellEffectEntry(&s_divinePleaModifier);
        }
        stored = true;
    }

    /// Takes them out of the spell store.
    void ForgetEchoIconRows()
    {
        for (uint32 spellId : { kEchoOfLightHeal, kDivinePlea, kOtherEchoIconAura })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }
}

TEST(SpellTables_EchoOfLightsHealAndDivinePleaStandTogetherInEitherOrder)
{
    StoreEchoIconRows();
    CHECK(sSpellStore.LookupEntry(kDivinePlea)->GetSpellFamilyName() == SPELLFAMILY_PALADIN);
    CHECK(sSpellStore.LookupEntry(kEchoOfLightHeal)->GetSpellClassOptions() == NULL);

    // The heal arriving beside Divine Plea keeps it, and Divine Plea arriving beside the heal keeps it.
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kEchoOfLightHeal, kDivinePlea));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kDivinePlea, kEchoOfLightHeal));

    // The generic rule stands for the icon's other pairs: the third aura against each of them, both ways.
    for (uint32 spellId : { kEchoOfLightHeal, kDivinePlea })
    {
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherEchoIconAura, spellId));
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(spellId, kOtherEchoIconAura));
    }

    // Divine Aegis and Power Word: Shield still stand together beside them.
    StorePriestAbsorbs();
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kDivineAegis, kPowerWordShield));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kPowerWordShield, kDivineAegis));
    ForgetPriestAbsorbs();

    ForgetEchoIconRows();
    CHECK(sSpellStore.LookupEntry(kEchoOfLightHeal) == NULL);
    CHECK(sSpellStore.LookupEntry(kDivinePlea) == NULL);
}

// Holy Word: Sanctuary's caster aura (88685) and Divine Hymn's healing buff (64844) stand together. The rows are the
// client's shapes, built in the stores: each a priest spell (class set 6) of icon 2845, Sanctuary on mask 0x200000 /
// 0 / 0x400000 and the buff on mask 0 / 0 / 0x4, beside a third priest aura of that icon, which the generic same-icon
// rule keeps from standing beside either. The rows hold no effect: the rule reads the effects only for a spell
// modifier, which neither of the client's two holds. The test takes the spell rows out of the spell store again.
namespace
{
    const uint32 kSanctuaryAura = 88685;
    const uint32 kHymnBuff = 64844;
    const uint32 kOtherSanctuaryIconAura = 94343;
    const uint32 kOptionsSanctuary = 94467;
    const uint32 kOptionsHymnBuff = 94468;
    const uint32 kSanctuaryIcon = 2845;

    SpellClassOptionsEntry s_optionsSanctuary;
    SpellClassOptionsEntry s_optionsHymnBuff;
    ServerSpell s_sanctuaryIconRows[3];

    /// Puts Sanctuary's aura, the Hymn's buff and the third aura into the spell store and their class options into
    /// theirs; the class options once.
    void StoreSanctuaryIconRows()
    {
        static bool stored = false;
        if (!stored)
        {
            stored = true;
            s_optionsSanctuary.SpellClassSet = SPELLFAMILY_PRIEST;
            s_optionsSanctuary.SpellClassMask = ClassFamilyMask(UI64LIT(0x200000), 0x400000);
            s_optionsHymnBuff.SpellClassSet = SPELLFAMILY_PRIEST;
            s_optionsHymnBuff.SpellClassMask = ClassFamilyMask(UI64LIT(0), 0x4);
            sSpellClassOptionsStore.SetEntry(kOptionsSanctuary, &s_optionsSanctuary);
            sSpellClassOptionsStore.SetEntry(kOptionsHymnBuff, &s_optionsHymnBuff);
        }
        uint32 const ids[3] = { kSanctuaryAura, kHymnBuff, kOtherSanctuaryIconAura };
        for (std::size_t i = 0; i < 3; ++i)
        {
            SpellEntry& row = s_sanctuaryIconRows[i].Entry();
            row.ID = ids[i];
            row.SpellIconID = kSanctuaryIcon;
            row.ClassOptionsID = ids[i] == kSanctuaryAura ? kOptionsSanctuary : kOptionsHymnBuff;
            sSpellStore.SetEntry(ids[i], &row);
        }
    }

    /// Takes them out of the spell store.
    void ForgetSanctuaryIconRows()
    {
        for (uint32 spellId : { kSanctuaryAura, kHymnBuff, kOtherSanctuaryIconAura })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }
}

TEST(SpellTables_SanctuarysAuraAndDivineHymnsBuffStandTogetherInEitherOrder)
{
    StoreSanctuaryIconRows();

    // Either arriving beside the other keeps it.
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kSanctuaryAura, kHymnBuff));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kHymnBuff, kSanctuaryAura));

    // The generic rule stands for the icon's other pairs: the third aura against each of them, both ways.
    for (uint32 spellId : { kSanctuaryAura, kHymnBuff })
    {
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherSanctuaryIconAura, spellId));
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(spellId, kOtherSanctuaryIconAura));
    }

    // The two pairs of the priest's earlier waves still stand together beside them, and the generic rule still keeps
    // the third priest absorb from either of the first.
    StorePriestAbsorbs();
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kDivineAegis, kPowerWordShield));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kPowerWordShield, kDivineAegis));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherPriestAbsorb, kPowerWordShield));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherPriestAbsorb, kDivineAegis));
    ForgetPriestAbsorbs();
    StoreEchoIconRows();
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kEchoOfLightHeal, kDivinePlea));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kDivinePlea, kEchoOfLightHeal));
    ForgetEchoIconRows();

    ForgetSanctuaryIconRows();
    CHECK(sSpellStore.LookupEntry(kSanctuaryAura) == NULL);
    CHECK(sSpellStore.LookupEntry(kHymnBuff) == NULL);
}

TEST(SpellTables_TheShadowfiendsSummonAndTheRetributionGuardiansAreTheSummonsWhosePetAssists)
{
    CHECK(Spells::SummonedPetAssists(34433));
    CHECK(Spells::SummonedPetAssists(86698));

    // The other pets' summons keep Defensive: the water elemental (31687), the warlock's imp (688), voidwalker (697),
    // succubus (712), felhunter (691) and felguard (30146), Inferno (1122), and the other two forms of Guardian of
    // Ancient Kings (Protection's 86659, Holy's 86669), Guardian of Ancient Kings itself (86150), Dancing Rune Weapon
    // (49028) and an id no table holds.
    for (uint32 spellId : { 31687u, 688u, 697u, 712u, 691u, 30146u, 1122u, 86659u, 86669u, 86150u, 49028u, 12345u, 0u })
    {
        CHECK(!Spells::SummonedPetAssists(spellId));
    }

    // The table holds exactly its two rows.
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::SummonedPetAssists(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(2));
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

TEST(SpellTables_ImprovedDevouringPlaguesHitAndConflagratesHitAreTheDamageSpellsThatTakeNoDoneBonus)
{
    CHECK(Spells::DamageTakesNoDoneBonus(12723));
    CHECK(Spells::DamageTakesNoDoneBonus(63675));
    CHECK(Spells::DamageTakesNoDoneBonus(17962));
    CHECK(Spells::DamageTakesNoDoneBonus(85421));
    CHECK(Spells::DamageTakesNoDoneBonus(85455));

    // The plague whose tick it is cast for, the talent's ranks, other shadow damage, the heals the heal table names,
    // Immolate whose tick Conflagrate's hit is a share of, Shadowflame's cone, Bane of Havoc's bane and tracker (the copy
    // is the one spell of the three that deals damage) and an id no table holds take their casters' bonus as before.
    for (uint32 spellId : { 2944u, 63625u, 63626u, 589u, 8092u, 15407u, 49821u, 63544u, 56160u, 348u, 47897u, 47960u, 80240u, 85466u, 12345u, 0u })
    {
        CHECK(!Spells::DamageTakesNoDoneBonus(spellId));
    }

    // The damage table and the heal table are two tables: neither holds a row of the other.
    CHECK(!Spells::HealTakesNoDoneBonus(63675));
    CHECK(!Spells::HealTakesNoDoneBonus(17962));
    CHECK(!Spells::DamageTakesNoDoneBonus(63544));
    CHECK(!Spells::DamageTakesNoDoneBonus(56160));

    // The table holds exactly its five rows.
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::DamageTakesNoDoneBonus(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(5));
}

TEST(SpellTables_DeepWoundsBleedAloneRollsItsUnspentDamageByTable)
{
    CHECK(Spells::RollsUnspentDamage(12721));

    // Ignite rolls by its own attribute, not by the table; the Deep Wounds talent ranks, Rend's bleed and an id no
    // table holds do not roll.
    for (uint32 spellId : { 12654u, 12834u, 12849u, 12867u, 94009u, 12345u, 0u })
    {
        CHECK(!Spells::RollsUnspentDamage(spellId));
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::RollsUnspentDamage(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(1));
}

TEST(SpellTables_RagingBlowsTwoHitsAndHandOfLightRollNoAvoidanceOfTheirOwn)
{
    // The main-hand hit (96103) and the off-hand hit (85384): the blow (85288) rolled miss, dodge and parry for both.
    CHECK(Spells::RollsNoAvoidance(96103));
    CHECK(Spells::RollsNoAvoidance(85384));
    // Hand of Light's hit (96172): never dodged or parried, whatever its parent's hit rolled.
    CHECK(Spells::RollsNoAvoidance(96172));

    // The blow itself rolls, as do Slam's hits, Whirlwind's, Mutilate's and Stormstrike's hits (the data's same
    // pattern, not built), Bloodthirst, the parents of Hand of Light (Templar's Verdict, Crusader Strike, Divine
    // Storm), and an id no table holds.
    for (uint32 spellId : { 85288u, 50782u, 50783u, 81101u, 97992u, 44949u, 5374u, 27576u, 32175u, 32176u, 23881u,
                            85256u, 35395u, 53385u, 12345u, 0u })
    {
        CHECK(!Spells::RollsNoAvoidance(spellId));
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::RollsNoAvoidance(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(3));
}

TEST(SpellTables_TitanGripHoldsTheAxesMacesSwordsFistsAndDaggersAndNotThePolearmsNorTheStaves)
{
    // Titan's Grip's weapon mask in the client data (46917: 41395) names the item subclasses 0 and 1 (axes), 4 and 5
    // (maces), 7 and 8 (swords), 13 (fist weapons) and 15 (daggers).
    for (uint32 subclass : { 0u, 1u, 4u, 5u, 7u, 8u, 13u, 15u })
    {
        CHECK(Spells::TitanGripHolds(subclass));
    }

    // The two-handed weapons it does not hold: the polearm (6) and the staff (10), and every other subclass, the
    // bows (2), guns (3), the exotics (11, 12), the miscellaneous (14), thrown (16), spears (17), crossbows (18),
    // wands (19), fishing poles (20) and a subclass past the mask's width.
    for (uint32 subclass : { 2u, 3u, 6u, 9u, 10u, 11u, 12u, 14u, 16u, 17u, 18u, 19u, 20u, 31u, 32u, 200u })
    {
        CHECK(!Spells::TitanGripHolds(subclass));
    }

    uint32 held = 0;
    for (uint32 subclass = 0; subclass < 64; ++subclass)
    {
        if (Spells::TitanGripHolds(subclass))
        {
            ++held;
        }
    }
    CHECK_EQ(held, uint32(8));
}

TEST(SpellTables_AnItemSubclassMaskHoldsItsBitsAndNoSubclassPastTheWord)
{
    CHECK(Spells::ItemSubclassInMask(41395, 1));
    CHECK(!Spells::ItemSubclassInMask(41395, 6));
    CHECK(Spells::ItemSubclassInMask(1 << 10, 10));
    CHECK(!Spells::ItemSubclassInMask(1 << 10, 9));
    CHECK(!Spells::ItemSubclassInMask(0, 0));

    // The all-bits mask a spell with no equipped item restriction could hold: every subclass of the word, none past it.
    CHECK(Spells::ItemSubclassInMask(-1, 0));
    CHECK(Spells::ItemSubclassInMask(-1, 31));
    CHECK(!Spells::ItemSubclassInMask(-1, 32));
}

TEST(SpellTables_ImmolateAloneSetsTheConflagrateStateOfAHolder)
{
    CHECK_EQ(int(Spells::HolderAuraState(348)), int(AURA_STATE_CONFLAGRATE));

    // Shadowflame's damage over time no longer sets it (the old mask did), nor do Conflagrate itself, Unstable
    // Affliction, the NPC ranks of Immolate, the spells the other classes' states come from, nor an id no table holds.
    for (uint32 spellId : { 47960u, 47897u, 17962u, 30108u, 44267u, 46191u, 172u, 5782u, 31803u, 12345u, 0u })
    {
        CHECK_EQ(int(Spells::HolderAuraState(spellId)), int(Spells::NoAuraState));
    }
    CHECK_EQ(int(Spells::NoAuraState), 0);

    // The table holds exactly its fourteen rows (Immolate, the two Victorious holders and the eleven seals).
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::HolderAuraState(spellId) != Spells::NoAuraState)
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(14));
}

TEST(SpellTables_BothVictoriousHoldersSetVictoryRushsState)
{
    CHECK_EQ(int(Spells::HolderAuraState(32216)), int(AURA_STATE_WARRIOR_VICTORY_RUSH));
    CHECK_EQ(int(Spells::HolderAuraState(82368)), int(AURA_STATE_WARRIOR_VICTORY_RUSH));
    CHECK_EQ(int(Spells::HolderAuraState(348)), int(AURA_STATE_CONFLAGRATE));

    // The spells around them (the Victorious proc 32215, Victory Rush 34428, the trigger 80128) set none.
    for (uint32 spellId : { 32215u, 34428u, 80128u, 32217u, 82369u })
    {
        CHECK_EQ(int(Spells::HolderAuraState(spellId)), int(Spells::NoAuraState));
    }
}

TEST(SpellTables_ShadowformAndItsTwoLooksAreTheOnlyPairsOfTheLookTable)
{
    CHECK(Spells::IsShadowformWithItsLook(15473, 107903));
    CHECK(Spells::IsShadowformWithItsLook(15473, 107904));

    // The form comes first: the answer is for the pair in that order, and the looks are not a pair of each other.
    CHECK(!Spells::IsShadowformWithItsLook(107903, 15473));
    CHECK(!Spells::IsShadowformWithItsLook(107904, 15473));
    CHECK(!Spells::IsShadowformWithItsLook(107903, 107904));
    CHECK(!Spells::IsShadowformWithItsLook(15473, 15473));

    // Glyph of Shadow (107906), the form's own boost (49868), the second form visual (105431) and an id no table holds
    // are no look of the form.
    for (uint32 spellId : { 107906u, 49868u, 105431u, 12345u, 0u })
    {
        CHECK(!Spells::IsShadowformWithItsLook(15473, spellId));
    }
    CHECK(!Spells::IsShadowformWithItsLook(0, 107903));
    CHECK(!Spells::IsShadowformWithItsLook(49868, 107903));
}

TEST(SpellTables_JinxSecondariesAndTheFourCostAurasAreTheOnlyPairsOfTheJinxTables)
{
    for (uint32 secondaryId : { 85547u, 86105u })
    {
        for (uint32 costId : { 85539u, 85540u, 85541u, 85542u })
        {
            CHECK(Spells::IsJinxSecondaryWithACostAura(secondaryId, costId));
            // The secondary comes first: the answer is for the pair in that order.
            CHECK(!Spells::IsJinxSecondaryWithACostAura(costId, secondaryId));
        }
    }

    // The two secondaries are no pair of each other, nor the cost auras; the curses themselves (Curse of the Elements
    // 1490, Curse of Weakness 702), the talents (18179, 85479) and an id no table holds are in neither table.
    CHECK(!Spells::IsJinxSecondaryWithACostAura(85547, 86105));
    CHECK(!Spells::IsJinxSecondaryWithACostAura(85539, 85540));
    for (uint32 spellId : { 1490u, 702u, 18179u, 85479u, 12345u, 0u })
    {
        CHECK(!Spells::IsJinxSecondaryWithACostAura(spellId, 85539));
        CHECK(!Spells::IsJinxSecondaryWithACostAura(86105, spellId));
    }
}

TEST(SpellTables_TheSixWarlockPetScalingPassivesAreTheOnlyPetScalingPassives)
{
    for (uint32 spellId : { 34947u, 34956u, 34957u, 34958u, 61013u, 89953u })
    {
        CHECK(Spells::PetScalingPassive(spellId));
    }

    // The scaling passives of the hunter's pet (34902), the death knight's ghoul (54566) and the mage's elemental
    // (89764), Kindred Spirits (88680), the demons' two shared passives (35695, 35697), Glyph of Voidwalker (56247),
    // the ids beside the six and an id no table holds are no warlock scaling passive.
    for (uint32 spellId : { 34902u, 54566u, 89764u, 88680u, 35695u, 35697u, 56247u, 34946u, 34948u, 34955u, 34959u,
                            61012u, 61014u, 89952u, 89954u, 12345u, 0u })
    {
        CHECK(!Spells::PetScalingPassive(spellId));
    }

    // The table holds exactly its six rows.
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::PetScalingPassive(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(6));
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

TEST(SpellTables_BaneOfDoomBaneOfAgonyAndBaneOfHavocAreTheOnlyWarlockBanes)
{
    for (uint32 spellId : { 603u, 980u, 80240u })
    {
        CHECK(Spells::IsWarlockBane(spellId));
    }

    // The four curses (Weakness 702, the Elements 1490, Tongues 1714, Exhaustion 18223), the old Curse of Agony and its
    // two copies (18671, 69404, 71112), the spells beside the three and an id no table holds are no bane.
    for (uint32 spellId : { 702u, 1490u, 1714u, 18223u, 18671u, 69404u, 71112u, 602u, 604u, 979u, 981u, 80239u, 80241u,
                            12345u, 0u })
    {
        CHECK(!Spells::IsWarlockBane(spellId));
    }

    // The table holds exactly its three rows.
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::IsWarlockBane(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(3));
}

TEST(SpellTables_TheSixDemonSpellsAreTheOnlyOnesThatStartOnAutocast)
{
    // Shadow Bite 54049, Spell Lock 19647, Torment 3716, Blood Pact 6307, Fel Intelligence 54424 and the Felguard's
    // Legion Strike 30213.
    for (uint32 spellId : { 3716u, 6307u, 19647u, 30213u, 54049u, 54424u })
    {
        CHECK(Spells::DemonAutocastsByDefault(spellId));
    }

    // Devour Magic (19505) and its heal (19658) stay off, as do the other demons' spells (Firebolt 3110, Lash of Pain
    // 7814, Seduction 6358, Sacrifice 7812, Suffering 17735), the Felguard's other spells (Pursuit 30151, Axe Toss
    // 89766, Felstorm 89751), a hunter pet's Bite (17253), the Water Elemental's Waterbolt (31707), the ids beside each
    // of the six and one no table holds.
    for (uint32 spellId : { 19505u, 19658u, 3110u, 7814u, 6358u, 7812u, 17735u, 30151u, 89766u, 89751u, 17253u, 31707u,
                            3715u, 3717u, 6306u, 6308u, 19646u, 19648u, 30212u, 30214u, 54048u, 54050u, 54423u, 54425u,
                            12345u, 0u })
    {
        CHECK(!Spells::DemonAutocastsByDefault(spellId));
    }

    // The table holds exactly its six rows.
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 100000; ++spellId)
    {
        if (Spells::DemonAutocastsByDefault(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(6));
}

TEST(SpellTables_InquisitionIsTheOnlySpellThatLastsItsDurationForEachHolyPower)
{
    // Inquisition 84963 lasts its 4 s for each Holy Power the cast spent; Word of Glory (85673), Guardian of Ancient
    // Kings (86150), Avenging Wrath (31884), the Zealotry that gives Inquisition its free cast (85696), the ids beside
    // 84963 and ids no table holds last their own duration.
    CHECK(Spells::LastsPerHolyPower(84963));
    for (uint32 spellId : { 85673u, 86150u, 31884u, 85696u, 84962u, 84964u, 12345u, 0u })
    {
        CHECK(!Spells::LastsPerHolyPower(spellId));
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::LastsPerHolyPower(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(1));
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
    // three of the four, and the hunter, ghoul and mage scaling passives and Kindred Spirits, which no table names.
    CHECK(!Spells::LearnedAsFamilyPassive(0, 12345));
    CHECK(!Spells::LearnedAsFamilyPassive(all & ~ability, 12345));
    CHECK(!Spells::LearnedAsFamilyPassive(all & ~passive, 12345));
    CHECK(!Spells::LearnedAsFamilyPassive(all & ~unk7, 12345));
    CHECK(!Spells::LearnedAsFamilyPassive(all & ~unk8, 12345));
    CHECK(!Spells::LearnedAsFamilyPassive(0x1c0, 34902));
    CHECK(!Spells::LearnedAsFamilyPassive(0x1c0, 54566));
    CHECK(!Spells::LearnedAsFamilyPassive(0x1c0, 89764));
    CHECK(!Spells::LearnedAsFamilyPassive(0x1c0, 88680));

    // The six warlock scaling passives, whose attributes in the client's data are 0x140 (34947) and 0x1c0 (the other
    // five), lack the ability bit: the table names them, and takes no other spell of the same attributes.
    for (uint32 spellId : { 34947u, 34956u, 34957u, 34958u, 61013u, 89953u })
    {
        CHECK(Spells::LearnedAsFamilyPassive(spellId == 34947u ? 0x140 : 0x1c0, spellId));
    }
}

// Shadowform (15473) and its looks (107903, 107904) stand together. The rows are the client's shapes, built in the
// stores: priest spells (class set 6, mask 0) of icon 1552, with no effect, which the same-icon rule reads only for a
// spell modifier that neither the form nor a look holds, beside a third priest aura of that icon, which the generic rule
// keeps from standing beside any of them. The test takes the spell rows out of the spell store again.
namespace
{
    const uint32 kShadowform = 15473;
    const uint32 kShadowformLook = 107903;
    const uint32 kShadowformGlyphedLook = 107904;
    const uint32 kOtherShadowformIconAura = 94346;
    const uint32 kOptionsShadowform = 94469;
    const uint32 kShadowformIcon = 1552;

    SpellClassOptionsEntry s_optionsShadowform;
    ServerSpell s_shadowformIconRows[4];

    /// Puts the form, its two looks and the third aura into the spell store and their class options into theirs; the
    /// class options once.
    void StoreShadowformIconRows()
    {
        static bool stored = false;
        if (!stored)
        {
            stored = true;
            s_optionsShadowform.SpellClassSet = SPELLFAMILY_PRIEST;
            s_optionsShadowform.SpellClassMask = ClassFamilyMask(UI64LIT(0), 0);
            sSpellClassOptionsStore.SetEntry(kOptionsShadowform, &s_optionsShadowform);
        }
        uint32 const ids[4] = { kShadowform, kShadowformLook, kShadowformGlyphedLook, kOtherShadowformIconAura };
        for (std::size_t i = 0; i < 4; ++i)
        {
            SpellEntry& row = s_shadowformIconRows[i].Entry();
            row.ID = ids[i];
            row.SpellIconID = kShadowformIcon;
            row.ClassOptionsID = kOptionsShadowform;
            sSpellStore.SetEntry(ids[i], &row);
        }
    }

    /// Takes them out of the spell store.
    void ForgetShadowformIconRows()
    {
        for (uint32 spellId : { kShadowform, kShadowformLook, kShadowformGlyphedLook, kOtherShadowformIconAura })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }
}

TEST(SpellTables_ShadowformAndItsLookStandTogetherInEitherOrder)
{
    StoreShadowformIconRows();

    // The look arriving beside the form keeps it, and the form arriving beside a look keeps it, for both looks.
    for (uint32 look : { kShadowformLook, kShadowformGlyphedLook })
    {
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(look, kShadowform));
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kShadowform, look));
    }

    // The generic rule stands for the icon's other pairs: the two looks against each other, and the third aura against
    // each of the three, both ways.
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kShadowformLook, kShadowformGlyphedLook));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kShadowformGlyphedLook, kShadowformLook));
    for (uint32 spellId : { kShadowform, kShadowformLook, kShadowformGlyphedLook })
    {
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherShadowformIconAura, spellId));
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(spellId, kOtherShadowformIconAura));
    }

    ForgetShadowformIconRows();
    CHECK(sSpellStore.LookupEntry(kShadowform) == NULL);
    CHECK(sSpellStore.LookupEntry(kShadowformLook) == NULL);
}

namespace
{
    const uint32 kAftermathDaze = 18118;
    const uint32 kAftermathStun = 85387;
    const uint32 kBaneOfHavoc = 80240;
    const uint32 kHavocTracker = 85466;
    const uint32 kOtherIcon11Aura = 94300;
    const uint32 kOtherIcon5005Aura = 94340;
    const uint32 kOptionsWarlockPairs = 94341;
    const uint32 kDazeIcon = 11;
    const uint32 kHavocIcon = 5005;

    SpellClassOptionsEntry s_optionsWarlockPairs;
    ServerSpell s_warlockPairRows[6];

    /// Puts the two pairs the warlock's talents add to the stacking table into the spell store, each pair's spells and
    /// one other aura of their icon beside them: Aftermath's daze and stun (icon 11, no class set), Bane of Havoc (a
    /// warlock spell) and its tracker (no class set, as the client's data has it) of icon 5005, and a warlock aura of
    /// icon 5005 the table does not name. None has an effect, so no spell modifier exempts the generic same-icon rule.
    void StoreWarlockPairRows()
    {
        static bool stored = false;
        if (!stored)
        {
            stored = true;
            s_optionsWarlockPairs.SpellClassSet = SPELLFAMILY_WARLOCK;
            s_optionsWarlockPairs.SpellClassMask = ClassFamilyMask(UI64LIT(0), 0);
            sSpellClassOptionsStore.SetEntry(kOptionsWarlockPairs, &s_optionsWarlockPairs);
        }
        struct Row
        {
            uint32 spellId;
            uint32 icon;
            uint32 options;
        };
        Row const rows[6] =
        {
            { kAftermathDaze, kDazeIcon, 0 }, { kAftermathStun, kDazeIcon, 0 }, { kOtherIcon11Aura, kDazeIcon, 0 },
            { kBaneOfHavoc, kHavocIcon, kOptionsWarlockPairs }, { kHavocTracker, kHavocIcon, 0 },
            { kOtherIcon5005Aura, kHavocIcon, kOptionsWarlockPairs },
        };
        for (std::size_t i = 0; i < 6; ++i)
        {
            SpellEntry& row = s_warlockPairRows[i].Entry();
            row.ID = rows[i].spellId;
            row.SpellIconID = rows[i].icon;
            row.ClassOptionsID = rows[i].options;
            sSpellStore.SetEntry(rows[i].spellId, &row);
        }
    }

    /// Takes them out of the spell store.
    void ForgetWarlockPairRows()
    {
        for (uint32 spellId : { kAftermathDaze, kAftermathStun, kOtherIcon11Aura, kBaneOfHavoc, kHavocTracker,
                                kOtherIcon5005Aura })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }
}

TEST(SpellTables_AftermathsDazeAndStunStandTogetherInEitherOrder)
{
    StoreWarlockPairRows();

    // The two share an icon and have no modifier effect, so the generic rule would have either replace the other; the
    // warlock's table answers first, in either order.
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kAftermathDaze, kAftermathStun));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kAftermathStun, kAftermathDaze));

    // The generic rule stands for another aura of their icon, against each of the two, both ways.
    for (uint32 spellId : { kAftermathDaze, kAftermathStun })
    {
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherIcon11Aura, spellId));
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(spellId, kOtherIcon11Aura));
    }

    // The table's own answer, both ways.
    CHECK_EQ(int(Spells::WarlockStackingAnswer(kAftermathDaze, kAftermathStun)), int(Spells::WARLOCK_STACKING_STACK));
    CHECK_EQ(int(Spells::WarlockStackingAnswer(kAftermathStun, kAftermathDaze)), int(Spells::WARLOCK_STACKING_STACK));

    ForgetWarlockPairRows();
    CHECK(sSpellStore.LookupEntry(kAftermathDaze) == NULL);
}

TEST(SpellTables_BaneOfHavocAndItsTrackerStandTogetherInEitherOrder)
{
    StoreWarlockPairRows();

    // Bane of Havoc (a warlock spell) and its tracker (no class set) share an icon and are neither passive: another
    // warlock's Havoc would take his tracker off a warlock, and his own tracker would take an enemy's Havoc off him. The
    // table answers first, in either order.
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kBaneOfHavoc, kHavocTracker));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kHavocTracker, kBaneOfHavoc));

    // The generic rule stands for another aura of their icon, a warlock's too, against each of the two, both ways.
    for (uint32 spellId : { kBaneOfHavoc, kHavocTracker })
    {
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kOtherIcon5005Aura, spellId));
        CHECK(sSpellMgr.IsNoStackSpellDueToSpell(spellId, kOtherIcon5005Aura));
    }

    CHECK_EQ(int(Spells::WarlockStackingAnswer(kBaneOfHavoc, kHavocTracker)), int(Spells::WARLOCK_STACKING_STACK));
    CHECK_EQ(int(Spells::WarlockStackingAnswer(kHavocTracker, kBaneOfHavoc)), int(Spells::WARLOCK_STACKING_STACK));

    ForgetWarlockPairRows();
    CHECK(sSpellStore.LookupEntry(kBaneOfHavoc) == NULL);
}

TEST(SpellTables_TheMagesArmorsAndPolymorphsAreClassifiedById)
{
    for (uint32 spellId : { 6117u, 7302u, 30482u, 35915u, 35917u, 36881u, 79563u })
    {
        CHECK_EQ(int(Spells::MageSpellSpecific(spellId)), int(SPELL_MAGE_ARMOR));
    }
    for (uint32 spellId : { 118u, 28271u, 28272u, 61305u, 61721u, 53325u, 59634u, 61025u, 61780u, 71319u })
    {
        CHECK_EQ(int(Spells::MageSpellSpecific(spellId)), int(SPELL_MAGE_POLYMORPH));
    }

    // Blink, Fireball, Demon Armor (the warlock's table) and ids no table holds are normal
    for (uint32 spellId : { 0u, 12345u, 1953u, 133u, 687u })
    {
        CHECK_EQ(int(Spells::MageSpellSpecific(spellId)), int(SPELL_NORMAL));
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::MageSpellSpecific(spellId) != SPELL_NORMAL)
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(17));
}

TEST(SpellTables_TheMagesBlizzardChilledLivingBombIgnitePyroblastAndIntellectPairsStandTogetherInEitherOrder)
{
    // Blizzard and a Chilled or Cone of Cold, Living Bomb and Ignite (and Languish), Fireball (and a creature's Throw) and
    // Pyroblast, Arcane Brilliance or Intellect and Insight
    const uint32 pairs[][2] =
    {
        { 10, 12485 }, { 10, 6136 }, { 44457, 12654 }, { 82886, 71023 }, { 133, 11366 }, { 38557, 92315 }, { 18820, 1459 },
        { 18820, 32557 },
    };
    for (auto const& pair : pairs)
    {
        CHECK(Spells::MageSpellsStack(pair[0], pair[1]));
        CHECK(Spells::MageSpellsStack(pair[1], pair[0]));
    }

    // A spell beside itself, two kinds that no rule pairs, two spells of one kind, Blink and Improved Blink (family 0 in
    // the data, no rule), Mana Shield and the missing Detect Invisibility (132), Insight beside itself and 0 do not
    const uint32 apart[][2] =
    {
        { 10, 10 }, { 10, 133 }, { 133, 12654 }, { 1459, 13326 }, { 1953, 61995 }, { 1463, 132 }, { 18820, 18820 }, { 0, 10 },
    };
    for (auto const& pair : apart)
    {
        CHECK(!Spells::MageSpellsStack(pair[0], pair[1]));
        CHECK(!Spells::MageSpellsStack(pair[1], pair[0]));
    }

    // Each kind's partners, counted against one id of the partner kind: the table's 126 rows, each of one kind
    const uint32 probes[][2] =
    {
        { 12485, 14 }, { 10, 44 }, { 12654, 2 }, { 44457, 2 }, { 11366, 50 }, { 133, 2 }, { 18820, 11 }, { 1459, 1 },
    };
    for (auto const& probe : probes)
    {
        uint32 rows = 0;
        for (uint32 spellId = 0; spellId < 1000000; ++spellId)
        {
            if (Spells::MageSpellsStack(spellId, probe[0]))
            {
                ++rows;
            }
        }
        CHECK_EQ(rows, probe[1]);
    }
}

TEST(SpellTables_ThePriestsWellFedFoodsAreClassifiedById)
{
    // Blessed Sunfruit, Blessed Sunfruit Juice and Alterac Spring Water
    for (uint32 spellId : { 18125u, 18141u, 23697u })
    {
        CHECK_EQ(int(Spells::PriestSpellSpecific(spellId)), int(SPELL_WELL_FED));
    }

    // Mage Armor (the mage's table) and ids no table holds are normal
    for (uint32 spellId : { 0u, 12345u, 17u, 585u, 6117u })
    {
        CHECK_EQ(int(Spells::PriestSpellSpecific(spellId)), int(SPELL_NORMAL));
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::PriestSpellSpecific(spellId) != SPELL_NORMAL)
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(3));
}

TEST(SpellTables_ThePriestsDevouringPlagueChakraStarshardsShadowWordPainAndDispersionPairsStandTogetherInEitherOrder)
{
    // Devouring Plague and Chakra, a Starshards or a Holy Word and Shadow Word: Pain, Dispersion and its regeneration
    const uint32 pairs[][2] =
    {
        { 2944, 14751 }, { 27636, 589 }, { 88625, 27605 }, { 88684, 589 }, { 88685, 589 }, { 88686, 27605 },
        { 47585, 60069 },
    };
    for (auto const& pair : pairs)
    {
        CHECK(Spells::PriestSpellsStack(pair[0], pair[1]));
        CHECK(Spells::PriestSpellsStack(pair[1], pair[0]));
    }

    // A spell beside itself, two kinds that no rule pairs, two spells of one kind, Dispersion and Power Word: Shield's
    // Weakened Soul (6788 is not a row), Chakra and Shadow Word: Pain, 0, and the mage's Blizzard and Chilled (this
    // table says false) do not
    const uint32 apart[][2] =
    {
        { 2944, 2944 }, { 2944, 589 }, { 589, 27605 }, { 88625, 88684 }, { 47585, 63230 }, { 14751, 589 }, { 0, 2944 },
        { 10, 12485 },
    };
    for (auto const& pair : apart)
    {
        CHECK(!Spells::PriestSpellsStack(pair[0], pair[1]));
        CHECK(!Spells::PriestSpellsStack(pair[1], pair[0]));
    }

    // Each kind's partners, counted against one id of the partner kind: the table's 11 rows, each of one kind
    const uint32 probes[][2] =
    {
        { 14751, 1 }, { 2944, 1 }, { 589, 5 }, { 27636, 2 }, { 60069, 1 }, { 47585, 1 },
    };
    uint32 sum = 0;
    for (auto const& probe : probes)
    {
        uint32 rows = 0;
        for (uint32 spellId = 0; spellId < 1000000; ++spellId)
        {
            if (Spells::PriestSpellsStack(spellId, probe[0]))
            {
                ++rows;
            }
        }
        CHECK_EQ(rows, probe[1]);
        sum += rows;
    }
    CHECK_EQ(sum, uint32(11));
}

TEST(SpellTables_DragonsBreathShackleUndeadAndTheirGlyphsAreTheDisorientGroup)
{
    for (uint32 spellId : { 31661u, 35250u, 37289u, 56373u, 9484u, 40135u, 57986u })
    {
        CHECK_EQ(int(Spells::DiminishingGroupOf(spellId)), int(DIMINISHING_DISORIENT));
    }

    // Deep Freeze, Mind Control, Psychic Scream and ids no table holds have none
    for (uint32 spellId : { 0u, 12345u, 44572u, 605u, 8122u })
    {
        CHECK_EQ(int(Spells::DiminishingGroupOf(spellId)), int(DIMINISHING_NONE));
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::DiminishingGroupOf(spellId) != DIMINISHING_NONE)
        {
            ++rows;
        }
    }
    // the seven rows of the mage and the priest, and Hamstring's two
    CHECK_EQ(rows, uint32(9));
}

TEST(SpellTables_HamstringAndImprovedHamstringAreTheLimitOnlyGroup)
{
    // the warrior's rows: the duration limit of a hit on a player, which the family's mask 0x2 gave both
    for (uint32 spellId : { 1715u, 24428u })
    {
        CHECK_EQ(int(Spells::DiminishingGroupOf(spellId)), int(DIMINISHING_LIMITONLY));
    }

    // Rend (94009), Thunder Clap (6343), Sunder Armor (7386) and Overpower (7384) hold none
    for (uint32 spellId : { 94009u, 6343u, 7386u, 7384u })
    {
        CHECK_EQ(int(Spells::DiminishingGroupOf(spellId)), int(DIMINISHING_NONE));
    }
}

TEST(SpellTables_ZeroDispelTakesNone_NamesCleanseSpiritAndShamanisticRage)
{
    CHECK(Spells::ZeroDispelTakesNone(51886));
    CHECK(Spells::ZeroDispelTakesNone(30823));

    // The other zero dispels (Cleanse, Remove Corruption, the creature and quest spells), the improvements that add to
    // the effect and ids no table holds keep the 0-means-1 reading.
    for (uint32 spellId : { 4987u, 2782u, 36544u, 77130u, 63280u, 12345u, 0u })
    {
        CHECK(!Spells::ZeroDispelTakesNone(spellId));
    }
}

TEST(SpellTables_ChainJumpRadius_IsTwelveAndAHalfYardsForChainHealAndTheEnginesRadiusForTheRest)
{
    CHECK(Spells::ChainJumpRadius(1064) == 12.5f);

    // Chain Lightning, its overload, a creature's Chain Heal and ids no table holds keep CHAIN_SPELL_JUMP_RADIUS
    for (uint32 spellId : { 421u, 45297u, 14900u, 0u, 12345u })
    {
        CHECK(Spells::ChainJumpRadius(spellId) == float(CHAIN_SPELL_JUMP_RADIUS));
    }
}

TEST(SpellTables_TheShamansElementalShieldsAreClassifiedById)
{
    // Lightning Shield, Earth Shield, the Ten Storms free shield (by id), the damage spells and creature copies carrying
    // the mask bits 10, 37 or 42, and Water Shield with its copy and their orbs
    for (uint32 spellId : { 324u, 974u, 23552u, 26364u, 27635u, 32642u, 34828u, 35320u, 52127u, 52128u, 79949u, 79950u,
                            88767u })
    {
        CHECK_EQ(int(Spells::ShamanSpellSpecific(spellId)), int(SPELL_ELEMENTAL_SHIELD));
    }

    // Ghost Wolf, Windfury Weapon, Bloodlust, the mage's and priest's rows and ids no table holds are normal
    for (uint32 spellId : { 0u, 12345u, 2645u, 8232u, 2825u, 6117u, 18125u, 23553u })
    {
        CHECK_EQ(int(Spells::ShamanSpellSpecific(spellId)), int(SPELL_NORMAL));
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::ShamanSpellSpecific(spellId) != SPELL_NORMAL)
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(13));
}

TEST(SpellTables_TheShamansGhostWolfAurasAndBloodlustWithBloodthirstStandTogetherInEitherOrder)
{
    // The six pairs of the four Ghost Wolf auras, and Bloodlust with the warrior's Bloodthirst aura
    const uint32 pairs[][2] =
    {
        { 2645, 67116 }, { 2645, 45528 }, { 2645, 47017 }, { 67116, 45528 }, { 67116, 47017 }, { 45528, 47017 },
        { 2825, 23885 },
    };
    for (auto const& pair : pairs)
    {
        CHECK(Spells::ShamanSpellsStack(pair[0], pair[1]));
        CHECK(Spells::ShamanSpellsStack(pair[1], pair[0]));
    }

    // A spell beside itself, two shields, Bloodlust with itself, a Windfury Weapon with its passive, Bloodthirst with
    // Ghost Wolf and 0 do not
    const uint32 apart[][2] =
    {
        { 2645, 2645 }, { 324, 52127 }, { 2825, 2825 }, { 8232, 33757 }, { 23885, 2645 }, { 0, 2645 }, { 2825, 2645 },
    };
    for (auto const& pair : apart)
    {
        CHECK(!Spells::ShamanSpellsStack(pair[0], pair[1]));
        CHECK(!Spells::ShamanSpellsStack(pair[1], pair[0]));
    }

    // Each kind's partners, counted over every id: a Ghost Wolf aura stands with the three others, Bloodlust and
    // Bloodthirst with each other alone
    const uint32 probes[][2] =
    {
        { 2645, 3 }, { 45528, 3 }, { 47017, 3 }, { 67116, 3 }, { 2825, 1 }, { 23885, 1 },
    };
    for (auto const& probe : probes)
    {
        uint32 rows = 0;
        for (uint32 spellId = 0; spellId < 1000000; ++spellId)
        {
            if (Spells::ShamanSpellsStack(spellId, probe[0]))
            {
                ++rows;
            }
        }
        CHECK_EQ(rows, probe[1]);
    }
}

TEST(SpellTables_TheWarriorsHamstringRendAndStanceAurasStandTogetherWithTheirPartnersInEitherOrder)
{
    // Hamstring (and the second Improved Hamstring spell of its mask bit) with Improved Hamstring's root; Rend (and the
    // Gushing Wounds) with Deep Wounds (and Deep Wound); Defensive Stance with each of the ten Armor auras
    const uint32 pairs[][2] =
    {
        { 1715, 23694 }, { 24428, 23694 },
        { 772, 12721 }, { 94009, 12721 }, { 84939, 43104 }, { 84124, 12721 }, { 84154, 43104 },
        { 71, 8091 }, { 71, 8094 }, { 71, 8095 }, { 71, 9234 }, { 71, 12175 }, { 71, 33079 }, { 71, 43196 },
        { 71, 58452 }, { 71, 58453 }, { 71, 89344 },
    };
    for (auto const& pair : pairs)
    {
        CHECK(Spells::WarriorSpellsStack(pair[0], pair[1]));
        CHECK(Spells::WarriorSpellsStack(pair[1], pair[0]));
    }

    // A pair the table does not name falls to the old rules: a spell beside itself, Hamstring with Rend, the root with
    // Deep Wounds, an Armor aura with Hamstring, two scrolls, Battle Shout with Rampage, the stance with a stance,
    // Bloodthirst with Bloodlust (the shaman's), and 0
    const uint32 apart[][2] =
    {
        { 1715, 1715 }, { 1715, 772 }, { 23694, 12721 }, { 8091, 1715 }, { 8091, 8094 }, { 6673, 29801 },
        { 71, 2457 }, { 71, 71 }, { 23885, 2825 }, { 0, 1715 }, { 23694, 23694 }, { 772, 94009 }, { 12721, 43104 },
    };
    for (auto const& pair : apart)
    {
        CHECK(!Spells::WarriorSpellsStack(pair[0], pair[1]));
        CHECK(!Spells::WarriorSpellsStack(pair[1], pair[0]));
    }

    // Each kind's partners, counted over every id: the root stands with the two Hamstring spells, a Hamstring with the
    // root alone, Rend with the two Deep Wounds, Deep Wounds with the five Rend spells, the stance with ten scrolls,
    // a scroll with the stance alone
    const uint32 probes[][2] =
    {
        { 23694, 2 }, { 1715, 1 }, { 24428, 1 }, { 772, 2 }, { 12721, 5 }, { 43104, 5 }, { 71, 10 }, { 89344, 1 },
    };
    for (auto const& probe : probes)
    {
        uint32 rows = 0;
        for (uint32 spellId = 0; spellId < 1000000; ++spellId)
        {
            if (Spells::WarriorSpellsStack(spellId, probe[0]))
            {
                ++rows;
            }
        }
        CHECK_EQ(rows, probe[1]);
    }
}

TEST(SpellTables_TheWarriorsNineStancesExcludeEachOtherInEitherOrderAndNothingElseDoes)
{
    // The players' three (2457, 71, 2458), the Black Temple creature's (41099, 41100, 41101) and Bjarngrim's (53790,
    // 53791, 53792): every pair of two different ids, in both orders (36 pairs, 72 answers)
    const uint32 stances[] = { 2457, 71, 2458, 41099, 41100, 41101, 53790, 53791, 53792 };
    uint32 answers = 0;
    for (uint32 a : stances)
    {
        for (uint32 b : stances)
        {
            if (a != b)
            {
                CHECK(Spells::WarriorStancesExclude(a, b));
                ++answers;
            }
        }
        // a stance beside itself is no pair
        CHECK(!Spells::WarriorStancesExclude(a, a));
    }
    CHECK_EQ(answers, uint32(72));

    // a stance with another warrior spell, the W1 pair, the shaman's pair and 0
    CHECK(!Spells::WarriorStancesExclude(71, 8091));
    CHECK(!Spells::WarriorStancesExclude(8091, 71));
    CHECK(!Spells::WarriorStancesExclude(2457, 1715));
    CHECK(!Spells::WarriorStancesExclude(23885, 2825));
    CHECK(!Spells::WarriorStancesExclude(0, 2457));
    CHECK(!Spells::WarriorStancesExclude(0, 0));

    // each stance excludes exactly the eight others, counted over every id
    for (uint32 stance : stances)
    {
        uint32 rows = 0;
        for (uint32 spellId = 0; spellId < 100000; ++spellId)
        {
            if (Spells::WarriorStancesExclude(spellId, stance))
            {
                ++rows;
            }
        }
        CHECK_EQ(rows, uint32(8));
    }
}

TEST(SpellTables_TheWarriorsStancesReachTheStackingRuleInEitherOrder)
{
    // Rows with the client's ids and no icon, effects or class options, so that only the table can answer true
    uint32 const ids[] = { 41099, 41100, 53790, 53792, 2457, 71, 8091 };
    static ServerSpell rows[7];
    for (std::size_t i = 0; i < 7; ++i)
    {
        SpellEntry& row = rows[i].Entry();
        row.ID = ids[i];
        sSpellStore.SetEntry(ids[i], &row);
    }

    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(41099, 41100));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(41100, 41099));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(53790, 53792));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(53792, 53790));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(2457, 71));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(71, 2457));

    // the W1 pair stands: Defensive Stance with an Armor scroll
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(71, 8091));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(8091, 71));

    // Bloodlust (2825) beside Bloodthirst's aura (23885) stands in both orders: the shaman's tests pin it, and the
    // warrior's family case no longer holds a line for the pair

    for (uint32 id : ids)
    {
        sSpellStore.SetEntry(id, NULL);
    }
}

// The old stance rule (SpellMgr.cpp, the warrior case of the family switch) tested bit 23 of the class mask's first
// word on both spells and the family of the first alone, so a stance gained (UnitAura.cpp's no-stack pass names the new
// holder first) was answered "no stack" against any non-passive aura held, of any caster and of any family, whose mask
// holds that bit: the client data holds 217 such spells outside the warrior's, among them Blood Pact (6307, a
// warlock's), Rip (1079) and Hemorrhage (16511). The table names the nine stances and nothing else, so those auras now
// stand beside a stance: the 4.3.4 client keeps them. Rows of the client's ids and class options (family and mask) with
// distinct icons and no effects: only the table, or the old bit, could answer true.
namespace
{
    const uint32 kOptionsStanceBattle = 94500;
    const uint32 kOptionsStanceDefensive = 94501;
    const uint32 kOptionsStanceOtherFamily = 94502;
    const uint32 kOptionsStanceOtherFamilyTwo = 94503;
    SpellClassOptionsEntry s_optionsStances[4];
    ServerSpell s_stanceRows[4];
}

TEST(SpellTables_AStanceStandsBesideAnotherFamilysAuraThatHoldsBit23TheOldRuleStrippedAndStancesStillExcludeEachOther)
{
    struct Row
    {
        uint32 spellId;
        uint32 icon;
        uint32 options;
        uint32 family;
    };
    // 2457 and 71 the warrior's (family 4), 6307 Blood Pact (family 5) and 1079 Rip (family 7), each on mask 0x800000
    Row const rows[4] =
    {
        { 2457, 2001, kOptionsStanceBattle, SPELLFAMILY_WARRIOR },
        { 71, 2002, kOptionsStanceDefensive, SPELLFAMILY_WARRIOR },
        { 6307, 2003, kOptionsStanceOtherFamily, SPELLFAMILY_WARLOCK },
        { 1079, 2004, kOptionsStanceOtherFamilyTwo, SPELLFAMILY_DRUID },
    };
    for (std::size_t i = 0; i < 4; ++i)
    {
        s_optionsStances[i].SpellClassSet = rows[i].family;
        s_optionsStances[i].SpellClassMask = ClassFamilyMask(UI64LIT(0x800000));
        sSpellClassOptionsStore.SetEntry(rows[i].options, &s_optionsStances[i]);
        SpellEntry& row = s_stanceRows[i].Entry();
        row.ID = rows[i].spellId;
        row.SpellIconID = rows[i].icon;
        row.ClassOptionsID = rows[i].options;
        sSpellStore.SetEntry(rows[i].spellId, &row);
    }

    // A stance gained beside Blood Pact or Rip leaves it: the master answered "no stack" here (bit 23 on both)
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(2457, 6307));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(71, 6307));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(2457, 1079));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(71, 1079));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(6307, 2457));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(1079, 71));

    // The stances against each other still replace one another, in both orders
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(2457, 71));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(71, 2457));

    for (std::size_t i = 0; i < 4; ++i)
    {
        sSpellStore.SetEntry(rows[i].spellId, NULL);
        sSpellClassOptionsStore.SetEntry(rows[i].options, NULL);
    }
}

TEST(SpellTables_TheWarriorsStackingPairsReachTheStackingRuleAndTheTableBeatsTheSameIconRule)
{
    // Rows of the client's ids and icons, with no effects and no class options, so that the generic rule of one icon
    // answers true (no stack) for any two of them that the table does not name: Defensive Stance (71) and the Armor
    // scroll (89344), both icon 276; Hamstring (1715) and its root (23694), one icon; Rend (772) and Deep Wounds' bleed
    // (12721), one icon; and a spare row of each icon that no table names.
    uint32 const kSpareStanceIcon = 94457;
    uint32 const kSpareHamstringIcon = 94458;
    uint32 const kSpareRendIcon = 94459;
    struct Row
    {
        uint32 spellId;
        uint32 icon;
    };
    Row const stored[] =
    {
        { 71, 276 }, { 89344, 276 }, { 1715, 1486 }, { 23694, 1486 }, { 772, 1900 }, { 12721, 1900 },
        { kSpareStanceIcon, 276 }, { kSpareHamstringIcon, 1486 }, { kSpareRendIcon, 1900 },
    };
    static ServerSpell rows[9];
    for (std::size_t i = 0; i < 9; ++i)
    {
        SpellEntry& row = rows[i].Entry();
        row.ID = stored[i].spellId;
        row.SpellIconID = stored[i].icon;
        sSpellStore.SetEntry(stored[i].spellId, &row);
    }

    // The three pairs stand together in either order, through the table
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(71, 89344));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(89344, 71));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(1715, 23694));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(23694, 1715));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(772, 12721));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(12721, 772));

    // The controls: another aura of each icon is a rival of the generic rule, which the table does not touch
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(71, kSpareStanceIcon));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kSpareStanceIcon, 89344));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(1715, kSpareHamstringIcon));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kSpareHamstringIcon, 23694));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(772, kSpareRendIcon));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kSpareRendIcon, 12721));

    for (Row const& row : stored)
    {
        sSpellStore.SetEntry(row.spellId, NULL);
    }
    CHECK(sSpellStore.LookupEntry(71) == NULL);
}

TEST(SpellTables_BladestormsMechanicImmunityMaskLeavesOutTheDisarmAndNoOtherSpellsMaskChanges)
{
    // Bladestorm (46924) holds the mask 1733 (mechanics 1, 3, 7, 8, 10 and 11 by bit 1 << (mechanic - 1)): the table
    // takes the disarm (mechanic 3, bit 4) out of it, "cannot be stopped unless killed or disarmed"
    CHECK_EQ(Spells::ImmunityMaskOf(46924, 1733), uint32(1729));
    CHECK_EQ(Spells::ImmunityMaskOf(46924, 1733) & (1u << (MECHANIC_DISARM - 1)), uint32(0));

    // Every other bit of it stays, and a mask without the bit stays whole
    CHECK_EQ(Spells::ImmunityMaskOf(46924, 1733) | (1u << (MECHANIC_DISARM - 1)), uint32(1733));
    CHECK_EQ(Spells::ImmunityMaskOf(46924, 1729), uint32(1729));
    CHECK_EQ(Spells::ImmunityMaskOf(46924, 0), uint32(0));

    // Another spell keeps the mask the data holds, the disarm bit and all: Berserker Rage (18499), Every Man for Himself
    // (59752), Shield Wall (871) and an id no table holds
    for (uint32 spellId : { 18499u, 59752u, 871u, 12345u, 0u })
    {
        CHECK_EQ(Spells::ImmunityMaskOf(spellId, 1733), uint32(1733));
        CHECK_EQ(Spells::ImmunityMaskOf(spellId, 4), uint32(4));
    }
}

TEST(SpellTables_TheShamansStackingPairsReachTheStackingRuleAndTheShieldsStayOnePerTarget)
{
    // Rows of the client's ids, icons and class options, with no effects, so that the generic rule of one icon answers
    // true for any two of them that the table does not name: Ghost Wolf (2645) and its speed floor (67116), icon 67,
    // under the shaman's options; Bloodlust (2825, icon 38, visual 7870) under the shaman's options; the warrior's
    // Bloodthirst aura (23885, icon 38, visual 0) under the warrior's; Lightning Shield (324); and a spare row for each
    // pair, of the pair's icon, that no table names.
    uint32 const kOptionsShaman = 94450;
    uint32 const kOptionsWarrior = 94451;
    uint32 const kSpareGhostWolfIcon = 94452;
    uint32 const kSpareBloodlustIcon = 94453;
    struct Row
    {
        uint32 spellId;
        uint32 icon;
        uint32 visual;
        uint32 options;                             // 0 for a generic spell
    };
    Row const stored[] =
    {
        { 2645, 67, 0, kOptionsShaman }, { 67116, 67, 0, kOptionsShaman }, { 2825, 38, 7870, kOptionsShaman },
        { 23885, 38, 0, kOptionsWarrior }, { 324, 0, 0, kOptionsShaman }, { kSpareGhostWolfIcon, 67, 0, kOptionsShaman },
        { kSpareBloodlustIcon, 38, 0, 0 },
    };
    static SpellClassOptionsEntry optionsShaman;
    static SpellClassOptionsEntry optionsWarrior;
    static ServerSpell rows[7];
    optionsShaman.SpellClassSet = SPELLFAMILY_SHAMAN;
    optionsShaman.SpellClassMask = ClassFamilyMask(UI64LIT(0x40) << 32);
    optionsWarrior.SpellClassSet = SPELLFAMILY_WARRIOR;
    optionsWarrior.SpellClassMask = ClassFamilyMask(UI64LIT(0x20000000) << 32);
    sSpellClassOptionsStore.SetEntry(kOptionsShaman, &optionsShaman);
    sSpellClassOptionsStore.SetEntry(kOptionsWarrior, &optionsWarrior);
    for (std::size_t i = 0; i < 7; ++i)
    {
        SpellEntry& row = rows[i].Entry();
        row.ID = stored[i].spellId;
        row.SpellIconID = stored[i].icon;
        row.SpellVisualID[0] = stored[i].visual;
        row.ClassOptionsID = stored[i].options;
        sSpellStore.SetEntry(stored[i].spellId, &row);
    }

    // The two pairs stand together in either order, through the table
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(2645, 67116));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(67116, 2645));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(2825, 23885));
    CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(23885, 2825));

    // The controls: another aura of each pair's icon is a rival of the generic rule, which the table does not touch
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(2645, kSpareGhostWolfIcon));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(kSpareGhostWolfIcon, 2645));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(67116, kSpareGhostWolfIcon));
    CHECK(sSpellMgr.IsNoStackSpellDueToSpell(2825, kSpareBloodlustIcon));

    // A shield is one per target from any caster: the specific both answer, the rule that makes it single
    CHECK_EQ(int(GetSpellSpecific(324)), int(SPELL_ELEMENTAL_SHIELD));
    CHECK(IsSingleFromSpellSpecificPerTarget(GetSpellSpecific(324), SPELL_ELEMENTAL_SHIELD));

    for (Row const& row : stored)
    {
        sSpellStore.SetEntry(row.spellId, NULL);
    }
    sSpellClassOptionsStore.SetEntry(kOptionsShaman, NULL);
    sSpellClassOptionsStore.SetEntry(kOptionsWarrior, NULL);
    CHECK(sSpellStore.LookupEntry(2645) == NULL);
    CHECK(sSpellClassOptionsStore.LookupEntry(kOptionsShaman) == NULL);
}

TEST(SpellTables_ChargeInterceptAndIntervenePullAtTwentyEightYardsASecondAndNoOtherSpellDoes)
{
    // The retail splines of 83 Charges run 22.9 to 28.1 yards a second, the median 27.7 on the path length: 28.
    CHECK_EQ(Spells::ChargeSpeed(100), 28.0f);      // Charge
    CHECK_EQ(Spells::ChargeSpeed(20252), 28.0f);    // Intercept
    CHECK_EQ(Spells::ChargeSpeed(3411), 28.0f);     // Intervene

    // Intercept's stun, Charge's own two casts, Feral Charge, the Heroic Leap pair and no spell: none, so the charge
    // effect keeps its 24.
    for (uint32 spellId : { 20253u, 7922u, 109128u, 16979u, 49376u, 6544u, 52174u, 0u })
    {
        CHECK_EQ(Spells::ChargeSpeed(spellId), 0.0f);
    }
}

TEST(SpellTables_HeroicLeapFliesFiftyYardsASecondOnItsOwnHeightsAndLeapOfFaithOnTheNaturalArc)
{
    CHECK_EQ(Spells::JumpSpeed(6544), 50.0f);
    CHECK(!Spells::JumpFliesNaturalArc(6544));
    CHECK(Spells::JumpFliesFloorBow(6544));
    CHECK_EQ(Spells::JumpSpeed(92832), 50.0f);
    CHECK(Spells::JumpFliesNaturalArc(92832));
    CHECK(!Spells::JumpFliesFloorBow(92832));

    // A spell the table does not hold has no speed and no natural arc.
    for (uint32 spellId : { 52174u, 100u, 0u })
    {
        CHECK_EQ(Spells::JumpSpeed(spellId), 0.0f);
        CHECK(!Spells::JumpFliesNaturalArc(spellId));
        CHECK(!Spells::JumpFliesFloorBow(spellId));
    }
}

TEST(SpellTables_ShieldBlockAlonePutsTheExcessOfItsHoldersAvoidanceIntoCriticalBlock)
{
    // Shield Block (2565): its effect 2 is the critical block aura (base points 0) and its text names the excess
    CHECK(Spells::ExcessToCriticalBlock(2565));

    // Defensive Stance, the stances, the mastery's Critical Block (76857), Hold the Line's buff (84620) and an id no
    // table holds do not
    for (uint32 spellId : { 2457u, 71u, 2458u, 76857u, 84620u, 12975u, 12345u, 0u })
    {
        CHECK(!Spells::ExcessToCriticalBlock(spellId));
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::ExcessToCriticalBlock(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(1));

    // the table by index: Shield Block at 0, nothing after
    CHECK_EQ(Spells::ExcessToCriticalBlockSpellAt(0), uint32(2565));
    CHECK_EQ(Spells::ExcessToCriticalBlockSpellAt(1), uint32(0));
    CHECK_EQ(Spells::ExcessToCriticalBlockSpellAt(100), uint32(0));
}

TEST(SpellTables_VengeancesBuffAloneSetsNoEnrageStateThoughItsDispelTypeIsEnrage)
{
    // Vengeance's buff (76691): the text reads "does not activate Enraged Regeneration"
    CHECK(Spells::SetsNoEnrageState(76691));

    // Death Wish (12292), Berserker Rage (18499), the Enrage buff (14202), Enraged Regeneration (55694), Vengeance's
    // passives (93098) and an id no table holds set it as they did
    for (uint32 spellId : { 12292u, 18499u, 14202u, 55694u, 93098u, 84839u, 12345u, 0u })
    {
        CHECK(!Spells::SetsNoEnrageState(spellId));
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::SetsNoEnrageState(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(1));
}

TEST(SpellTables_ThePaladinsSealsBlessingsHandsJudgementsAndAurasAreClassifiedById)
{
    // The four seals of a player (Righteousness, Justice, Insight, Truth, Justice by id) and the creatures' (Seal of
    // Command, Mark of Light, the two Seals of Blood, the three Protector of the Innocent heals) are seals.
    for (uint32 spellId : { 20154u, 20164u, 20165u, 31801u, 33127u, 37555u, 38008u, 41459u, 94286u, 94288u, 94289u })
    {
        CHECK_EQ(int(Spells::PaladinSpellSpecific(spellId)), int(SPELL_SEAL));
    }
    // A blessing is a blessing whichever caster's: Might (19740, 79101), Kings (20217, 79062, 79063), the greater ones,
    // Salvation and Light; a hand is a hand (Protection 1022, Salvation 1038, Freedom 1044, Sacrifice 6940)
    for (uint32 spellId : { 19740u, 20217u, 29381u, 31745u, 32770u, 41450u, 43223u, 79062u, 79063u, 79101u, 79102u })
    {
        CHECK_EQ(int(Spells::PaladinSpellSpecific(spellId)), int(SPELL_BLESSING));
    }
    for (uint32 spellId : { 1022u, 1038u, 1044u, 6940u, 66115u, 68756u })
    {
        CHECK_EQ(int(Spells::PaladinSpellSpecific(spellId)), int(SPELL_HAND));
    }
    // The judgements the old test caught: Truth, Righteousness, Command, Blood, Corruption, the Just
    for (uint32 spellId : { 31804u, 20187u, 32778u, 41461u, 53733u, 68055u })
    {
        CHECK_EQ(int(Spells::PaladinSpellSpecific(spellId)), int(SPELL_JUDGEMENT));
    }
    // The auras: Devotion, Retribution, Concentration, Resistance, Crusader
    for (uint32 spellId : { 465u, 7294u, 19746u, 19891u, 32223u })
    {
        CHECK_EQ(int(Spells::PaladinSpellSpecific(spellId)), int(SPELL_AURA));
    }

    // The spells the paladin casts that are none of them, an id of another class and ids no table holds are normal:
    // Judgement (20271), Judgement (54158, which the old test did not catch), Crusader Strike, Seal of Truth's Censure
    // and its extra hit, Seal of Justice's strike, Seal of Insight's proc, Seal of Righteousness' strike, Hand of
    // Reckoning, Divine Shield, a mage's Blink and a warlock's Demon Armor
    for (uint32 spellId : { 0u, 12345u, 20271u, 54158u, 35395u, 31803u, 42463u, 20170u, 20167u, 25742u, 62124u, 642u,
                            1953u, 687u })
    {
        CHECK_EQ(int(Spells::PaladinSpellSpecific(spellId)), int(SPELL_NORMAL));
    }

    // The table holds 57 rows: 11 seals, 27 blessings, 8 hands, 6 judgements and 5 auras
    uint32 counts[5] = { 0, 0, 0, 0, 0 };
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        switch (Spells::PaladinSpellSpecific(spellId))
        {
            case SPELL_SEAL:        ++counts[0]; break;
            case SPELL_BLESSING:    ++counts[1]; break;
            case SPELL_HAND:        ++counts[2]; break;
            case SPELL_JUDGEMENT:   ++counts[3]; break;
            case SPELL_AURA:        ++counts[4]; break;
            default:                break;
        }
    }
    CHECK_EQ(counts[0], uint32(11));
    CHECK_EQ(counts[1], uint32(27));
    CHECK_EQ(counts[2], uint32(8));
    CHECK_EQ(counts[3], uint32(6));
    CHECK_EQ(counts[4], uint32(5));
}

TEST(SpellTables_EverySealAndNoOtherSpellSetsJudgementsStateOfItsHolder)
{
    // The state Judgement's cast check asks for (caster aura state 5) stands while any holder of a seal does: each seal
    // is a holder row, and no spell of another kind is.
    uint32 seals = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        bool const seal = Spells::PaladinSpellSpecific(spellId) == SPELL_SEAL;
        CHECK((Spells::HolderAuraState(spellId) == AURA_STATE_JUDGEMENT) == seal);
        seals += seal ? 1 : 0;
    }
    CHECK_EQ(seals, uint32(11));
    CHECK_EQ(int(AURA_STATE_JUDGEMENT), 5);

    // Seal of Justice is one of them, as the other three are
    for (uint32 spellId : { 20154u, 20164u, 20165u, 31801u })
    {
        CHECK_EQ(int(Spells::HolderAuraState(spellId)), int(AURA_STATE_JUDGEMENT));
    }
    // and the judgements, the blessings and the strikes of the seals set none
    for (uint32 spellId : { 31804u, 20187u, 54158u, 20271u, 19740u, 20170u, 25742u, 20167u, 31803u, 42463u })
    {
        CHECK_EQ(int(Spells::HolderAuraState(spellId)), int(Spells::NoAuraState));
    }
}

TEST(SpellTables_RetributionAuraStandsBesideAnotherPaladinsOverflowPlaceholder)
{
    // Retribution Aura (7294) and Retribution Aura Overflow (63531) share icon 555: they stand together, either order
    CHECK(Spells::PaladinSpellsStack(7294, 63531));
    CHECK(Spells::PaladinSpellsStack(63531, 7294));
    // a spell beside itself, the other auras and the other overflows are no such pair
    CHECK(!Spells::PaladinSpellsStack(7294, 7294));
    CHECK(!Spells::PaladinSpellsStack(63531, 63531));
    CHECK(!Spells::PaladinSpellsStack(465, 63531));
    CHECK(!Spells::PaladinSpellsStack(7294, 63510));
    CHECK(!Spells::PaladinSpellsStack(7294, 63514));
    CHECK(!Spells::PaladinSpellsStack(7294, 465));
}

TEST(SpellTables_HandOfSacrificeIsTheOnlySplitDamageSpellWithACap)
{
    // Hand of Sacrifice 6940 holds its cap at effect 1, an effect of no type whose 100 base points are the percent of
    // the caster's maximum health the Hand may move to him.
    CHECK_EQ(Spells::SplitDamageCapEffect(6940), int32(EFFECT_INDEX_1));
    CHECK_EQ(Spells::NoSplitDamageCap, int32(-1));

    // The ids beside it, Hand of Salvation (1038), Avenging Wrath (31884) and ids no table holds have none.
    for (uint32 spellId : { 6939u, 6941u, 1038u, 31884u, 86150u, 12345u, 0u })
    {
        CHECK_EQ(Spells::SplitDamageCapEffect(spellId), Spells::NoSplitDamageCap);
    }

    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (Spells::SplitDamageCapEffect(spellId) != Spells::NoSplitDamageCap)
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(1));
}

TEST(SpellTables_ASplitDamageWordAddsWhatTheCasterTookAndStopsAtTheMostAWordHolds)
{
    CHECK_EQ(Spells::SplitDamageWord(0, 500), int32(500));
    CHECK_EQ(Spells::SplitDamageWord(500, 250), int32(750));
    CHECK_EQ(Spells::SplitDamageWord(500, 0), int32(500));

    // The word is a signed 32-bit number: a sum past it stays at the most one holds, and a damage that would not fit
    // in it at all does the same.
    int32 const most = 2147483647;
    CHECK_EQ(Spells::SplitDamageWord(most - 10, 5), most - 5);
    CHECK_EQ(Spells::SplitDamageWord(most - 10, 10), most);
    CHECK_EQ(Spells::SplitDamageWord(most - 10, 100), most);
    CHECK_EQ(Spells::SplitDamageWord(0, 4000000000u), most);
    CHECK_EQ(Spells::SplitDamageWord(most, 4000000000u), most);
}

TEST(SpellTables_ASplitDamageHolderReachesItsCapAtTheSharesOfTheCastersMaximumHealth)
{
    // 100% of 70000 maximum health: 69999 is short of it, 70000 and more reach it.
    CHECK(!Spells::SplitDamageCapReached(69999, 70000, 100));
    CHECK(Spells::SplitDamageCapReached(70000, 70000, 100));
    CHECK(Spells::SplitDamageCapReached(70001, 70000, 100));

    // 30% of 100000: 30000; and the share is of the caster's maximum health as it is when the damage is moved.
    CHECK(!Spells::SplitDamageCapReached(29999, 100000, 30));
    CHECK(Spells::SplitDamageCapReached(30000, 100000, 30));
    CHECK(!Spells::SplitDamageCapReached(30000, 110000, 30));
    CHECK(Spells::SplitDamageCapReached(33000, 110000, 30));

    // A large maximum health and percent do not overflow a 32-bit product: 4000000000 of it at 100% is 4000000000.
    CHECK(!Spells::SplitDamageCapReached(2147483647, 4000000000u, 100));
    CHECK(Spells::SplitDamageCapReached(2147483647, 2147483647u, 100));

    // Nothing moved, or no share, reaches nothing.
    CHECK(!Spells::SplitDamageCapReached(0, 70000, 100));
    CHECK(!Spells::SplitDamageCapReached(0, 0, 100));
    CHECK(!Spells::SplitDamageCapReached(50000, 70000, 0));
    CHECK(!Spells::SplitDamageCapReached(50000, 70000, -10));
}

TEST(SpellTables_AvengingWrathStandsBesideSanctifiedWrathsAura)
{
    // Avenging Wrath (31884) and Sanctified Wrath's aura (57318) share icon 2168: they stand together, either order
    CHECK(Spells::PaladinSpellsStack(31884, 57318));
    CHECK(Spells::PaladinSpellsStack(57318, 31884));
    // a spell beside itself and either with another paladin aura is no such pair
    CHECK(!Spells::PaladinSpellsStack(31884, 31884));
    CHECK(!Spells::PaladinSpellsStack(57318, 57318));
    CHECK(!Spells::PaladinSpellsStack(31884, 7294));
    CHECK(!Spells::PaladinSpellsStack(57318, 63531));
}

TEST(SpellTables_DivinePurposesAuraStandsBesideEveryAuraThatSharesItsIcon)
{
    // Divine Purpose's aura (90174) has icon 502, which dozens of item and creature auras share (Great Fortitude 92172
    // among them): any pair that holds it stands, either order, and it stands beside a second 90174 too (the generic
    // rule of one icon already skips a pair with a modifier effect: this is the rule written out)
    CHECK(Spells::PaladinSpellsStack(90174, 92172));
    CHECK(Spells::PaladinSpellsStack(92172, 90174));
    CHECK(Spells::PaladinSpellsStack(90174, 90174));
    CHECK(Spells::PaladinSpellsStack(465, 90174));
    // Saint's Vigor (105742) holds one aura 108 of misc 14 like 90174's: the family rule of equal effects would take
    // one off the other
    CHECK(Spells::PaladinSpellsStack(90174, 105742));
    CHECK(Spells::PaladinSpellsStack(105742, 90174));
    // the pairs the table held before are unchanged, and a pair that holds no 90174 is no such pair
    CHECK(Spells::PaladinSpellsStack(7294, 63531));
    CHECK(Spells::PaladinSpellsStack(63531, 7294));
    CHECK(Spells::PaladinSpellsStack(31884, 57318));
    CHECK(!Spells::PaladinSpellsStack(7294, 7294));
    CHECK(!Spells::PaladinSpellsStack(92172, 92172));
    CHECK(!Spells::PaladinSpellsStack(92172, 7294));
    CHECK(!Spells::PaladinSpellsStack(90175, 92172));
    CHECK(!Spells::PaladinSpellsStack(0, 0));
}

// The paladin case of the no-stack rule meets an aura with no class row. The rows are built in the stores: a paladin
// spell of icon 502 whose one effect is a percent modifier (Divine Purpose's shape; its own id is answered by the
// table's pair before the family switch, so the shape has an id of its own here), beside three auras with no
// ClassOptions row, the family of none: icon 502 with the visual 969 of Great Fortitude, icon 502 with no visual, and
// another icon. The rule used to read the null class row of the second spell (and the process died); it reads the
// family name, which is generic for no row. The spell rows go out of the spell store again; the class row and the
// effects stay with the static rows they point at.
namespace
{
    const uint32 kPaladinIcon502 = 95010;
    const uint32 kNoRowVisual969 = 95011;
    const uint32 kNoRowIcon502 = 95012;
    const uint32 kNoRowOtherIcon = 95013;
    const uint32 kOptionsPaladinIcon502 = 95010;

    SpellClassOptionsEntry s_optionsPaladinIcon502;
    ServerSpell s_noRowRows[4];

    /// Puts the four spells into the spell store, the class options of the first into theirs and every effect beside
    /// them; the class options and the effects once.
    void StoreNoRowAuras()
    {
        static bool stored = false;
        struct Row
        {
            uint32 spellId;
            uint32 icon;
            uint32 visual;
            uint32 options;
            uint32 aura;
        };
        Row const rows[4] =
        {
            { kPaladinIcon502, 502, 6597, kOptionsPaladinIcon502, SPELL_AURA_ADD_PCT_MODIFIER },
            { kNoRowVisual969, 502, 969, 0, SPELL_AURA_MOD_INCREASE_HEALTH_2 },
            { kNoRowIcon502, 502, 0, 0, SPELL_AURA_MOD_INCREASE_HEALTH_2 },
            { kNoRowOtherIcon, 3000, 0, 0, SPELL_AURA_MOD_INCREASE_HEALTH_2 },
        };
        for (std::size_t i = 0; i < 4; ++i)
        {
            SpellEntry& row = s_noRowRows[i].Entry();
            row.ID = rows[i].spellId;
            row.SpellIconID = rows[i].icon;
            row.SpellVisualID[0] = rows[i].visual;
            row.ClassOptionsID = rows[i].options;
            sSpellStore.SetEntry(rows[i].spellId, &row);
            if (stored)
            {
                continue;
            }
            SpellEffectEntry& effect = s_noRowRows[i].effect;
            effect.SpellID = rows[i].spellId;
            effect.EffectIndex = EFFECT_INDEX_0;
            effect.Effect = SPELL_EFFECT_APPLY_AURA;
            effect.EffectAura = rows[i].aura;
            AddSpellEffectEntry(&effect);
        }
        if (!stored)
        {
            s_optionsPaladinIcon502.SpellClassSet = SPELLFAMILY_PALADIN;
            sSpellClassOptionsStore.SetEntry(kOptionsPaladinIcon502, &s_optionsPaladinIcon502);
        }
        stored = true;
    }

    /// Takes the four spells out of the spell store again.
    void ForgetNoRowAuras()
    {
        for (uint32 spellId : { kPaladinIcon502, kNoRowVisual969, kNoRowIcon502, kNoRowOtherIcon })
        {
            sSpellStore.SetEntry(spellId, NULL);
        }
    }
}

TEST(SpellTables_ThePaladinCaseOfTheNoStackRuleReadsNoClassRowOfAnAuraThatHasNone)
{
    StoreNoRowAuras();

    // The paladin shape landing beside each aura with no class row, and each of them landing beside it: every pair
    // stands (the Sanctity Aura rule answers the visual 969; the others reach the rules after it, which read no class
    // row of a spell that has none). Before the guard the first order read the null class row and died.
    for (uint32 other : { kNoRowVisual969, kNoRowIcon502, kNoRowOtherIcon })
    {
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(kPaladinIcon502, other));
        CHECK(!sSpellMgr.IsNoStackSpellDueToSpell(other, kPaladinIcon502));
    }

    ForgetNoRowAuras();
    CHECK(sSpellStore.LookupEntry(kPaladinIcon502) == NULL);
}

TEST(SpellTables_RepentanceHoldsAPlayerForSixSecondsAtMost)
{
    // Repentance (20066): 6000 ms, in place of the generic 8 s limit of a duration-limited group
    CHECK_EQ(Spells::PvpDurationLimitMs(20066), int32(6000));

    // The spells next to it, a paladin stun (Hammer of Justice 853), the other spells whose limit the engine keeps
    // elsewhere (Wyvern Sting 19386, Faerie Fire 770) and the spell 0 hold none in this table
    for (uint32 spellId : { 20065u, 20067u, 853u, 19386u, 770u, 12345u, 0u })
    {
        CHECK_EQ(Spells::PvpDurationLimitMs(spellId), int32(0));
    }
}

TEST(SpellTables_TheDiminishingLimitOfRepentanceIsTheTablesAndEveryOtherSpellKeepsTheGenericEightSeconds)
{
    // The engine's answer reads the table first: Repentance (a spell with no class options row in this store: the
    // retired paladin arm read the family and a class mask, which no row of the store holds) holds a player 6 s in
    // the disorient group it is in, and another paladin stun, Hammer of Justice, the generic 8 s of a duration-limited
    // group.
    ServerSpell repentance;
    repentance.Entry().ID = 20066;
    ServerSpell hammer;
    hammer.Entry().ID = 853;
    CHECK_EQ(GetDiminishingReturnsLimitDuration(DIMINISHING_DISORIENT, &repentance.Entry()), int32(6000));
    CHECK_EQ(GetDiminishingReturnsLimitDuration(DIMINISHING_CONTROL_STUN, &hammer.Entry()), int32(8000));

    // A group with no duration limit has none, whatever the spell: the table is read after that test.
    CHECK_EQ(GetDiminishingReturnsLimitDuration(DIMINISHING_NONE, &repentance.Entry()), int32(0));
}
