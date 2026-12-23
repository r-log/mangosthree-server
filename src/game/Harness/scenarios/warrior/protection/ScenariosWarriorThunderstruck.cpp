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
#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorThunderstruck.cpp
 * @brief The scenario of Thunderstruck (1974): one stack of its buff for each Thunder Clap, and the next Shockwave
 * spends them all.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Protection staging puts on him and of what the scenario casts or reads, as
        /// prints.py writes them from the client data: the primary tree's Shield Slam (23922), Sentinel (29144),
        /// Vengeance (93098), Critical Block (76857) and the Mastery passive (86479) come from ProtectionPrints; the
        /// path's ranks (Incite rank 2 50686, Toughness 12762, Shield Specialization 12725, Shield Mastery 84608, Hold
        /// the Line 84621, Gag Order 12958, Last Stand 12975, Concussion Blow 12809, Warbringer 57499, Improved Revenge
        /// 12799, Devastate 20243, Impending Victory 80129, Thunderstruck 80980, Vigilance 50720, Heavy Repercussions
        /// 86896, Safeguard 46949, Sword and Board 46953, Shockwave 46968) and what they trigger (86627, 84993,
        /// 97954, 84620, 18498, 82368, 87096, 50725, 46947, 50227) and Vengeance's buff (76691) follow; then the
        /// Glyph of Shockwave (63325), Thunderstruck's first rank (80979) and its first buff (87095), Thunder Clap
        /// (6343), Rend (772) and its bleed (94009) and Cleave (845).
        std::vector<SpellPrint> const& ThunderstruckPrints()
        {
            static std::vector<SpellPrint> const prints = ProtectionPrints(
            {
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
// 63325: 26 fields, fnv 14c7302b
{ 63325, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 140737488355328 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 80979: 72 fields, fnv 506ee9ce
{ 80979, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4194464 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 87095 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 32 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 87095: 26 fields, fnv 335c9b0d
{ 87095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 140737488355328 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 6343: 49 fields, fnv 5dd9ed53
{ 6343, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 772: 26 fields, fnv c2ae2765
{ 772, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 94009 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94009: 26 fields, fnv f803906b
{ 94009, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 845: 49 fields, fnv ed261d3c
{ 845, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 2 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1974 `warrior-thunderstruck`: a level 85 human warrior in Defensive Stance, staged as a Protection warrior
         * (ProtectionPath(): Thunderstruck rank 2, 80980, is on it, with Shockwave 46968), his one-hander and shield
         * in his hands, and three Camels of level 85 with their armor taken to 0 by call: the first three yards
         * ahead of him, the other two behind him (four yards, and five), all inside Thunder Clap's eight yards (6343,
         * the area around him) and none of the last two in Shockwave's cone, so that one Camel takes the Shockwave
         * and its damage is the one number read. Seven steps, each a wait whose act is a cast of his through the cast
         * handler's calls (his rage full, the cooldown, its category and the global cooldown taken off first, a plain
         * hit armed for each target), read one update after it:
         *  0. the talent held, no buff on him, and what Thunderstruck's modifiers make of Thunder Clap's damage, Rend's
         *     periodic damage and Cleave's damage (the percent over 100: 80980's first and third effects, +6);
         *  1. a Thunder Clap (6343) hits the three Camels in one update: his buff 87096 stands at the stack the three
         *     hits gave it (the data's chance of 100 is one roll for a cast);
         *  2. a second and 3. a third Thunder Clap (made ready), the stacks read after each;
         *  4. a fourth Thunder Clap: the buff stays at its three stacks;
         *  5. his Shockwave (46968) at the first Camel (made ready, the Camel's health full, its stun off): the first
         *     Camel's health lost, and whether the buff is gone after it (87096's one charge, spent by the cast);
         *  6. the buff taken off by call (none was left), the Shockwave made ready again and cast at the Camel with its
         *     health full and its stun off: the health lost with no stack, at the same attack power.
         *
         * `thunderstruck`: `clap1=<stacks after the first Thunder Clap>,clap3=<after the third>,clap4=<after the
         * fourth>,shock=<the Shockwave's damage with the stacks over the damage with none>,spent=<1 when the buff is
         * gone after the Shockwave>,mods=<Thunder Clap's percent>/<Rend's>/<Cleave's>`. OK at
         * `clap1=1,clap3=3,clap4=3,shock=1.30,spent=1,mods=6/6/6` on the head: the row on 80979 and 80980 answers a
         * hit of a cast after its first that it cannot trigger, so a Thunder Clap puts one stack on him (the stacks
         * of 87096 are +10% each of Shockwave's damage: three of them, 1.30, spent at once by its one charge). On the
         * master each Camel's hit is a roll that lands: `clap1=3,clap3=3,clap4=3,shock=1.30,spent=1,mods=6/6/6` (BUG).
         * The ratio is judged within 1% of 1.30.
         */
        class WarriorThunderstruck : public WarriorStrikeScenario
        {
        public:
            WarriorThunderstruck() : WarriorStrikeScenario("warrior-thunderstruck", 1974, "thunderstruck") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ProtectionTalents(ProtectionPath());
            }

            // Block (107; taught at creation, listed so that a stage change cannot lose it), Thunder Clap
            std::vector<uint32> KitSpells() const override { return { kBlockSpell, kThunderClap }; }

            // the first Camel is three yards ahead of him; the others four and five yards behind him: the first
            // offset is the yards ahead of the first Camel, the second the yards to its side
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { -7.0f, 0.0f }, { -7.0f, 3.0f } };
            }

            void AfterStage(Player& p) override
            {
                m_shield = GiveOneHandAndShield(p);
                m_stance = EnterStance(p, kDefensiveStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his one-hander and shield ") + (m_shield ? "held" : "not both held") +
                           ", Defensive Stance " + (m_stance ? "entered" : "not entered"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kFirstMs));
                for (uint32 k = kClapFirst; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kActMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ThunderstruckPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel || st.targets.size() < kCamels)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k >= kClapFirst)
                    {
                        reads["stacks"] = StacksOf(*p);
                        if (k >= kShockStep)
                        {
                            reads["lost"] = reads["hpBefore"] - int64(camel->GetHealth());
                        }
                        m_rec.Note("step " + U(k) + ": his buff " + U(kBuff) + " at " + std::to_string(reads["stacks"]) +
                                   " stack(s) at the read" +
                                   (k >= kShockStep ? ", the first Camel's health lost " + std::to_string(reads["lost"]) : ""));
                    }
                    return;
                }
                if (k == kStage)
                {
                    reads["held"] = Holds(p, kThunderstruck);
                    reads["buff"] = Holds(p, kBuff);
                    reads["clapMod"] = ModPercent(*p, kThunderClap, SPELLMOD_DAMAGE);
                    reads["rendMod"] = ModPercent(*p, kRend, SPELLMOD_DOT);
                    reads["cleaveMod"] = ModPercent(*p, kCleave, SPELLMOD_DAMAGE);
                    for (uint32 i = 0; i < kCamels; ++i)
                    {
                        if (Creature* const unit = Get(st.targets[i]))
                        {
                            NoArmor(*unit);
                        }
                    }
                    m_rec.Note("Thunderstruck rank 2 " + std::to_string(reads["held"]) + ", his buff " +
                               std::to_string(reads["buff"]) + "; the percent its modifiers add: Thunder Clap " +
                               std::to_string(reads["clapMod"]) + ", Rend's periodic damage " + std::to_string(reads["rendMod"]) +
                               ", Cleave " + std::to_string(reads["cleaveMod"]));
                    return;
                }
                if (k >= kClapFirst && k <= kClapFourth)
                {
                    // the Thunder Clap, made ready, his rage full, a plain hit armed for each of the three Camels
                    ReadyAgain(*p, kThunderClap);
                    HoldInCombat(*p, *camel);
                    SetRage(*p, kMaxRage);
                    ForceCleanHits(*p, kCamels);
                    reads["cast"] = int64(CastAsHandler(p, kThunderClap, camel, uint8(k + 1)));
                    DropForced();
                    reads["stacksAct"] = StacksOf(*p);
                    m_rec.Note("his Thunder Clap: cast " + std::to_string(reads["cast"]) + ", his buff " + U(kBuff) + " at " +
                               std::to_string(reads["stacksAct"]) + " stack(s) right after it");
                    return;
                }
                // the two Shockwaves at the first Camel: the second with the buff taken off by call
                if (k == kPlainStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kBuff);
                    reads["buffOff"] = Holds(p, kBuff) ? 0 : 1;
                }
                camel->Auras().RemoveAurasDueToSpell(kShockwave);
                camel->SetHealth(camel->GetMaxHealth());
                reads["hpBefore"] = int64(camel->GetHealth());
                NoArmor(*camel);
                ReadyAgain(*p, kShockwave);
                HoldInCombat(*p, *camel);
                SetRage(*p, kMaxRage);
                ForceCleanHits(*p, kCamels);
                reads["stacksBefore"] = StacksOf(*p);
                reads["cast"] = int64(CastAsHandler(p, kShockwave, camel, uint8(k + 1)));
                DropForced();
                p->Combat().AttackStop();
                reads["spent"] = Holds(p, kBuff) ? 0 : 1;
                reads["ap"] = AttackPowerOf(*p);
                m_rec.Note("his Shockwave at the first Camel with " + std::to_string(reads["stacksBefore"]) + " stack(s): cast " +
                           std::to_string(reads["cast"]) + ", the buff " + (reads["spent"] ? "gone" : "still on him") +
                           " right after it, attack power " + std::to_string(reads["ap"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const clap1 = Kept(st, kClapFirst, "stacks");
                int64 const clap2 = Kept(st, kClapSecond, "stacks");
                int64 const clap3 = Kept(st, kClapThird, "stacks");
                int64 const clap4 = Kept(st, kClapFourth, "stacks");
                int64 const withStacks = Kept(st, kShockStep, "lost");
                int64 const plain = Kept(st, kPlainStep, "lost");
                double const ratio = plain > 0 ? double(withStacks) / double(plain) : 0.0;
                int64 const spent = Kept(st, kShockStep, "spent");
                int64 const clapMod = Kept(st, kStage, "clapMod");
                int64 const rendMod = Kept(st, kStage, "rendMod");
                int64 const cleaveMod = Kept(st, kStage, "cleaveMod");
                char ratioText[32];
                snprintf(ratioText, sizeof(ratioText), "%.2f", ratio);
                std::string const value = "clap1=" + std::to_string(clap1) + ",clap3=" + std::to_string(clap3) + ",clap4=" +
                                          std::to_string(clap4) + ",shock=" + ratioText + ",spent=" + std::to_string(spent) +
                                          ",mods=" + std::to_string(clapMod) + "/" + std::to_string(rendMod) + "/" +
                                          std::to_string(cleaveMod);
                bool casts = true;
                for (uint32 k = kClapFirst; k <= kClapFourth; ++k)
                {
                    casts = casts && Kept(st, k, "cast") == int64(kThunderClap) && CastFailedResult(k, kThunderClap) < 0;
                }
                casts = casts && Kept(st, kShockStep, "cast") == int64(kShockwave) && Kept(st, kPlainStep, "cast") == int64(kShockwave) &&
                        CastFailedResult(kShockStep, kShockwave) < 0 && CastFailedResult(kPlainStep, kShockwave) < 0;
                bool const staged = m_shield && m_stance && casts && Kept(st, kStage, "held") == 1 &&
                                    Kept(st, kStage, "buff") == 0 && Kept(st, kShockStep, "stacksBefore") > 0 &&
                                    Kept(st, kPlainStep, "buffOff") == 1 && Kept(st, kPlainStep, "stacksBefore") == 0 &&
                                    Kept(st, kShockStep, "ap") == Kept(st, kPlainStep, "ap") && withStacks > 0 && plain > 0;
                if (!staged)
                {
                    return value + "(INVALID: his staging, the casts or the buff before the Shockwave did not hold as the "
                           "scenario needs them; the notes name each read)";
                }
                bool const ok = clap1 == 1 && clap2 == 2 && clap3 == 3 && clap4 == 3 && NearTo(ratio, kStackRatio, 1.0, 0.0) &&
                                spent == 1 && clapMod == kMod && rendMod == kMod && cleaveMod == kMod;
                std::string const detail =
                    "a Thunder Clap that hits three enemies puts one stack of Thunderstruck's buff on him (the stacks after the "
                    "first, second, third and fourth clap " + std::to_string(clap1) + "/" + std::to_string(clap2) + "/" +
                    std::to_string(clap3) + "/" + std::to_string(clap4) + ", at most three); the next Shockwave deals " +
                    std::to_string(withStacks) + " with the three stacks and " + std::to_string(plain) + " with none and "
                    "spends the buff; Thunderstruck's modifiers add 6% to Thunder Clap, Rend's periodic damage and Cleave "
                    "(rank 2 on the path); the master puts a stack on him for each enemy a clap hits";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kClapFirst, kClapSecond, kClapThird, kClapFourth, kShockStep, kPlainStep,
                kSteps
            };

            /// The stacks of his buff 87096; 0 for none.
            static int64 StacksOf(Player& p)
            {
                SpellAuraHolder const* buff = p.Auras().GetSpellAuraHolder(kBuff);
                return buff ? int64(buff->GetStackAmount()) : 0;
            }

            /// What his spell modifiers of `op` make of 100 for `spell`, over 100, whole: the percent they add.
            static int64 ModPercent(Player& p, uint32 spell, SpellModOp op)
            {
                float value = 100.0f;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spell, op, value);
                }
                return int64(std::lround(value)) - 100;
            }

            static constexpr uint32 kBlockSpell = 107;
            /// 200 rage, effect 0 radius 8 yards, no category
            static constexpr uint32 kThunderClap = 6343;
            static constexpr uint32 kRend = 772;
            static constexpr uint32 kCleave = 845;
            static constexpr uint32 kShockwave = 46968;
            static constexpr uint32 kThunderstruck = 80980;             ///< Thunderstruck rank 2 (on the path)
            /// what it triggers: +10% of Shockwave, 3 stacks, 1 charge
            static constexpr uint32 kBuff = 87096;
            static constexpr uint32 kCamels = 3;
            static constexpr uint32 kMaxRage = 1000;
            static constexpr uint32 kFirstMs = 600;
            static constexpr uint32 kActMs = 2200;
            static constexpr double kStackRatio = 1.30;                 ///< three stacks of +10%
            static constexpr int64 kMod = 6;                            ///< 80980's first and third effects: +6

            bool m_shield = false;
            bool m_stance = false;
        };
    }

    void RegisterWarriorThunderstruckScenarios(Runner& r)
    {
        r.Register(new WarriorThunderstruck());
    }
}
