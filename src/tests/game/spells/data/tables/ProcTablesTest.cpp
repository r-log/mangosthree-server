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
#include "spells/data/tables/HealTables.h"
#include "spells/data/tables/ProcTables.h"
#include "spells/data/tables/ClassSpellTables.h"

#include <algorithm>
#include <cstddef>
#include <vector>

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
    // starting Sudden Death, and the rogue's Main Gauche strike (86392), a melee attack of his own
    for (uint32 spellId : { 12484u, 12485u, 83154u, 44461u, 34913u, 63544u, 63675u, 5857u, 42223u, 27285u, 45284u, 45297u,
                            50622u, 76858u, 86392u })
    {
        CHECK(TriggeredCastStartsProcs(spellId));
    }

    // Divine Hymn's heal, so Echo of Light and a critical heal's Divine Aegis follow it; its channel starts none here
    CHECK(TriggeredCastStartsProcs(64844));
    CHECK(TriggeredCastStartsProcsOf(64844, 0));
    CHECK(!TriggeredCastStartsProcs(64843));

    // The paladin's five self heals the talents' auras cast: Enlightened Judgements' two ranks (87188, 87189) and
    // Protector of the Innocent's three (94286, 94288, 94289); the talents' own ranks and the heals they copy do not
    for (uint32 spellId : { 87188u, 87189u, 94286u, 94288u, 94289u })
    {
        CHECK(TriggeredCastStartsProcs(spellId));
    }
    for (uint32 spellId : { 53556u, 53557u, 20138u, 20139u, 20140u, 19750u, 635u, 82326u, 25914u })
    {
        CHECK(!TriggeredCastStartsProcs(spellId));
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

    // Fury Swipes' strike (80861) does, its talent's ranks do not
    CHECK(TriggeredCastStartsProcs(80861));
    for (uint32 spellId : { 48532u, 80552u, 80553u })
    {
        CHECK(!TriggeredCastStartsProcs(spellId));
    }

    // The table holds exactly its twenty-two rows
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        if (TriggeredCastStartsProcs(spellId))
        {
            ++rows;
        }
    }
    CHECK_EQ(rows, uint32(22));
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

    // The poisons (the old family mask 0x101001E000), the rogue's and the creatures'
    for (uint32 spellId : { 2818u, 2823u, 3408u, 3409u, 5760u, 5761u, 8679u, 8680u, 13218u, 13219u, 14795u, 32643u,
                            34615u, 36839u, 41190u, 79136u })
    {
        CHECK(Spells::TriggeredOrItemCastStartsProcs(spellId));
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
    // 208 mage, priest and creature rows, the 18 paladin ids (PaladinJudgementTest names them), the 14 of the hunter
    // and the 16 of the poisons
    CHECK_EQ(rows, uint32(256));
}

TEST(SpellTables_TheHuntersTrapsSetTheTrapActivationFlagAndImmolationTrapDoesNot)
{
    for (uint32 spellId : { 3355u, 13810u, 13812u, 57879u, 71647u })
    {
        CHECK(Spells::IsTrapActivation(spellId));
    }
    for (uint32 spellId : { 13797u, 3674u, 1499u, 13809u, 0u })
    {
        CHECK(!Spells::IsTrapActivation(spellId));
    }
    uint32 rows = 0;
    for (uint32 spellId = 0; spellId < 1000000; ++spellId)
    {
        rows += Spells::IsTrapActivation(spellId) ? 1u : 0u;
    }
    CHECK_EQ(rows, uint32(15));
}

TEST(SpellTables_TheHuntersTriggeredTrapsAndShotsStartProcs)
{
    for (uint32 spellId : { 5116u, 13810u, 13812u, 35098u, 35099u, 39900u, 41086u, 45145u, 47784u, 51740u, 52606u,
                            57879u, 71647u, 77769u })
    {
        CHECK(Spells::TriggeredOrItemCastStartsProcs(spellId));
    }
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
    // Brain Freeze's Ex3 (44546: 0x04080000) holds the bit too, and Conviction's (20049: 0x04080000)
    CHECK(TriggeredCastStartsProcsOf(12485, 0x04080000));

    // The paladin's five self heals start only the procs of auras that carry it: Conviction's rank answers, Protector
    // of the Innocent and Enlightened Judgements (Ex3 without the bit) do not. The Beacon's aura and the mastery carry
    // the bit: the Beacon refuses these heals by its share table, the mastery by its check-proc row
    for (uint32 spellId : { 87188u, 87189u, 94286u, 94288u, 94289u })
    {
        CHECK(TriggeredCastStartsProcsOf(spellId, 0x04080000));
        CHECK(!TriggeredCastStartsProcsOf(spellId, 0x00080000));
        CHECK(!TriggeredCastStartsProcsOf(spellId, 0));
    }
    for (uint32 spellId : { 44461u, 63544u, 63675u, 5857u, 42223u, 27285u, 7321u, 83073u, 82739u, 30482u, 12345u, 0u })
    {
        CHECK(TriggeredCastStartsProcsOf(spellId, 0));
        CHECK(TriggeredCastStartsProcsOf(spellId, SPELL_ATTR_EX3_CAN_PROC_FROM_PROCS));
    }
}

TEST(SpellTables_TheProcRankTablesAnswerTheirSwitchesLiveRowsAndNoOthers)
{
    CHECK_EQ(GetArcanePotencyProcSpell(31571), uint32(57529));
    CHECK_EQ(GetArcanePotencyProcSpell(31572), uint32(57531));
    CHECK_EQ(GetArcanePotencyHiddenAura(57529), uint32(33421));
    CHECK_EQ(GetArcanePotencyHiddenAura(57531), uint32(33713));
    CHECK_EQ(GetBlessedRecoveryProcSpell(27811), uint32(27813));
    CHECK_EQ(GetBlessedRecoveryProcSpell(27815), uint32(27817));
    CHECK_EQ(GetBlessedRecoveryProcSpell(27816), uint32(27818));
    CHECK(IsBlazingSpeedRank(31641));
    CHECK(IsBlazingSpeedRank(31642));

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
        CHECK_EQ(GetBlessedRecoveryProcSpell(spellId), uint32(0));
        CHECK(!IsBlazingSpeedRank(spellId));
    }
}

TEST(SpellTables_DrainLifesAndTheFerociousBiteGlyphsHealsStartNoProcs)
{
    CHECK(Spells::CastStartsNoProcs(57669));
    CHECK(Spells::CastStartsNoProcs(89653));
    CHECK(Spells::CastStartsNoProcs(101024));
    CHECK(!Spells::CastStartsNoProcs(689));
}

TEST(ProcTables_AnApparitionsHitStartsTheProcsOfTheUnitItStrikes)
{
    CHECK(Spells::HitStartsTargetProcs(87532));
    CHECK(!TriggeredCastStartsProcs(87532));
    CHECK(!Spells::HitStartsTargetProcs(589));
}
