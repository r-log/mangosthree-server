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
#include "Opcodes.h"

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorBlock.cpp
 * @brief The scenarios of a block (1947 to 1949): what it takes of a hit, rounded to the nearest point, on a white
 * swing and on a special attack; the critical block on both; the mastery's chance and Shield Block's excess.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Protection staging puts on him, as prints.py writes them from the client data
        /// (the same ranks and triggers as the fixture's 1944), and of what the scenarios cast: Shield Block (2565) and
        /// the Camel's Strike (11976). The primary tree's Shield Slam (23922), Sentinel (29144), Vengeance (93098),
        /// Critical Block (76857) and the Mastery passive (86479) come first; the path's ranks (Incite rank 2 50686,
        /// Toughness 12762, Shield Specialization 12725, Shield Mastery 84608, Hold the Line 84621, Gag Order 12958,
        /// Last Stand 12975, Concussion Blow 12809, Warbringer 57499, Improved Revenge 12799, Devastate 20243,
        /// Impending Victory 80129, Thunderstruck 80980, Vigilance 50720, Heavy Repercussions 86896, Safeguard 46949,
        /// Sword and Board 46953, Shockwave 46968) and what they trigger or Vengeance's buff (76691, 18498, 46947,
        /// 50227, 50725, 82368, 84620, 84993, 86627, 87096, 97954) follow.
        std::vector<SpellPrint> const& BlockPrints()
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
// 2565: 72 fields, fnv 646b01bf
{ 2565, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 51 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 2199023255552 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 253 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 11976: 26 fields, fnv d1c4f773
{ 11976, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1069547520 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// What a block takes of a hit of `total`, in whole points, half up: 30% (BASE_BLOCK_DAMAGE_PERCENT; the retail
        /// 4.3.4 capture of 2012-05-28: 656 of 2186, 125 of 415 read from 124.5).
        int64 BlockOf(int64 total)
        {
            return (total * 30 + 50) / 100;
        }

        /// What a critical block takes: twice that, at most the hit.
        int64 CriticalBlockOf(int64 total)
        {
            return std::min<int64>(2 * BlockOf(total), total);
        }

        /// A percent in hundredths as a trace prints it: two places.
        std::string PercentText(int64 hundredths)
        {
            char text[32];
            snprintf(text, sizeof(text), "%s%lld.%02lld", hundredths < 0 ? "-" : "",
                     (long long)(std::llabs(hundredths) / 100), (long long)(std::llabs(hundredths) % 100));
            return text;
        }

        /**
         * What the block scenarios share: a level 85 human warrior staged as a Protection warrior (ProtectionPath()),
         * in no stance (a stance takes 5 or 10% off the damage he takes, which would move the Camel's pinned total), a
         * one-hander and a shield in his hands, Block (107) in his kit (it sets the 30% a block takes), the Camel's
         * damage pinned to 2186 (the retail capture's blocked hit) with his armor off, and every block and critical
         * block forced (no re-swing, no draw: the chance a critical block roll draws against is only read). Every act
         * is one step at 0.3 s of the stage; the Camel's special reads at its step's read.
         */
        class BlockScenario : public WarriorProofScenario
        {
        public:
            BlockScenario(char const* name, int order, char const* category)
                : WarriorProofScenario(name, order, category) {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ProtectionTalents(ProtectionPath());
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return BlockPrints(); }

            /// What a Strike's damage log held: the part he took, blocked, absorbed and resisted, in whole points.
            struct SpecialLog
            {
                bool found = false;
                int64 damage = 0;
                int64 blocked = 0;
                int64 absorbed = 0;
                int64 resisted = 0;

                int64 Total() const { return damage + blocked + absorbed + resisted; }
            };

            /// The Camel's Strike (11976, a melee-class weapon strike) of the damage logs of step k's windows, the
            /// first of the spell. A hit that lands is told to him by SMSG_SPELLNONMELEEDAMAGELOG with the blocked
            /// part.
            SpecialLog StrikeLogOf(uint32 k) const
            {
                SpecialLog read;
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size() && !read.found; ++w)
                {
                    std::vector<Recorder::Seen const*> seen = m_rec.SeenIn(windows[w], SMSG_SPELLNONMELEEDAMAGELOG);
                    for (size_t i = 0; i < seen.size() && !read.found; ++i)
                    {
                        Trace::SpellDamageLog log;
                        if (seen[i]->payload.empty() ||
                            !Trace::ReadSpellDamageLog(&seen[i]->payload[0], seen[i]->payload.size(), log) ||
                            log.spell != kStrike)
                        {
                            continue;
                        }
                        read.found = true;
                        read.damage = int64(log.damage);
                        read.blocked = int64(log.blocked);
                        read.absorbed = int64(log.absorb);
                        read.resisted = int64(log.resist);
                    }
                }
                return read;
            }

            /// His gear, Block, the Camel's damage and his armor staged in the act; false when his one-hander and
            /// shield are not both held, he cannot block, or the Camel's damage is not pinned.
            bool StageBlock(Player& p, Creature& camel)
            {
                m_shield = GiveOneHandAndShield(p);
                m_canBlock = p.CanBlock();
                m_pinned = NoArmor(p) && CamelDamage(camel, uint32(kSwingTotal));
                m_rec.Note(std::string("his one-hander and shield ") + (m_shield ? "held" : "not both held") + ", he " +
                           (m_canBlock ? "can" : "cannot") + " block; the Camel's damage " +
                           (m_pinned ? "pinned to " + U(uint32(kSwingTotal)) + ", his armor off"
                                     : std::string("not pinned")));
                return m_shield && m_canBlock && m_pinned;
            }

            /// A white swing of the Camel's at him forced to a block, its critical block forced to `critical`, made and
            /// read in the act (CamelSwingsAt: the swing's own log shows the blocked part and the total), his health
            /// set to the maximum before it.
            CamelSwing BlockedBySwing(Player& p, Creature& camel, bool critical)
            {
                p.SetHealth(p.GetMaxHealth());
                ForceCriticalBlock(camel, critical);
                return CamelSwingsAt(camel, p, Combat::ForcedOutcome::Block, m_rec);
            }

            /// Whether a swing was the block it was forced to, its log found, of the Camel's pinned total.
            static bool SwingBlocked(CamelSwing const& swing)
            {
                return swing.answered && swing.logged && swing.outcome == MELEE_HIT_BLOCK &&
                       swing.total == kSwingTotal;
            }

            /// The Camel's Strike at him by call, as EnemyCastsAt makes a cast of the Camel's (its spell hit chance
            /// raised by 100, the Camel hostile to him for the cast alone), but with the outcomes armed after its drop
            /// of the Camel's armed outcomes, not before: a plain hit and no crit for the Camel's rolls, the block roll
            /// forced to a block and the critical block roll to `critical`. What no roll took is dropped.
            void StrikeBlocked(Player& p, Creature& camel, bool critical)
            {
                p.SetHealth(p.GetMaxHealth());
                float const owned = camel.Combat().m_modSpellHitChance;
                uint32 const native = camel.getFaction();
                camel.Combat().m_modSpellHitChance = owned + 100.0f;
                camel.setFaction(kHostileCasterFaction);
                ForcedOutcomes::DropArmedOf(camel.GetObjectGuid());
                Force(camel, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                Force(camel, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Block);
                Force(camel, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                ForceCriticalBlock(camel, critical);
                camel.CastSpell(&p, kStrike, true, NULL, NULL, camel.GetObjectGuid());
                ForcedOutcomes::DropArmedOf(camel.GetObjectGuid());
                camel.setFaction(native);
                camel.Combat().m_modSpellHitChance = owned;
            }

            /// The chance of a critical block the critical block roll of a block swing of the Camel's at him tells the
            /// seam (the swing's critical block forced off: no draw), in hundredths of a percent; kChanceNotAsked when
            /// the roll was not asked.
            int32 AskedCriticalBlockChance(Player& p, Creature& camel)
            {
                size_t const mark = ForcedOutcomes::LogSize();
                p.SetHealth(p.GetMaxHealth());
                ForceCriticalBlock(camel, false);
                CamelSwingsAt(camel, p, Combat::ForcedOutcome::Block, m_rec);
                return AskedChance(camel, Combat::ForcedRoll::CriticalBlock, mark);
            }

            // Block (107; its one effect sets Player::m_canBlock, which the 30% a block takes reads) and Strike, the
            // Camel's weapon strike (11976: its damage class is melee, so it rolls a block as a special attack)
            static constexpr uint32 kBlockSpell = 107;
            static constexpr uint32 kStrike = 11976;
            static constexpr int64 kSwingTotal = 2186;      ///< the retail capture's blocked hit (2012-05-28: 656)
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kActStep = 0;
            static constexpr size_t kSteps = 2;

            bool m_ran = false;
            bool m_shield = false;
            bool m_canBlock = false;
            bool m_pinned = false;
        };

        /**
         * S1947 `warrior-block`: the staging above (no Mastery passive, so his critical block chance is 0), and two
         * blocks, each with the critical block forced off: a white swing of the Camel's forced to a block (the Camel's
         * damage 2186, his armor off, so the swing's total is 2186), and the Camel's Strike (11976) at him by call, its
         * block roll forced, the judge reckoning the share of the total its damage log holds (the damage he took, the
         * part blocked, absorbed and resisted). A block stops 30% of the hit rounded to the nearest point (the retail
         * 4.3.4 capture of 2012-05-28: ten blocks, 124.5 of 415 read 125 and 655.8 of 2186 read 656).
         *
         * `block`: `melee=<blocked>/<total>,special=<blocked>/<total>`. OK at `melee=656/2186,special=<30% of its
         * total, half up>/<total>`. On the master a block takes the truncated 30%: `melee=655/2186` and the special's
         * truncated 30% (BUG; the special's total is the Camel's pinned damage and the spell's own, so its fraction may
         * be under a half).
         */
        class WarriorBlock : public BlockScenario
        {
        public:
            WarriorBlock() : BlockScenario("warrior-block", 1947, "block") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBlockSpell }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (k != kActStep || !p || !camel)
                {
                    return;
                }
                if (!atRead)
                {
                    m_ran = true;
                    m_staged = StageBlock(*p, *camel);
                    m_melee = BlockedBySwing(*p, *camel, false);
                    StrikeBlocked(*p, *camel, false);
                    m_rec.Note("the white swing blocked " + std::to_string(m_melee.blocked) + " of " +
                               std::to_string(m_melee.total) + "; the Strike was cast at him");
                }
                else
                {
                    m_special = StrikeLogOf(k);
                    m_rec.Note("the Strike's damage log " + std::string(m_special.found ? "came" : "did not come") +
                               ": he took " + std::to_string(m_special.damage) + ", blocked " +
                               std::to_string(m_special.blocked) + ", absorbed " + std::to_string(m_special.absorbed) +
                               ", resisted " + std::to_string(m_special.resisted));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                std::string const value = "melee=" + std::to_string(m_melee.blocked) + "/" +
                                          std::to_string(m_melee.total) + ",special=" +
                                          std::to_string(m_special.blocked) + "/" + std::to_string(m_special.Total());
                if (!m_staged || !SwingBlocked(m_melee) || !m_special.found)
                {
                    return value + "(INVALID: his staging " + (m_staged ? "held" : "did not hold") +
                           ", the white swing " +
                           (SwingBlocked(m_melee) ? "blocked" : "was not the block of the pinned total") +
                           ", the Strike's log " + (m_special.found ? "came" : "did not come") + ")";
                }
                bool const ok = m_melee.blocked == BlockOf(m_melee.total) &&
                                m_special.blocked == BlockOf(m_special.Total());
                std::string const detail =
                    "a block stops 30% of the hit rounded to the nearest point, on a white swing and on a special "
                    "attack: " + std::to_string(BlockOf(m_melee.total)) + " of " + std::to_string(m_melee.total) +
                    " and " + std::to_string(BlockOf(m_special.Total())) + " of " + std::to_string(m_special.Total());
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            bool m_staged = false;
            CamelSwing m_melee;
            SpecialLog m_special;
        };

        /**
         * S1948 `warrior-critical-block`: the staging above with the Mastery passive (86479) in his kit, and the same
         * two blocks with the critical block forced on: a critical block stops twice the block, at most the hit, on a
         * white swing and on a special attack (patch 4.0.3a era: the mastery and Hold the Line name no hit type). Then
         * the mastery's chance: his block chance (PLAYER_BLOCK_PERCENTAGE) less the 5 of every block and Sentinel's 15
         * (29144 effect 2, printed apart), and the critical block chance the roll of a block swing tells the seam
         * (AskedChance), at the mastery of the Mastery passive alone (8 points: 12) and with a mastery rating worth ten
         * points more put on him by call (the client's rating table at level 85, 179.28 a point, printed: 18 points,
         * 27). Both are the mastery's coefficient 1.5 a point (76857 effects 1 and 0), as the engine holds them (the
         * block chance with its fraction, the critical block chance as the aura's whole number).
         *
         * `criticalBlock`: `melee=<blocked>/<total>,special=<blocked>/<total>,mastery=<block>/<critical block>,
         * rated=<block>/<critical block>`, the percents of the mastery's part. OK at `melee=1312/2186,special=<twice
         * the special's block, at most its total>/<total>,mastery=12.00/12.00,rated=27.00/27.00`. On the master the
         * white swing's doubled block is the truncated one, `melee=1310/2186`, and a special attack rolls no critical
         * block and blocks the plain truncated 30% (BUG); the mastery reads are the same on both trees.
         */
        class WarriorCriticalBlock : public BlockScenario
        {
        public:
            WarriorCriticalBlock() : BlockScenario("warrior-critical-block", 1948, "criticalBlock") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBlockSpell, kMasteryPassive }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (k != kActStep || !p || !camel)
                {
                    return;
                }
                if (!atRead)
                {
                    m_ran = true;
                    m_staged = StageBlock(*p, *camel);
                    m_melee = BlockedBySwing(*p, *camel, true);
                    StrikeBlocked(*p, *camel, true);
                    ReadMastery(*p, *camel);
                    m_rec.Note("the white swing blocked " + std::to_string(m_melee.blocked) + " of " +
                               std::to_string(m_melee.total) + " with the critical block forced; the Strike was "
                               "cast at him with it forced");
                }
                else
                {
                    m_special = StrikeLogOf(k);
                    m_rec.Note("the Strike's damage log " + std::string(m_special.found ? "came" : "did not come") +
                               ": he took " + std::to_string(m_special.damage) + ", blocked " +
                               std::to_string(m_special.blocked) + ", absorbed " + std::to_string(m_special.absorbed) +
                               ", resisted " + std::to_string(m_special.resisted));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                std::string const value =
                    "melee=" + std::to_string(m_melee.blocked) + "/" + std::to_string(m_melee.total) + ",special=" +
                    std::to_string(m_special.blocked) + "/" + std::to_string(m_special.Total()) + ",mastery=" +
                    PercentText(m_masteryBlock) + "/" + PercentText(m_masteryAsked) + ",rated=" +
                    PercentText(m_ratedBlock) + "/" + PercentText(m_ratedAsked);
                if (!m_staged || !SwingBlocked(m_melee) || !m_special.found || m_rating <= 0 ||
                    m_masteryAsked == int64(kChanceNotAsked) || m_ratedAsked == int64(kChanceNotAsked))
                {
                    return value + "(INVALID: his staging " + (m_staged ? "held" : "did not hold") +
                           ", the white swing " +
                           (SwingBlocked(m_melee) ? "blocked" : "was not the block of the pinned total") +
                           ", the Strike's log " + (m_special.found ? "came" : "did not come") + ", the rating " +
                           std::to_string(m_rating) +
                           ", the critical block roll " +
                           (m_masteryAsked == int64(kChanceNotAsked) ? "was not asked" : "was asked") + ")";
                }
                bool const meleeOk = m_melee.blocked == CriticalBlockOf(m_melee.total);
                bool const specialOk = m_special.blocked == CriticalBlockOf(m_special.Total());
                bool const masteryOk = m_masteryBlock == 1200 && m_masteryAsked == 1200 && m_ratedBlock == 2700 &&
                                       m_ratedAsked == 2700;
                bool const ok = meleeOk && specialOk && masteryOk;
                std::string const detail =
                    "a critical block stops twice the block, at most the hit, on a white swing (" +
                    std::to_string(CriticalBlockOf(m_melee.total)) + " of " + std::to_string(m_melee.total) +
                    ") and on a special attack (" + std::to_string(CriticalBlockOf(m_special.Total())) + " of " +
                    std::to_string(m_special.Total()) +
                    "); the mastery's 8 points are 12% block and 12% critical block, " +
                    "10 points more 27 of each (1.5 a point; the block chance keeps its fraction, "
                    "the critical block's is whole)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// His block chance less 5 and Sentinel's 15, and the critical block chance a block swing tells the seam,
            /// at the Mastery passive alone and with a rating of ten points more on him, in hundredths of a percent;
            /// the rating is put on and taken off in the act.
            void ReadMastery(Player& p, Creature& camel)
            {
                m_masteryBlock = MasteryBlockHundredths(p);
                m_masteryAsked = int64(AskedCriticalBlockChance(p, camel));
                m_rec.Note("his mastery " + MasteryText(p) + ", block chance " + PercentText(BlockHundredths(p)) +
                           " (5 base and " +
                           "Sentinel's 15 apart), the critical block roll told " + PercentText(m_masteryAsked));

                float const perRating = p.GetRatingMultiplier(CR_MASTERY);
                m_rating = perRating > 0.0f ? int32(std::lround(10.0 / double(perRating))) : 0;
                p.ApplyRatingMod(CR_MASTERY, m_rating, true);
                m_ratedBlock = MasteryBlockHundredths(p);
                m_ratedAsked = int64(AskedCriticalBlockChance(p, camel));
                m_rec.Note("a mastery rating of " + std::to_string(m_rating) +
                           " (ten points at level 85, 179.28 a point) put "
                           "on him by call: his mastery " + MasteryText(p) + ", block chance " +
                           PercentText(BlockHundredths(p)) + ", the critical block roll told " +
                           PercentText(m_ratedAsked));
                p.ApplyRatingMod(CR_MASTERY, m_rating, false);
            }

            /// His block chance (PLAYER_BLOCK_PERCENTAGE) in hundredths.
            static int64 BlockHundredths(Player const& p)
            {
                return int64(std::llround(double(p.GetFloatValue(PLAYER_BLOCK_PERCENTAGE)) * 100.0));
            }

            /// His block chance less the 5 every block has and Sentinel's 15 (29144 effect 2), in hundredths: the
            /// mastery's part.
            static int64 MasteryBlockHundredths(Player const& p)
            {
                return BlockHundredths(p) - 2000;
            }

            static constexpr uint32 kMasteryPassive = 86479;

            bool m_staged = false;
            CamelSwing m_melee;
            SpecialLog m_special;
            int32 m_rating = 0;
            int64 m_masteryBlock = 0;
            int64 m_masteryAsked = 0;
            int64 m_ratedBlock = 0;
            int64 m_ratedAsked = 0;
        };

        /**
         * S1949 `warrior-shield-block-excess`: the staging above with the Mastery passive (86479) in his kit, Shield
         * Block (2565, its cooldown taken off, cast at himself by call: 25% more block, ten seconds, and its effect 2,
         * an aura of critical block chance of 0 points) and his avoidance against the Camel staged above 100%: the four
         * chances the white roll is given (the Camel's miss chance against him, UnitCombat::MeleeMissChanceCalc, and
         * his dodge, parry and block chances, read by their public calls, printed apart) are brought to about 130 with
         * a mastery rating put on him by call (1.5% block a mastery point; the client's rating table at level 85,
         * noted): miss + dodge + parry + block over 100 is the excess Shield Block adds to the critical block chance
         * (patch 4.0.3a: "if your total chance to block or avoid an attack exceeds 100%, your chance to critically
         * block is increased by the excess"). A block swing of the Camel's with the critical block forced off (no draw)
         * tells the seam the chance its roll draws against (AskedChance): once with Shield Block up and once without.
         *
         * `excess`: `sum=<the four, with Shield Block up>,without=<chance>,with=<chance>`, the chances in percent. OK
         * when with is without plus the whole part of the sum less 100. On the master Shield Block's effect 2 adds
         * nothing: with is without (BUG).
         */
        class WarriorShieldBlockExcess : public BlockScenario
        {
        public:
            WarriorShieldBlockExcess() : BlockScenario("warrior-shield-block-excess", 1949, "shieldBlockExcess") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBlockSpell, kMasteryPassive }; }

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
                m_staged = StageBlock(*p, *camel);
                ReadyAgain(*p, kShieldBlock);
                p->CastSpell(p, kShieldBlock, true);
                m_shieldBlock = p->Auras().HasAura(kShieldBlock, EFFECT_INDEX_0);
                Raise(*p, *camel);
                m_with = int64(AskedCriticalBlockChance(*p, *camel));
                p->Auras().RemoveAurasDueToSpell(kShieldBlock);
                m_without = int64(AskedCriticalBlockChance(*p, *camel));
                p->ApplyRatingMod(CR_MASTERY, m_rating, false);
                m_rec.Note("Shield Block " + std::string(m_shieldBlock ? "held" : "not held") +
                           "; the critical block roll told " +
                           PercentText(m_with) + " with it and " + PercentText(m_without) + " without it");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                std::string const value = "sum=" + PercentText(int64(std::llround(double(m_sum) * 100.0))) +
                                          ",without=" +
                                          PercentText(m_without) + ",with=" + PercentText(m_with);
                if (!m_staged || !m_shieldBlock || m_sum <= 100.0f || m_with == int64(kChanceNotAsked) ||
                    m_without == int64(kChanceNotAsked))
                {
                    return value + "(INVALID: his staging " + (m_staged ? "held" : "did not hold") + ", Shield Block " +
                           (m_shieldBlock ? "held" : "not held") + ", the four chances add to " +
                           PercentText(int64(std::llround(double(m_sum) * 100.0))) + ", the critical block roll " +
                           (m_with == int64(kChanceNotAsked) ? "was not asked" : "was asked") + ")";
                }
                int64 const excess = int64(m_sum - 100.0f);
                bool const ok = m_with == m_without + excess * 100;
                std::string const detail =
                    "with Shield Block up the part of his miss, dodge, parry and block chances above 100% is critical "
                    "block chance: " + std::to_string(excess) + " whole points of " +
                    PercentText(int64(std::llround(double(m_sum) * 100.0)));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// A mastery rating put on him by call that brings the four chances, Shield Block up, to about 130 (1.5%
            /// block a mastery point, 76857 effect 1; none when they are there already), then the four read as the
            /// engine's critical block chance reads them and noted.
            void Raise(Player& p, Creature& camel)
            {
                float const perRating = p.GetRatingMultiplier(CR_MASTERY);
                float const base = FourChances(p, camel);
                float const points = (kTargetSum - base) / 1.5f;
                m_rating = perRating > 0.0f && points > 0.0f
                    ? int32(std::lround(double(points) / double(perRating))) : 0;
                p.ApplyRatingMod(CR_MASTERY, m_rating, true);
                m_sum = FourChances(p, camel);
                m_rec.Note("the four chances add to " + PercentText(int64(std::llround(double(base) * 100.0))) +
                           " with Shield Block up; a mastery rating of " + std::to_string(m_rating) +
                           " put on him by call "
                           "(1.5% block a point; 179.28 a point at level 85) brings them to " +
                           PercentText(int64(std::llround(double(m_sum) * 100.0))));
            }

            /// The Camel's miss chance against him, and his dodge, parry and block chances, added as the engine adds
            /// them (Combat::ShieldBlockExcess); each is noted.
            float FourChances(Player& p, Creature& camel)
            {
                float const miss = camel.Combat().MeleeMissChanceCalc(&p, BASE_ATTACK);
                float const dodge = p.Combat().GetUnitDodgeChance();
                float const parry = p.Combat().GetUnitParryChance();
                float const block = p.Combat().GetUnitBlockChance();
                m_rec.Note("miss " + PercentText(int64(std::llround(double(miss) * 100.0))) + ", dodge " +
                           PercentText(int64(std::llround(double(dodge) * 100.0))) + ", parry " +
                           PercentText(int64(std::llround(double(parry) * 100.0))) + ", block " +
                           PercentText(int64(std::llround(double(block) * 100.0))));
                return miss + dodge + parry + block;
            }

            static constexpr uint32 kMasteryPassive = 86479;
            static constexpr uint32 kShieldBlock = 2565;
            static constexpr float kTargetSum = 130.0f;

            bool m_staged = false;
            bool m_shieldBlock = false;
            int32 m_rating = 0;
            float m_sum = 0.0f;
            int64 m_with = 0;
            int64 m_without = 0;
        };
    }

    void RegisterWarriorBlockScenarios(Runner& r)
    {
        r.Register(new WarriorBlock());
        r.Register(new WarriorCriticalBlock());
        r.Register(new WarriorShieldBlockExcess());
    }
}
