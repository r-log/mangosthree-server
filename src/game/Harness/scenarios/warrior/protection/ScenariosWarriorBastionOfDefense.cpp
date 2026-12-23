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
 * @file ScenariosWarriorBastionOfDefense.cpp
 * @brief The scenario of Bastion of Defense (1963): the enrage a dodge starts, its refusal while Enraged
 * Regeneration heals, and the critical hit chance the passive takes off.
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
        /// 97954), and of what this scenario stages or casts: Bastion of Defense's two ranks (29593, 29594) and their
        /// enrages (57514, 57516), Enraged Regeneration (55694) and Berserker Rage (18499), a holder that can proc.
        std::vector<SpellPrint> const& BastionOfDefensePrints()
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
// 29593: 49 fields, fnv cfbe172c
{ 29593, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 187 }, { "eff0.EffectBasePoints", -3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 57514 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 29594: 49 fields, fnv 111dd661
{ 29594, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 187 }, { "eff0.EffectBasePoints", -6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 57516 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 57514: 26 fields, fnv f17ec829
{ 57514, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57516: 26 fields, fnv 3ba14c2b
{ 57516, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55694: 26 fields, fnv 7bcdccb5
{ 55694, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 20 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 18499: 72 fields, fnv 567c54a1
{ 18499, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 30 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /**
         * S1963 `warrior-bastion-of-defense`: a level 85 human warrior staged as a Protection warrior (ProtectionPath()
         * with Bastion of Defense rank 2, 29594, appended: 20 percent to become Enraged on a block, a dodge or a parry,
         * +10 percent physical damage for 12 s as 57516, and 6 percent less critical hit chance against him in
         * Defensive Stance), a one-hander and a shield in his hands, Defensive Stance, taught Enraged Regeneration
         * (55694) and Berserker Rage (18499), a Camel three yards ahead, held in combat. In four steps, each a wait
         * whose act is made by call and read in the act:
         *  1. the staging: the passive's holder, and the sum of the melee critical chances against him that his auras
         *     give (the aura 187 total, which UnitCombat::GetUnitCriticalChance takes from the victim: -6, the
         *     passive's);
         *  2. the Camel's white swing at him forced to a dodge (made and read from its log: CamelSwingsAt), the answer
         *     of Bastion's chance armed as landed (two armed, the rest dropped): 57516 on him and its maximum duration;
         *  3. 57516 taken off, Berserker Rage by call (the Enrage state set at its apply), Enraged Regeneration cast as
         *     the client casts it (its cooldown and the global cooldown off, rage at the most): its holder; then the
         *     Camel's swing forced to a dodge again with the answer armed as landed: 57516 on him or not;
         *  4. nothing is done; the step marks the end.
         * A dodged swing deals him nothing: no Vengeance (WR28) and no rage from damage taken (WR27) enters a read
         * here.
         *
         * The 4.3.4 client data: 29594 (effect 0 aura 187 of -6 on every school, effect 1 a proc trigger of 57516, proc
         * chance 20, proc flags 174760; the world database's row names a block, a dodge and a parry), 57516 (aura 79
         * physical +10, dispel type 9, mechanic 31, 12000 ms), Berserker Rage 18499 (dispel type 9) and Enraged
         * Regeneration 55694 (needs the Enrage aura state, 15 rage, 10 s; its text: new Enrage effects may not be
         * gained while it is active).
         *
         * `bastionOfDefense`: `dodge=<57516 or none>/<its maximum duration in ms, -1 for none>,underER=<57516 or none
         * for the second dodge>,crit=<the aura 187 total>`. OK at `dodge=57516/12000,underER=none,crit=-6` (head).
         * Master reads `dodge=57516/12000,underER=57516,crit=-6` (BUG): its proc starts the enrage under Enraged
         * Regeneration.
         */
        class WarriorBastionOfDefense : public WarriorProofScenario
        {
        public:
            WarriorBastionOfDefense() : WarriorProofScenario("warrior-bastion-of-defense", 1963, "bastionOfDefense") {}

        protected:
            bool TakesDamage() const override { return true; }

            // Enraged Regeneration heals him for ten ticks
            bool Heals() const override { return true; }

            /// The path with Bastion of Defense's second rank appended.
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                std::vector<uint32> path = ProtectionPath();
                path.push_back(kBastion);
                return ProtectionTalents(path);
            }

            // Enraged Regeneration and Berserker Rage
            std::vector<uint32> KitSpells() const override { return { kEnragedRegeneration, kBerserkerRage }; }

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
                steps[kDodgeStep] = Wait(kStepMs);
                steps[kUnderErStep] = Wait(kStepMs);
                steps[kEndStep] = Wait(kShortMs);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return BastionOfDefensePrints(); }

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
                        reads["held"] = Holds(p, kBastion);
                        reads["buffBefore"] = Holds(p, kEnrage);
                        reads["crit"] = int64(p->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_ATTACKER_MELEE_CRIT_CHANCE));
                        m_rec.Note("his Bastion of Defense " + U(kBastion) + ": " + HolderOf(p, kBastion) + "; the sum of the critical chances "
                                   "against him (aura 187) " + std::to_string(reads["crit"]) + "; his " + U(kEnrage) + " held: " +
                                   std::to_string(reads["buffBefore"]));
                        break;
                    case kDodgeStep:
                        DodgeAt(*p, *camel, reads);
                        break;
                    case kUnderErStep:
                        UnderRegeneration(*p, *camel, k, reads);
                        break;
                    default:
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
                    "dodge=" + BuffWord(read(kDodgeStep, "buff")) + "/" + std::to_string(read(kDodgeStep, "ms")) +
                    ",underER=" + BuffWord(read(kUnderErStep, "buff")) + ",crit=" + std::to_string(read(kStageStep, "crit"));
                bool const staged =
                    m_shield && m_stance && read(kStageStep, "held") == 1 && read(kStageStep, "buffBefore") == 0 &&
                    read(kDodgeStep, "answered") == 1 && read(kDodgeStep, "logged") == 1 && read(kDodgeStep, "dodged") == 1 &&
                    read(kDodgeStep, "asked") >= 1 && read(kUnderErStep, "state") == 1 && read(kUnderErStep, "regen") == 1 &&
                    CastFailedResult(kUnderErStep, kEnragedRegeneration) < 0 && read(kUnderErStep, "answered") == 1 &&
                    read(kUnderErStep, "logged") == 1 && read(kUnderErStep, "dodged") == 1 && read(kUnderErStep, "asked") >= 1;
                if (!staged)
                {
                    return "INVALID(his staging, a dodge the fixture forced, the answer of Bastion's chance the seam took, Berserker "
                           "Rage's Enrage state or Enraged Regeneration's cast was not as the scenario needs: " + value + ")";
                }
                bool const ok = read(kDodgeStep, "buff") == 1 && read(kDodgeStep, "ms") == kEnrageMs &&
                                read(kUnderErStep, "buff") == 0 && read(kStageStep, "crit") == kCrit;
                std::string const detail =
                    "a dodge starts Bastion of Defense's enrage 57516 (+10 percent physical damage for 12 s at rank 2) when its "
                    "20 percent lands, a dodge while Enraged Regeneration heals starts none (new Enrage effects may not be "
                    "gained), and the passive takes 6 off the critical hit chance against him in Defensive Stance; master "
                    "starts the enrage under Enraged Regeneration";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStageStep, kDodgeStep, kUnderErStep, kEndStep,
                kSteps
            };

            static constexpr uint32 kBastion = 29594;           ///< rank 2: chance 20, 57516, aura 187 of -6
            static constexpr uint32 kEnrage = 57516;            ///< aura 79 physical +10, dispel type 9, 12000 ms
            static constexpr uint32 kEnragedRegeneration = 55694;   ///< needs the Enrage state, 15 rage, 10 s
            static constexpr uint32 kBerserkerRage = 18499;     ///< dispel type 9: the Enrage state
            static constexpr int64 kEnrageMs = 12000;
            static constexpr int64 kCrit = -6;                  ///< 29594 effect 0
            static constexpr uint32 kArmed = 2;                 ///< the landed answers armed per swing
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kStepMs = 1500;

            bool m_shield = false;
            bool m_stance = false;

            /// 57516 or none, as the line prints the enrage's holder.
            static std::string BuffWord(int64 held)
            {
                return held == 1 ? U(kEnrage) : std::string("none");
            }

            /// The asks of the roll of `aura` held by `owner` that the seam answered as landed, from the `from`th
            /// of its log on.
            static uint32 AnsweredLanded(uint64 owner, uint32 aura, size_t from)
            {
                uint32 answered = 0;
                for (ForcedProcs::Asked const& ask : ForcedProcs::LogFrom(from))
                {
                    if (ask.owner == owner && ask.aura == aura && ask.answered && ask.lands)
                    {
                        ++answered;
                    }
                }
                return answered;
            }

            /// The Camel's white swing at him forced to a dodge with Bastion's chance answered as landed (two answers
            /// armed, the rest dropped after the swing), his health at the most first, the Enrage buff off before: the
            /// swing as its log shows it, the asks the seam answered as landed and 57516 on him with its duration.
            void SwingAtHim(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                HoldInCombat(p, camel);
                p.Auras().RemoveAurasDueToSpell(kEnrage);
                p.SetHealth(p.GetMaxHealth());
                DropForced();
                DropForcedProcs();
                for (uint32 i = 0; i < kArmed; ++i)
                {
                    ForceProc(p, kBastion, true);
                }
                size_t const from = ForcedProcs::LogSize();
                CamelSwing const swing = CamelSwingsAt(camel, p, Combat::ForcedOutcome::Dodge, m_rec);
                reads["answered"] = swing.answered ? 1 : 0;
                reads["logged"] = swing.logged ? 1 : 0;
                reads["dodged"] = swing.outcome == MELEE_HIT_DODGE ? 1 : 0;
                reads["asked"] = int64(AnsweredLanded(p.GetObjectGuid().GetRawValue(), kBastion, from));
                DropForced();
                DropForcedProcs();
                reads["buff"] = Holds(&p, kEnrage);
                reads["ms"] = int64(HolderDuration(&p, kEnrage));
                m_rec.Note(std::string("the Camel's swing at him forced to a dodge: ") + (reads["dodged"] ? "a dodge" : "not a dodge") +
                           ", Bastion's answers taken as landed " + std::to_string(reads["asked"]) + "; his " + U(kEnrage) + ": " +
                           HolderOf(&p, kEnrage));
            }

            /// The first dodge: nothing on him before it.
            void DodgeAt(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                SwingAtHim(p, camel, reads);
            }

            /// Berserker Rage by call (the Enrage state), Enraged Regeneration cast as the client casts it, then a
            /// dodge again: the state, the heal's holder and 57516 after it.
            void UnderRegeneration(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                HoldInCombat(p, camel);
                p.Auras().RemoveAurasDueToSpell(kEnrage);
                reads["state"] = EnrageBy(p, kBerserkerRage) ? 1 : 0;
                ReadyAgain(p, kEnragedRegeneration);
                SetRage(p, 1000);
                CastAsHandler(&p, kEnragedRegeneration, &p, uint8(k + 1));
                reads["regen"] = Holds(&p, kEnragedRegeneration);
                m_rec.Note(std::string("Berserker Rage by call: the Enrage state ") + (reads["state"] ? "set" : "clear") +
                           "; Enraged Regeneration cast: " + HolderOf(&p, kEnragedRegeneration));
                SwingAtHim(p, camel, reads);
            }
        };
    }

    void RegisterWarriorBastionOfDefenseScenarios(Runner& r)
    {
        r.Register(new WarriorBastionOfDefense());
    }
}
