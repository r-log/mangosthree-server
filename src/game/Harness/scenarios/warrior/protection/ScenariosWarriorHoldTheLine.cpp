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
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorHoldTheLine.cpp
 * @brief The scenario of Hold the Line (1958): its critical strike and critical block chance from a parry alone.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Protection staging puts on him, as prints.py writes them from the client data
        /// (the same ranks and triggers as the fixture's 1944), and of what the shield talents' scenarios stage or
        /// cast: Shield Specialization's three ranks (12298, 12724, 12725) and their energizes (23602, 84994, 84993),
        /// Spell Reflection (23920), Shield Mastery's three ranks (29598, 84607, 84608) and its buff (97954), Hold the
        /// Line's two ranks (84604, 84621) and their buffs (84619, 84620), Shield Block (2565), Shield Wall (871) and
        /// its exclusion (98836), Heroic Strike (78), Revenge (6572) and the Camel's Spark (32110). The primary tree's
        /// Shield Slam (23922), Sentinel (29144), Vengeance (93098), Critical Block (76857) and the Mastery passive
        /// (86479) come first; the path's other ranks (Incite rank 2 50686, Toughness 12762, Gag Order 12958, Last
        /// Stand 12975, Concussion Blow 12809, Warbringer 57499, Improved Revenge 12799, Devastate 20243, Impending
        /// Victory 80129, Thunderstruck 80980, Vigilance 50720, Heavy Repercussions 86896, Safeguard 46949, Sword and
        /// Board 46953, Shockwave 46968) and what they trigger (76691, 18498, 46947, 50227, 50725, 82368, 86627, 87096)
        /// follow.
        std::vector<SpellPrint> const& ShieldTalentPrints()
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
// 23920: 26 fields, fnv 77d199e0
{ 23920, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 28 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2565: 72 fields, fnv 646b01bf
{ 2565, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 51 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 2199023255552 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 253 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 871: 26 fields, fnv 97c2b77b
{ 871, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 98836: 26 fields, fnv ba87eed9
{ 98836, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32110: 26 fields, fnv 56b50723
{ 32110, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 6572: 26 fields, fnv 34f81a20
{ 6572, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 88 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 19 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// A signed amount in hundredths as a trace prints it: `+10` for a whole number of points, `+10.25` otherwise.
        std::string SignedText(int64 hundredths)
        {
            char text[48];
            char const* sign = hundredths < 0 ? "-" : "+";
            long long const whole = (long long)(std::llabs(hundredths) / 100);
            long long const part = (long long)(std::llabs(hundredths) % 100);
            if (part == 0)
            {
                snprintf(text, sizeof(text), "%s%lld", sign, whole);
            }
            else
            {
                snprintf(text, sizeof(text), "%s%lld.%02lld", sign, whole, part);
            }
            return text;
        }

        /**
         * S1958 `warrior-hold-the-line`: a level 85 human warrior staged as a Protection warrior (ProtectionPath():
         * Hold the Line rank 2, 84621: 84620, +10 critical strike and +10 critical block chance for 10 s), a one-hander
         * and a shield in his hands, Defensive Stance. The Camel's white swing at him forced to a parry (made and read
         * from its log: CamelSwingsAt): 84620 on him, its holder's maximum duration, and his melee critical chance
         * (PLAYER_CRIT_PERCENTAGE) and his critical block chance (the aura 253 total) with it and with the holder taken
         * off by call (the amounts of 84620 are the difference). Then, the holder off, the Camel's swing forced to a
         * plain hit: 84620 is on him or not. The hit on him gives Vengeance (WR28) and rage from damage taken (WR27);
         * neither changes what is read here (Vengeance adds attack power, and the critical chance reads agility and
         * rating).
         *
         * `holdTheLine`: `parry=<84620 or none>/<maximum duration ms>/<crit change>/<critical block change>, hit=<84620
         * or none>`. OK at `parry=84620/10000/+10/+10,hit=none` on both trees on world 22.16.043 (DB-WR6: the row of
         * the first rank takes a parry alone, procEx 32). On world 22.16.042 a hit starts it and a parry does not
         * (`parry=none/0/+0/+0,hit=84620`).
         */
        class WarriorHoldTheLine : public WarriorProofScenario
        {
        public:
            WarriorHoldTheLine() : WarriorProofScenario("warrior-hold-the-line", 1958, "holdTheLine") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ProtectionTalents(ProtectionPath());
            }

            // Block (107; its effect sets Player::m_canBlock)
            std::vector<uint32> KitSpells() const override { return { kBlockSpell }; }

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
                return { Wait(kActMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return ShieldTalentPrints(); }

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
                m_canBlock = p->CanBlock();
                m_rankHeld = Holds(p, kRank) == 1;
                m_noBuffBefore = !Holds(p, kBuff);

                p->SetHealth(p->GetMaxHealth());
                m_parry = CamelSwingsAt(*camel, *p, Combat::ForcedOutcome::Parry, m_rec);
                m_buffHeld = Holds(p, kBuff) == 1;
                if (SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kBuff))
                {
                    m_duration = int64(holder->GetAuraMaxDuration());
                }
                int64 const critWith = CritHundredths(*p);
                int64 const blockWith = int64(p->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_BLOCK_CRIT_CHANCE)) * 100;
                p->Auras().RemoveAurasDueToSpell(kBuff);
                m_crit = critWith - CritHundredths(*p);
                m_criticalBlock = blockWith - int64(p->Auras().GetTotalAuraModifier(SPELL_AURA_MOD_BLOCK_CRIT_CHANCE)) * 100;
                m_rec.Note(std::string("the parried swing: 84620 ") + (m_buffHeld ? "on him" : "not on him") +
                           ", its maximum duration " + std::to_string(m_duration) + " ms; his critical strike chance " +
                           SignedText(m_crit) + " and critical block chance " + SignedText(m_criticalBlock) +
                           " with it over without it");

                p->SetHealth(p->GetMaxHealth());
                m_hit = CamelSwingsAt(*camel, *p, Combat::ForcedOutcome::Hit, m_rec);
                m_hitBuff = Holds(p, kBuff) == 1;
                m_rec.Note(std::string("the hit swing: 84620 ") + (m_hitBuff ? "on him" : "not on him"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                std::string const value = std::string("parry=") + (m_buffHeld ? U(kBuff) : std::string("none")) + "/" +
                                          std::to_string(m_duration) + "/" + SignedText(m_crit) + "/" +
                                          SignedText(m_criticalBlock) + ",hit=" +
                                          (m_hitBuff ? U(kBuff) : std::string("none"));
                bool const staged = m_shield && m_stance && m_canBlock && m_rankHeld && m_noBuffBefore;
                bool const swung = m_parry.answered && m_parry.logged && m_parry.outcome == MELEE_HIT_PARRY &&
                                   m_hit.answered && m_hit.logged && m_hit.outcome == MELEE_HIT_NORMAL;
                if (!staged || !swung)
                {
                    return value + "(INVALID: his staging " + (staged ? "held" : "did not hold") + ", the two swings " +
                           (swung ? "were made as forced" : "were not made as forced") + ")";
                }
                bool const ok = value == "parry=84620/10000/+10/+10,hit=none";
                std::string const detail =
                    "a parry starts Hold the Line's buff (84620: +10 critical strike chance and +10 critical block "
                    "chance for 10 s at rank 2) and a hit does not";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// His melee critical strike chance (PLAYER_CRIT_PERCENTAGE) in hundredths.
            static int64 CritHundredths(Player const& p)
            {
                return int64(std::llround(double(p.GetFloatValue(PLAYER_CRIT_PERCENTAGE)) * 100.0));
            }

            static constexpr uint32 kBlockSpell = 107;
            static constexpr uint32 kRank = 84621;              ///< Hold the Line rank 2: casts 84620 on a parry
            static constexpr uint32 kBuff = 84620;              ///< +10 critical strike, +10 critical block, 10 s
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kActStep = 0;
            static constexpr size_t kSteps = 2;

            bool m_ran = false;
            bool m_shield = false;
            bool m_stance = false;
            bool m_canBlock = false;
            bool m_rankHeld = false;
            bool m_noBuffBefore = false;
            bool m_buffHeld = false;
            bool m_hitBuff = false;
            int64 m_duration = 0;
            int64 m_crit = 0;
            int64 m_criticalBlock = 0;
            CamelSwing m_parry;
            CamelSwing m_hit;
        };
    }

    void RegisterWarriorHoldTheLineScenarios(Runner& r)
    {
        r.Register(new WarriorHoldTheLine());
    }
}
