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

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorRageTaken.cpp
 * @brief The scenarios of the rage a hit pays the unit it lands on (1945, a Protection warrior; 1946, a bear-form
 * druid): a share of his maximum health, whatever his level, and nothing for an attack that was avoided.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Protection staging puts on him, as prints.py writes them from the client data
        /// (the same ranks and triggers as the fixture's 1944), and of what the scenario casts at him: Berserker Rage
        /// (18499) and Power Word: Shield (17). The primary tree's Shield Slam (23922), Sentinel (29144), Vengeance
        /// (93098), Critical Block (76857) and the Mastery passive (86479) come first; the path's ranks (Incite rank 2
        /// 50686, Toughness 12762, Shield Specialization 12725, Shield Mastery 84608, Hold the Line 84621, Gag Order
        /// 12958, Last Stand 12975, Concussion Blow 12809, Warbringer 57499, Improved Revenge 12799, Devastate 20243,
        /// Impending Victory 80129, Thunderstruck 80980, Vigilance 50720, Heavy Repercussions 86896, Safeguard 46949,
        /// Sword and Board 46953, Shockwave 46968) and what they trigger or Vengeance's buff (76691, 18498, 46947,
        /// 50227, 50725, 82368, 84620, 84993, 86627, 87096, 97954) follow.
        std::vector<SpellPrint> const& RageTakenPrints()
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
// 18499: 72 fields, fnv 567c54a1
{ 18499, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 30 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 17: 26 fields, fnv bff13de9
{ 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The fingerprints of what the bear scenario stages: Bear Form (5487) and the Eclipse mastery driver (79577)
        /// every druid holds, with the two spells it triggers (48517, 48518) and theirs (93430, 93431).
        std::vector<SpellPrint> const& BearRageTakenPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 79577: 49 fields, fnv 18a81964
{ 79577, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 328 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectTriggerSpell", 48517 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 328 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 8 }, { "eff1.EffectMiscValue_1", 1 }, { "eff1.EffectTriggerSpell", 48518 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 48517: 49 fields, fnv a8458ac4
{ 48517, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 93430 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 48518: 49 fields, fnv ebe63150
{ 48518, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 64 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 93431 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 93430: 26 fields, fnv ba87eed9
{ 93430, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 93431: 26 fields, fnv ba87eed9
{ 93431, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /// The rage a hit pays, in tenths, by the rule Combat::RageFromDamageTaken holds, typed here as a judge: 0.4
        /// rage for each 1% of his maximum health (400 tenths for the whole of it), at least 1 rage (10 tenths); the
        /// retail 4.3.4 capture of 2012-05-28 (0.38 for five warriors).
        int64 RageOfHit(int64 size, int64 maxHealth)
        {
            if (size <= 0 || maxHealth <= 0)
            {
                return 0;
            }
            int64 const share = int64(std::llround(400.0 * double(size) / double(maxHealth)));
            return share > 10 ? share : 10;
        }

        /**
         * S1945 `warrior-rage-taken`: a level 85 human warrior staged as a Protection warrior (ProtectionPath()), his
         * maximum health staged at 150000 before each hit (StageMaxHealth), held in combat with the Camel so no rage
         * decays, his rage set to 0 by call before each hit and read in the same act. Each hit is the engine's own
         * path to the victim: a physical blow of the Camel's by call (BlowAt: the `.damage` command's calls), a swing
         * of the Camel's (CamelSwingsAt, a forced outcome), an environmental hit (Player::EnvironmentalDamage):
         *  - the blows of 750, 7500 and 30000 (0.5%, 5% and 20% of his health): 0.4 rage for each 1% of it, at least 1
         *    rage: 2 tenths floored to 10, 20 and 80;
         *  - a 7500 blow under Berserker Rage (18499, its cooldown taken off, cast at himself by call): no more than
         *    without it, 20 (the retail 4.3.4 capture shows no scaling of the rage taken under Berserker Rage);
         *  - a swing of the Camel fully absorbed by a Power Word: Shield (17, cast at himself by call, the amount read
         *    from its holder) with the Camel's damage pinned to 80% of that amount (CamelDamage, his armor off by
         *    NoArmor), a forced plain hit: the whole hit was absorbed, none reached his health, and the hit pays at its
         *    size, max(10, 400 x size / 150000) (the capture's 31 fully absorbed windows paid by the damage before the
         *    absorb; the shield's loss is the size);
         *  - an environmental hit of 7500 fire damage: nothing (his own damage pays no rage);
         *  - a swing of the Camel forced to a dodge, its damage pinned to 7500: nothing, since no hit landed.
         *
         * `rageTaken`: `blows=<750>/<7500>/<30000>,berserker=<7500 under Berserker Rage>,absorbed=<rage>/<size>,
         * env=<rage>,dodge=<rage>`, every rage in tenths. OK at `blows=10/20/80,berserker=20,absorbed=<max(10, 400 x
         * size / 150000)>/<size>,env=0,dodge=0` (the size is printed, the shield's loss). On the master the rage
         * follows a level constant: 750 / 344.27 x 2.5 = 5.4 rage (54 tenths), 54.5 (544) and 217.9 capped at 100
         * (1000), Berserker Rage's 1.3 of the second (708: the master still scales it on the old formula, BUG), the
         * absorbed swing pays 0 (its damage and its clean damage are 0), the environmental hit 0, and the dodge pays
         * the dodged swing's damage as rage, `dodge=544` (BUG).
         */
        class WarriorRageTaken : public WarriorProofScenario
        {
        public:
            WarriorRageTaken() : WarriorProofScenario("warrior-rage-taken", 1945, "rageTaken") {}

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

            std::vector<SpellPrint> Prints() const override { return RageTakenPrints(); }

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
                HoldInCombat(*p, *camel);
                ReadBlows(*p, *camel);
                ReadBerserker(*p, *camel);
                ReadAbsorbed(*p, *camel);
                ReadEnvironment(*p);
                ReadDodge(*p, *camel);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }

                int64 const wantAbsorbed = RageOfHit(m_size, kHealth);
                bool const stagedOk = m_maxHealthOk && m_berserkerHeld && m_shieldHeld && m_sizeOk && m_dodgePinned &&
                                      m_absorbedSwing && m_dodgeSwing;
                bool const blowsOk = m_blows[0] == 10 && m_blows[1] == 20 && m_blows[2] == 80;
                bool const berserkerOk = m_berserker == 20;
                bool const absorbedOk = m_absorbed == wantAbsorbed && m_absorbedHealth == 0;
                bool const envOk = m_env == 0;
                bool const dodgeOk = m_dodge == 0 && m_dodgeHealth == 0;

                std::string const value =
                    "blows=" + std::to_string(m_blows[0]) + "/" + std::to_string(m_blows[1]) + "/" +
                    std::to_string(m_blows[2]) + ",berserker=" + std::to_string(m_berserker) + ",absorbed=" +
                    std::to_string(m_absorbed) + "/" + std::to_string(m_size) + ",env=" + std::to_string(m_env) +
                    ",dodge=" + std::to_string(m_dodge);
                if (!stagedOk)
                {
                    return value + "(INVALID: the staging did not hold: maximum health " +
                           (m_maxHealthOk ? "yes" : "no") + ", Berserker Rage " + (m_berserkerHeld ? "yes" : "no") +
                           ", the shield " +
                           (m_shieldHeld ? "yes" : "no") + ", the absorbed size " + (m_sizeOk ? "yes" : "no") +
                           ", the Camel's damage " + (m_dodgePinned ? "yes" : "no") + ", the absorbed swing " +
                           (m_absorbedSwing ? "yes" : "no") + ", the dodged swing " + (m_dodgeSwing ? "yes" : "no") +
                           ")";
                }
                bool const ok = blowsOk && berserkerOk && absorbedOk && envOk && dodgeOk;
                std::string const detail =
                    "a hit pays 0.4 rage for each 1% of his 150000 health it takes, at least 1 rage, the same under "
                    "Berserker Rage; the absorbed part counts, so a hit the shield took whole pays at its size (" +
                    std::to_string(wantAbsorbed) + " tenths for " + std::to_string(m_size) +
                    "); his own damage and an avoided swing pay nothing";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// His maximum and current health set to 150000 after the stage; true when the maximum reads 150000.
            bool StageHealth(Player& p)
            {
                return StageMaxHealth(p, uint32(kHealth)) == uint32(kHealth);
            }

            /// His rage set to 0, then a physical blow of `amount` of the Camel's at him; his rage right after it.
            int64 RageAfterBlow(Player& p, Creature& camel, uint32 amount)
            {
                m_maxHealthOk = StageHealth(p) && m_maxHealthOk;
                SetRage(p, 0);
                BlowAt(camel, p, amount, SPELL_SCHOOL_MASK_NORMAL);
                return int64(p.GetPower(POWER_RAGE));
            }

            /// The three blows, each from a rage of 0 at full health.
            void ReadBlows(Player& p, Creature& camel)
            {
                for (size_t i = 0; i < 3; ++i)
                {
                    m_blows[i] = RageAfterBlow(p, camel, kBlows[i]);
                }
                m_rec.Note("his rage after the blows of " + U(kBlows[0]) + ", " + U(kBlows[1]) + " and " +
                           U(kBlows[2]) + " at the maximum health 150000: " + std::to_string(m_blows[0]) + ", " +
                           std::to_string(m_blows[1]) + " and " + std::to_string(m_blows[2]) + " tenths");
            }

            /// Berserker Rage on him (its cooldown taken off, cast at himself by call), then the 7500 blow; the buff
            /// off.
            void ReadBerserker(Player& p, Creature& camel)
            {
                EnrageBy(p, kBerserkerRage);
                m_berserkerHeld = p.Auras().HasAura(kBerserkerRage, EFFECT_INDEX_0);
                m_berserker = RageAfterBlow(p, camel, kBlows[1]);
                p.Auras().RemoveAurasDueToSpell(kBerserkerRage);
                m_rec.Note(std::string("Berserker Rage ") + (m_berserkerHeld ? "held" : "not held") +
                           ": his rage after the blow of " + U(kBlows[1]) + " " + std::to_string(m_berserker) +
                           " tenths");
            }

            /// Power Word: Shield on him, the Camel's damage pinned to 80% of its amount, his armor off, then a swing
            /// forced to a plain hit: the shield's loss is the size absorbed, none of it reached his health, his rage
            /// after the swing.
            void ReadAbsorbed(Player& p, Creature& camel)
            {
                m_maxHealthOk = StageHealth(p) && m_maxHealthOk;
                p.Casting().RemoveSpellCooldown(kShield, true);
                p.CastSpell(&p, kShield, true);
                int64 const shield = ShieldAmount(p);
                m_shieldHeld = shield > 0;
                int64 const pinned = shield * 4 / 5;
                m_sizeOk = pinned > 0 && NoArmor(p) && CamelDamage(camel, uint32(pinned));
                SetRage(p, 0);
                CamelSwing const swing = CamelSwingsAt(camel, p, Combat::ForcedOutcome::Hit, m_rec);
                m_absorbedSwing = swing.answered && swing.logged;
                m_absorbedHealth = swing.healthBefore - swing.healthAfter;
                m_absorbed = swing.rageAfter;
                m_size = swing.absorbed;
                int64 const lost = shield - ShieldAmount(p);
                p.Auras().RemoveAurasDueToSpell(kShield);
                m_rec.Note("Power Word: Shield " + std::to_string(shield) + " on him, the Camel's swing pinned to " +
                           std::to_string(pinned) + ": the log shows " + std::to_string(swing.absorbed) +
                           " absorbed and " + std::to_string(swing.damage) + " taken, the shield lost " +
                           std::to_string(lost) + ", his health lost " + std::to_string(m_absorbedHealth) +
                           ", his rage " + std::to_string(m_absorbed) + " tenths");
                m_sizeOk = m_sizeOk && m_size == pinned && lost == pinned && swing.damage == 0;
            }

            /// The environmental hit of 7500 fire damage (Player::EnvironmentalDamage); his rage right after it.
            void ReadEnvironment(Player& p)
            {
                m_maxHealthOk = StageHealth(p) && m_maxHealthOk;
                SetRage(p, 0);
                HitRead const hit = EnvironmentalHit(p, DAMAGE_FIRE, kBlows[1]);
                m_env = int64(p.GetPower(POWER_RAGE));
                m_rec.Note("the environmental hit of " + U(kBlows[1]) + " took " + std::to_string(hit.lost) +
                           " of his health: his rage " + std::to_string(m_env) + " tenths");
            }

            /// A swing of the Camel's of 7500 forced to a dodge: nothing lands, his health is whole, his rage after it.
            void ReadDodge(Player& p, Creature& camel)
            {
                m_maxHealthOk = StageHealth(p) && m_maxHealthOk;
                m_dodgePinned = NoArmor(p) && CamelDamage(camel, kBlows[1]);
                SetRage(p, 0);
                CamelSwing const swing = CamelSwingsAt(camel, p, Combat::ForcedOutcome::Dodge, m_rec);
                m_dodgeSwing = swing.answered && swing.logged && swing.outcome == MELEE_HIT_DODGE;
                m_dodgeHealth = swing.healthBefore - swing.healthAfter;
                m_dodge = swing.rageAfter;
                m_rec.Note("the dodged swing of " + U(kBlows[1]) + ": the log shows " + SwingName(swing.outcome) +
                           ", his health lost " + std::to_string(m_dodgeHealth) + ", his rage " +
                           std::to_string(m_dodge) + " tenths");
            }

            /// What his Power Word: Shield still absorbs (the amount of its holder's first effect); 0 when he holds
            /// none.
            static int64 ShieldAmount(Player& p)
            {
                Aura const* shield = p.Auras().GetAura(kShield, EFFECT_INDEX_0);
                return shield ? int64(shield->GetModifier()->m_amount) : 0;
            }

            // Berserker Rage (18499: its effect 0 is read as held, no rage factor follows) and Power Word: Shield (17)
            static constexpr uint32 kBerserkerRage = 18499;
            static constexpr uint32 kShield = 17;
            static constexpr uint32 kBlows[3] = { 750, 7500, 30000 };
            static constexpr int64 kHealth = 150000;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kActStep = 0;
            static constexpr size_t kSteps = 2;

            bool m_ran = false;
            bool m_maxHealthOk = true;
            bool m_berserkerHeld = false;
            bool m_shieldHeld = false;
            bool m_sizeOk = false;
            bool m_dodgePinned = false;
            bool m_absorbedSwing = false;
            bool m_dodgeSwing = false;
            int64 m_blows[3] = { 0, 0, 0 };
            int64 m_berserker = 0;
            int64 m_absorbed = 0;
            int64 m_absorbedHealth = -1;
            int64 m_size = 0;
            int64 m_env = 0;
            int64 m_dodge = 0;
            int64 m_dodgeHealth = -1;
        };

        /**
         * S1946 `warrior-bear-rage-taken`: a level 85 night elf druid in Bear Form (5487, put on him by a triggered
         * self-cast: 1807's staging), his maximum health staged at 150000 after the form (it changes his stats), and
         * a Camel three yards ahead. Rage is engine-wide: the bear's rage from a hit taken is the warrior's rule, a
         * share of his maximum health (Combat::RageFromDamageTaken). Two blows of the Camel's by call (BlowAt), his
         * rage set to 0 before each and read right after: 7500 (5% of his health) and 750 (0.5%).
         *
         * `bearRageTaken`: `form=bear,blows=<rage after 7500>/<rage after 750>`, in tenths. OK at
         * `form=bear,blows=20/10` (2 rage, and 2 tenths floored to the 1 rage a hit pays at least). On the master the
         * rage follows the level constant, `blows=544/54` (BUG).
         */
        class WarriorBearRageTaken : public StagedCasterScenario
        {
        public:
            WarriorBearRageTaken()
                : StagedCasterScenario("warrior-bear-rage-taken", 1946, "bearRageTaken", CLASS_DRUID) {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            std::vector<uint32> Spells() const override { return { kBearForm }; }

            float TargetDistance() const override { return 3.0f; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return BearRageTakenPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || k >= st.seen.size())
                {
                    return;
                }
                st.seen[k].reads[atRead ? "read" : "ran"] = 1;
                if (atRead || k != kActStep || !p || !camel)
                {
                    return;
                }
                m_ran = true;
                p->CastSpell(p, kBearForm, true);
                m_form = p->GetShapeshiftForm();
                m_powerRage = p->GetPowerType() == POWER_RAGE;
                // held in combat, so that no rage decays between the hit and its read
                camel->Combat().AddThreat(p, 100.0f);
                p->Combat().SetInCombatWith(camel);
                camel->Combat().SetInCombatWith(p);
                m_big = RageAfterBlow(*p, *camel, kBigBlow);
                m_small = RageAfterBlow(*p, *camel, kSmallBlow);
                m_rec.Note("his form " + std::to_string(uint32(m_form)) + ", maximum health " +
                           std::to_string(m_maxHealth) + ": his rage after the blows of " + std::to_string(kBigBlow) +
                           " and " + std::to_string(kSmallBlow) + " " + std::to_string(m_big) + " and " +
                           std::to_string(m_small) + " tenths");
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps || !m_ran || !Ran(st))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                std::string const value = std::string("form=") +
                                          (m_form == FORM_BEAR ? "bear" : "form" + U(uint32(m_form))) + ",blows=" +
                                          std::to_string(m_big) + "/" + std::to_string(m_small);
                if (!m_powerRage || m_maxHealth != kHealth)
                {
                    return value + "(INVALID: his power type " + (m_powerRage ? "rage" : "not rage") +
                           ", his maximum health " + std::to_string(m_maxHealth) + ")";
                }
                bool const ok = m_form == FORM_BEAR && m_big == 20 && m_small == 10;
                std::string const detail =
                    "a bear's rage from a hit is the warrior's: 0.4 rage for each 1% of his maximum health, at least "
                    "1 rage";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// His health staged at 150000 (after the form's stat update), his rage set to 0, then a physical blow of
            /// the Camel's of `amount` at him; his rage right after it.
            int64 RageAfterBlow(Player& p, Creature& camel, uint32 amount)
            {
                p.SetMaxHealth(uint32(kHealth));
                p.SetHealth(uint32(kHealth));
                m_maxHealth = int64(p.GetMaxHealth());
                p.SetPower(POWER_RAGE, 0);
                StagedWarriorScenario::BlowAt(camel, p, amount, SPELL_SCHOOL_MASK_NORMAL);
                return int64(p.GetPower(POWER_RAGE));
            }

            /// Whether every step ran and was read.
            static bool Ran(St const& st)
            {
                for (size_t k = 0; k < st.seen.size(); ++k)
                {
                    std::map<std::string, int64>::const_iterator ran = st.seen[k].reads.find("ran");
                    std::map<std::string, int64>::const_iterator read = st.seen[k].reads.find("read");
                    if (ran == st.seen[k].reads.end() || read == st.seen[k].reads.end() || ran->second != 1 ||
                        read->second != 1)
                    {
                        return false;
                    }
                }
                return true;
            }

            static constexpr uint32 kBearForm = 5487;
            static constexpr uint32 kBigBlow = 7500;
            static constexpr uint32 kSmallBlow = 750;
            static constexpr int64 kHealth = 150000;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kActStep = 0;
            static constexpr size_t kSteps = 2;

            bool m_ran = false;
            bool m_powerRage = false;
            ShapeshiftForm m_form = FORM_NONE;
            int64 m_maxHealth = 0;
            int64 m_big = 0;
            int64 m_small = 0;
        };
    }

    void RegisterWarriorRageTakenScenarios(Runner& r)
    {
        r.Register(new WarriorRageTaken());
        r.Register(new WarriorBearRageTaken());
    }
}
