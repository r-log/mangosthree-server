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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorBloodAndThunder.cpp
 * @brief The scenario of Blood and Thunder (1964): a Thunder Clap that hits an enemy bleeding from his Rend puts his
 * Rend on every enemy it hits.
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
        /// 97954, 84620, 18498, 82368, 87096, 50725, 46947, 50227) and Vengeance's buff (76691) follow; then Blood
        /// and Thunder's two ranks (84614, 84615), Thunder Clap (6343), Rend (772) and its bleed (94009).
        std::vector<SpellPrint> const& BloodAndThunderPrints()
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
// 84615: 26 fields, fnv c34c7034
{ 84615, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84614: 26 fields, fnv 9b50fda6
{ 84614, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 6343: 49 fields, fnv 5dd9ed53
{ 6343, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 772: 26 fields, fnv c2ae2765
{ 772, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 94009 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94009: 26 fields, fnv f803906b
{ 94009, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1964 `warrior-blood-and-thunder`: a level 85 human warrior staged as a Protection warrior
         * (ProtectionPath() and Blood and Thunder rank 1, 84614: its chance is 50, so that the roll is asked and can be
         * forced either way; rank 2's is 100 and never asks), a one-hander and a shield in his hands, Battle Stance,
         * held in combat with three Camels (NearCamels(2)) at three, four and four yards from him, all inside Thunder
         * Clap's eight. A hit on him gives Vengeance (WR28) and rage from damage taken (WR27); no Camel hits him here.
         * Eight steps, each a wait whose act is a cast of his through the cast handler's calls (his rage 1000, the
         * cooldown, its category and the global cooldown taken off first), read one update after it. Every hit roll is
         * forced, the bleeds' too: a Rend (772) and its bleed (94009) are two casts, and each bleed that the talent
         * casts is another, each a melee-class cast that rolls its own dodge. So a Rend arms two plain hits and a
         * Thunder Clap six: its three targets and the three bleeds the talent can cast.
         *  1. the talent held, and what Thunderstruck 80980 holds (printed);
         *  2. Rend (772) at the first Camel: his bleed 94009 stands on the first Camel and on no other;
         *  3. Thunder Clap (6343) with the talent's roll forced to land: his bleed stands on all three Camels;
         *  4. the bleeds and Thunder Clap's debuff taken off by call, Rend at the first Camel again;
         *  5. Thunder Clap with the roll forced to fail: his bleed stands on the first Camel only;
         *  6. the bleeds taken off, Thunder Clap with the roll armed to land: no Camel holds a bleed, and the armed
         *     answer is never taken (no roll is made when no Rend is in reach);
         *  7. the bleeds and Thunder Clap's debuff taken off by call, Rend at the first Camel again;
         *  8. rank 1 (84614) taken off him by call and rank 2 (84615) put on him, he its caster, one answer armed as
         *     failed for rank 2's roll, Thunder Clap: his bleed stands on all three Camels, and the answer is never
         *     taken (rank 2's chance of 100 lands without asking the seam).
         * Thunderstruck's stacks after each Thunder Clap are printed, not judged (W8's rule).
         *
         * `bloodAndThunder`: `spread=<the Camels holding his 94009 after the roll forced to land>/<after the roll
         * forced to fail>/<with no Rend>,rolls=<asks of the talent's roll in the three casts>,rank2=<the Camels holding
         * his 94009 after the clap under rank 2>/<asks of rank 2's roll>`, each set the Camels' numbers joined by +, or
         * `none`. OK at `spread=1+2+3/1/none,rolls=1/1/0,rank2=1+2+3/0`: one roll for a cast that hit three Camels, one
         * for the cast that failed it, none for the cast with no Rend in reach (the data's 4.3.4 text: "a chance to
         * affect every target with Rend"; patch 4.1.0, hotfix 2011-12-06), and none under rank 2, whose chance of 100
         * lands with the armed failed answer left untaken. On the master Thunder Clap casts no Rend:
         * `spread=1/1/none,rolls=0/0/0,rank2=1/0` (BUG).
         */
        class WarriorBloodAndThunder : public WarriorStrikeScenario
        {
        public:
            WarriorBloodAndThunder() : WarriorStrikeScenario("warrior-blood-and-thunder", 1964, "bloodAndThunder") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                std::vector<uint32> path = ProtectionPath();
                path.push_back(kRankOne);
                return ProtectionTalents(path);
            }

            std::vector<uint32> KitSpells() const override { return { kRend, kThunderClap }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override { return NearCamels(kCamels - 1); }

            void AfterStage(Player& p) override
            {
                m_shield = GiveOneHandAndShield(p);
                m_stance = EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his one-hander and shield ") + (m_shield ? "held" : "not both held") +
                           ", Battle Stance " + (m_stance ? "entered" : "not entered"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kFirstMs));
                for (uint32 k = kRendFirst; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kActMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return BloodAndThunderPrints(); }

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
                    if (k >= kRendFirst)
                    {
                        reads["has"] = Spread(st, *p);
                        reads["clap"] = ClapHolders(st);
                        m_rec.Note("step " + U(k) + ": his " + U(kRendBleed) + " on the Camels " + SpreadText(reads["has"]) +
                                   ", Thunder Clap's " + U(kThunderClap) + " on " + std::to_string(reads["clap"]) + " of them");
                    }
                    return;
                }
                if (k == kStage)
                {
                    reads["rankOne"] = Holds(p, kRankOne);
                    reads["rankTwo"] = Holds(p, kRankTwo);
                    reads["stance"] = p->GetShapeshiftForm() == FORM_BATTLESTANCE ? 1 : 0;
                    m_rec.Note("Blood and Thunder rank 1 " + std::to_string(reads["rankOne"]) + ", rank 2 " +
                               std::to_string(reads["rankTwo"]) + ", Thunderstruck rank 2 " + std::to_string(Holds(p, kThunderstruck)) +
                               ", his stance " + StanceName(p->GetShapeshiftForm()));
                    return;
                }
                if (k == kRendFirst || k == kRendSecond || k == kRendThird)
                {
                    RemoveBleeds(st, *p);
                    ReadyAgain(*p, kRend);
                    HoldInCombat(*p, *camel);
                    SetRage(*p, kMaxRage);
                    ForceCleanHits(*p, kHitsPerTarget);
                    reads["cast"] = int64(CastAsHandler(p, kRend, camel, uint8(k + 1)));
                    DropForced();
                    m_rec.Note("his Rend at the first Camel: cast " + std::to_string(reads["cast"]));
                    return;
                }
                // the four Thunder Claps: the bleeds of the third are taken off first, and the roll is armed; the
                // fourth is cast under rank 2, put on him in place of rank 1, and arms a failed answer for it
                if (k == kClapNoRend)
                {
                    RemoveBleeds(st, *p);
                }
                bool const rankTwo = k == kClapRankTwo;
                uint32 const rank = rankTwo ? kRankTwo : kRankOne;
                if (rankTwo)
                {
                    p->Auras().RemoveAurasDueToSpell(kRankOne);
                    PutAura(p, kRankTwo, p);
                    reads["rankTwo"] = Holds(p, kRankTwo);
                    reads["rankOneGone"] = Holds(p, kRankOne) ? 0 : 1;
                    m_rec.Note("his Blood and Thunder rank 2 " + U(kRankTwo) + " put on him by call, rank 1's off: " +
                               HolderOf(p, kRankTwo));
                }
                RemoveClapDebuffs(st);
                ReadyAgain(*p, kThunderClap);
                HoldInCombat(*p, *camel);
                SetRage(*p, kMaxRage);
                ForceCleanHits(*p, kHitsPerTarget * kCamels);
                DropForcedProcs();
                ForceProc(*p, rank, !rankTwo && k != kClapFails);
                size_t const asked = ForcedProcs::LogSize();
                reads["cast"] = int64(CastAsHandler(p, kThunderClap, camel, uint8(k + 1)));
                int64 rolls = 0;
                for (ForcedProcs::Asked const& ask : ForcedProcs::LogFrom(asked))
                {
                    rolls += (ask.owner == p->GetObjectGuid().GetRawValue() && ask.aura == rank) ? 1 : 0;
                }
                reads["rolls"] = rolls;
                reads["unused"] = int64(ForcedProcs::Pending());
                DropForced();
                DropForcedProcs();
                SpellAuraHolder* const buff = p->Auras().GetSpellAuraHolder(kThunderstruckBuff);
                bool const failing = k == kClapFails || rankTwo;
                m_rec.Note("his Thunder Clap, the roll armed to " + std::string(failing ? "fail" : "land") + ": cast " +
                           std::to_string(reads["cast"]) + ", the roll asked " + std::to_string(rolls) + " time(s), " +
                           std::to_string(reads["unused"]) + " armed answer(s) not taken; Thunderstruck's " + U(kThunderstruckBuff) +
                           " stacks " + U(buff ? buff->GetStackAmount() : 0) + " (W8's rule, not judged)");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const landed = Kept(st, kClapLands, "has");
                int64 const failed = Kept(st, kClapFails, "has");
                int64 const none = Kept(st, kClapNoRend, "has");
                int64 const rankTwo = Kept(st, kClapRankTwo, "has");
                int64 const rolls[3] = { Kept(st, kClapLands, "rolls"), Kept(st, kClapFails, "rolls"), Kept(st, kClapNoRend, "rolls") };
                std::string const value = "spread=" + SpreadText(landed) + "/" + SpreadText(failed) + "/" + SpreadText(none) +
                                          ",rolls=" + std::to_string(rolls[0]) + "/" + std::to_string(rolls[1]) + "/" +
                                          std::to_string(rolls[2]) + ",rank2=" + SpreadText(rankTwo) + "/" +
                                          std::to_string(Kept(st, kClapRankTwo, "rolls"));
                bool const casts = Kept(st, kRendFirst, "cast") == int64(kRend) && Kept(st, kRendSecond, "cast") == int64(kRend) &&
                                   Kept(st, kRendThird, "cast") == int64(kRend) &&
                                   Kept(st, kClapLands, "cast") == int64(kThunderClap) &&
                                   Kept(st, kClapFails, "cast") == int64(kThunderClap) &&
                                   Kept(st, kClapNoRend, "cast") == int64(kThunderClap) &&
                                   Kept(st, kClapRankTwo, "cast") == int64(kThunderClap) &&
                                   CastFailedResult(kRendFirst, kRend) == -1 && CastFailedResult(kRendSecond, kRend) == -1 &&
                                   CastFailedResult(kRendThird, kRend) == -1 &&
                                   CastFailedResult(kClapLands, kThunderClap) == -1 &&
                                   CastFailedResult(kClapFails, kThunderClap) == -1 &&
                                   CastFailedResult(kClapNoRend, kThunderClap) == -1 &&
                                   CastFailedResult(kClapRankTwo, kThunderClap) == -1;
                bool const staged = m_shield && m_stance && Kept(st, kStage, "rankOne") == 1 && Kept(st, kStage, "rankTwo") == 0 &&
                                    Kept(st, kStage, "stance") == 1 && casts && Kept(st, kRendFirst, "has") == 1 &&
                                    Kept(st, kRendSecond, "has") == 1 && Kept(st, kRendThird, "has") == 1 &&
                                    Kept(st, kClapRankTwo, "rankTwo") == 1 &&
                                    Kept(st, kClapRankTwo, "rankOneGone") == 1 &&
                                    Kept(st, kClapLands, "clap") == int64(kCamels) &&
                                    Kept(st, kClapFails, "clap") == int64(kCamels) &&
                                    Kept(st, kClapNoRend, "clap") == int64(kCamels) &&
                                    Kept(st, kClapRankTwo, "clap") == int64(kCamels);
                if (!staged)
                {
                    return value + "(INVALID: his staging, the casts or the Camels' Rend and Thunder Clap before the roll did not hold as "
                           "the scenario needs them; the notes name each read)";
                }
                // the forced roll is asked once for a cast of three hits, once for the one that fails it, and not
                // at all with no Rend in reach, where the answer armed for it is left untaken; under rank 2 it is not
                // asked either (a chance of 100 asks nothing), and the failed answer armed for it is left untaken too
                bool const ok = landed == kAllCamels && failed == 1 && none == 0 && rolls[0] == 1 && rolls[1] == 1 && rolls[2] == 0 &&
                                Kept(st, kClapLands, "unused") == 0 && Kept(st, kClapFails, "unused") == 0 &&
                                Kept(st, kClapNoRend, "unused") == 1 && rankTwo == kAllCamels &&
                                Kept(st, kClapRankTwo, "rolls") == 0 && Kept(st, kClapRankTwo, "unused") == 1;
                std::string const detail =
                    "a Thunder Clap that hits an enemy bleeding from his Rend rolls Blood and Thunder's chance once for the cast; a "
                    "roll that lands puts his Rend on every enemy the clap hits, one that fails puts it on none, and a clap with no "
                    "Rend in reach makes no roll, and rank 2's chance of 100 makes none and puts his Rend on every "
                    "enemy; the master casts no Rend from Thunder Clap";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kRendFirst, kClapLands, kRendSecond, kClapFails, kClapNoRend, kRendThird, kClapRankTwo,
                kSteps
            };

            /// The bit of the Camel `index` in a spread: the Camels holding his Rend, first Camel lowest.
            static int64 BitOf(uint32 index) { return int64(1) << index; }

            /// The Camels (by their number in the staging, 1 to 3) that hold his Rend's bleed, as a mask of BitOf.
            int64 Spread(St const& st, Player& p) const
            {
                int64 mask = 0;
                for (uint32 i = 0; i < kCamels; ++i)
                {
                    Creature* const camel = Get(st.targets[i]);
                    mask |= (camel && BleedView(*camel, p.GetObjectGuid(), kRendBleed).found) ? BitOf(i) : 0;
                }
                return mask;
            }

            /// How many Camels hold Thunder Clap's debuff.
            int64 ClapHolders(St const& st) const
            {
                int64 count = 0;
                for (uint32 i = 0; i < kCamels; ++i)
                {
                    count += Holds(Get(st.targets[i]), kThunderClap);
                }
                return count;
            }

            /// A spread as a line prints it: the Camels' numbers joined by +, or `none`.
            static std::string SpreadText(int64 mask)
            {
                std::string text;
                for (uint32 i = 0; i < kCamels; ++i)
                {
                    if (mask & BitOf(i))
                    {
                        text += (text.empty() ? "" : "+") + std::to_string(i + 1);
                    }
                }
                return text.empty() ? std::string("none") : text;
            }

            /// His Rend's bleed taken off every Camel, by his guid, and Thunder Clap's debuff with it (setup by call).
            void RemoveBleeds(St const& st, Player& p)
            {
                for (uint32 i = 0; i < kCamels; ++i)
                {
                    if (Creature* const camel = Get(st.targets[i]))
                    {
                        camel->Auras().RemoveAurasByCasterSpell(kRendBleed, p.GetObjectGuid());
                    }
                }
                RemoveClapDebuffs(st);
                m_rec.Note("his bleeds and Thunder Clap's debuff taken off the Camels by call");
            }

            /// Thunder Clap's debuff taken off every Camel (setup by call), so that each cast starts from clean Camels.
            void RemoveClapDebuffs(St const& st)
            {
                for (uint32 i = 0; i < kCamels; ++i)
                {
                    if (Creature* const camel = Get(st.targets[i]))
                    {
                        camel->Auras().RemoveAurasDueToSpell(kThunderClap);
                    }
                }
            }

            static constexpr uint32 kRend = 772;
            static constexpr uint32 kRendBleed = 94009;                 ///< 772 effect 0 triggers it: periodic damage
            static constexpr uint32 kThunderClap = 6343;                ///< 200 rage, effect 0 radius 8 yards
            static constexpr uint32 kRankOne = 84614;                   ///< Blood and Thunder rank 1: effect 0 dummy 50
            static constexpr uint32 kRankTwo = 84615;                   ///< rank 2: dummy 100, which asks no roll
            static constexpr uint32 kThunderstruck = 80980;             ///< Thunderstruck rank 2 (on the path)
            static constexpr uint32 kThunderstruckBuff = 87096;         ///< what it triggers
            static constexpr uint32 kCamels = 3;
            static constexpr uint32 kHitsPerTarget = 2;                 ///< a target's hit roll and its bleed's
            static constexpr int64 kAllCamels = 7;                      ///< the three bits
            static constexpr uint32 kMaxRage = 1000;
            static constexpr uint32 kFirstMs = 600;
            static constexpr uint32 kActMs = 2200;

            bool m_shield = false;
            bool m_stance = false;
        };
    }

    void RegisterWarriorBloodAndThunderScenarios(Runner& r)
    {
        r.Register(new WarriorBloodAndThunder());
    }
}
