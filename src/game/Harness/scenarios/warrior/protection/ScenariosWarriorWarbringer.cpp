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
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorWarbringer.cpp
 * @brief The scenario of Warbringer (1965): Intervene frees the warrior of roots and snares as he casts it, and
 * Charge does not.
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
        /// 86896, Safeguard 46949, Sword and Board 46953, Shockwave 46968) and what they trigger (86627, 84993, 97954,
        /// 84620, 18498, 82368, 87096, 50725, 46947, 50227) and Vengeance's buff (76691) follow; then Intervene (3411)
        /// and its threat cut (59667), Charge (100) and what it casts (7922, 109128, 34846), and the Camel's Frost Nova
        /// (122) and Hamstring (1715).
        std::vector<SpellPrint> const& WarbringerPrints()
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
// 3411: 49 fields, fnv 7404fbfc
{ 3411, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 111 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 59667: 26 fields, fnv 2eddb9e4
{ 59667, { { "eff0.present", 1 }, { "eff0.Effect", 125 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1715: 26 fields, fnv 5ca4e43e
{ 1715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 122: 49 fields, fnv 2ec0d9e1
{ 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 100: 49 fields, fnv e3496402
{ 100, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 36 }, { "eff1.EffectRadiusIndex_1", 36 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 7922: 26 fields, fnv 4fd159da
{ 7922, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 109128: 49 fields, fnv bf83a848
{ 109128, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 94 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 34846: 26 fields, fnv 17b30654
{ 34846, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1965 `warrior-warbringer`: a level 85 human warrior staged as a Protection warrior (ProtectionPath(), which
         * holds Warbringer, 57499), a one-hander and a shield in his hands, Battle Stance, held in combat with the
         * first Camel three yards ahead; a friend (a level 85 priest in his group, JoinParty) fifteen yards to his
         * side, and a second Camel fifteen yards ahead. The Camel's casts at him are its own (EnemyCastsAt: Frost Nova
         * 122 roots him, Hamstring 1715 snares him), never an aura put on by call. A hit on him gives Vengeance (WR28)
         * and rage from damage taken (WR27): Frost Nova's damage, not judged. Five steps, each a wait whose act is:
         *  1. read: the talent held, the group, the friend and the second Camel;
         *  2. (a) he is rooted and snared, his rage 1000, Intervene's cooldown off; his Intervene at the friend through
         *     the cast handler's calls (the friend's own Hamstring, cast at it by the Camel, is there to see that it
         *     is not touched);
         *  3. (b) his root and snare taken off by call (what (a) left on him), the Camel snares him, his Charge's
         *     cooldown off; his Charge at the second Camel, in combat and in Battle Stance (the talent's other two
         *     effects);
         *  4. (c) in Defensive Stance with Warbringer taken off by call and the friend's buff off, Intervene's
         *     cooldown off, rooted by the Camel again: his Intervene at the friend, his rage set to the most after the
         *     stance entry (a stance switch empties it, and a cast refused for power, 87, would come before the rooted
         *     refusal), in combat, just before the cast. After (b)'s Charge he stands about ten yards from the first
         *     Camel, inside the twelve of its Frost Nova (122's radius): the act measures it, and the line is INVALID,
         *     naming the distance, when he is outside them;
         *  5. the group broken.
         *
         * `warbringer`: `intervene=<landed, rooted or refused:<name>>/<freed or kept>,charge=<freed or kept>,
         * no-talent=<landed, rooted or refused:<name>>`, the second word of the first part saying whether his Frost
         * Nova and Hamstring were off him right after the cast, the charge's whether his Hamstring was off him a step
         * after it. OK at `intervene=landed/freed,charge=kept,no-talent=rooted`: the 4.3.4 client data puts
         * Warbringer's class script 6953 on the caster (57499 effect 2, the warrior himself, Intervene's mask alone),
         * so the warrior is freed of roots and snares at Intervene's cast, before the rooted refusal; Charge and
         * Intercept free nobody; without the talent the same cast is refused SPELL_FAILED_ROOTED. The cast is checked
         * in order: the stance, the range, the power and his own auras come before the rooted refusal (SpellChecks.cpp,
         * the effect loop), so a cast they refuse frees nobody. On the master a rooted warrior's Intervene is refused:
         * `intervene=rooted/kept,charge=kept,no-talent=rooted` (BUG), and Charge frees him only while
         * the world holds the proc row of 57499 (the Wrath rule), which the wave's world no longer does.
         */
        class WarriorWarbringer : public WarriorPartyScenario
        {
        public:
            WarriorWarbringer() : WarriorPartyScenario("warrior-warbringer", 1965, "warbringer") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ProtectionTalents(ProtectionPath());
            }

            std::vector<uint32> KitSpells() const override { return { kIntervene, kCharge }; }

            /// The second Camel: fifteen yards ahead of him, twelve beyond the first.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(kBeyondYards, 0.0f) };
            }

            /// The Camel's Frost Nova strikes him (damage), which noPersistence reads as damage taken.
            bool TakesDamage() const override { return true; }

            void AfterStage(Player& p) override
            {
                m_shield = GiveOneHandAndShield(p);
                m_stance = EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_friend = ObjectGuid();
                if (Player* mate = JoinParty(p, kFriendYards, kFriendLevel))
                {
                    m_friend = mate->GetObjectGuid();
                }
                m_rec.Note(std::string("his one-hander and shield ") + (m_shield ? "held" : "not both held") +
                           ", Battle Stance " + (m_stance ? "entered" : "not entered"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kFirstMs));
                for (uint32 k = kInterveneStep; k < kEndStep; ++k)
                {
                    steps.push_back(Wait(kActMs));
                }
                steps.push_back(Wait(kFirstMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return WarbringerPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel || st.targets.size() < kCamels)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Player* const mate = sPlayerRegistry.Find(m_friend);
                Creature* const second = Get(st.targets[1]);
                if (atRead)
                {
                    if (k == kInterveneStep || k == kNoTalentStep)
                    {
                        reads["buff"] = Holds(mate, kInterveneBuff);
                    }
                    else if (k == kChargeStep)
                    {
                        reads["snared"] = Holds(p, kHamstring);
                        reads["frostRead"] = Holds(p, kFrostNova);
                    }
                    m_rec.Note("step " + U(k) + " read: his Frost Nova " + HolderOf(p, kFrostNova) + ", his Hamstring " +
                               HolderOf(p, kHamstring) + "; the friend's Intervene " +
                               (mate ? HolderOf(mate, kInterveneBuff) : std::string("-")));
                    return;
                }
                if (k == kStage)
                {
                    reads["talent"] = Holds(p, kWarbringer);
                    reads["stance"] = p->GetShapeshiftForm() == FORM_BATTLESTANCE ? 1 : 0;
                    reads["party"] = PartyMembers(*p);
                    reads["mate"] = mate ? 1 : 0;
                    reads["second"] = second ? 1 : 0;
                    m_rec.Note("Warbringer " + std::to_string(reads["talent"]) + ", his stance " + StanceName(p->GetShapeshiftForm()) +
                               ", his group of " + std::to_string(reads["party"]) + ", the friend " + std::to_string(reads["mate"]) +
                               ", the second Camel " + std::to_string(reads["second"]));
                    return;
                }
                if (k == kEndStep)
                {
                    GroupBreak(p, { mate });
                    return;
                }
                if (!mate || !second)
                {
                    m_rec.Note("the friend or the second Camel was not staged");
                    return;
                }
                HoldInCombat(*p, *camel);
                SetRage(*p, kMaxRage);
                if (k == kInterveneStep)
                {
                    // (a) rooted and snared by the Camel, the friend snared by it as well
                    ReadyAgain(*p, kIntervene);
                    EnemyCastsAt(*camel, *p, kFrostNova);
                    EnemyCastsAt(*camel, *p, kHamstring);
                    EnemyCastsAt(*camel, *mate, kHamstring);
                    CastAtTarget(st, k, *p, *mate, kIntervene, reads);
                    reads["mateSnared"] = Holds(mate, kHamstring);
                    m_rec.Note("the friend's own Hamstring after the cast: " + std::to_string(reads["mateSnared"]) +
                               " (its own snare is not his to free)");
                }
                else if (k == kChargeStep)
                {
                    // (b) what (a) left on him taken off by call; the Camel snares him; he Charges the second Camel
                    p->Auras().RemoveAurasDueToSpell(kFrostNova);
                    p->Auras().RemoveAurasDueToSpell(kHamstring);
                    ReadyAgain(*p, kCharge);
                    EnemyCastsAt(*camel, *p, kHamstring);
                    m_rec.Note("his Frost Nova and Hamstring taken off by call, then the Camel's Hamstring on him");
                    // (a)'s Intervene, landing on the head, carries him to the friend: he faces the second Camel again,
                    // or Charge is refused 136 (not in front) on the head and not on the record. SetInFront turns him at
                    // once (SetFacingToObject only starts a spline, which has not turned him by the same act's cast)
                    p->SetInFront(second);
                    CastAtTarget(st, k, *p, *second, kCharge, reads);
                }
                else
                {
                    // (c) no talent: Defensive Stance, Warbringer and the friend's buff off, rooted again
                    EnterStance(*p, kDefensiveStance);
                    p->Auras().RemoveAurasDueToSpell(kWarbringer);
                    p->Auras().RemoveAurasDueToSpell(kHamstring);
                    mate->Auras().RemoveAurasDueToSpell(kInterveneBuff);
                    ReadyAgain(*p, kIntervene);
                    float const novaYards = p->Where().DistanceTo(camel->Where());
                    reads["novaChecked"] = 1;
                    reads["novaYards"] = int64(novaYards);
                    reads["inNova"] = novaYards <= kFrostNovaYards ? 1 : 0;
                    EnemyCastsAt(*camel, *p, kFrostNova);
                    // the stance entry emptied his rage: it is set again here, in combat, just before the cast
                    HoldInCombat(*p, *camel);
                    SetRage(*p, kMaxRage);
                    m_rec.Note("in " + StanceName(p->GetShapeshiftForm()) + " stance with Warbringer " +
                               std::to_string(Holds(p, kWarbringer)) + " (taken off by call), the friend's buff off; " +
                               "he is " + (reads["inNova"] ? "inside" : "outside") + " the first Camel's Frost Nova; " +
                               "his rage " + std::to_string(int64(p->GetPower(POWER_RAGE))) + " set after the stance");
                    CastAtTarget(st, k, *p, *mate, kIntervene, reads);
                    reads["talent"] = Holds(p, kWarbringer);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int32 const refusedA = CastFailedResult(kInterveneStep, kIntervene);
                int32 const refusedB = CastFailedResult(kChargeStep, kCharge);
                int32 const refusedC = CastFailedResult(kNoTalentStep, kIntervene);
                bool const goneA = Kept(st, kInterveneStep, "frostAfter") == 0 && Kept(st, kInterveneStep, "snareAfter") == 0;
                bool const landedA = refusedA < 0 && CastPathOf(kInterveneStep).go == kIntervene &&
                                     Kept(st, kInterveneStep, "buff") == 1;
                bool const landedC = refusedC < 0 && CastPathOf(kNoTalentStep).go == kIntervene &&
                                     Kept(st, kNoTalentStep, "buff") == 1;
                bool const chargedB = refusedB < 0 && CastPathOf(kChargeStep).go == kCharge;
                bool const freedB = Kept(st, kChargeStep, "snared") == 0;
                std::string const value = std::string("intervene=") + Word(refusedA, landedA) + "/" + (goneA ? "freed" : "kept") +
                                          ",charge=" + (freedB ? "freed" : "kept") + ",no-talent=" + Word(refusedC, landedC);
                if (Kept(st, kNoTalentStep, "novaChecked") == 1 && Kept(st, kNoTalentStep, "inNova") == 0)
                {
                    return value + "(INVALID: at (c) he stood " + std::to_string(Kept(st, kNoTalentStep, "novaYards")) +
                           " yards from the Camel whose Frost Nova roots him, outside its " +
                           std::to_string(int(kFrostNovaYards)) + ": (b)'s Charge left him too far for (c)'s root)";
                }
                bool const staged = m_shield && m_stance && Kept(st, kStage, "talent") == 1 && Kept(st, kStage, "stance") == 1 &&
                                    Kept(st, kStage, "party") == 2 && Kept(st, kStage, "mate") == 1 &&
                                    Kept(st, kStage, "second") == 1 && Kept(st, kInterveneStep, "frost") == 1 && Kept(st, kInterveneStep, "snare") == 1 &&
                                    Kept(st, kInterveneStep, "cast") == int64(kIntervene) && Kept(st, kChargeStep, "frost") == 0 &&
                                    Kept(st, kChargeStep, "snare") == 1 && chargedB &&
                                    Kept(st, kNoTalentStep, "talent") == 0 && Kept(st, kNoTalentStep, "frost") == 1 &&
                                    Kept(st, kNoTalentStep, "cast") == int64(kIntervene);
                if (!staged)
                {
                    return value + "(INVALID: his staging, his group, the Camel's root and snare on him or the casts did not hold as "
                           "the scenario needs them; the notes name each read)";
                }
                bool const ok = landedA && goneA && !freedB && refusedC == SPELL_FAILED_ROOTED;
                std::string const detail =
                    "Warbringer frees the warrior himself of roots and snares at Intervene's cast, before the rooted refusal, so a "
                    "rooted warrior's Intervene lands; Charge frees nobody; without the talent the same cast is refused as rooted; "
                    "the friend's own snare is not touched (" + std::to_string(Kept(st, kInterveneStep, "mateSnared")) + ")";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kInterveneStep, kChargeStep, kNoTalentStep, kEndStep,
                kSteps
            };

            /// A cast's word in the line: `landed`, `rooted` (refused SPELL_FAILED_ROOTED), `refused:<name>` or `none`.
            static std::string Word(int32 refused, bool landed)
            {
                if (refused >= 0)
                {
                    return refused == SPELL_FAILED_ROOTED ? std::string("rooted") : "refused:" + RefusalName(refused);
                }
                return landed ? "landed" : "none";
            }

            /// His cast of `spell` at `target` through the cast handler's calls, the landing area of his move planned
            /// first; what stood on him before it (rooted, Frost Nova, Hamstring) and right after it (Frost Nova,
            /// Hamstring) is kept under the step.
            void CastAtTarget(St& st, uint32 k, Player& p, Unit& target, uint32 spell, std::map<std::string, int64>& reads)
            {
                reads["rooted"] = p.IsRooted() ? 1 : 0;
                reads["frost"] = Holds(&p, kFrostNova);
                reads["snare"] = Holds(&p, kHamstring);
                PlanExploration(st, target.Where().X(), target.Where().Y(), target.Where().Z());
                m_rec.Note("before the cast: he is " + std::string(p.IsRooted() ? "rooted" : "not rooted") + ", Frost Nova " +
                           std::to_string(reads["frost"]) + ", Hamstring " + std::to_string(reads["snare"]) + "; his " + U(spell) +
                           " at the target");
                reads["cast"] = int64(CastAsHandler(&p, spell, &target, uint8(k + 1)));
                reads["frostAfter"] = Holds(&p, kFrostNova);
                reads["snareAfter"] = Holds(&p, kHamstring);
                m_rec.Note("right after the cast: Frost Nova " + std::to_string(reads["frostAfter"]) + ", Hamstring " +
                           std::to_string(reads["snareAfter"]));
            }

            static constexpr uint32 kIntervene = 3411;
            static constexpr uint32 kInterveneBuff = 3411;              ///< the friend's buff is the cast's own spell
            static constexpr uint32 kCharge = 100;
            static constexpr uint32 kWarbringer = 57499;
            static constexpr uint32 kFrostNova = 122;                   ///< root, mechanic 7, 8 s; the Camel's cast
            static constexpr uint32 kHamstring = 1715;                  ///< snare, mechanic 11, 15 s; the Camel's cast
            static constexpr float kFrostNovaYards = 12.0f;             ///< 122's area radius (the client's radius 32)
            static constexpr uint32 kCamels = 2;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr float kFriendYards = 15.0f;                ///< to his side: inside Intervene's 25 yards
            static constexpr float kBeyondYards = 12.0f;                ///< the second Camel 15 yards ahead
            static constexpr uint32 kMaxRage = 1000;
            static constexpr uint32 kFirstMs = 600;
            static constexpr uint32 kActMs = 2500;

            bool m_shield = false;
            bool m_stance = false;
            ObjectGuid m_friend;    ///< the friend: a priest in his group
        };
    }

    void RegisterWarriorWarbringerScenarios(Runner& r)
    {
        r.Register(new WarriorWarbringer());
    }
}
