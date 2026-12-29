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
#include "spells/pipeline/Spell.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorGagOrder.cpp
 * @brief The scenario of Gag Order (1962): the silence his Pummel and his Heroic Throw put on the target, the cooldown
 * cut the talent gives Heroic Throw, and the roll of its first rank.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Protection staging puts on him, as prints.py writes them from the client data
        /// (the primary tree's Shield Slam 23922, Sentinel 29144, Vengeance 93098, Critical Block 76857 and the Mastery
        /// passive 86479 come first through ProtectionPrints; the path's ranks: Incite rank 2 50686, Toughness 12762,
        /// Shield Specialization 12725, Shield Mastery 84608, Hold the Line 84621, Gag Order 12958, Last Stand 12975,
        /// Concussion Blow 12809, Warbringer 57499, Improved Revenge 12799, Devastate 20243, Impending Victory 80129,
        /// Thunderstruck 80980, Vigilance 50720, Heavy Repercussions 86896, Safeguard 46949, Sword and Board 46953,
        /// Shockwave 46968; what they trigger: 76691, 18498, 46947, 50227, 50725, 82368, 84620, 84993, 86627, 87096,
        /// 97954), and of what this scenario casts or puts on him: Gag Order rank 1 (12311; the silence 18498 is on the
        /// path's list), Pummel (6552), Heroic Throw (57755) and the Camel's Spark (32110).
        std::vector<SpellPrint> const& GagOrderPrints()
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
// 12311: 49 fields, fnv c8ae30c2
{ 12311, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 18498 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -15000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 4294967296 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 6552: 26 fields, fnv 4daf6710
{ 6552, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57755: 26 fields, fnv 0f6d1699
{ 57755, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32110: 26 fields, fnv 56b50723
{ 32110, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1962 `warrior-gag-order`: a level 85 human warrior staged as a Protection warrior (ProtectionPath(): Gag
         * Order rank 2, 12958: 100 percent, the silence 18498 for 3 s, and 30 s off Heroic Throw's 60 s), a one-hander
         * and a shield in his hands, Defensive Stance, taught Pummel (6552) and Heroic Throw (57755), a Camel three
         * yards ahead. In seven steps, each a wait whose act is made by call and read in the act:
         *  1. the staging: the talent's holder, the two spells known, rank 1 not held, no silence on the Camel;
         *  2. the Camel starts Spark (32110: 2000 ms, Nature, interruptible) at him and leaves it running
         *     (EnemyStartsCast);
         *  3. 0.8 s later a forced-hit Pummel (a plain hit armed for its roll, its cooldown, its category 88 and the
         *     global cooldown off, his rage at the most, him held in combat): the Camel's cast stops, its Nature school
         *     is locked, and the silence 18498 is on the Camel with its maximum duration (Pummel's own cast, with the
         *     proc of the talent at its cast end and its hit);
         *  4. 1.5 s later the Camel idle and the silence taken off by call, a Heroic Throw with a plain hit forced (its
         *     cooldown, its global cooldown off, him held in combat): the cooldown its cast stored, in milliseconds,
         *     read from the stored entry with the clock read around the cast (the throw's hit lands later, at 50 yards
         *     a second);
         *  5. 1.5 s later: the silence on the Camel and its maximum duration;
         *  6. 0.5 s later the silence taken off, rank 2's holder taken off him by call and rank 1 (12311) put on him,
         *     he its caster (the stage teaches one rank), four answers armed as failed for the chance of 12311 (a
         *     special attack's cast end asks the chance too, and its hit does), a Heroic Throw as in step 4;
         *  7. 1.5 s later: the silence on the Camel, and how many of the armed answers the rolls took (the rest
         *     dropped).
         * A Pummel and a Heroic Throw of his deal nothing to him: no Vengeance (WR28) and no rage from damage taken
         * (WR27) enters a read here.
         *
         * The 4.3.4 client data: 12311 / 12958 (effect 0 a dummy aura that names 18498, proc chance 50 / 100, effect 1
         * op 11 of -15000 / -30000 on Heroic Throw's mask), 18498 (aura 27, silence, mechanic 9, 3000 ms), Pummel
         * (6552: INTERRUPT_CAST, 10 rage, category 88) and Heroic Throw (57755: 60000 ms, speed 50). The engine casts
         * the silence itself: the legacy dummy proc path (UnitAuras::HandleDummyAuraProc) casts the dummy aura's own trigger
         * spell at the victim, and the world database's proc row admits the two spells (spell_proc_event, 22.16.043:
         * Pummel's word 0 bit 0x8 as the client's data has it, Heroic Throw's word 1 bit 0x1). No class script is
         * involved: the scenario proves that the rule works, on both trees.
         *
         * `gagOrder`: `pummel=<18498 or none>/<its maximum duration in ms, -1 for none>,throw=<the same for the
         * Heroic Throw>,cd=<Heroic Throw's stored cooldown in ms>,failed=<18498 or none for rank 1 with its roll
         * failed>`. OK at `pummel=18498/3000,throw=18498/3000,cd=30000,failed=none` on both trees, on the world
         * 22.16.043: master reads the same line, the cooldown cut being the engine's modifier.
         */
        class WarriorGagOrder : public WarriorProofScenario
        {
        public:
            WarriorGagOrder() : WarriorProofScenario("warrior-gag-order", 1962, "gagOrder") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ProtectionTalents(ProtectionPath());
            }

            // Pummel and Heroic Throw
            std::vector<uint32> KitSpells() const override { return { kPummel, kHeroicThrow }; }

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
                std::vector<Step> steps(kSteps);
                steps[kStageStep] = Wait(kShortMs);
                steps[kStartStep] = Wait(kLeadMs);
                steps[kPummelStep] = Wait(kLongMs);
                steps[kThrowStep] = Wait(kLongMs);
                steps[kThrowReadStep] = Wait(kShortMs);
                steps[kRankOneStep] = Wait(kLongMs);
                steps[kRankOneReadStep] = Wait(kShortMs);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return GagOrderPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                switch (k)
                {
                    case kStageStep:
                        reads["held"] = Holds(p, kRankTwo);
                        reads["rankOne"] = Holds(p, kRankOne);
                        reads["known"] = p->HasSpell(kPummel) && p->HasSpell(kHeroicThrow) ? 1 : 0;
                        reads["silenceBefore"] = Holds(camel, kSilence);
                        m_rec.Note("his Gag Order rank 2 " + U(kRankTwo) + ": " + HolderOf(p, kRankTwo) + "; rank 1 " + U(kRankOne) +
                                   " held: " + std::to_string(reads["rankOne"]) + "; Pummel and Heroic Throw known: " +
                                   std::to_string(reads["known"]) + "; the Camel's silence " + U(kSilence) + " held: " +
                                   std::to_string(reads["silenceBefore"]));
                        break;
                    case kStartStep:
                        HoldInCombat(*p, *camel);
                        reads["casting"] = EnemyStartsCast(*camel, *p, kSpark) ? 1 : 0;
                        m_rec.Note(std::string("the Camel starts ") + U(kSpark) + " at him: " +
                                   (reads["casting"] ? "it casts" : "it casts nothing"));
                        break;
                    case kPummelStep:
                        ReadPummel(*p, *camel, k, reads);
                        break;
                    case kThrowStep:
                        ReadThrow(*p, *camel, k, reads, kRankTwo, false);
                        break;
                    case kThrowReadStep:
                        ReadSilence(*camel, reads, "the first Heroic Throw");
                        break;
                    case kRankOneStep:
                        ReadThrow(*p, *camel, k, reads, kRankOne, true);
                        break;
                    default:
                        ReadSilence(*camel, reads, "the Heroic Throw at rank 1");
                        reads["asked"] = int64(Answered(p->GetObjectGuid().GetRawValue(), kRankOne, m_askFrom));
                        reads["pending"] = int64(ForcedProcs::Pending());
                        DropForced();
                        DropForcedProcs();
                        m_rec.Note("the rolls of " + U(kRankOne) + " the seam answered: " + std::to_string(reads["asked"]) +
                                   " of " + U(kArmed) + " armed, " + std::to_string(reads["pending"]) + " left (dropped)");
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                auto read = [&st](uint32 k, char const* name) { return Kept(st, k, name); };
                std::string const value =
                    "pummel=" + SilenceWord(read(kPummelStep, "silence")) + "/" + std::to_string(read(kPummelStep, "ms")) +
                    ",throw=" + SilenceWord(read(kThrowReadStep, "silence")) + "/" + std::to_string(read(kThrowReadStep, "ms")) +
                    ",cd=" + std::to_string(read(kThrowStep, "cooldown")) +
                    ",failed=" + SilenceWord(read(kRankOneReadStep, "silence"));
                bool const staged =
                    m_shield && m_stance && read(kStageStep, "held") == 1 && read(kStageStep, "rankOne") == 0 &&
                    read(kStageStep, "known") == 1 && read(kStageStep, "silenceBefore") == 0 &&
                    read(kStartStep, "casting") == 1 && read(kPummelStep, "castingBefore") == 1 &&
                    read(kPummelStep, "castingAfter") == 0 && read(kThrowStep, "castingBefore") == 0 &&
                    read(kRankOneStep, "castingBefore") == 0 && CastFailedResult(kPummelStep, kPummel) < 0 &&
                    CastFailedResult(kThrowStep, kHeroicThrow) < 0 && CastFailedResult(kRankOneStep, kHeroicThrow) < 0 &&
                    read(kThrowStep, "cooldown") > 0 && read(kRankOneStep, "held") == 1 &&
                    read(kRankOneStep, "rankTwoGone") == 1 && read(kRankOneReadStep, "asked") >= 1;
                if (!staged)
                {
                    return "INVALID(his staging, the Camel's cast, a cast of Pummel or Heroic Throw, the stored cooldown, rank 1's "
                           "holder or the roll the seam answers was not as the scenario needs: " + value + ")";
                }
                bool const ok = read(kPummelStep, "silence") == 1 && read(kPummelStep, "ms") == kSilenceMs &&
                                read(kPummelStep, "locked") == 1 && read(kThrowReadStep, "silence") == 1 &&
                                read(kThrowReadStep, "ms") == kSilenceMs && read(kThrowStep, "cooldown") == kThrowCooldownMs &&
                                read(kRankOneReadStep, "silence") == 0;
                std::string const detail =
                    "at rank 2 a Pummel that stops the Camel's cast (its school locked) and a Heroic Throw at an idle Camel each "
                    "put the silence 18498 on it for 3 s, Heroic Throw's cooldown is 30 s (60 s less the talent's 30 s), and rank 1 "
                    "with its 50 percent failed casts no silence; master reads the same";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStageStep, kStartStep, kPummelStep, kThrowStep, kThrowReadStep, kRankOneStep, kRankOneReadStep,
                kSteps
            };

            static constexpr uint32 kPummel = 6552;             ///< INTERRUPT_CAST, 10 rage, category 88 (10000 ms)
            static constexpr uint32 kHeroicThrow = 57755;       ///< 60000 ms, speed 50, no cost
            static constexpr uint32 kSpark = 32110;             ///< the Camel's cast: 2000 ms, Nature, interruptible
            static constexpr uint32 kSilence = 18498;           ///< aura 27, mechanic 9, 3000 ms
            static constexpr uint32 kRankOne = 12311;           ///< Gag Order rank 1: chance 50, op 11 -15000
            static constexpr uint32 kRankTwo = 12958;           ///< Gag Order rank 2: chance 100, op 11 -30000
            static constexpr int64 kSilenceMs = 3000;
            static constexpr int64 kThrowCooldownMs = 30000;    ///< 60000 less 12958's 30000
            static constexpr int64 kThrowCooldownSeconds = 30;
            static constexpr uint32 kArmed = 4;                 ///< the failed answers armed for rank 1's rolls
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kLeadMs = 800;              ///< the Camel's cast to Pummel, inside Spark's 2000 ms
            static constexpr uint32 kLongMs = 1500;

            bool m_shield = false;
            bool m_stance = false;
            size_t m_askFrom = 0;                               ///< the proc seam's log size at rank 1's arming

            /// 18498 or none, as the line prints the silence's holder.
            static std::string SilenceWord(int64 held)
            {
                return held == 1 ? U(kSilence) : std::string("none");
            }

            /// Whether the Camel is casting Spark.
            static int64 CastsSpark(Creature const& camel)
            {
                Spell const* cast = camel.Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                return cast && cast->m_spellInfo->ID == kSpark ? 1 : 0;
            }

            /// The asks of the roll of `aura` held by `owner` that the seam answered, from the `from`th of its log on.
            static uint32 Answered(uint64 owner, uint32 aura, size_t from)
            {
                uint32 answered = 0;
                for (ForcedProcs::Asked const& ask : ForcedProcs::LogFrom(from))
                {
                    if (ask.owner == owner && ask.aura == aura && ask.answered)
                    {
                        ++answered;
                    }
                }
                return answered;
            }

            /// The cooldown of `spell` in milliseconds from the stored entry's end and the clock read before and after
            /// the cast: `wantSeconds` seconds when the whole cooldown fits both, else the longer of the two; -1 for
            /// none. No wall-clock value is kept or printed.
            static int64 StoredCooldownMs(Player& p, uint32 spell, int64 before, int64 after, int64 wantSeconds)
            {
                auto const& stored = p.Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                auto const entry = stored.find(spell);
                if (entry == stored.end())
                {
                    return -1;
                }
                int64 const upTo = (entry->second.endMs - before) / 1000;
                int64 const from = (entry->second.endMs - after) / 1000;
                return (from <= wantSeconds && wantSeconds <= upTo) ? wantSeconds * 1000 : upTo * 1000;
            }

            /// The silence on the Camel into the reads: whether it is held and its maximum duration (-1 for none).
            void ReadSilence(Creature& camel, std::map<std::string, int64>& reads, char const* what)
            {
                reads["silence"] = Holds(&camel, kSilence);
                reads["ms"] = int64(HolderDuration(&camel, kSilence));
                m_rec.Note(std::string("the Camel's ") + U(kSilence) + " after " + what + ": " + HolderOf(&camel, kSilence));
            }

            /// A forced-hit Pummel at the Camel while it casts Spark, then the Camel's faction put back; read: whether
            /// it was casting before and after, the silence on it with its duration, and whether its Nature school is
            /// locked.
            void ReadPummel(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                HoldInCombat(p, camel);
                ReadyAgain(p, kPummel);
                SetRage(p, 1000);
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                reads["castingBefore"] = CastsSpark(camel);
                CastAsHandler(&p, kPummel, &camel, uint8(k + 1));
                p.Combat().AttackStop();
                DropForced();
                reads["castingAfter"] = CastsSpark(camel);
                EnemyCastDone(camel);
                reads["locked"] = camel.IsSpellSchoolLocked(SPELL_SCHOOL_MASK_NATURE) ? 1 : 0;
                ReadSilence(camel, reads, "his Pummel");
                m_rec.Note("his Pummel at the Camel, casting Spark: the Camel casting before " + std::to_string(reads["castingBefore"]) +
                           " and after " + std::to_string(reads["castingAfter"]) + ", its Nature school " +
                           (reads["locked"] ? "locked" : "free"));
            }

            /// A Heroic Throw at the idle Camel with a plain hit forced, the Camel's silence off first: the cooldown it
            /// stored. With `rankOne` the talent's rank 2 holder is taken off him first and rank 1 put on him, and
            /// kArmed failed answers are armed for rank 1's chance; they are read and dropped at the next step's act
            /// (the throw's hit lands after this act).
            void ReadThrow(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads, uint32 rank, bool rankOne)
            {
                camel.Auras().RemoveAurasDueToSpell(kSilence);
                DropForced();
                DropForcedProcs();
                if (rankOne)
                {
                    p.Auras().RemoveAurasDueToSpell(kRankTwo);
                    PutAura(&p, kRankOne, &p);
                    reads["held"] = Holds(&p, kRankOne);
                    reads["rankTwoGone"] = Holds(&p, kRankTwo) ? 0 : 1;
                    for (uint32 i = 0; i < kArmed; ++i)
                    {
                        ForceProc(p, kRankOne, false);
                    }
                    m_askFrom = ForcedProcs::LogSize();
                    m_rec.Note("his Gag Order rank 1 " + U(kRankOne) + " put on him by call, rank 2's holder off: " + HolderOf(&p, kRankOne) +
                               "; " + U(kArmed) + " answers armed as failed for its chance");
                }
                HoldInCombat(p, camel);
                ReadyAgain(p, kHeroicThrow);
                ForceCleanHit(p);
                reads["castingBefore"] = CastsSpark(camel);
                int64 const before = WorldClock::NowUnixMs();
                CastAsHandler(&p, kHeroicThrow, &camel, uint8(k + 1));
                int64 const after = WorldClock::NowUnixMs();
                p.Combat().AttackStop();
                reads["cooldown"] = StoredCooldownMs(p, kHeroicThrow, before, after, kThrowCooldownSeconds);
                m_rec.Note("his Heroic Throw at the idle Camel under " + U(rank) + ": the Camel casting before " +
                           std::to_string(reads["castingBefore"]) + ", the cooldown it stored " + std::to_string(reads["cooldown"]) + " ms");
            }
        };
    }

    void RegisterWarriorGagOrderScenarios(Runner& r)
    {
        r.Register(new WarriorGagOrder());
    }
}
