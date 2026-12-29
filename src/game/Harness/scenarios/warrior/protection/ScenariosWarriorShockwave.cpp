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
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <cmath>
#include <cstdio>
#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorShockwave.cpp
 * @brief The scenario of Shockwave (1973): a 90 degree cone, 75 percent of his attack power, a 4 s stun and a 20 s
 * cooldown.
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
        std::vector<SpellPrint> const& ShockwavePrints()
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
         * S1973 `warrior-shockwave`: a level 85 human warrior in Defensive Stance, staged as a Protection warrior
         * (ProtectionPath(): Shockwave 46968 is the talent at the end of its path), his one-hander and shield in his
         * hands, four Camels of level 85 with their armor taken to 0 by call, and no hit taken. The Camels stand four
         * yards from him at angles off his facing, put there in step 0 (Unit::NearTeleportTo) and read back in each act
         * from where they stand: straight ahead (0 degrees), 40 degrees to his right, 80 degrees to his left and behind
         * him (180). He is turned at the first Camel by SetInFront before each act (never a spline), so the angles are
         * those of his facing at the cast. He casts Shockwave twice, each cast made by call in the act of a wait: his
         * rage set to the cost (46968's power cost, 150 tenths: 15 rage), him and the first Camel held in combat, the
         * cooldown off (ReadyAgain: its category 1201 too), a plain hit armed for each of the four rolls
         * (ForceCleanHits), every Camel's health full and every stun of the first cast taken off before the second.
         * 2000 more attack power is added before the first cast as an item's stat adds it, 3000 more before the
         * second, and the second is cast with the Glyph of Shockwave (63325) put on him by call:
         *  - the cone: the Camels the first cast hit (a stun on it, or health lost by the read): the data names a cone
         *    of 90 degrees for the spell (SpellTargetRestrictions field 1), so the one 40 degrees to his side is hit
         *    (inside the 45 degrees either side of his facing) and the ones 80 degrees off and behind him are not;
         *  - the damage: the first Camel's health lost over his attack power, over the done step of his stance (what
         *    the engine's melee damage bonus makes of 10000, read at each act: Defensive Stance's passive 7376 holds a
         *    damage taken and a threat effect and none of damage done, so 1.00), is the text's 0.75 (the third
         *    effect's 75 over a hundred: ${$m3/100*$AP}) at both attack powers, whatever armor and rating do (the
         *    armor is 0, no mastery is taught, no crit is forced);
         *  - the stun: the holder of 46968 on the first Camel after the first cast, its duration, 4000 ms (the first
         *    effect, a stun of mechanic 12);
         *  - the cooldown: the cast stores its own entry for 20000 ms (the category's recovery, 1201), and 17000 ms
         *    with the glyph (its cooldown modifier of -3000 ms), each read from the stored entry against the clock
         *    read before and after the cast.
         * No hit is made on him: no Vengeance (WR28) and no rage from damage taken (WR27) enter the reads.
         *
         * `shockwave`: `hit=<the Camels the first cast hit, by their angle (ahead, 40, 80, behind) joined by +>,
         * share=<the first Camel's damage over attack power, per cast>,stun=<ms>,cd=<stored ms>/<with the glyph>`. OK
         * at `hit=ahead+40,share=0.75,stun=4000,cd=20000/17000` on the head: the engine fills the area around him and
         * keeps the units inside the 90 degrees the spell's data names (the cone, scenario 1973's BUG on the master:
         * `hit=ahead`, where the fill keeps 30 degrees whatever the data names), and the class script puts the 75
         * percent in the school damage effect's value (warrior/protection/Shockwave.cpp; the master adds it in the
         * effect's own arm, the same amount). The shares are judged within 1% of 0.75, the amounts are printed in the
         * notes.
         */
        class WarriorShockwave : public WarriorStrikeScenario
        {
        public:
            WarriorShockwave() : WarriorStrikeScenario("warrior-shockwave", 1973, "shockwave") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ProtectionTalents(ProtectionPath());
            }

            // Block (107; taught at creation, listed so that a stage change cannot lose it)
            std::vector<uint32> KitSpells() const override { return { kBlockSpell }; }

            // the Camels are put at their angles in step 0 (these are the places they spawn at)
            std::vector<std::pair<float, float> > ExtraTargets() const override { return NearCamels(kCamels - 1); }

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
                // the Camels are placed in step 0; the two casts are made by call in the acts of steps 1 and 2
                return { Wait(kPrepMs), Wait(kCastGapMs), Wait(kCastGapMs) };
            }

            std::vector<SpellPrint> Prints() const override { return ShockwavePrints(); }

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
                    if (k != kPlaceStep)
                    {
                        for (uint32 i = 0; i < kCamels; ++i)
                        {
                            Creature* const unit = Get(st.targets[i]);
                            int64 const before = Kept(st, k, KeyOf("hp", i).c_str());
                            reads[KeyOf("lost", i)] = (unit && before >= 0) ? before - int64(unit->GetHealth()) : -1;
                        }
                        m_rec.Note("step " + U(k) + ": health lost by the Camels " + LostText(st, k));
                    }
                    return;
                }
                if (k == kPlaceStep)
                {
                    Place(st, *p);
                    return;
                }
                if (k == kFirstStep)
                {
                    AddAttackPower(*p, kFirstAttackPower);
                }
                else
                {
                    AddAttackPower(*p, kMoreAttackPower);
                    // the first cast's stun comes off every Camel by call; the glyph is put on him by call
                    for (uint32 i = 0; i < kCamels; ++i)
                    {
                        if (Creature* const unit = Get(st.targets[i]))
                        {
                            unit->Auras().RemoveAurasDueToSpell(kShockwave);
                        }
                    }
                    PutAura(p, kGlyph, p);
                    reads["glyph"] = Holds(p, kGlyph);
                }
                // he is turned at the first Camel at once (SetInFront: no spline), then the angles are read back
                p->SetInFront(camel);
                for (uint32 i = 0; i < kCamels; ++i)
                {
                    Creature* const unit = Get(st.targets[i]);
                    if (!unit)
                    {
                        continue;
                    }
                    reads[KeyOf("angle", i)] = AngleOf(*p, *unit);
                    reads[KeyOf("yards", i)] = YardsOf(*p, *unit);
                    unit->SetHealth(unit->GetMaxHealth());
                    reads[KeyOf("hp", i)] = int64(unit->GetHealth());
                }
                bool const noArmor = NoArmor(*camel);
                // in one act, so that no regeneration or decay tick runs between the set and the spend: held in combat,
                // the cooldown off, the rage at the cost, a plain hit armed for each roll, the clock read around it
                HoldInCombat(*p, *camel);
                ReadyAgain(*p, kShockwave);
                SetRage(*p, kCostRage);
                ForceCleanHits(*p, kCamels);
                int64 const before = WorldClock::NowUnixMs();
                reads["cast"] = int64(CastAsHandler(p, kShockwave, camel, uint8(k + 1)));
                int64 const after = WorldClock::NowUnixMs();
                DropForced();
                p->Combat().AttackStop();
                SpellAuraHolder const* stun = camel->Auras().GetSpellAuraHolder(kShockwave);
                reads["stunMs"] = stun ? int64(stun->GetAuraMaxDuration()) : -1;
                for (uint32 i = 0; i < kCamels; ++i)
                {
                    reads[KeyOf("stun", i)] = Holds(Get(st.targets[i]), kShockwave);
                }
                reads["rage"] = int64(kCostRage) - int64(p->GetPower(POWER_RAGE));
                reads["cooldownMs"] = StoredCooldownMs(*p, kShockwave, before, after,
                                                       k == kFirstStep ? kCooldownSeconds : kGlyphCooldownSeconds);
                reads["ap"] = AttackPowerOf(*p);
                reads["done"] = DoneStepOf(*p, camel);
                m_rec.Note("his Shockwave (armor of the first Camel " + U(camel->GetArmor()) + ", taken to 0: " +
                           (noArmor ? "yes" : "no") + "): cast " + std::to_string(reads["cast"]) + ", attack power " +
                           std::to_string(reads["ap"]) + ", the done step of " + U(kDoneDamage) + " damage " +
                           std::to_string(reads["done"]) + ", rage spent " + std::to_string(reads["rage"]) + ", stun " +
                           std::to_string(reads["stunMs"]) + " ms, cooldown stored " +
                           std::to_string(reads["cooldownMs"]) + " ms; the Camels' angles off his facing (degrees, " +
                           "left positive) " + AnglesText(st, k) + ", their stuns " + StunsText(st, k));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                int64 const apFirst = Kept(st, kFirstStep, "ap");
                int64 const apSecond = Kept(st, kSecondStep, "ap");
                int64 const doneFirst = Kept(st, kFirstStep, "done");
                int64 const doneSecond = Kept(st, kSecondStep, "done");
                double const stanceFirst = double(doneFirst) / double(kDoneDamage);
                double const stanceSecond = double(doneSecond) / double(kDoneDamage);
                double const shareFirst = apFirst > 0 && stanceFirst > 0.0
                    ? double(Kept(st, kFirstStep, "lost0")) / (double(apFirst) * stanceFirst) : 0.0;
                double const shareSecond = apSecond > 0 && stanceSecond > 0.0
                    ? double(Kept(st, kSecondStep, "lost0")) / (double(apSecond) * stanceSecond) : 0.0;
                int64 const stun = Kept(st, kFirstStep, "stunMs");
                int64 const cooldown = Kept(st, kFirstStep, "cooldownMs");
                int64 const glyphCooldown = Kept(st, kSecondStep, "cooldownMs");
                std::string hit;
                for (uint32 i = 0; i < kCamels; ++i)
                {
                    if (Hit(st, kFirstStep, i))
                    {
                        hit += (hit.empty() ? "" : "+") + std::string(kNames[i]);
                    }
                }
                std::string const first = HundredthsText(shareFirst);
                std::string const second = HundredthsText(shareSecond);
                std::string const value = "hit=" + (hit.empty() ? std::string("none") : hit) + ",share=" + first +
                                          (first == second ? std::string() : "/" + second) +
                                          ",stun=" + std::to_string(stun) + ",cd=" + std::to_string(cooldown) + "/" +
                                          std::to_string(glyphCooldown);
                bool placed = true;
                for (uint32 step : { kFirstStep, kSecondStep })
                {
                    for (uint32 i = 0; i < kCamels; ++i)
                    {
                        placed = placed && Within(Kept(st, step, KeyOf("angle", i).c_str()), kAngles[i], 1) &&
                                 Within(Kept(st, step, KeyOf("yards", i).c_str()), kYards, 1);
                    }
                }
                bool const staged = m_shield && m_stance && placed && doneFirst == int64(kDoneDamage) &&
                                    doneSecond == int64(kDoneDamage) && apFirst > 0 && apSecond > apFirst &&
                                    Kept(st, kSecondStep, "glyph") == 1 &&
                                    Kept(st, kFirstStep, "cast") == int64(kShockwave) &&
                                    Kept(st, kSecondStep, "cast") == int64(kShockwave) &&
                                    CastFailedResult(kFirstStep, kShockwave) < 0 &&
                                    CastFailedResult(kSecondStep, kShockwave) < 0;
                if (!staged)
                {
                    return value + "(INVALID: his staging " + (m_shield && m_stance ? "held" : "did not hold") +
                           ", the Camels " + (placed ? "stood" : "did not stand") + " at their angles and four yards, the done steps " +
                           std::to_string(doneFirst) + "/" + std::to_string(doneSecond) + " of " + U(kDoneDamage) +
                           ", the casts' refusals " + RefusalName(CastFailedResult(kFirstStep, kShockwave)) + "/" +
                           RefusalName(CastFailedResult(kSecondStep, kShockwave)) + ")";
                }
                bool const ok = hit == "ahead+40" && Kept(st, kFirstStep, "lost0") > 0 &&
                                Kept(st, kSecondStep, "lost0") > 0 && NearTo(shareFirst, kShare, 1.0, 0.0) &&
                                NearTo(shareSecond, kShare, 1.0, 0.0) && stun == kStunMs &&
                                cooldown == kCooldownSeconds * 1000 && glyphCooldown == kGlyphCooldownSeconds * 1000;
                std::string const detail =
                    "Shockwave (46968) hits the enemies in the 90 degree cone its client data names (the one 40 degrees "
                    "to his side as well as the one ahead, neither the one 80 degrees off nor the one behind him) for 75% "
                    "of his attack power as the client's text reads, times his stance's done step (1.00 in Defensive "
                    "Stance): " + std::to_string(Kept(st, kFirstStep, "lost0")) + " at attack power " + std::to_string(apFirst) +
                    " and " + std::to_string(Kept(st, kSecondStep, "lost0")) + " at " + std::to_string(apSecond) +
                    "; the first Camel is stunned for 4 s and the cast stores the 20 s cooldown, 17 s with the Glyph of "
                    "Shockwave";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kPlaceStep, kFirstStep, kSecondStep,
                kSteps
            };

            /// The distance of `unit` from him on the ground, in whole yards.
            static int64 YardsOf(Player& p, Unit& unit)
            {
                double const dx = double(unit.Where().X()) - double(p.Where().X());
                double const dy = double(unit.Where().Y()) - double(p.Where().Y());
                return int64(std::lround(std::sqrt(dx * dx + dy * dy)));
            }

            /// Whether `value` is within `slack` of `want`.
            static bool Within(int64 value, int64 want, int64 slack)
            {
                return value >= want - slack && value <= want + slack;
            }

            /// The reads' key of Camel `index` under `name`.
            static std::string KeyOf(char const* name, uint32 index) { return std::string(name) + std::to_string(index); }

            /// The Camels put at their angles off his facing at four yards (step 0): the facing is his own at the
            /// stage, so each stands at `kYards` yards along the facing turned by its angle.
            void Place(St const& st, Player& p)
            {
                float const facing = p.Where().Facing();
                for (uint32 i = 0; i < kCamels; ++i)
                {
                    Creature* const unit = Get(st.targets[i]);
                    if (!unit)
                    {
                        continue;
                    }
                    float const turn = facing + float(kAngles[i]) * kRadiansPerDegree;
                    float const x = p.Where().X() + float(kYards) * std::cos(turn);
                    float const y = p.Where().Y() + float(kYards) * std::sin(turn);
                    unit->NearTeleportTo(x, y, Ground(x, y, P0.z), turn + 3.14159f);
                    NoArmor(*unit);
                }
                m_rec.Note("the Camels put at " + U(uint32(kYards)) + " yards from him, at angles 0, -40, 80 and 180 degrees off "
                           "his facing (left positive)");
            }

            /// The angle of `unit` off his facing, in whole degrees in (-180, 180], left positive: what his own
            /// position, facing and the Camel's position say (the same bearing the in-front test reckons).
            static int64 AngleOf(Player& p, Unit& unit)
            {
                double const dx = double(unit.Where().X()) - double(p.Where().X());
                double const dy = double(unit.Where().Y()) - double(p.Where().Y());
                double angle = std::atan2(dy, dx) - double(p.Where().Facing());
                while (angle > 3.14159265358979)
                {
                    angle -= 6.28318530717959;
                }
                while (angle <= -3.14159265358979)
                {
                    angle += 6.28318530717959;
                }
                int64 const degrees = int64(std::lround(angle * 180.0 / 3.14159265358979));
                return degrees == -180 ? 180 : degrees;
            }

            /// Whether the cast of step k hit Camel `index`: its stun holder at the act, or health lost by the read.
            static bool Hit(St const& st, uint32 k, uint32 index)
            {
                return Kept(st, k, KeyOf("stun", index).c_str()) == 1 || Kept(st, k, KeyOf("lost", index).c_str()) > 0;
            }

            /// The angles of the four Camels at step k, joined by /.
            static std::string AnglesText(St const& st, uint32 k)
            {
                std::string text;
                for (uint32 i = 0; i < kCamels; ++i)
                {
                    text += (i ? "/" : "") + std::to_string(Kept(st, k, KeyOf("angle", i).c_str()));
                }
                return text;
            }

            /// The stun holders of the four Camels at step k, joined by /.
            static std::string StunsText(St const& st, uint32 k)
            {
                std::string text;
                for (uint32 i = 0; i < kCamels; ++i)
                {
                    text += (i ? "/" : "") + std::to_string(Kept(st, k, KeyOf("stun", i).c_str()));
                }
                return text;
            }

            /// The health lost by the four Camels at step k, joined by /.
            static std::string LostText(St const& st, uint32 k)
            {
                std::string text;
                for (uint32 i = 0; i < kCamels; ++i)
                {
                    text += (i ? "/" : "") + std::to_string(Kept(st, k, KeyOf("lost", i).c_str()));
                }
                return text;
            }

            /// The cooldown of `spell` in milliseconds, from the stored entry's end (the spell store keeps it on the
            /// wall clock) and the clock read before and after the cast, which takes no second: `wantSeconds` seconds
            /// when the whole cooldown fits both, else the longer of the two; -1 for none. No wall-clock value is kept
            /// or printed.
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

            /// What the done step makes of kDoneDamage for his main hand against `victim`, as the damage of a
            /// melee-class spell takes it (UnitCombat::MeleeDamageBonusDone, entities/unit/UnitCombatDamage.cpp): his
            /// stance's and his auras' done percents, which the hit then takes as the cast reckons it; -1 for a spell
            /// the store lacks.
            static int64 DoneStepOf(Player& p, Unit* victim)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kShockwave);
                if (!info)
                {
                    return -1;
                }
                return int64(p.Combat().MeleeDamageBonusDone(victim, kDoneDamage, BASE_ATTACK, info, SPELL_DIRECT_DAMAGE));
            }

            /// `value` to the hundredth, as a line prints a share.
            static std::string HundredthsText(double value)
            {
                char text[32];
                snprintf(text, sizeof(text), "%.2f", value);
                return text;
            }

            static constexpr uint32 kBlockSpell = 107;
            /// effect 0 a stun (4000 ms), 1 school damage, 2 a dummy of 75
            static constexpr uint32 kShockwave = 46968;
            static constexpr uint32 kGlyph = 63325;                 ///< Glyph of Shockwave: -3000 ms of the cooldown
            static constexpr int64 kCostRage = 150;                 ///< 46968's power cost in tenths: 15 rage
            static constexpr int64 kCooldownSeconds = 20;           ///< its category's recovery (1201), 20000 ms
            static constexpr int64 kGlyphCooldownSeconds = 17;      ///< with the glyph's -3000 ms
            static constexpr int64 kStunMs = 4000;                  ///< 46968's duration
            static constexpr double kShare = 0.75;                  ///< the third effect's 75 over a hundred
            static constexpr uint32 kDoneDamage = 10000;            ///< the damage the done step is read on
            static constexpr int32 kFirstAttackPower = 2000;
            static constexpr int32 kMoreAttackPower = 3000;
            static constexpr uint32 kPrepMs = 500;
            static constexpr uint32 kCastGapMs = 2500;
            static constexpr uint32 kCamels = 4;
            static constexpr int64 kYards = 4;                      ///< each Camel's distance from him
            static constexpr float kRadiansPerDegree = 3.14159265f / 180.0f;
            /// the angles of the Camels off his facing, left positive: ahead, 40 to his right, 80 to his left, behind
            static constexpr int64 kAngles[kCamels] = { 0, -40, 80, 180 };
            static constexpr char const* kNames[kCamels] = { "ahead", "40", "80", "behind" };

            bool m_shield = false;
            bool m_stance = false;
        };
    }

    void RegisterWarriorShockwaveScenarios(Runner& r)
    {
        r.Register(new WarriorShockwave());
    }
}
