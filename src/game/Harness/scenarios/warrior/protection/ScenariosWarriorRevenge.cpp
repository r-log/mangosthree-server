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
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <cmath>
#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorRevenge.cpp
 * @brief The scenario of Revenge (1978): what opens it, its damage at two attack powers, its glyph, Improved Revenge's
 * second target in both ranks, its cost and its cooldown.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Revenge (6572), Improved Revenge's two ranks (12797, 12799) and Glyph of Revenge
        /// (58364), as prints.py writes them from the client data; the Protection tree's own spells come from
        /// ProtectionPrints.
        ///
        /// The whole Protection path comes first (ProtectionPath(): every rank it teaches, its chain's first ranks and the
        /// spells they trigger, as ShieldSlam's and Devastate's scenarios print them): the harness refuses every step
        /// while he holds a proc holder that is not fingerprinted. The scenario's own spells follow.
        std::vector<SpellPrint> const& RevengePrints()
        {
            static std::vector<SpellPrint> const prints = ProtectionPrints(
            {
// 50686: 49 fields, fnv 576a6385
{ 50686, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 86627 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12762: 26 fields, fnv d35965c6
{ 12762, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 142 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12298: 26 fields, fnv ce3aa172
{ 12298, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 23602 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12724: 26 fields, fnv 85d6ca4b
{ 12724, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 84994 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12725: 26 fields, fnv 746dd74c
{ 12725, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 84993 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 23602: 26 fields, fnv 55577244
{ 23602, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84994: 26 fields, fnv 1d8162a0
{ 84994, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84993: 26 fields, fnv 89f57e27
{ 84993, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 29598: 72 fields, fnv e0243a23
{ 29598, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -10000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -60000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 231 }, { "eff2.EffectBasePoints", -7 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 97954 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84607: 72 fields, fnv 92198755
{ 84607, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -20000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -120000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 231 }, { "eff2.EffectBasePoints", -14 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 97954 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84608: 72 fields, fnv 8bb5af33
{ 84608, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -30000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -180000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 231 }, { "eff2.EffectBasePoints", -20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 97954 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 97954: 26 fields, fnv ce4bdfd1
{ 97954, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84604: 26 fields, fnv 3b41683a
{ 84604, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.EffectTriggerSpell", 84619 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84621: 26 fields, fnv e1aae4a6
{ 84621, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.EffectTriggerSpell", 84620 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84619: 49 fields, fnv b9d0d174
{ 84619, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 52 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 253 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84620: 49 fields, fnv b9d0d174
{ 84620, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 52 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 253 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
// 86627: 26 fields, fnv 43f4dfba
{ 86627, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 200 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87096: 26 fields, fnv 92f09351
{ 87096, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 140737488355328 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 6572: 26 fields, fnv 34f81a20
{ 6572, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 88 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 19 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12797: 72 fields, fnv ce65f49b
{ 12797, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1024 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", -50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 20 }, { "eff2.EffectSpellClassMask.Flags", 1024 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 58364: 49 fields, fnv 2531047a
{ 58364, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1978 `warrior-revenge`: a level 85 human warrior in Defensive Stance, staged as a Protection warrior
         * (ProtectionPath(): Improved Revenge rank 2, 12799, a talent of its fourth tier: +60% damage and one more
         * target (two in all), no cut on it), his one-hander and shield in his hands, and two Camels of level 85 with their armor
         * taken to 0: the first three yards ahead of him, the second three yards beside it (inside Revenge's 5 yards).
         * Four pairs of steps, each pair the Camel's white swing at him forced to an avoidance (the defence state
         * Revenge needs is read in the same step and Revenge is cast in the next, as the state is set on the next
         * update) and
         * his Revenge (6572) at the first Camel, made by call (him and the Camels held in combat, its cooldown and the
         * global cooldown off, his rage full, plain hits forced for every target, his Vengeance taken off first so that
         * his attack power is the staged one):
         *  1. a dodge, then Revenge at his attack power as staged; its cooldown stored and the rage it spent read;
         *  2. a parry, then Revenge with 4000 more attack power added as an item's stat adds it;
         *  3. a block (no critical block), then Revenge with Glyph of Revenge (58364) put on him by call, he the
         *     caster;
         *  4. a dodge, then Revenge with the glyph taken off, Improved Revenge rank 2's aura taken off and rank 1's
         *     (12797) put on him by call, he the caster.
         * Each hit is placed by `amount / factor - 0.31 x attack power` inside the data's range 1618 to 1978 (Revenge's
         * scaling: 1.598 at level 85 with variance 0.2, 1798 plus or minus 180; the attack power share is the spell's
         * BonusCoefficient 0.31): the factor is 1.60 for rank 2 (+60%), 1.70 with the glyph (the engine adds the percent modifiers of one operation:
         * 60 + 10 = 70, SpellModMgr's totalpct; not 1.60 x 1.10) and, for
         * rank 1, 1.30 (+30%) on the first target and 0.65 (the second target's -50% on top) on the second.
         *
         * `revenge`: `open=<the casts that landed after a dodge, a parry, a block and a dodge>,band=<ok or off for step
         * 1's first target>/<step 2's>,glyph=<ok or off>,second=<ok or off: step 1's second target at the full factor>,
         * rank1=<ok or off: step 4's first target>/<its second>,rage=<spent in tenths>,cd=<the stored cooldown in
         * ms>`. OK at `open=1/1/1/1,band=ok/ok,glyph=ok,second=ok,rank1=ok/ok,rage=50,cd=5000` on both trees (Revenge's
         * cost 50 and its 5000 ms cooldown are the client data's).
         */
        class WarriorRevenge : public WarriorStrikeScenario
        {
        public:
            WarriorRevenge() : WarriorStrikeScenario("warrior-revenge", 1978, "revenge") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ProtectionTalents(ProtectionPath());
            }

            // Block (107; taught at creation, listed so that a stage change cannot lose it) and Revenge
            std::vector<uint32> KitSpells() const override { return { kBlockSpell, kRevenge }; }

            // the second Camel three yards to the side of the first: inside Revenge's 5 yards
            std::vector<std::pair<float, float> > ExtraTargets() const override { return NearCamels(1); }

            bool TakesDamage() const override { return true; }

            void AfterStage(Player& p) override
            {
                m_shield = GiveOneHandAndShield(p);
                m_stance = EnterStance(p, kDefensiveStance);
                SetRage(p, 0);
                m_healthOk = StageMaxHealth(p, kHealth) == kHealth;
                m_rec.Note(std::string("his one-hander and shield ") + (m_shield ? "held" : "not both held") +
                           ", Defensive Stance " + (m_stance ? "entered" : "not entered"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kPrepMs));
                for (uint32 k = kAvoidFirst; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kGapMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return RevengePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel || st.targets.size() < 2)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || k == kPrepStep)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Creature* const second = Get(st.targets[1]);
                if (!second)
                {
                    return;
                }
                if (IsAvoidStep(k))
                {
                    Combat::ForcedOutcome const outcome = AvoidOf(k);
                    p->Combat().ClearAllReactives();
                    DropForced();
                    if (outcome == Combat::ForcedOutcome::Block)
                    {
                        ForceCriticalBlock(*camel, false);
                    }
                    CamelSwing const swing = CamelSwingsAt(*camel, *p, outcome, m_rec);
                    reads["answered"] = swing.answered ? 1 : 0;
                    reads["state"] = p->Auras().HasAuraState(AURA_STATE_DEFENSE) ? 1 : 0;
                    m_rec.Note(std::string("the Camel's swing forced to ") + ForcedName(outcome) + ": " +
                               (swing.answered ? "answered" : "not answered") + ", his defence state " +
                               std::to_string(reads["state"]));
                    DropForced();
                    return;
                }
                p->Auras().RemoveAurasDueToSpell(kVengeanceBuff);
                if (k == kSecondCast)
                {
                    AddAttackPower(*p, kAddedAttackPower);
                }
                else if (k == kGlyphCast)
                {
                    PutAura(p, kGlyph, p);
                }
                else if (k == kRankOneCast)
                {
                    p->Auras().RemoveAurasDueToSpell(kGlyph);
                    p->Auras().RemoveAurasDueToSpell(kImprovedRankTwo);
                    PutAura(p, kImprovedRankOne, p);
                    m_rec.Note("the glyph taken off, Improved Revenge rank 2 taken off and rank 1 put on him by call: " +
                               HolderOf(p, kImprovedRankOne));
                }
                for (Creature* unit : { camel, second })
                {
                    HoldInCombat(*p, *unit);
                    unit->SetMaxHealth(kCamelHealth);
                    unit->SetHealth(kCamelHealth);
                    NoArmor(*unit);
                }
                ReadyAgain(*p, kRevenge);
                SetRage(*p, kRage);
                DropForcedProcs();
                ForceCleanHits(*p, kHitSets);
                for (uint32 answer = 0; answer < kProcAnswers; ++answer)
                {
                    // the path's two procs that roll on a Revenge fail: no random 50227 or Victory state in the trace
                    ForceProc(*p, kSwordAndBoard, false);
                    ForceProc(*p, kImpendingVictory, false);
                }
                reads["ap"] = int64(std::llround(p->GetTotalAttackPowerValue(BASE_ATTACK)));
                reads["rageBefore"] = int64(p->GetPower(POWER_RAGE));
                int64 const before = WorldClock::NowUnixMs();
                reads["cast"] = int64(CastAsHandler(p, kRevenge, camel, uint8(k + 1)));
                int64 const after = WorldClock::NowUnixMs();
                p->Combat().AttackStop();
                DropForcedProcs();
                reads["rageAfter"] = int64(p->GetPower(POWER_RAGE));
                reads["cooldown"] = StoredMs(*p, kRevenge, before, after, kCooldownSeconds);
                DropForced();
                m_rec.Note("his Revenge at the Camel: attack power " + std::to_string(reads["ap"]) + ", cast " +
                           std::to_string(reads["cast"]) + ", rage " + std::to_string(reads["rageBefore"]) + " before and " +
                           std::to_string(reads["rageAfter"]) + " after, cooldown stored " + std::to_string(reads["cooldown"]) +
                           " ms");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                std::string open;
                bool staged = m_shield && m_stance && m_healthOk;
                for (uint32 pair = 0; pair < kPairs; ++pair)
                {
                    uint32 const avoid = kAvoidFirst + 2 * pair;
                    uint32 const cast = avoid + 1;
                    bool const landed = Kept(st, avoid, "answered") == 1 && Kept(st, avoid, "state") == 1 &&
                                        Kept(st, cast, "cast") == int64(kRevenge) && CastFailedResult(cast, kRevenge) < 0 &&
                                        AmountsIn(cast, kRevenge).size() >= 2;
                    open += (pair ? "/" : "") + std::string(landed ? "1" : "0");
                    staged = staged && landed;
                }
                std::vector<int64> const first = AmountsIn(kAvoidFirst + 1, kRevenge);
                std::vector<int64> const again = AmountsIn(kAvoidFirst + 3, kRevenge);
                std::vector<int64> const glyph = AmountsIn(kAvoidFirst + 5, kRevenge);
                std::vector<int64> const rank = AmountsIn(kAvoidFirst + 7, kRevenge);
                if (!staged)
                {
                    return "open=" + open + "(INVALID: his staging, an avoidance or a Revenge did not hold as the scenario needs "
                           "it; the notes name each read)";
                }
                bool const bandOne = Inside(first, 0, kRankTwo, Kept(st, kAvoidFirst + 1, "ap"));
                bool const bandTwo = Inside(again, 0, kRankTwo, Kept(st, kAvoidFirst + 3, "ap"));
                bool const glyphOk = Inside(glyph, 0, kRankTwo + kGlyphAdd, Kept(st, kAvoidFirst + 5, "ap"));
                bool const secondOk = Inside(first, 1, kRankTwo, Kept(st, kAvoidFirst + 1, "ap"));
                bool const rankFirst = Inside(rank, 0, kRankOne, Kept(st, kAvoidFirst + 7, "ap"));
                bool const rankSecond = Inside(rank, 1, kRankOne * kPastFirst, Kept(st, kAvoidFirst + 7, "ap"));
                int64 const spent = Kept(st, kAvoidFirst + 1, "rageBefore") - Kept(st, kAvoidFirst + 1, "rageAfter");
                int64 const cooldown = Kept(st, kAvoidFirst + 1, "cooldown");
                std::string const value = "open=" + open + ",band=" + Word(bandOne) + "/" + Word(bandTwo) + ",glyph=" +
                                          Word(glyphOk) + ",second=" + Word(secondOk) + ",rank1=" + Word(rankFirst) + "/" +
                                          Word(rankSecond) + ",rage=" + std::to_string(spent) + ",cd=" +
                                          std::to_string(cooldown);
                bool const ok = bandOne && bandTwo && glyphOk && secondOk && rankFirst && rankSecond && spent == kCost &&
                                cooldown == kCooldownSeconds * 1000;
                std::string const detail =
                    "a dodge, a parry and a block each open Revenge (6572); its damage is its scaling 1618 to 1978 (1.598 and the "
                    "variance 0.2) and 0.31 of his attack power (read at " + std::to_string(Kept(st, kAvoidFirst + 1, "ap")) +
                    " and " + std::to_string(Kept(st, kAvoidFirst + 3, "ap")) + "), times 1.60 with Improved Revenge rank 2 "
                    "(1.70 with Glyph of Revenge: the engine sums the two percent modifiers), the second Camel within 5 yards taking the full hit; rank 1 makes it "
                    "1.30 and the second target's half; it costs 50 and its cooldown is 5000 ms";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order: the prep, then four pairs of an avoidance and a Revenge.
            enum : uint32
            {
                kPrepStep, kAvoidFirst,
                kSecondCast = kAvoidFirst + 3, kGlyphCast = kAvoidFirst + 5, kRankOneCast = kAvoidFirst + 7,
                kSteps = kAvoidFirst + 8
            };

            static constexpr uint32 kPairs = 4;

            /// Whether step k is an avoidance (the first of a pair).
            static bool IsAvoidStep(uint32 k) { return k >= kAvoidFirst && (k - kAvoidFirst) % 2 == 0; }

            /// The outcome of the Camel's swing in the avoidance step k: a dodge, a parry, a block, a dodge.
            static Combat::ForcedOutcome AvoidOf(uint32 k)
            {
                switch ((k - kAvoidFirst) / 2)
                {
                    case 1:
                        return Combat::ForcedOutcome::Parry;
                    case 2:
                        return Combat::ForcedOutcome::Block;
                    default:
                        return Combat::ForcedOutcome::Dodge;
                }
            }

            static char const* Word(bool inside) { return inside ? "ok" : "off"; }

            /// Whether the hit `index` of `amounts` lies inside the range: `amount / factor - 0.31 x attackPower`
            /// between 1618 and 1978, less two for the truncations of the share and of the factors and plus one for the
            /// share's float product.
            static bool Inside(std::vector<int64> const& amounts, size_t index, double factor, int64 attackPower)
            {
                if (index >= amounts.size() || amounts[index] <= 0)
                {
                    return false;
                }
                double const excess = double(amounts[index]) / factor - kAttackPowerShare * double(attackPower);
                return excess >= kRangeLow - kTruncation && excess <= kRangeHigh + kFloatSlack;
            }

            /// The stored cooldown of `spell` in milliseconds, from the entry's end and the clock read before and after
            /// the cast (a cast takes no second): `wantSeconds` seconds when the whole cooldown fits both, else the
            /// longer of the two; -1 for none. No wall-clock value is kept or printed.
            static int64 StoredMs(Player& p, uint32 spell, int64 before, int64 after, int64 wantSeconds)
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

            static constexpr uint32 kBlockSpell = 107;
            static constexpr uint32 kRevenge = 6572;                ///< 50 power, category 65, 5000 ms
            static constexpr uint32 kImprovedRankOne = 12797;       ///< +30% damage, one more target (two in all), the second's -50%
            static constexpr uint32 kImprovedRankTwo = 12799;       ///< +60% damage, one more target (two in all)
            static constexpr uint32 kGlyph = 58364;                 ///< Glyph of Revenge: +10% on its damage operation
            static constexpr uint32 kVengeanceBuff = 76691;
            static constexpr uint32 kSwordAndBoard = 46953;         ///< rank 3: 30% on a Revenge
            static constexpr uint32 kImpendingVictory = 80129;      ///< rank 2: 50% on a melee ability's hit
            static constexpr uint32 kProcAnswers = 6;
            static constexpr double kRankTwo = 1.60;
            static constexpr double kRankOne = 1.30;
            static constexpr double kPastFirst = 0.50;              ///< 12797's operation 20: -50 on the second target
            static constexpr double kGlyphAdd = 0.10;               ///< 58364: +10, summed with the talent's +60 (one operation)
            static constexpr double kAttackPowerShare = 0.31;       ///< Revenge's Spell.BonusCoefficient
            static constexpr double kRangeLow = 1618.0;             ///< 1798 less 180: 1.598 times the level 85 scaling
            static constexpr double kRangeHigh = 1978.0;            ///< 1798 plus 180 (variance 0.2, half each way)
            static constexpr double kTruncation = 2.0;
            static constexpr double kFloatSlack = 1.0;
            static constexpr int64 kCost = 50;                      ///< Revenge's power cost, in the engine's tenths
            static constexpr int64 kCooldownSeconds = 5;
            static constexpr int32 kAddedAttackPower = 4000;
            static constexpr uint32 kCamelHealth = 3000000;
            static constexpr uint32 kHealth = 1000000;
            static constexpr uint32 kRage = 1000;
            static constexpr uint32 kHitSets = 6;
            static constexpr uint32 kPrepMs = 500;
            static constexpr uint32 kGapMs = 1500;

            bool m_shield = false;
            bool m_stance = false;
            bool m_healthOk = false;
        };
    }

    void RegisterWarriorRevengeScenarios(Runner& r)
    {
        r.Register(new WarriorRevenge());
    }
}
