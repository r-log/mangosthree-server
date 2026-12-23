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
#include "data/dbc/DBCStores.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorDevastate.cpp
 * @brief The scenarios of Devastate: its damage for each Sunder Armor on the target (1970), and its second target and
 * critical modifiers with the glyphs (1971).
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
        /// 50725, 82368, 84620, 84993, 86627, 87096, 97954) follow; then Sunder Armor 7386 and the debuff it casts
        /// (58567), Glyph of Sunder Armor 58387, Glyph of Devastate 58388, Impending Victory's first rank 80128,
        /// Victory Rush 34428 and Heroic Strike 78, which the scenarios of this file and of Impending Victory's cast
        /// or hold.
        std::vector<SpellPrint> const& DevastatePrints()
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
         * What the two Devastate scenarios share: a level 85 human warrior in Defensive Stance, staged as a Protection
         * warrior (ProtectionPath(): Devastate 20243 is a talent of its fourth tier), his one-hander and shield in his
         * hands, and the Camels' armor taken to 0 by call at each act. Each cast is made by call in the act of a wait,
         * so that nothing runs between the rage set, the hits armed and the cast: him and the Camel held in combat, the
         * cooldown and the global cooldown off (ReadyAgain), plain hits forced for every roll the cast holds (the
         * cast's own, and a Sunder Armor cast at each Camel it reaches rolls its own), and Sword and Board's roll
         * (46953) and Impending Victory's (80129) forced to fail around every Devastate, so that no proc draws and none
         * changes a read (Sword and Board's free Shield Slam and Impending Victory's Victorious change no amount here).
         */
        class WarriorDevastateBase : public WarriorStrikeScenario
        {
        public:
            WarriorDevastateBase(char const* name, int order, char const* ownCategory)
                : WarriorStrikeScenario(name, order, ownCategory) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ProtectionTalents(ProtectionPath());
            }

            // Block (107; taught at creation, listed so that a stage change cannot lose it) and Sunder Armor (7386)
            std::vector<uint32> KitSpells() const override { return { kBlockSpell, kSunderArmor }; }

            void AfterStage(Player& p) override
            {
                m_shield = GiveOneHandAndShield(p);
                m_stance = EnterStance(p, kDefensiveStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his one-hander and shield ") + (m_shield ? "held" : "not both held") +
                           ", Defensive Stance " + (m_stance ? "entered" : "not entered"));
            }

            std::vector<SpellPrint> Prints() const override { return DevastatePrints(); }

            /// The stacks of Sunder Armor's debuff (58567) he holds on `unit`; 0 for none.
            static int64 StacksOf(Unit* unit, Unit const& caster)
            {
                SpellAuraHolder const* holder = unit ? unit->Auras().GetSpellAuraHolder(kSunderDebuff, caster.GetObjectGuid()) : NULL;
                return holder ? int64(holder->GetStackAmount()) : 0;
            }

            /// The armor of `unit` taken to 0 so that any rebuild of it yields 0: SetArmor alone is rebuilt from the base
            /// and total of UNIT_MOD_ARMOR by every armor aura that applies (Creature::UpdateArmor; Sunder Armor's
            /// debuff 58567 is one), so the base and the total are zeroed and the armor rebuilt. True when it reads 0.
            static bool NoArmor(Unit& unit)
            {
                unit.SetModifierValue(UNIT_MOD_ARMOR, BASE_VALUE, 0.0f);
                unit.SetModifierValue(UNIT_MOD_ARMOR, TOTAL_VALUE, 0.0f);
                unit.UpdateArmor();
                unit.SetArmor(0);
                return unit.GetArmor() == 0;
            }

            /// He and `camel` held in combat, its armor taken to 0 and its health made large and full, so that no hit
            /// of the act kills it and none is reduced by its armor.
            static bool Ready(Player& p, Creature& camel)
            {
                HoldInCombat(p, camel);
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                return NoArmor(camel);
            }

            /// A cast of `spell` at `camel` by call: its cooldown and the global cooldown off, 100 rage, plain hits
            /// armed for every roll the cast makes and the two procs of the path that roll on Devastate forced to fail,
            /// the auto-attack its hit starts stopped; the spell the cast started (0 when the spellbook refused it).
            uint32 CastReady(Player& p, uint32 spell, Creature& camel, uint8 count)
            {
                ReadyAgain(p, spell);
                SetRage(p, kRage);
                DropForcedProcs();
                ForceCleanHits(p, kHitSets);
                for (uint32 answer = 0; answer < kProcAnswers; ++answer)
                {
                    ForceProc(p, kSwordAndBoard, false);
                    ForceProc(p, kImpendingVictory, false);
                }
                uint32 const cast = CastAsHandler(&p, spell, &camel, count);
                p.Combat().AttackStop();
                return cast;
            }

            /// `value` as a trace prints a signed change: `+5`, `-5`, `+0`.
            static std::string Signed(int64 value)
            {
                return (value < 0 ? "-" : "+") + std::to_string(value < 0 ? -value : value);
            }

            static constexpr uint32 kBlockSpell = 107;
            static constexpr uint32 kSunderArmor = 7386;
            static constexpr uint32 kSunderDebuff = 58567;          ///< 7386's trigger: aura 101 -4, 3 stacks, 30000 ms
            /// Devastate: effect 0 the weapon percent (150), effect 1 the normalized weapon damage (854).
            static constexpr uint32 kDevastate = 20243;
            static constexpr uint32 kGlyphOfSunderArmor = 58387;
            static constexpr uint32 kGlyphOfDevastate = 58388;      ///< +5 critical chance on Devastate's mask
            static constexpr uint32 kSwordAndBoard = 46953;         ///< rank 3: +15 critical chance on Devastate's mask
            static constexpr uint32 kImpendingVictory = 80129;      ///< rank 2: 50% on a melee ability's hit
            static constexpr uint32 kCamelHealth = 3000000;
            static constexpr uint32 kRage = 1000;
            static constexpr uint32 kHitSets = 6;
            static constexpr uint32 kProcAnswers = 6;            ///< a margin over every draw a cast makes (its end, each Sunder Armor it applies, its hit)
            static constexpr uint32 kPrepMs = 500;
            static constexpr uint32 kGapMs = 2500;
            static constexpr uint32 kPrepStep = 0;
            static constexpr uint32 kDoneDamage = 10000;            ///< the damage the done step is read on

            bool m_shield = false;
            bool m_stance = false;
        };

        /**
         * S1970 `warrior-devastate`: a Protection warrior with a Camel three yards ahead, its armor 0. He casts
         * Devastate four times, each in the act of a wait, at the Camel with 0, 1, 2 and 3 of his Sunder Armor on it
         * (the debuff 58567 taken off, then staged by that many casts of Sunder Armor, 7386, each made ready and its
         * hits forced): each Devastate's logged damage is placed in the band
         * `1.5 x [normalized weapon damage low, high] + 854 x k`, the weapon range read from his own
         * (Player::CalculateMinMaxDamage, normalized, which holds his weapon's total percent) and the 854 and the 150
         * percent typed from the client's data (effect 1 of 20243: 58 scaled, 0.759 x 1125.2274; effect 0: 109 and one
         * a level from 39 to 80), each part taken with his weapon total percent and the done step of his stance (read
         * for 10000 damage as the cast reads it: Defensive Stance holds no damage done, 1.00); the bands of k = 1, 2
         * and 3 do not overlap because his main-hand roll is pinned: the act sets the low end of his base weapon damage
         * to its high end (as S1430 pins its Felguard's), so the range is one number and the bands sit 854 x his total
         * percent x the done step apart, against a slack of a few points (the staged one-hander's own range, 1.5 times
         * it, is wider than 854). The stacks it leaves on the Camel are
         * read after the cast. The Camel's armor base and total are taken to 0 after the Sunder Armor casts (the debuff rebuilds the armor
         * from them, so it stays 0 and is read again after the cast), no
         * mastery is taught, no hit is made on him (no Vengeance and no rage from damage taken) and Sword and Board's
         * and Impending Victory's rolls are forced to fail.
         *
         * `devastate`: `k=<k0>/<k1>/<k2>/<k3>,sunder=<s0>/<s1>/<s2>/<s3>`: the k of each band the damage fell in (0 for
         * none) and the stacks after each cast. OK at `k=1/2/3/3,sunder=1/2/3/3` (the damage counts the Sunder Armor
         * the hit applies, up to the debuff's limit of 3): the master takes the 854 once whatever the stacks,
         * `k=1/1/1/1` with the same stacks (BUG), the head's effect-value row of Devastate counts them and its
         * pre-hit row applies the Sunder Armor first.
         */
        class WarriorDevastate : public WarriorDevastateBase
        {
        public:
            WarriorDevastate() : WarriorDevastateBase("warrior-devastate", 1970, "devastate") {}

        protected:
            std::vector<Step> Steps() const override
            {
                // the four casts are made by call in the acts of steps 1 to 4, so these are waits of a cast's length
                return { Wait(kPrepMs), Wait(kGapMs), Wait(kGapMs), Wait(kGapMs), Wait(kGapMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || k == kPrepStep)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                uint32 const staged = k - 1;
                camel->Auras().RemoveAurasDueToSpell(kSunderDebuff);
                Ready(*p, *camel);
                for (uint32 cast = 0; cast < staged; ++cast)
                {
                    CastReady(*p, kSunderArmor, *camel, uint8(kSunderCastCount + cast));
                }
                bool const noArmor = NoArmor(*camel);
                reads["before"] = StacksOf(camel, *p);
                // his main-hand roll pinned to the top of the weapon's range, so the damage has one value and the bands
                // of k = 1, 2 and 3 cannot overlap (the staged weapon's range times 1.5 is wider than 854)
                p->SetBaseWeaponDamage(BASE_ATTACK, MINDAMAGE, p->GetWeaponDamageRange(BASE_ATTACK, MAXDAMAGE));
                float low = 0.0f;
                float high = 0.0f;
                p->CalculateMinMaxDamage(BASE_ATTACK, true, low, high);
                reads["low"] = int64(uint32(low));
                reads["high"] = int64(uint32(high));
                reads["pct"] = int64(std::llround(p->GetModifierValue(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT) * 1000.0));
                reads["done"] = DoneStepOf(*p, camel);
                reads["cast"] = int64(CastReady(*p, kDevastate, *camel, uint8(k + 1)));
                reads["after"] = StacksOf(camel, *p);
                reads["armorAfter"] = int64(camel->GetArmor());
                m_rec.Note("his Devastate at the Camel (armor " + U(camel->GetArmor()) + " after the cast, " + (noArmor ? "set to 0" : "not 0") +
                           ") with " + std::to_string(reads["before"]) + " of his Sunder Armor staged by " + U(staged) +
                           " casts: cast " + std::to_string(reads["cast"]) + ", main-hand roll pinned, normalized weapon damage " +
                           std::to_string(reads["low"]) + " to " + std::to_string(reads["high"]) + ", his weapon total percent " +
                           std::to_string(reads["pct"]) + " thousandths, the done step of " + U(kDoneDamage) + " damage " +
                           std::to_string(reads["done"]) + ", stacks after " + std::to_string(reads["after"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                std::string counts;
                std::string stacks;
                std::string amounts;
                bool staged = m_shield && m_stance;
                bool wanted = true;
                for (uint32 step = kFirstStep; step < kSteps; ++step)
                {
                    uint32 const before = step - kFirstStep;
                    std::vector<int64> const hits = AmountsIn(step, kDevastate);
                    int64 const amount = hits.empty() ? 0 : hits[0];
                    int64 const count = CountOf(st, step, amount);
                    int64 const after = Kept(st, step, "after");
                    counts += (before ? "/" : "") + std::to_string(count);
                    stacks += (before ? "/" : "") + std::to_string(after);
                    amounts += (before ? "/" : "") + std::to_string(amount);
                    staged = staged && Kept(st, step, "before") == int64(before) && amount > 0 &&
                             Kept(st, step, "cast") == int64(kDevastate) && Kept(st, step, "done") > 0 &&
                             Kept(st, step, "armorAfter") == 0 && CastFailedResult(step, kDevastate) < 0;
                    wanted = wanted && count == int64(std::min<uint32>(before + 1, kStackLimit)) &&
                             after == int64(std::min<uint32>(before + 1, kStackLimit));
                }
                std::string const value = "k=" + counts + ",sunder=" + stacks;
                if (!staged)
                {
                    return value + "(INVALID: his staging " + (m_shield && m_stance ? "held" : "did not hold") +
                           ", the stacks staged or the casts did not hold; logged amounts " + amounts + ")";
                }
                std::string const detail =
                    "Devastate (20243) deals 150% of his normalized weapon damage plus 854 for each of his Sunder Armor on the "
                    "target counting the one it applies, up to 3: its logged damage was " + amounts + " at 0, 1, 2 and 3 stacks "
                    "before it, which fall in the bands of " + counts + " times 854, and it leaves " + stacks + " stacks";
                return value + (wanted ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The k, 1 to 3, whose band holds the logged `amount` of step `step`: `1.5 x [low, high] + 854 x k`, each
            /// part with his weapon total percent, the sum with the done step, the engine's truncations allowed by two
            /// points and half a percent; 0 for none.
            static int64 CountOf(St const& st, uint32 step, int64 amount)
            {
                double const percent = double(Kept(st, step, "pct")) / 1000.0;
                double const done = double(Kept(st, step, "done")) / double(kDoneDamage);
                if (percent <= 0.0 || done <= 0.0)
                {
                    return 0;
                }
                for (int64 k = 1; k <= int64(kStackLimit); ++k)
                {
                    double const flat = double(int64(double(kStackDamage * k) * percent));
                    double const lowest = (flat + double(int64(double(Kept(st, step, "low")) * kWeaponPercent))) * done;
                    double const highest = (flat + double(int64(double(Kept(st, step, "high")) * kWeaponPercent))) * done;
                    if (double(amount) >= lowest * 0.995 - 2.0 && double(amount) <= highest * 1.005 + 2.0)
                    {
                        return k;
                    }
                }
                return 0;
            }

            /// What the done step makes of kDoneDamage for his main hand against `victim`, as the damage of a
            /// melee-class spell takes it (UnitCombat::MeleeDamageBonusDone, entities/unit/UnitCombatDamage.cpp): his
            /// stance's and his auras' done percents; -1 for a spell the store lacks.
            static int64 DoneStepOf(Player& p, Unit* victim)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kDevastate);
                if (!info)
                {
                    return -1;
                }
                return int64(p.Combat().MeleeDamageBonusDone(victim, kDoneDamage, BASE_ATTACK, info, SPELL_DIRECT_DAMAGE));
            }

            static constexpr int64 kStackDamage = 854;              ///< 20243's second effect at level 85 (58 scaled)
            static constexpr double kWeaponPercent = 1.5;           ///< 20243's first effect at level 85 (150)
            static constexpr uint32 kStackLimit = 3;                ///< 58567's stacks
            static constexpr uint32 kSunderCastCount = 40;          ///< the cast count of the first staging cast
            static constexpr uint32 kFirstStep = 1;
            static constexpr uint32 kSteps = 5;
        };

        /**
         * S1971 `warrior-devastate-glyphs`: a Protection warrior with two Camels three yards apart (NearCamels: the
         * second three yards to the side of the first, which is three yards ahead of him), both armor 0, each act with
         * the debuff 58567 off both. Glyph of Sunder Armor (58387) is put on him by call, he its caster:
         *  1. Devastate at Camel 1: the Camels that hold his Sunder Armor afterwards;
         *  2. its debuffs off, Sunder Armor (7386) at Camel 1: the Camels that hold it afterwards;
         *  3. the glyph off him: the critical chance his spell modifiers add to Devastate (Sword and Board rank 3's
         *     15), then with Glyph of Devastate (58388) put on him by call, he its caster: the change (the glyph's 5).
         *
         * `devastateGlyphs`: `devastate=<Camels>,sunder=<Camels>,glyph=<change>,snb=<chance>`, the Camels as their
         * numbers joined by `+` (`1`, `1+2`, `none`). OK at `devastate=1+2,sunder=1+2,glyph=+5,snb=+15`. The master's
         * Devastate does not reach the second Camel, `devastate=1` (BUG); its Sunder Armor with the glyph does, as the
         * engine's melee chain found the unit within 5 yards of the first (S1842's rule, now a script row), and the two
         * critical modifiers are the spells' own data.
         */
        class WarriorDevastateGlyphs : public WarriorDevastateBase
        {
        public:
            WarriorDevastateGlyphs() : WarriorDevastateBase("warrior-devastate-glyphs", 1971, "devastateGlyphs") {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override { return NearCamels(1); }

            std::vector<Step> Steps() const override
            {
                return { Wait(kPrepMs), Wait(kGapMs), Wait(kGapMs), Wait(kGapMs) };
            }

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
                Creature* const side = Get(st.targets[1]);
                if (!side)
                {
                    return;
                }
                if (k == kCritStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kGlyphOfSunderArmor);
                    reads["snb"] = CriticalPoints(*p, kDevastate);
                    PutAura(p, kGlyphOfDevastate, p);
                    reads["with"] = CriticalPoints(*p, kDevastate);
                    p->Auras().RemoveAurasDueToSpell(kGlyphOfDevastate);
                    m_rec.Note("the critical chance his modifiers add to Devastate: " + std::to_string(reads["snb"]) +
                               " without Glyph of Devastate, " + std::to_string(reads["with"]) + " with it");
                    return;
                }
                camel->Auras().RemoveAurasDueToSpell(kSunderDebuff);
                side->Auras().RemoveAurasDueToSpell(kSunderDebuff);
                Ready(*p, *camel);
                HoldInCombat(*p, *side);
                side->SetMaxHealth(kCamelHealth);
                side->SetHealth(kCamelHealth);
                if (k == kDevastateStep)
                {
                    PutAura(p, kGlyphOfSunderArmor, p);
                    m_rec.Note("Glyph of Sunder Armor put on him by call, he its caster: " + HolderOf(p, kGlyphOfSunderArmor));
                }
                uint32 const spell = k == kDevastateStep ? kDevastate : kSunderArmor;
                NoArmor(*camel);
                NoArmor(*side);
                reads["cast"] = int64(CastReady(*p, spell, *camel, uint8(k + 1)));
                reads["a"] = StacksOf(camel, *p);
                reads["b"] = StacksOf(side, *p);
                m_rec.Note("his " + U(spell) + " at Camel 1: cast " + std::to_string(reads["cast"]) + ", his Sunder Armor on Camel 1 " +
                           std::to_string(reads["a"]) + " stack(s), on Camel 2 " + std::to_string(reads["b"]) + ", Camel 2 at " +
                           std::to_string(int64(std::lround(camel->Where().DistanceTo(side->Where()) * 10.0))) +
                           " tenths of a yard from Camel 1");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                std::string const devastate = CamelsWord(Kept(st, kDevastateStep, "a"), Kept(st, kDevastateStep, "b"));
                std::string const sunder = CamelsWord(Kept(st, kSunderStep, "a"), Kept(st, kSunderStep, "b"));
                int64 const snb = Kept(st, kCritStep, "snb");
                int64 const glyph = Kept(st, kCritStep, "with") - snb;
                std::string const value = "devastate=" + devastate + ",sunder=" + sunder + ",glyph=" + Signed(glyph) +
                                          ",snb=" + Signed(snb);
                bool const staged = m_shield && m_stance && Kept(st, kDevastateStep, "cast") == int64(kDevastate) &&
                                    Kept(st, kSunderStep, "cast") == int64(kSunderArmor) &&
                                    CastFailedResult(kDevastateStep, kDevastate) < 0 &&
                                    CastFailedResult(kSunderStep, kSunderArmor) < 0 && Kept(st, kCritStep, "snb") >= 0;
                if (!staged)
                {
                    return value + "(INVALID: his staging " + (m_shield && m_stance ? "held" : "did not hold") +
                           ", or a cast was refused or not made)";
                }
                bool const ok = devastate == "1+2" && sunder == "1+2" && glyph == kGlyphChance && snb == kSwordAndBoardChance;
                std::string const detail =
                    "with Glyph of Sunder Armor (58387) Devastate (20243) and Sunder Armor (7386) each put his Sunder Armor "
                    "(58567) on a second enemy within 5 yards of the target; the critical chance Devastate holds is Sword and "
                    "Board rank 3's 15 and Glyph of Devastate (58388) adds 5";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The Camels, by their numbers, that hold stacks of his debuff: `1`, `2`, `1+2`, `none`.
            static std::string CamelsWord(int64 first, int64 second)
            {
                std::string word;
                if (first > 0)
                {
                    word = "1";
                }
                if (second > 0)
                {
                    word += (word.empty() ? "" : "+") + std::string("2");
                }
                return word.empty() ? "none" : word;
            }

            /// The critical chance his spell modifiers add to `spell`, as UnitCombat::IsSpellCrit takes them, rounded;
            /// -1 when he has no modifiers.
            static int64 CriticalPoints(Unit& unit, uint32 spell)
            {
                float value = 0.0f;
                SpellModMgr* mods = unit.GetSpellMods();
                if (!mods)
                {
                    return -1;
                }
                mods->ApplySpellMod(spell, SPELLMOD_CRITICAL_CHANCE, value);
                return int64(std::lround(value));
            }

            static constexpr int64 kGlyphChance = 5;                ///< 58388 effect 0
            static constexpr int64 kSwordAndBoardChance = 15;       ///< 46953 effect 1
            static constexpr uint32 kDevastateStep = 1;
            static constexpr uint32 kSunderStep = 2;
            static constexpr uint32 kCritStep = 3;
            static constexpr uint32 kSteps = 4;
        };
    }

    void RegisterWarriorDevastateScenarios(Runner& r)
    {
        r.Register(new WarriorDevastate());
        r.Register(new WarriorDevastateGlyphs());
    }
}
