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
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorImpendingVictory.cpp
 * @brief The scenario of Impending Victory (1972): Victory Rush offered by Devastate on a target at 20% health or less,
 * and the 5% it heals then.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Protection staging puts on him, as prints.py writes them from the client data
        /// (the same ranks and triggers as the fixture's 1944): the primary tree's Shield Slam (23922), Sentinel
        /// (29144), Vengeance (93098), Critical Block (76857) and the Mastery passive (86479) first; the path's ranks
        /// (Incite rank 2 50686, Toughness 12762, Shield Specialization 12725, Shield Mastery 84608, Hold the Line
        /// 84621, Gag Order 12958, Last Stand 12975, Concussion Blow 12809, Warbringer 57499, Improved Revenge 12799,
        /// Devastate 20243, Impending Victory 80129, Thunderstruck 80980, Vigilance 50720, Heavy Repercussions 86896,
        /// Safeguard 46949, Sword and Board 46953, Shockwave 46968) and what they trigger (76691, 18498, 46947, 50227,
        /// 50725, 82368, 84620, 84993, 86627, 87096, 97954) follow; then Sunder Armor 7386 and the debuff Devastate
        /// casts (58567), Glyph of Sunder Armor 58387, Glyph of Devastate 58388, Impending Victory's first rank 80128,
        /// Victory Rush 34428 and Heroic Strike 78.
        std::vector<SpellPrint> const& ImpendingVictoryPrints()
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
// 7386: 26 fields, fnv fbd68618
{ 7386, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 58567 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58567: 72 fields, fnv d76dbc39
{ 58567, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 63 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 58387: 49 fields, fnv 58069611
{ 58387, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58388: 49 fields, fnv e0a14e48
{ 58388, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 274877906944 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 80128: 26 fields, fnv 1fe0b10b
{ 80128, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 82368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 34428: 49 fields, fnv 2217e91d
{ 34428, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 56 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 136 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1972 `warrior-impending-victory`: a level 85 human warrior in Defensive Stance, staged as a Protection
         * warrior (ProtectionPath(): Impending Victory rank 2, 80129, 50% and its 5, is on it), his one-hander and
         * shield in his hands, his maximum health 150000, a Camel three yards ahead (its health large, its armor 0 by
         * call) and a second Camel a yard and a half to its side, which he kills. Each cast is made by call in the act
         * of a wait: him and the Camel held in combat, the cooldown and the global cooldown off (ReadyAgain), 100 rage,
         * plain hits forced, Sword and Board's roll (46953) forced to fail and the roll of Impending Victory (80129)
         * forced to land (six answers armed: the cast end, each Sunder Armor it applies and its hit each draw), the
         * Camel's health set first:
         *  1. the Camel at 19%: Devastate. Victorious (82368) comes on him with the state Victory Rush needs, which
         *     is read a step later;
         *  2. his health set to 50%: Victory Rush at the Camel, healing him by 5% of his maximum, 7500 (the heal
         *     the log tells);
         *  3. 82368 off him by call, the Camel at 21%: Devastate;
         *  4. 82368 held, taken off by call, the Camel at 19%: Heroic Strike;
         *  5. 82368 held, taken off by call;
         *  6. he kills the second Camel (a plain blow): Victorious (32216) comes on him with the state;
         *  7. his health set to 50%: Victory Rush at the first Camel, healing him by 20%, 30000 (the kill's Victorious,
         *     not Impending Victory's, is held).
         * Each Victory Rush takes the Victorious it used off him (the retail 4.3.4 sniff, build 15595, 2012-05-28,
         * shows the buff's slot cleared after each of its 14 casts): read after steps 2 and 7.
         *
         * `impendingVictory`: `devastate19=<82368 or none>,heal=<step 2's heal>,devastate21=<82368 or
         * none>,strike=<82368 or none>,kill=<step 7's heal>,spent=<82368 held after step 2>/<32216 held after step
         * 7>`. OK at `devastate19=82368,heal=7500,devastate21=none,strike=none,kill=30000,spent=0/0`. Master
         * (`4653bb1e1`) already holds the check-proc row of the two ranks (Devastate at 20% health or less alone) and
         * Victory Rush's heal row (the talent's 5 while 82368 is held and 32216 is not), and keeps the buffs after the
         * casts: `devastate19=82368,heal=7500,devastate21=none,strike=none,kill=30000,spent=1/1`, BUG on `spent`
         * alone.
         */
        class WarriorImpendingVictory : public WarriorStrikeScenario
        {
        public:
            WarriorImpendingVictory() : WarriorStrikeScenario("warrior-impending-victory", 1972, "impendingVictory") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ProtectionTalents(ProtectionPath());
            }

            // Block (107; taught at creation, listed so that a stage change cannot lose it), Heroic Strike (78) and
            // Victory Rush (34428)
            std::vector<uint32> KitSpells() const override { return { kBlockSpell, kHeroicStrike, kVictoryRush }; }

            bool Heals() const override { return true; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                // the second Camel, which he kills, to the side of the first
                return { std::make_pair(0.0f, 1.5f) };
            }

            void AfterStage(Player& p) override
            {
                m_shield = GiveOneHandAndShield(p);
                m_stance = EnterStance(p, kDefensiveStance);
                m_maxHealth = StageMaxHealth(p, kHealth);
                SetRage(p, 0);
                m_rec.Note(std::string("his one-hander and shield ") + (m_shield ? "held" : "not both held") +
                           ", Defensive Stance " + (m_stance ? "entered" : "not entered") + ", his maximum health " +
                           U(m_maxHealth));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(kPrepMs));
                for (uint32 act = kFirstDevastate; act < kKillStep; ++act)
                {
                    steps.push_back(Wait(kGapMs));
                }
                Step kill = Kill(kKillMs);
                kill.target = 1;                                        // the second Camel
                steps.push_back(kill);
                steps.push_back(Wait(kGapMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ImpendingVictoryPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    // what each Victory Rush left of the Victorious it read: the cast spends it, as the retail 4.3.4
                    // sniff (build 15595, 2012-05-28) shows after each of its 14 casts
                    if (k == kFirstRush)
                    {
                        st.seen[k].reads["after"] = Holds(p, kImpendingVictorious);
                    }
                    else if (k == kSecondRush)
                    {
                        st.seen[k].reads["after"] = Holds(p, kVictorious);
                    }
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                switch (k)
                {
                    case kPrepStep:
                        camel->SetMaxHealth(kCamelHealth);
                        camel->SetHealth(kCamelHealth);
                        break;
                    case kFirstDevastate:
                        Strike(*p, *camel, kDevastate, kLowPercent, k, reads);
                        break;
                    case kFirstRush:
                        ReadVictorious(*p, kImpendingVictorious, reads);
                        VictoryRushAt(*p, *camel, k, reads);
                        break;
                    case kHighDevastate:
                        p->Auras().RemoveAurasDueToSpell(kImpendingVictorious);
                        Strike(*p, *camel, kDevastate, kHighPercent, k, reads);
                        break;
                    case kLowStrike:
                        ReadVictorious(*p, kImpendingVictorious, reads);
                        p->Auras().RemoveAurasDueToSpell(kImpendingVictorious);
                        Strike(*p, *camel, kHeroicStrike, kLowPercent, k, reads);
                        break;
                    case kReadStrike:
                        ReadVictorious(*p, kImpendingVictorious, reads);
                        p->Auras().RemoveAurasDueToSpell(kImpendingVictorious);
                        break;
                    case kKillStep:
                        break;
                    case kSecondRush:
                        ReadVictorious(*p, kVictorious, reads);
                        VictoryRushAt(*p, *camel, k, reads);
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
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                int64 const heal = HealOf(kFirstRush);
                int64 const killHeal = HealOf(kSecondRush);
                std::string const value = "devastate19=" + Word(Kept(st, kFirstRush, "held")) + ",heal=" + std::to_string(heal) +
                                          ",devastate21=" + Word(Kept(st, kLowStrike, "held")) + ",strike=" +
                                          Word(Kept(st, kReadStrike, "held")) + ",kill=" + std::to_string(killHeal) +
                                          ",spent=" + std::to_string(Kept(st, kFirstRush, "after")) + "/" +
                                          std::to_string(Kept(st, kSecondRush, "after"));
                bool const staged = m_shield && m_stance && m_maxHealth == kHealth &&
                                    Kept(st, kFirstDevastate, "cast") == int64(kDevastate) &&
                                    Kept(st, kFirstDevastate, "percent") == int64(kLowPercent) &&
                                    Kept(st, kFirstRush, "cast") == int64(kVictoryRush) &&
                                    Kept(st, kFirstRush, "state") == 1 &&
                                    Kept(st, kFirstRush, "maxHealth") == int64(kHealth) &&
                                    Kept(st, kSecondRush, "maxHealth") == int64(kHealth) &&
                                    Kept(st, kHighDevastate, "cast") == int64(kDevastate) &&
                                    Kept(st, kHighDevastate, "percent") == int64(kHighPercent) &&
                                    Kept(st, kLowStrike, "cast") == int64(kHeroicStrike) &&
                                    Kept(st, kLowStrike, "percent") == int64(kLowPercent) &&
                                    Kept(st, kSecondRush, "cast") == int64(kVictoryRush) &&
                                    Kept(st, kSecondRush, "held") == 1 && Kept(st, kSecondRush, "state") == 1 &&
                                    CastFailedResult(kFirstDevastate, kDevastate) < 0 &&
                                    CastFailedResult(kFirstRush, kVictoryRush) < 0 &&
                                    CastFailedResult(kHighDevastate, kDevastate) < 0 &&
                                    CastFailedResult(kLowStrike, kHeroicStrike) < 0 &&
                                    CastFailedResult(kSecondRush, kVictoryRush) < 0 && heal >= 0 && killHeal >= 0;
                if (!staged)
                {
                    return value + "(INVALID: his staging " + (m_shield && m_stance ? "held" : "did not hold") +
                           ", or a cast was refused, the Camel's health or Victory Rush's state was not as set)";
                }
                bool const ok = Kept(st, kFirstRush, "held") == 1 &&
                                heal == Kept(st, kFirstRush, "maxHealth") * kImpendingPercent / 100 &&
                                Kept(st, kLowStrike, "held") == 0 && Kept(st, kReadStrike, "held") == 0 &&
                                killHeal == Kept(st, kSecondRush, "maxHealth") * kRushPercent / 100 &&
                                Kept(st, kFirstRush, "after") == 0 && Kept(st, kSecondRush, "after") == 0;
                std::string const detail =
                    "Devastate (20243) on a target at 19% health puts Impending Victory's Victorious (82368) on him and the "
                    "Victory Rush it allows heals 5% of his maximum health, " + std::to_string(heal) +
                    "; Devastate at 21% and Heroic Strike (78) at 19% put none; with the Victorious of a kill (32216) Victory "
                    "Rush heals 20%, " + std::to_string(killHeal) +
                    "; each Victory Rush takes the Victorious it used off him (spent)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// `82368` for a held aura, `none` for the other, as a line prints a holder.
            static std::string Word(int64 held)
            {
                return held == 1 ? "82368" : "none";
            }

            /// The aura `spell` held by him and Victory Rush's aura state, kept in `reads` as `held` and `state`.
            static void ReadVictorious(Player& p, uint32 spell, std::map<std::string, int64>& reads)
            {
                reads["held"] = Holds(&p, spell);
                reads["state"] = p.Auras().HasAuraState(AURA_STATE_WARRIOR_VICTORY_RUSH) ? 1 : 0;
            }

            /// The armor of `unit` taken to 0 so that any rebuild of it yields 0 (SetArmor alone is rebuilt from the base
            /// and total of UNIT_MOD_ARMOR by every armor aura that applies, Sunder Armor's debuff 58567 among them).
            static bool NoArmor(Unit& unit)
            {
                unit.SetModifierValue(UNIT_MOD_ARMOR, BASE_VALUE, 0.0f);
                unit.SetModifierValue(UNIT_MOD_ARMOR, TOTAL_VALUE, 0.0f);
                unit.UpdateArmor();
                unit.SetArmor(0);
                return unit.GetArmor() == 0;
            }

            /// A cast of `spell` (Devastate or Heroic Strike) at `camel` with its health at `percent` of its maximum,
            /// by call in this act: the cooldown off, 100 rage, plain hits forced and Impending Victory's roll forced
            /// to land for every draw the cast makes (the cast end, each Sunder Armor 58567 it applies, its hit: the
            /// holder has no class mask, so each melee-spell hit draws), with Sword and Board's forced to fail; the
            /// answers no draw took are dropped after the cast, so that only the 20% check can refuse. What the cast
            /// and the Camel's health were are kept in `reads`.
            void Strike(Player& p, Creature& camel, uint32 spell, uint32 percent, uint32 k, std::map<std::string, int64>& reads)
            {
                HoldInCombat(p, camel);
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(uint32(uint64(kCamelHealth) * percent / 100));
                NoArmor(camel);
                ReadyAgain(p, spell);
                SetRage(p, kRage);
                DropForcedProcs();
                ForceCleanHits(p, kHitSets);
                for (uint32 answer = 0; answer < kProcAnswers; ++answer)
                {
                    ForceProc(p, kSwordAndBoard, false);
                    ForceProc(p, kImpendingVictory, true);
                }
                reads["percent"] = int64(uint64(camel.GetHealth()) * 100 / camel.GetMaxHealth());
                reads["cast"] = int64(CastAsHandler(&p, spell, &camel, uint8(k + 1)));
                p.Combat().AttackStop();
                DropForcedProcs();
                m_rec.Note("his " + U(spell) + " at the Camel at " + std::to_string(reads["percent"]) + "% health: cast " +
                           std::to_string(reads["cast"]) + ", Impending Victory's Victorious held " + U(uint32(Holds(&p, kImpendingVictorious))));
            }

            /// Victory Rush at `camel`, his health set to half of his maximum first; the cast and the state it found
            /// are kept in `reads`.
            void VictoryRushAt(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                HoldInCombat(p, camel);
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                NoArmor(camel);
                ReadyAgain(p, kVictoryRush);
                DropForced();
                DropForcedProcs();
                ForceCleanHits(p, kHitSets);
                // his maximum health staged again (a stat update since the stage may have moved it), then half of
                // that health is set
                reads["maxHealth"] = int64(StageMaxHealth(p, m_maxHealth));
                p.SetHealth(m_maxHealth / 2);
                reads["cast"] = int64(CastAsHandler(&p, kVictoryRush, &camel, uint8(k + 1)));
                p.Combat().AttackStop();
                m_rec.Note("his health set to " + U(m_maxHealth / 2) + " of " + U(p.GetMaxHealth()) + ", Victory Rush at the Camel: cast " +
                           std::to_string(reads["cast"]) + ", Victory Rush's state before it " + std::to_string(reads["state"]));
            }

            /// What the heal logs of Victory Rush on him in step k's windows healed, with the overheal; -1 for no log.
            int64 HealOf(uint32 k) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                std::vector<std::string> const windows = StepWindows(k);
                int64 healed = 0;
                uint32 logs = 0;
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    Recorder::Seen const& packet = packets[i];
                    Trace::SpellHealLog log;
                    if (packet.opcode != SMSG_SPELLHEALLOG || packet.payload.empty() ||
                        std::find(windows.begin(), windows.end(), packet.window) == windows.end() ||
                        !Trace::ReadSpellHealLog(&packet.payload[0], packet.payload.size(), log) || log.spell != kVictoryRush)
                    {
                        continue;
                    }
                    ++logs;
                    healed += int64(log.heal) + int64(log.overheal);
                }
                return logs ? healed : -1;
            }

            static constexpr uint32 kBlockSpell = 107;
            static constexpr uint32 kDevastate = 20243;
            static constexpr uint32 kHeroicStrike = 78;
            static constexpr uint32 kVictoryRush = 34428;
            static constexpr uint32 kVictorious = 32216;               ///< what a kill gives
            static constexpr uint32 kImpendingVictorious = 82368;      ///< what Impending Victory casts
            static constexpr uint32 kSwordAndBoard = 46953;
            static constexpr uint32 kImpendingVictory = 80129;         ///< rank 2: 50%, effect 0 holds 5
            static constexpr uint32 kHealth = 150000;                  ///< his maximum health
            static constexpr uint32 kImpendingPercent = 5;             ///< 80129 effect 0
            static constexpr uint32 kRushPercent = 20;                 ///< 34428 effect 2
            static constexpr uint32 kLowPercent = 19;
            static constexpr uint32 kHighPercent = 21;
            static constexpr uint32 kCamelHealth = 3000000;
            static constexpr uint32 kRage = 1000;
            static constexpr uint32 kHitSets = 6;
            static constexpr uint32 kProcAnswers = 6;                   ///< a margin over every draw a cast makes
            static constexpr uint32 kPrepMs = 500;
            static constexpr uint32 kGapMs = 2500;
            static constexpr uint32 kKillMs = 1500;
            static constexpr uint32 kPrepStep = 0;
            static constexpr uint32 kFirstDevastate = 1;
            static constexpr uint32 kFirstRush = 2;
            static constexpr uint32 kHighDevastate = 3;
            static constexpr uint32 kLowStrike = 4;
            static constexpr uint32 kReadStrike = 5;
            static constexpr uint32 kKillStep = 6;
            static constexpr uint32 kSecondRush = 7;
            static constexpr uint32 kSteps = 8;

            bool m_shield = false;
            bool m_stance = false;
            uint32 m_maxHealth = 0;
        };
    }

    void RegisterWarriorImpendingVictoryScenarios(Runner& r)
    {
        r.Register(new WarriorImpendingVictory());
    }
}
