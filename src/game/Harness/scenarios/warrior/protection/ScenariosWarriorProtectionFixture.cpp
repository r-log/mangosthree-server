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
#include "entities/player/talents/TalentMgr.h"

#include <string>
#include <vector>

/**
 * @file ScenariosWarriorProtectionFixture.cpp
 * @brief The scenario of the Protection services of the fixture (1944): the self-test of the Protection staging, the
 * Camel's swing at him with a known total, a forced critical block and the chance its roll told, a blow and an
 * environmental hit read in the act that makes them, and his Vengeance read.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Protection staging puts on him and of what the scenario casts or reads, as
        /// prints.py writes them from the client data: the primary tree's Shield Slam (23922), Sentinel (29144),
        /// Vengeance (93098) and Critical Block (76857), the warrior's Mastery passive (86479); the path's talents and
        /// what they trigger: Incite rank 2 (50686) and its buff (86627), Toughness rank 3 (12762), Shield
        /// Specialization rank 3 (12725) and its 84993, Shield Mastery rank 3 (84608) and its 97954, Hold the Line rank
        /// 2 (84621) and its buff (84620), Gag Order rank 2 (12958) and its silence (18498), Last Stand (12975),
        /// Concussion Blow (12809), Warbringer (57499), Improved Revenge rank 2 (12799), Devastate (20243), Impending
        /// Victory rank 2 (80129) and its state (82368), Thunderstruck rank 2 (80980) and its 87096, Vigilance (50720)
        /// and its 50725, Heavy Repercussions rank 2 (86896), Safeguard rank 2 (46949) and its 46947, Sword and Board
        /// rank 3 (46953) and its buff (50227), Shockwave (46968); Vengeance's buff (76691); the base prints (the
        /// stances, Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& FixturePrints()
        {
            static std::vector<SpellPrint> const prints = ProtectionPrints(
            {
// 23922: 49 fields, fnv e61c2d66
{ 23922, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 293 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 29144: 72 fields, fnv 37ace947
{ 29144, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 51 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 93098: 26 fields, fnv 2a1aaa36
{ 93098, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76857: 72 fields, fnv 0e1d4dd3
{ 76857, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 253 }, { "eff0.EffectBonusCoefficient", 1069547520 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 51 }, { "eff1.EffectBonusCoefficient", 1069547520 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 150 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 86479: 26 fields, fnv d7de8265
{ 86479, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50686: 49 fields, fnv 576a6385
{ 50686, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 86627 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12762: 26 fields, fnv d35965c6
{ 12762, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 142 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12725: 26 fields, fnv 746dd74c
{ 12725, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 84993 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84608: 72 fields, fnv 8bb5af33
{ 84608, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -30000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -180000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 231 }, { "eff2.EffectBasePoints", -20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 97954 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84621: 26 fields, fnv e1aae4a6
{ 84621, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.EffectTriggerSpell", 84620 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12958: 49 fields, fnv cab5e065
{ 12958, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 18498 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -30000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 4294967296 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12975: 26 fields, fnv 9ab8b879
{ 12975, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12809: 72 fields, fnv 7efef679
{ 12809, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 75 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 57499: 72 fields, fnv fdf04248
{ 57499, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 275 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 281476050452481 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 112 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 6953 }, { "eff2.EffectSpellClassMask.Flags", 281474976710656 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 12799: 49 fields, fnv bad7e868
{ 12799, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1024 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 20243: 49 fields, fnv 3d5f3a0c
{ 20243, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 109 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectBasePoints", 58 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 80129: 26 fields, fnv 1fe0b10b
{ 80129, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 82368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 80980: 72 fields, fnv a4ef1cd7
{ 80980, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4194464 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 87096 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 32 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 50720: 49 fields, fnv 933bf16f
{ 50720, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 50725 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 86896: 26 fields, fnv a1791bda
{ 86896, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46949: 26 fields, fnv ced1074e
{ 46949, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.EffectTriggerSpell", 46947 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46953: 49 fields, fnv bd162662
{ 46953, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectTriggerSpell", 50227 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 274877906944 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 46968: 72 fields, fnv a6f2fda9
{ 46968, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 104 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.ImplicitTarget_0", 104 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 75 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 76691: 72 fields, fnv 86c7b8fe
{ 76691, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 31 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 124 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 18498: 26 fields, fnv 3204750c
{ 18498, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46947: 26 fields, fnv f209635b
{ 46947, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50227: 26 fields, fnv 8b4ee145
{ 50227, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 2199023255552 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50725: 26 fields, fnv 22591947
{ 50725, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82368: 26 fields, fnv ba87eed9
{ 82368, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84620: 49 fields, fnv b9d0d174
{ 84620, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 52 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 253 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84993: 26 fields, fnv 89f57e27
{ 84993, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86627: 26 fields, fnv 43f4dfba
{ 86627, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 200 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87096: 26 fields, fnv 92f09351
{ 87096, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 140737488355328 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 97954: 26 fields, fnv ce4bdfd1
{ 97954, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1944 `warrior-prot-fixture`: the fixture's self-test. A level 85 human warrior in no stance (Battle Stance's
         * 21156 takes 5% and Defensive Stance's 7376 10% off the damage he takes, which would move the swing's total
         * off the Camel's pinned damage), staged as a Protection warrior (ProtectionTalents of ProtectionPath(): the
         * first talent, Incite rank 2, is a tier-0 talent of the Protection tab, so the primary tree is Protection; the
         * Mastery passive 86479 taught with his kit, and Block 107, taught at creation and listed so that a stage
         * change cannot lose it), and a Camel three yards ahead. One step acts (the
         * other only reads at its end), at 0.3 s, each read made inside the act:
         *  - the staging: the primary tree's three spells (Shield Slam 23922, Sentinel 29144, Vengeance 93098) known,
         *    the mastery spell Critical Block 76857 known, his primary tree the Protection tab 845, and his mastery
         *    (PLAYER_MASTERY) at no rating: Mastery's 8 (86479 effect 0, base points 8), 8.00 (ProtectionPath() holds
         *    no talent that adds to it); his Vengeance read (VengeanceRead: the buff 76691 held or not and the amounts
         *    of its three effects, with his attack power) before any hit: not held, 0, 0 and 0;
         *  - the gear: GiveOneHandAndShield holds the one-hander 70229 and the shield 73446 (equipped in the act,
         *    before the reads that follow);
         *  - the Camel's swing: CamelDamage pins its white damage to 2000 and NoArmor takes his armor off, so that each
         *    swing's total is 2000 (the damage after armor and the taken modifiers, before the block); CamelSwingsAt, a
         *    block forced for each (a white swing forced to a block; his shield takes 30%, base block value 30%), makes
         *    the swing and reads its own log (the recorder's SMSG_ATTACKERSTATEUPDATE) and his health before and after:
         *    the first with no critical block forced (ForceCriticalBlock false: the roll takes no draw) blocks 600 of
         *    2000 and deals the 1400 left, which his health falls by; the second with a critical block forced
         *    (ForceCriticalBlock true) blocks 1200 of 2000, the master rule's doubling of the 600, and deals 800; the
         *    third with nothing forced for the critical block roll asks it and draws, and the log's chance for it
         *    (AskedChance, read from the mark taken before the swing) is 1200: aura 253 (Critical Block 76857
         *    effect 0, coefficient 1.5 of 8.00: 12) times 100; that ask was not answered by the seam;
         *  - the blow: BlowAt, the Camel striking him for 1000 physical (his health set to the maximum first, read
         *    before and after in the act): 1000 lower; then EnvironmentalHit, fire for 12
         *    (Player::EnvironmentalDamage): 12 lower.
         *
         * `fixture`: `tree=<the three spells>,mastery=<m>,shield=<main>/<off>,block=<blocked>/<total>,
         * crit=<blocked>/<total>,chance=<the told chance>,blow=<the health lost>,env=<the health lost>,
         * veng=<0 when none, else held/melee/ranged/periodic>`. OK at
         * `tree=23922/29144/93098,mastery=8.00,shield=70229/73446,block=600/2000,crit=1200/2000,chance=1200,blow=1000,
         * env=12,veng=0`. The scenario file builds only on the head of the PR that adds the services (master has none
         * of them), so the wave's BUG base is that head and the line reads OK there; at the heads after it the blow and
         * the environmental hit give him Vengeance (WR28), so the `veng` read is the one taken in the staging, before
         * any hit, and the line reads OK on every head. No later PR changes what it reads.
         */
        class WarriorProtectionFixture : public WarriorProofScenario
        {
        public:
            WarriorProtectionFixture() : WarriorProofScenario("warrior-prot-fixture", 1944, "fixture") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ProtectionTalents(ProtectionPath());
            }

            std::vector<uint32> KitSpells() const override { return { kMasteryPassive, kBlockSpell }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return FixturePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || k != kActStep || !p || !camel)
                {
                    return;
                }
                m_ran = true;
                ReadStaging(*p);
                ReadGear(*p);
                ReadSwings(*p, *camel);
                ReadHits(*p, *camel);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_shield)
                {
                    return "INVALID(his one-hander and shield did not hold in his hands; the gear notes name what he "
                           "holds)";
                }

                bool const treeOk = m_treeKnown == 3 && m_criticalBlockKnown && m_tab == kProtectionTab;
                bool const masteryOk = m_masteryHundredths == kMasteryHundredths;
                bool const pinnedOk = m_damagePinned && m_armorOff && m_canBlock;
                // each swing was made: its log was read, and his health fell by the damage the log shows (the
                // total less the blocked part, nothing absorbed or resisted)
                bool const plainOk = Made(m_plain, kBlockedPlain) && m_plain.answered;
                bool const critOk = Made(m_crit, 2 * kBlockedPlain) && m_crit.answered;
                bool const chanceOk = m_free.logged && m_free.answered && m_free.outcome == MELEE_HIT_BLOCK &&
                                      m_chance == kCriticalBlockChance && !m_askAnswered && m_pendingAfterSwings == 0 &&
                                      m_free.healthBefore - m_free.healthAfter == m_free.damage;
                bool const blowOk = m_blow.lost == kBlow && m_blow.absorbed == 0;
                bool const envOk = m_env.lost == kEnvironment;
                bool const vengNone = !m_veng.held && m_veng.melee == 0 && m_veng.ranged == 0 && m_veng.periodic == 0;
                bool const vengOk = vengNone && m_veng.attackPower > 0;

                std::string const veng =
                    vengNone ? std::string("0")
                             : std::string(m_veng.held ? "1" : "0") + "/" + std::to_string(m_veng.melee) + "/" +
                                   std::to_string(m_veng.ranged) + "/" + std::to_string(m_veng.periodic);
                std::string const value =
                    "tree=" + m_treeText + ",mastery=" + m_mastery + ",shield=" + m_held + ",block=" +
                    std::to_string(m_plain.blocked) + "/" + std::to_string(m_plain.total) + ",crit=" +
                    std::to_string(m_crit.blocked) + "/" + std::to_string(m_crit.total) + ",chance=" +
                    std::to_string(m_chance) + ",blow=" + std::to_string(m_blow.lost) + ",env=" +
                    std::to_string(m_env.lost) + ",veng=" + veng;
                bool const ok = treeOk && masteryOk && pinnedOk && plainOk && critOk && chanceOk && blowOk && envOk &&
                                vengOk;
                std::string const detail =
                    "the Protection staging teaches the primary tree's three spells and the mastery counts the "
                    "path's points; the Camel's pinned damage with his armor off is a swing of " +
                    U(uint32(kSwingTotal)) + ", his shield blocks 30% of it, a forced critical block doubles that and "
                    "the critical block roll tells the seam its chance (aura 253 times 100); the blow and the "
                    "environmental hit each take their amount off his full health; Vengeance is not on him before any "
                    "hit";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The primary tree's three spells, the mastery spell, his primary tree, his mastery and his Vengeance
            /// read, before any gear or hit.
            void ReadStaging(Player& p)
            {
                static uint32 const tree[] = { kShieldSlam, kSentinel, kVengeance };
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
                m_criticalBlockKnown = p.HasSpell(kCriticalBlock);
                m_tab = p.GetTalentMgr().PrimaryTree(p.GetTalentMgr().ActiveSpec());
                m_masteryHundredths = MasteryHundredths(p);
                m_mastery = MasteryText(p);
                m_veng = VengeanceRead(p);
                m_rec.Note("his primary tree " + U(m_tab) + ", spells known " + m_treeText + ", Critical Block " +
                           (m_criticalBlockKnown ? "known" : "not known") + "; mastery " + m_mastery + "; Vengeance " +
                           (m_veng.held ? "held" : "not held") + ", amounts " + std::to_string(m_veng.melee) + ", " +
                           std::to_string(m_veng.ranged) + " and " + std::to_string(m_veng.periodic) +
                           "; his attack power " + (m_veng.attackPower > 0 ? "read above 0" : "read as 0"));
            }

            /// The one-hander and the shield, equipped in the act; they add no mastery rating (items 70229 and 73446
            /// carry strength, stamina, crit and resilience).
            void ReadGear(Player& p)
            {
                m_shield = GiveOneHandAndShield(p);
                m_held = U(HeldIn(p, EQUIPMENT_SLOT_MAINHAND)) + "/" + U(HeldIn(p, EQUIPMENT_SLOT_OFFHAND));
                m_canBlock = p.CanBlock();
                m_rec.Note("the one-hander and shield set: " + m_held +
                           (m_shield ? " (both held)" : " (not both held)") + "; he " +
                           (m_canBlock ? "can" : "cannot") + " block");
            }

            /// The Camel's three blocked swings: the first with no critical block forced, the second with one forced,
            /// the third with nothing forced for the critical block roll, whose told chance is read from the log.
            void ReadSwings(Player& p, Creature& camel)
            {
                m_damagePinned = CamelDamage(camel, uint32(kSwingTotal));
                m_armorOff = NoArmor(p);
                ForceCriticalBlock(camel, false);
                m_plain = CamelSwingsAt(camel, p, Combat::ForcedOutcome::Block, m_rec);
                ForceCriticalBlock(camel, true);
                m_crit = CamelSwingsAt(camel, p, Combat::ForcedOutcome::Block, m_rec);
                size_t const mark = ForcedOutcomes::LogSize();
                m_free = CamelSwingsAt(camel, p, Combat::ForcedOutcome::Block, m_rec);
                m_chance = AskedChance(camel, Combat::ForcedRoll::CriticalBlock, mark);
                uint64 const mine = camel.GetObjectGuid().GetRawValue();
                for (ForcedOutcomes::Asked const& ask : ForcedOutcomes::LogFrom(mark))
                {
                    if (ask.attacker == mine && ask.roll == Combat::ForcedRoll::CriticalBlock)
                    {
                        m_askAnswered = ask.answered;
                    }
                }
                m_pendingAfterSwings = ForcedOutcomes::Pending();
                m_rec.Note(std::string("the Camel's damage ") + (m_damagePinned ? "pinned" : "not pinned") +
                           ", his armor " + (m_armorOff ? "off" : "not off") + "; swing one: " + SwingText(m_plain) +
                           "; swing two, critical block forced: " + SwingText(m_crit) +
                           "; swing three, nothing forced for the critical block: " + SwingName(m_free.outcome) +
                           ", dealt " + std::to_string(m_free.damage) + ", its roll told " + std::to_string(m_chance) +
                           (m_askAnswered ? " and was answered" : " and was not answered") +
                           "; armed outcomes left " + U(m_pendingAfterSwings));
            }

            /// What one swing read: its outcome from its log, the blocked part of its total, what it dealt (the logged
            /// damage) and what his health fell by (the same number when the swing was made as the log says), and
            /// whether his rage rose (the swing's damage pays rage; the amount is not printed).
            static std::string SwingText(CamelSwing const& swing)
            {
                return std::string(swing.logged ? "" : "not logged, ") + SwingName(swing.outcome) + ", blocked " +
                       std::to_string(swing.blocked) + " of " + std::to_string(swing.total) + ", dealt " +
                       std::to_string(swing.damage) + ", his health fell by " +
                       std::to_string(swing.healthBefore - swing.healthAfter) + ", his rage " +
                       (swing.rageAfter > swing.rageBefore ? "rose" : "did not rise");
            }

            /// A Camel swing that was made and read as asked: its log was found and it was a block of `blocked` out of
            /// the swing's total, which dealt the rest (nothing absorbed or resisted), and his health fell by that.
            static bool Made(CamelSwing const& swing, int64 blocked)
            {
                return swing.logged && swing.outcome == MELEE_HIT_BLOCK && swing.blocked == blocked &&
                       swing.total == kSwingTotal && swing.damage == kSwingTotal - blocked && swing.absorbed == 0 &&
                       swing.resisted == 0 && swing.healthBefore - swing.healthAfter == swing.damage;
            }

            /// The Camel's blow of 1000 physical at him and the environmental hit of 12 fire, each read in its own act.
            void ReadHits(Player& p, Creature& camel)
            {
                m_blow = BlowAt(camel, p, uint32(kBlow), SPELL_SCHOOL_MASK_NORMAL);
                m_env = EnvironmentalHit(p, DAMAGE_FIRE, uint32(kEnvironment));
                m_rec.Note("the blow of " + std::to_string(kBlow) + " took " + std::to_string(m_blow.lost) +
                           " off his full health, absorbed " + std::to_string(m_blow.absorbed) +
                           "; the environmental hit of " + std::to_string(kEnvironment) + " took " +
                           std::to_string(m_env.lost));
            }

            // the warrior's Mastery: aura 318 bp 8 (86479 effect 0); the Protection tree's three spells and its mastery
            // spell Critical Block (23922, 29144, 93098 and 76857: TalentTreePrimarySpells and TalentTreeMastery of tab
            // 845)
            static constexpr uint32 kMasteryPassive = 86479;
            // Block (107; its one effect, SPELL_EFFECT_BLOCK, sets Player::m_canBlock, which the 30% a block takes
            // reads; taught at creation, and listed so that a stage change cannot lose it)
            static constexpr uint32 kBlockSpell = 107;
            static constexpr uint32 kShieldSlam = 23922;
            static constexpr uint32 kSentinel = 29144;
            static constexpr uint32 kVengeance = 93098;
            static constexpr uint32 kCriticalBlock = 76857;
            static constexpr uint32 kProtectionTab = 845;
            static constexpr int64 kMasteryHundredths = 800;        ///< 86479's 8 at no rating
            static constexpr int64 kSwingTotal = 2000;          ///< the Camel's pinned damage, armor off, no stance
            static constexpr int64 kBlockedPlain = 600;         ///< a block takes 30% of it (BASE_BLOCK_DAMAGE_PERCENT)
            static constexpr int32 kCriticalBlockChance = 1200;     ///< 76857 effect 0: 8.00 x 1.5 = 12, times 100
            static constexpr int64 kBlow = 1000;
            static constexpr int64 kEnvironment = 12;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kActStep = 0;
            static constexpr size_t kSteps = 2;

            bool m_ran = false;
            bool m_shield = false;
            bool m_canBlock = false;
            uint32 m_treeKnown = 0;
            uint32 m_tab = 0;
            bool m_criticalBlockKnown = false;
            std::string m_treeText = "-";
            std::string m_mastery = "-";
            int64 m_masteryHundredths = 0;
            std::string m_held = "-";
            VengeanceState m_veng;
            bool m_damagePinned = false;
            bool m_armorOff = false;
            CamelSwing m_plain;
            CamelSwing m_crit;
            CamelSwing m_free;
            int32 m_chance = kChanceNotAsked;
            bool m_askAnswered = false;
            uint32 m_pendingAfterSwings = 0;
            HitRead m_blow;
            HitRead m_env;
        };
    }

    void RegisterWarriorProtectionFixtureScenarios(Runner& r)
    {
        r.Register(new WarriorProtectionFixture());
    }
}
