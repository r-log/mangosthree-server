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
 * @file ScenariosWarriorSwordAndBoard.cpp
 * @brief The scenario of Sword and Board (1977): its buff resets Shield Slam's cooldown and makes the next Shield Slam
 * free, after a Devastate and after a Revenge, and rolls once for each target a Revenge hits.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of Sword and Board's ranks (46951, 46952, 46953) and its buff (50227), Shield Slam (23922,
        /// from the Protection tree), Devastate (20243), Revenge (6572) and Improved Revenge rank 2 (12799), as
        /// prints.py writes them from the client data; the Protection tree's own spells come from ProtectionPrints.
        ///
        /// The whole Protection path comes first (ProtectionPath(): every rank it teaches, its chain's first ranks and the
        /// spells they trigger, as ShieldSlam's and Devastate's scenarios print them): the harness refuses every step
        /// while he holds a proc holder that is not fingerprinted. The scenario's own spells follow.
        std::vector<SpellPrint> const& SwordAndBoardPrints()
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
// 46951: 49 fields, fnv be613479
{ 46951, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectTriggerSpell", 50227 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 274877906944 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 46952: 49 fields, fnv 3a830397
{ 46952, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectTriggerSpell", 50227 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 274877906944 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 6572: 26 fields, fnv 34f81a20
{ 6572, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 88 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 19 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1977 `warrior-sword-and-board`: a level 85 human warrior in Defensive Stance, staged as a Protection warrior
         * (ProtectionPath(): Sword and Board rank 3, 46953, a talent of its sixth tier, whose 30% roll gives 50227 on
         * a Devastate or a Revenge, and Improved Revenge rank 2, 12799, which makes Revenge hit up to one more
         * enemy), his one-hander and shield in his hands, and two Camels of level 85 with their armor taken to 0:
         * the first three yards ahead of him, the second three yards beside it (inside Revenge's 5 yards). Every cast
         * is made by call in the act of a wait, him and the Camels held in combat, the cooldown and the global
         * cooldown off, his rage full, plain hits forced for every roll the cast makes, Impending Victory's roll
         * (80129) forced to fail and Sword and Board's (46953) forced to land (the hit asks one answer and the cast
         * end another):
         *  1. Shield Slam (23922): its cooldown stored, 6000 ms (the category 971 of the client data);
         *  2. Devastate (20243), Shield Slam still on cooldown: 50227 on him at the read (5000 ms, 1 charge) and
         *     Shield Slam's cooldown gone;
         *  3. Shield Slam again (made ready by call, its cooldown stored again): it costs no rage and spends 50227;
         *  4. the Camel's white swing at him forced to a dodge (the defence state Revenge needs, read in the step
         *     before the cast);
         *  5. Revenge (6572) at the first Camel, which hits both: 50227 on him again and Shield Slam's cooldown (stored
         *     by step 3) gone; the roll's asks for Sword and Board counted for the cast: one for each target and one at
         *     the cast end (the proc row's event mask is 0, so the cast end asks too, before its filter).
         *
         * `swordAndBoard`: `devastate=<reset or kept>,free=<the rage the free Shield Slam spent in tenths>,
         * revenge=<reset or kept>,asks=<the asks of Sword and Board's roll in step 5>`. OK at
         * `devastate=reset,free=0,revenge=reset,asks=3` on the head: the buff's real apply ends the cooldown of Shield
         * Slam's category (23922's category 971, read from the client data). The master reads
         * `devastate=kept,free=0,revenge=kept,asks=3` (BUG): its handler looks for category 1209, which Shield Slam
         * no longer has, so only the free cast is left.
         */
        class WarriorSwordAndBoard : public WarriorStrikeScenario
        {
        public:
            WarriorSwordAndBoard() : WarriorStrikeScenario("warrior-sword-and-board", 1977, "swordAndBoard") {}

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
                m_rec.Note(std::string("his one-hander and shield ") + (m_shield ? "held" : "not both held") +
                           ", Defensive Stance " + (m_stance ? "entered" : "not entered"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kPrepMs));
                for (uint32 k = kSlamStep; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kGapMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return SwordAndBoardPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel || st.targets.size() < 2)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Creature* const second = Get(st.targets[1]);
                if (atRead)
                {
                    if (k == kDevastateStep || k == kRevengeStep)
                    {
                        reads["buff"] = Holds(p, kBuff);
                        SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kBuff);
                        reads["ms"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                        reads["charges"] = holder ? int64(holder->GetAuraCharges()) : -1;
                        reads["slamCooldown"] = OnCooldown(*p, kShieldSlam) ? 1 : 0;
                        m_rec.Note("the buff " + HolderOf(p, kBuff) + ", Shield Slam on cooldown " +
                                   std::to_string(reads["slamCooldown"]));
                    }
                    else if (k == kFreeStep)
                    {
                        reads["buff"] = Holds(p, kBuff);
                    }
                    return;
                }
                if (k == kPrepStep || !second)
                {
                    return;
                }
                switch (k)
                {
                    case kSlamStep:
                        Prime(*p, *camel, *second, kShieldSlam);
                        reads["cast"] = Timed(*p, kShieldSlam, *camel, k, reads["cooldown"]);
                        break;
                    case kDevastateStep:
                        Prime(*p, *camel, *second, kDevastate);
                        reads["slamBefore"] = OnCooldown(*p, kShieldSlam) ? 1 : 0;
                        ArmRolls(*p, kDevastateAnswers);
                        reads["cast"] = int64(CastAsHandler(p, kDevastate, camel, uint8(k + 1)));
                        DropForcedProcs();
                        p->Combat().AttackStop();
                        break;
                    case kFreeStep:
                    {
                        p->Auras().RemoveAurasDueToSpell(kBuffVengeance);
                        Prime(*p, *camel, *second, kShieldSlam);
                        reads["buffBefore"] = Holds(p, kBuff);
                        reads["rageBefore"] = int64(p->GetPower(POWER_RAGE));
                        reads["cast"] = int64(CastAsHandler(p, kShieldSlam, camel, uint8(k + 1)));
                        p->Combat().AttackStop();
                        reads["rageAfter"] = int64(p->GetPower(POWER_RAGE));
                        break;
                    }
                    case kAvoidStep:
                    {
                        p->Auras().RemoveAurasDueToSpell(kBuff);
                        p->Combat().ClearAllReactives();
                        DropForced();
                        CamelSwing const swing = CamelSwingsAt(*camel, *p, Combat::ForcedOutcome::Dodge, m_rec);
                        reads["answered"] = swing.answered ? 1 : 0;
                        reads["state"] = p->Auras().HasAuraState(AURA_STATE_DEFENSE) ? 1 : 0;
                        m_rec.Note(std::string("the Camel's swing forced to a dodge: ") + (swing.answered ? "answered" : "not answered") +
                                   ", his defence state " + std::to_string(reads["state"]));
                        break;
                    }
                    case kRevengeStep:
                    {
                        Prime(*p, *camel, *second, kRevenge);
                        reads["slamBefore"] = OnCooldown(*p, kShieldSlam) ? 1 : 0;
                        reads["buffBefore"] = Holds(p, kBuff);
                        ArmRolls(*p, kProcAnswers);
                        size_t const from = ForcedProcs::LogSize();
                        reads["cast"] = int64(CastAsHandler(p, kRevenge, camel, uint8(k + 1)));
                        p->Combat().AttackStop();
                        reads["asks"] = AsksOf(*p, from);
                        break;
                    }
                    default:
                        break;
                }
                DropForced();
                DropForcedProcs();
                m_rec.Note("step " + U(k) + ": cast " + std::to_string(reads["cast"]) + ", Shield Slam on cooldown before it " +
                           std::to_string(Kept(st, k, "slamBefore")) + ", rage " + U(uint32(p->GetPower(POWER_RAGE))));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                bool const devastateReset = Kept(st, kDevastateStep, "slamCooldown") == 0;
                bool const revengeReset = Kept(st, kRevengeStep, "slamCooldown") == 0;
                int64 const spent = Kept(st, kFreeStep, "rageBefore") - Kept(st, kFreeStep, "rageAfter");
                std::string const value = std::string("devastate=") + (devastateReset ? "reset" : "kept") + ",free=" +
                                          std::to_string(spent) + ",revenge=" + (revengeReset ? "reset" : "kept") + ",asks=" +
                                          std::to_string(Kept(st, kRevengeStep, "asks"));
                bool const staged = m_shield && m_stance && Kept(st, kSlamStep, "cooldown") == kSlamSeconds * 1000 &&
                                    Kept(st, kDevastateStep, "slamBefore") == 1 && Kept(st, kRevengeStep, "slamBefore") == 1 &&
                                    Kept(st, kAvoidStep, "state") == 1 && Kept(st, kFreeStep, "buffBefore") == 1 &&
                                    Kept(st, kSlamStep, "cast") == int64(kShieldSlam) &&
                                    Kept(st, kDevastateStep, "cast") == int64(kDevastate) &&
                                    Kept(st, kFreeStep, "cast") == int64(kShieldSlam) &&
                                    Kept(st, kRevengeStep, "cast") == int64(kRevenge) &&
                                    CastFailedResult(kSlamStep, kShieldSlam) < 0 && CastFailedResult(kDevastateStep, kDevastate) < 0 &&
                                    CastFailedResult(kFreeStep, kShieldSlam) < 0 && CastFailedResult(kRevengeStep, kRevenge) < 0;
                if (!staged)
                {
                    return value + "(INVALID: his staging, the Shield Slam cooldown, the buff before the free cast, the defence "
                           "state or a cast did not hold as the scenario needs it; the notes name each read)";
                }
                bool const ok = devastateReset && revengeReset && spent == 0 && Kept(st, kFreeStep, "buff") == 0 &&
                                Kept(st, kDevastateStep, "buff") == 1 && Kept(st, kDevastateStep, "ms") == kBuffMs &&
                                Kept(st, kDevastateStep, "charges") == 1 && Kept(st, kRevengeStep, "buff") == 1 &&
                                Kept(st, kRevengeStep, "asks") == kTargets + 1;
                std::string const detail =
                    "Sword and Board's buff (50227: 5000 ms, 1 charge) ends the cooldown of Shield Slam's category (971) at "
                    "its apply, after a Devastate and after a Revenge, makes the next Shield Slam cost nothing and is spent by "
                    "it; its roll is made for each target a Revenge hits and once at the cast end (" +
                    std::to_string(Kept(st, kRevengeStep, "asks")) + " asks for two Camels)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kPrepStep, kSlamStep, kDevastateStep, kFreeStep, kAvoidStep, kRevengeStep,
                kSteps
            };

            /// He and both Camels held in combat, their armor 0, their health large and full, the cooldown and the
            /// global cooldown of `spell` off, his rage full, plain hits forced for every roll of the next cast.
            static void Prime(Player& p, Creature& camel, Creature& second, uint32 spell)
            {
                for (Creature* unit : { &camel, &second })
                {
                    HoldInCombat(p, *unit);
                    unit->SetMaxHealth(kCamelHealth);
                    unit->SetHealth(kCamelHealth);
                    NoArmor(*unit);
                }
                ReadyAgain(p, spell);
                SetRage(p, kRage);
                DropForcedProcs();
                ForceCleanHits(p, kHitSets);
            }

            /// Sword and Board's roll forced to land for every ask a cast makes (the hit of each target and the cast
            /// end), Impending Victory's forced to fail: `answers` pairs. A roll is drawn for every triggered melee hit
            /// of a cast before the proc row's class mask is read, so Devastate's own Sunder Armor (58567) and its cast
            /// end draw too and spend an answer the mask then refuses: Devastate arms a margin, so its own hit's roll is
            /// always forced, and the leftovers are dropped right after the cast. Revenge applies no Sunder and its asks
            /// are counted, so it arms the plain count.
            static void ArmRolls(Player& p, uint32 answers)
            {
                DropForcedProcs();
                for (uint32 answer = 0; answer < answers; ++answer)
                {
                    ForceProc(p, kSwordAndBoard, true);
                    ForceProc(p, kImpendingVictory, false);
                }
            }

            /// His cast of `spell` at `camel` by call, in step k, with the stored cooldown of the spell read as
            /// StoredMs does; the spell the cast started.
            int64 Timed(Player& p, uint32 spell, Creature& camel, uint32 k, int64& cooldown)
            {
                int64 const before = WorldClock::NowUnixMs();
                int64 const cast = int64(CastAsHandler(&p, spell, &camel, uint8(k + 1)));
                int64 const after = WorldClock::NowUnixMs();
                p.Combat().AttackStop();
                cooldown = StoredMs(p, spell, before, after, kSlamSeconds);
                return cast;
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

            /// Whether the store holds a cooldown entry of `spell`.
            static bool OnCooldown(Player& p, uint32 spell)
            {
                auto const& stored = p.Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                return stored.find(spell) != stored.end();
            }

            /// The asks of Sword and Board's chance he made since the log held `from` asks.
            static int64 AsksOf(Player& p, size_t from)
            {
                int64 asks = 0;
                uint64 const mine = p.GetObjectGuid().GetRawValue();
                for (ForcedProcs::Asked const& ask : ForcedProcs::LogFrom(from))
                {
                    asks += (ask.owner == mine && ask.aura == kSwordAndBoard) ? 1 : 0;
                }
                return asks;
            }

            static constexpr uint32 kBlockSpell = 107;
            static constexpr uint32 kShieldSlam = 23922;            ///< category 971, 6000 ms
            static constexpr uint32 kDevastate = 20243;
            static constexpr uint32 kRevenge = 6572;
            static constexpr uint32 kSwordAndBoard = 46953;         ///< rank 3: 30% on Revenge and Devastate
            static constexpr uint32 kBuff = 50227;                  ///< -100% cost on Shield Slam, 1 charge, 5000 ms
            static constexpr uint32 kBuffVengeance = 76691;         ///< Vengeance's buff, taken off before a read
            static constexpr uint32 kImpendingVictory = 80129;
            static constexpr int64 kSlamSeconds = 6;
            static constexpr int64 kBuffMs = 5000;
            static constexpr int64 kTargets = 2;
            static constexpr uint32 kCamelHealth = 3000000;
            static constexpr uint32 kRage = 1000;
            static constexpr uint32 kHitSets = 6;
            static constexpr uint32 kProcAnswers = 6;
            static constexpr uint32 kDevastateAnswers = 16;         ///< margin: Sunder Armor's draws spend answers too
            static constexpr uint32 kPrepMs = 500;
            static constexpr uint32 kGapMs = 2500;

            bool m_shield = false;
            bool m_stance = false;
        };
    }

    void RegisterWarriorSwordAndBoardScenarios(Runner& r)
    {
        r.Register(new WarriorSwordAndBoard());
    }
}
