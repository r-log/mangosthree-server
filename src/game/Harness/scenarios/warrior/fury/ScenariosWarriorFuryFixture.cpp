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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/talents/TalentMgr.h"
#include "spells/pipeline/Spell.h"
#include "spells/SpellCooldownMgr.h"

#include <string>
#include <vector>

/**
 * @file ScenariosWarriorFuryFixture.cpp
 * @brief The scenario of the Fury services of the fixture (1910): the self-test of the Fury staging, the Titan's Grip
 * and dual wield gear sets, the outcomes of both hands, the enemy's cast left running, the enraged state and the
 * cast made ready again.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Fury staging puts on him and of what the scenario casts or reads, as prints.py
        /// writes them from the client data: the primary tree's Bloodthirst (23881), Dual Wield Specialization (23588),
        /// Precision (29592) and Unshackled Fury (76856), the warrior's Mastery passive (86479); the path's talents and
        /// what they trigger: Cruelty rank 2 (12852), Blood Craze rank 3 (16492) and its buff (16491), Booming Voice
        /// rank 2 (12835), Piercing Howl (12323), Executioner rank 2 (20503) and its buff (90806), Rude Interruption
        /// rank 1 (61216) and its 86662, Death Wish (12292), Flurry rank 3 (12972) and its buff (12968), Raging Blow
        /// (85288) and its two hits (96103, 85384), Rampage (29801), Heroic Fury (60970), Die by the Sword rank 2
        /// (81914) and its heal (86624), Intensify Rage rank 2 (46909), Meat Cleaver rank 2 (12950) and its buff
        /// (85739), Furious Attacks (46910) and its 56112, Skirmisher rank 2 (29889), Bloodsurge rank 3 (46915) and its
        /// buff (46916), Titan's Grip (46917) with the penalty it casts (49152) and its second spell (50483); the
        /// Camel's Spark (32110), Berserker Rage (18499), the Enrage buff (14202), Unholy Frenzy (49016), Pummel
        /// (6552), and Bloodthirst's buff (23885) and heal (23880), which the cast puts on him and which can proc; the
        /// base prints (the stances, Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& FixturePrints()
        {
            static std::vector<SpellPrint> const prints = FuryPrints(
            {
// 23881: 49 fields, fnv 73827e35
{ 23881, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 43 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1057451147 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 500 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 23588: 72 fields, fnv cf6a4a94
{ 23588, { { "eff0.present", 1 }, { "eff0.Effect", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 122 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 29592: 72 fields, fnv cabd1619
{ 29592, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 318 }, { "eff1.EffectBasePoints", -6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 344 }, { "eff2.EffectBasePoints", 40 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 76856: 72 fields, fnv 6f848422
{ 76856, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1085485875 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 288230376151711744 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBonusCoefficient", 1085485875 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags", 288230376151711744 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 560 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 86479: 26 fields, fnv d7de8265
{ 86479, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12852: 26 fields, fnv aa1478c8
{ 12852, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 6597103321088 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16492: 26 fields, fnv 2ee88f10
{ 16492, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 16491 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16491: 26 fields, fnv d9ba2c6c
{ 16491, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 20 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12835: 49 fields, fnv bad6af90
{ 12835, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -30000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 549755879424 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags2", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12323: 26 fields, fnv 77354e88
{ 12323, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20503: 26 fields, fnv 914c0ee7
{ 20503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 536870912 }, { "eff0.EffectTriggerSpell", 90806 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90806: 26 fields, fnv 0dc65185
{ 90806, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 319 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 61216: 26 fields, fnv f02ba36e
{ 61216, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 549756010496 }, { "eff0.EffectTriggerSpell", 86662 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86662: 26 fields, fnv 3f11f5e8
{ 86662, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 144115188646281220 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12292: 49 fields, fnv f59de45c
{ 12292, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectBasePoints", 5 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 12972: 26 fields, fnv 2d8afb22
{ 12972, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12968 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12968: 26 fields, fnv 7d635b7e
{ 12968, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 138 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85288: 49 fields, fnv f8ce3fc8
{ 85288, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 96103 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 85384 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96103: 49 fields, fnv d355828e
{ 96103, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 72 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1060034839 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85384: 49 fields, fnv d355828e
{ 85384, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 72 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1060034839 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 29801: 49 fields, fnv f46d8c69
{ 29801, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 52 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 60970: 26 fields, fnv 99e621e0
{ 60970, { { "eff0.present", 0 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 7 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 81914: 26 fields, fnv 5e1edd85
{ 81914, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 256 }, { "eff0.EffectTriggerSpell", 86624 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86624: 26 fields, fnv 949bf29e
{ 86624, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 47 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46909: 26 fields, fnv 698885c5
{ 46909, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.EffectSpellClassMask.Flags", 269484048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12950: 26 fields, fnv 0f46d49b
{ 12950, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 85739 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85739: 26 fields, fnv 0df9ebc7
{ 85739, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46910: 26 fields, fnv c3bf527a
{ 46910, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectTriggerSpell", 56112 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56112: 26 fields, fnv b6b56580
{ 56112, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 29889: 49 fields, fnv 70218526
{ 29889, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -10000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 1073741824 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -20000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 2305843009213693952 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 46915: 26 fields, fnv df306c3b
{ 46915, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectTriggerSpell", 46916 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46916: 49 fields, fnv c3015ca9
{ 46916, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 2097152 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 2097152 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 46917: 49 fields, fnv 473cc8b4
{ 46917, { { "eff0.present", 1 }, { "eff0.Effect", 155 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 49152 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 140 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 50483 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 49152: 26 fields, fnv ef79b7d4
{ 49152, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 76163433104484 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50483: 26 fields, fnv ff7b3bdd
{ 50483, { { "eff0.present", 1 }, { "eff0.Effect", 155 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 49152 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32110: 26 fields, fnv 56b50723
{ 32110, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 18499: 72 fields, fnv 567c54a1
{ 18499, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 30 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 14202: 26 fields, fnv 3ba14c2b
{ 14202, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49016: 49 fields, fnv 7bb3eb11
{ 49016, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 192 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 89 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 6552: 26 fields, fnv 4daf6710
{ 6552, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 23885: 26 fields, fnv 748fb46a
{ 23885, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 23880 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 23880: 26 fields, fnv c28756b1
{ 23880, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1910 `warrior-fury-fixture`: the fixture's self-test. A level 85 human warrior in Battle Stance, staged as a
         * Fury warrior (FuryTalents of FuryPath() and Titan's Grip 46917: the first talent, Cruelty rank 2, is a tier-0
         * talent of the Fury tab, so the primary tree is Fury; the Mastery passive 86479 taught with his kit), and a
         * Camel three yards ahead. The first step acts at 0.3 s; each read is named by the step that makes it:
         *  - the staging (the first step's act): the primary tree's four spells (Bloodthirst 23881, Dual Wield
         *    Specialization 23588, Precision 29592, Unshackled Fury 76856) known and his primary tree the Fury tab 815;
         *    his mastery (PLAYER_MASTERY) at no rating: the Mastery passive's 8 and Precision's -6, 2.00 (FuryPath()
         *    holds no talent that adds to it);
         *  - the gear sets (the first step's act): GiveTitanGrip holds the two-handed mace 70224 and the two-handed axe
         *    72814, with Titan's Grip on from the talent (CanTitanGrip before the set) and 49152 on him; then
         *    GiveDualWield holds the one-handers 70229 and 63799 with no call (dual wield from his weapon skills,
         *    Dual Wield 674: CanDualWield before it);
         *  - the enemy's cast (the first step's act): EnemyStartsCast leaves the Camel hostile (faction 14) and casting
         *    Spark 32110 (2000 ms, Nature, interruptible); the cast is interrupted and EnemyCastDone puts its faction
         *    back;
         *  - the enraged state (the first step's act): EnrageBy casts Berserker Rage 18499 at him (dispel 9) and his
         *    Enrage aura state is set in the same act; the holder is taken off after the read;
         *  - the outcomes of both hands (the second step's act): ForceHands arms a hit and then a miss for two white
         *    swings (ForcedRoll::WhiteSwing, armed at the first step's read, him held in combat, rage 0); StrikeRead
         *    reads each swing: the main hand's takes the hit (damage dealt, rage gained), the off hand's the miss (no
         *    damage, no rage: the swing's packet shows rage 0 on a miss), and no armed outcome is left;
         *  - the cast made ready again (the third and fourth steps): Bloodthirst 23881 cast at the Camel with a plain
         *    hit armed (the second step's read), rage 100 and him held in combat; right after the cast his stored
         *    cooldown of it, its category's (Mortal Strike 12294 shares category 971: its entry is stored too) and the
         *    global cooldown are read; ReadyAgain takes all three off, read again; the fourth step casts Bloodthirst
         *    again (armed at the third step's read) and it lands: not refused, its damage log in the step's window.
         *
         * `fixture`: `tree=<the four spells>,mastery=<m>,tg=<main>/<off>/<penalty>,dw=<main>/<off>,hands=<main>/<off>,
         * casting=<spell>,enraged=<0|1>,ready=<0|1>`. OK at `tree=23881/23588/29592/76856,mastery=2.00,
         * tg=70224/72814/49152,dw=70229/63799,hands=hit/miss,casting=32110,enraged=1,ready=1`. On the master the
         * fixture's services do not exist and the scenario cannot build; on the head the line reads OK, and it reads OK
         * on every later head of the wave: no later PR changes what it reads.
         */
        class WarriorFuryFixture : public WarriorProofScenario
        {
        public:
            WarriorFuryFixture() : WarriorProofScenario("warrior-fury-fixture", 1910, "fixture") {}

        protected:
            bool TakesDamage() const override { return true; }
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                std::vector<uint32> path = FuryPath();
                path.push_back(kTitansGrip);
                return FuryTalents(path);
            }

            std::vector<uint32> KitSpells() const override { return { kMasteryPassive }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                // k0: the act reads the staging and sets the enemy and the state; its read arms the swings
                steps.push_back(Wait(600));
                // k1: the act makes the two white swings; its read arms the first cast
                steps.push_back(Wait(600));
                // k2: the first cast, then ReadyAgain; its read arms the second
                steps.push_back(Cast(kBloodthirst, false));
                // k3: the second cast
                steps.push_back(Cast(kBloodthirst, false));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return FixturePrints(); }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!atRead)
                {
                    if (k == kStageStep)
                    {
                        ReadStaging(*p);
                        ReadGear(*p);
                        ReadEnemy(*p, *camel);
                        ReadEnrage(*p);
                    }
                    else if (k == kSwingStep)
                    {
                        ReadSwings(*p, *camel);
                    }
                    else if (k == kFirstCastStep)
                    {
                        ReadReady(*p);
                    }
                    return;
                }
                if (k == kStageStep)
                {
                    // the two white swings of the next step: rage 0, held in combat, a hit for the main hand and a miss
                    // for the off
                    HoldInCombat(*p, *camel);
                    SetRage(*p, 0);
                    DropForced();
                    ForceHands(*p, Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Miss, Combat::ForcedRoll::WhiteSwing);
                    m_rec.Note("a hit and then a miss armed for his next two white swings; pending " + U(ForcedOutcomes::Pending()));
                }
                else if (k == kSwingStep || k == kFirstCastStep)
                {
                    // the next cast of Bloodthirst: rage 100, held in combat, a plain hit armed (nothing else armed is
                    // kept)
                    HoldInCombat(*p, *camel);
                    SetRage(*p, 1000);
                    ForceCleanHit(*p);
                    m_rec.Note("rage set to 100 and a plain hit armed for the next Bloodthirst; him held in combat with the Camel");
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }

                bool const treeOk = m_treeKnown == 4 && m_tree == kFuryTab;
                bool const masteryOk = m_masteryHundredths == kMasteryHundredths;
                bool const tgOk = m_titanNative && m_tgSet && m_tgHeld == "70224/72814/49152";
                bool const dwOk = m_dualNative && m_dwSet && m_dwHeld == "70229/63799" && !m_titanPenaltyAfterDw;
                std::string const hands = HandWord(m_main) + "/" + HandWord(m_off);
                bool const mainOk = m_main.answered && m_main.forced == Combat::ForcedOutcome::Hit && m_main.damage > 0 && m_main.rage > 0;
                bool const offOk = m_off.answered && m_off.forced == Combat::ForcedOutcome::Miss && m_off.damage == 0 && m_off.rage == 0;
                bool const handsOk = mainOk && offOk && m_pendingAfterSwings == 0;
                bool const castingOk = m_casting == kSpark && m_hostileDuring && m_factionBack && m_cutShort;
                bool const enrageOk = m_enraged;
                std::string const first = CastWord(st, kFirstCastStep, kBloodthirst);
                std::string const second = CastWord(st, kSecondCastStep, kBloodthirst);
                bool const readyOk = m_ownBefore && m_categoryBefore && m_gcdBefore > 0 && m_readyAnswer && !m_ownAfter &&
                                     !m_categoryAfter && m_gcdAfter == 0 && first == "hit" && second == "hit";

                std::string const value = "tree=" + m_treeText + ",mastery=" + m_mastery + ",tg=" + m_tgHeld + ",dw=" + m_dwHeld + ",hands=" + hands +
                                          ",casting=" + U(m_casting) + ",enraged=" + std::string(m_enraged ? "1" : "0") + ",ready=" +
                                          std::string(readyOk ? "1" : "0");
                bool const ok = treeOk && masteryOk && tgOk && dwOk && handsOk && castingOk && enrageOk && readyOk;
                std::string const detail =
                    "the Fury staging teaches the primary tree's four spells and the mastery counts the path's points; Titan's Grip "
                    "taught by the talent holds a two-hander in each hand with 49152 on him, and dual wield from his weapon skills "
                    "holds a one-hander in each; both hands' forced outcomes are taken by two white swings in order; the Camel's "
                    "cast stays running until it is cut and its faction comes back; the enrage state is set at the holder's apply; "
                    "ReadyAgain takes off the spell's cooldown, its category's and the global cooldown, and the next Bloodthirst "
                    "lands (first cast " + first + ", second " + second + ")";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The primary tree's four spells and the mastery, read; his native dual wield and Titan's Grip, read
            /// before a gear set turns either on.
            void ReadStaging(Player& p)
            {
                static uint32 const tree[] = { 23881, 23588, 29592, 76856 };
                m_treeKnown = 0;
                m_treeText.clear();
                for (uint32 spell : tree)
                {
                    if (p.HasSpell(spell))
                    {
                        ++m_treeKnown;
                        m_treeText += (m_treeText.empty() ? "" : "/") + U(spell);
                    }
                }
                if (m_treeText.empty())
                {
                    m_treeText = "-";
                }
                m_tree = p.GetTalentMgr().PrimaryTree(p.GetTalentMgr().ActiveSpec());
                m_masteryHundredths = MasteryHundredths(p);
                m_mastery = MasteryText(p);
                m_titanNative = p.CanTitanGrip();
                m_dualNative = p.CanDualWield();
                m_rec.Note("his primary tree " + U(m_tree) + ", spells known " + m_treeText + "; mastery " + m_mastery + "; Titan's Grip " +
                           (m_titanNative ? "on" : "off") + " and dual wield " + (m_dualNative ? "on" : "off") + " before any gear set");
            }

            /// The Titan's Grip set, then the dual wield set (each empties both hands first), each read: the two
            /// entries and, for the first, whether 49152 is on him; after the second 49152 must be off him (no
            /// two-hander in a hand).
            void ReadGear(Player& p)
            {
                m_tgSet = GiveTitanGrip(p);
                m_tgHeld = U(HeldIn(p, EQUIPMENT_SLOT_MAINHAND)) + "/" + U(HeldIn(p, EQUIPMENT_SLOT_OFFHAND)) + "/" +
                           (p.Auras().HasAura(kTitansGripPenalty) ? U(kTitansGripPenalty) : std::string("0"));
                m_rec.Note("the Titan's Grip set: " + m_tgHeld + (m_tgSet ? " (both held)" : " (not both held)"));
                m_dwSet = GiveDualWield(p);
                m_dwHeld = U(HeldIn(p, EQUIPMENT_SLOT_MAINHAND)) + "/" + U(HeldIn(p, EQUIPMENT_SLOT_OFFHAND));
                m_titanPenaltyAfterDw = p.Auras().HasAura(kTitansGripPenalty);
                m_rec.Note("the dual wield set: " + m_dwHeld + (m_dwSet ? " (both held)" : " (not both held)") + "; 49152 " +
                           (m_titanPenaltyAfterDw ? "still on him" : "off him"));
            }

            /// The Camel's own cast of Spark at him, left running and read, then cut short; its faction read during the
            /// cast and after EnemyCastDone.
            void ReadEnemy(Player& p, Creature& camel)
            {
                uint32 const native = camel.getFaction();
                bool const started = EnemyStartsCast(camel, p, kSpark);
                Spell const* cast = camel.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                m_casting = cast ? cast->m_spellInfo->ID : 0;
                m_hostileDuring = camel.getFaction() == kHostileCasterFaction;
                camel.Casting().InterruptNonMeleeSpells(false);
                m_cutShort = camel.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL) == NULL;
                EnemyCastDone(camel);
                m_factionBack = camel.getFaction() == native;
                m_rec.Note(std::string("the Camel's cast of ") + U(kSpark) + ": " + (started ? "begun" : "not begun") + ", current spell " +
                           U(m_casting) + ", hostile during it: " + (m_hostileDuring ? "yes" : "no") + "; cut short: " +
                           (m_cutShort ? "yes" : "no") + "; its own faction back: " + (m_factionBack ? "yes" : "no"));
            }

            /// Berserker Rage cast at himself by call, the Enrage state read in the same act, and the holder taken off,
            /// which ends the state.
            void ReadEnrage(Player& p)
            {
                m_enraged = EnrageBy(p, kBerserkerRage);
                bool const held = p.Auras().HasAura(kBerserkerRage);
                p.Auras().RemoveAurasDueToSpell(kBerserkerRage);
                m_enrageCleared = !p.Auras().HasAuraState(AURA_STATE_ENRAGE);
                m_rec.Note(std::string("Berserker Rage cast at him: holder ") + (held ? "held" : "not held") + ", Enrage state " +
                           (m_enraged ? "set" : "not set") + "; taken off, the state " + (m_enrageCleared ? "gone" : "still set"));
            }

            /// The two white swings, the main hand's then the off hand's, each read.
            void ReadSwings(Player& p, Creature& camel)
            {
                m_main = StrikeRead(p, &camel, BASE_ATTACK);
                m_off = StrikeRead(p, &camel, OFF_ATTACK);
                m_pendingAfterSwings = ForcedOutcomes::Pending();
                m_rec.Note("the main hand's swing: " + HandWord(m_main) + ", damage dealt " + std::string(m_main.damage > 0 ? "yes" : "no") +
                           ", rage gained " + std::string(m_main.rage > 0 ? "yes" : "no") + "; the off hand's swing: " + HandWord(m_off) +
                           ", damage dealt " + std::string(m_off.damage > 0 ? "yes" : "no") + ", rage gained " +
                           std::string(m_off.rage > 0 ? "yes" : "no") + "; armed outcomes left " + U(m_pendingAfterSwings));
            }

            /// Bloodthirst's cooldown, its category's and the global cooldown, read right after the first cast, then
            /// taken off by ReadyAgain and read again.
            void ReadReady(Player& p)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kBloodthirst);
                if (!info)
                {
                    return;
                }
                auto const& stored = p.Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                m_ownBefore = stored.count(kBloodthirst) != 0;
                m_categoryBefore = stored.count(kMortalStrike) != 0;
                m_gcdBefore = p.GetGlobalCooldownMgr().GetGlobalCooldown(info);
                m_readyAnswer = ReadyAgain(p, kBloodthirst);
                m_ownAfter = stored.count(kBloodthirst) != 0;
                m_categoryAfter = stored.count(kMortalStrike) != 0;
                m_gcdAfter = p.GetGlobalCooldownMgr().GetGlobalCooldown(info);
                m_rec.Note(std::string("after the first Bloodthirst: its own cooldown ") + (m_ownBefore ? "stored" : "not stored") +
                           ", the category's other spell " + (m_categoryBefore ? "stored" : "not stored") + ", the global cooldown " +
                           (m_gcdBefore ? "running" : "not running") + "; after ReadyAgain (" + (m_readyAnswer ? "ready" : "not ready") +
                           "): " + (m_ownAfter ? "stored" : "not stored") + ", " + (m_categoryAfter ? "stored" : "not stored") + ", " +
                           (m_gcdAfter ? "running" : "not running"));
            }

            /// A white swing as the line prints it: the outcome the seam forced for it, `free` when none was armed.
            static std::string HandWord(SwingRead const& swing)
            {
                return swing.answered ? std::string(ForcedName(swing.forced)) : std::string("free");
            }

            static constexpr uint32 kBloodthirst = 23881;
            // category 971 with Bloodthirst; he does not know it, and its stored entry shows the category's reach
            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kBerserkerRage = 18499;     ///< dispel 9, no cooldown but its own 30 s
            static constexpr uint32 kSpark = 32110;             ///< 2000 ms, Nature, no cost, interruptible
            // the warrior's Mastery: aura 318 bp 8; Precision 29592's aura 318 holds -6
            static constexpr uint32 kMasteryPassive = 86479;
            static constexpr uint32 kFuryTab = 815;
            static constexpr int64 kMasteryHundredths = 200;    ///< 8 - 6 at no rating
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kSwingStep = 1;
            static constexpr uint32 kFirstCastStep = 2;
            static constexpr uint32 kSecondCastStep = 3;
            static constexpr size_t kSteps = 4;

            uint32 m_treeKnown = 0;
            uint32 m_tree = 0;
            std::string m_treeText = "-";
            std::string m_mastery = "-";
            int64 m_masteryHundredths = 0;
            bool m_titanNative = false;
            bool m_dualNative = false;
            bool m_tgSet = false;
            std::string m_tgHeld = "-";
            bool m_dwSet = false;
            std::string m_dwHeld = "-";
            bool m_titanPenaltyAfterDw = true;
            uint32 m_casting = 0;
            bool m_hostileDuring = false;
            bool m_cutShort = false;
            bool m_factionBack = false;
            bool m_enraged = false;
            bool m_enrageCleared = false;
            SwingRead m_main;
            SwingRead m_off;
            uint32 m_pendingAfterSwings = 1;
            bool m_ownBefore = false;
            bool m_categoryBefore = false;
            uint32 m_gcdBefore = 0;
            bool m_readyAnswer = false;
            bool m_ownAfter = true;
            bool m_categoryAfter = true;
            uint32 m_gcdAfter = 1;
        };
    }

    void RegisterWarriorFuryFixtureScenarios(Runner& r)
    {
        r.Register(new WarriorFuryFixture());
    }
}
