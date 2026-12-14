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

#include "scenarios/warrior/WarriorScenarioHelpers.h"
#include "DBCStores.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorArmsKit.cpp
 * @brief The scenarios of the Arms talents the data carries (1882) and of Heroic Throw, Intercept and the Charge glyphs
 * (1884).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Arms staging puts on him (Mortal Strike 12294, Anger Management 12296,
        /// Two-Handed
        /// Weapon Specialization 12712, Strikes of Opportunity 76838), of the staged talents (War Academy rank 3 84572,
        /// Field
        /// Dressing rank 2 84580, Blitz rank 2 80977, Deep Wounds rank 3 12867 and its trigger 12868, Drums of War rank
        /// 2 12963,
        /// Impale rank 2 16494, Taste for Blood rank 3 56638 and its window 60503, Improved Hamstring rank 2 12668 and
        /// its root
        /// 23694) and of Hamstring (1715), as prints.py writes them from the client data; the base prints come from
        /// WarriorPrints.
        std::vector<SpellPrint> const& ArmsKitPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 12294: 72 fields, fnv eec36ce5
{ 12294, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectBasePoints", 94 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 80 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 12296: 49 fields, fnv 619c298e
{ 12296, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 85 }, { "eff0.EffectBasePoints", 17 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 213 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12712: 26 fields, fnv c15687bd
{ 12712, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76838: 49 fields, fnv d9a90c41
{ 76838, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1074580685 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68988035072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 220 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84572: 26 fields, fnv a0631a91
{ 84572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35459285647360 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84580: 72 fields, fnv 7ce72c5f
{ 84580, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 80977: 49 fields, fnv 9d454427
{ 80977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12867: 26 fields, fnv c3b1a970
{ 12867, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12868 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12868: 26 fields, fnv 486cb2c3
{ 12868, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12963: 26 fields, fnv 8ccb7c48
{ 12963, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 917512 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16494: 26 fields, fnv aed8c88b
{ 16494, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 35651588 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56638: 49 fields, fnv 099a660e
{ 56638, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.EffectTriggerSpell", 60503 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 60503: 26 fields, fnv c745316f
{ 60503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12668: 49 fields, fnv 4a03e08a
{ 12668, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 23694 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -500 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 21 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 23694: 26 fields, fnv d54f866c
{ 23694, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1715: 26 fields, fnv 5ca4e43e
{ 1715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 7384: 49 fields, fnv 3d0de64e
{ 7384, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1062467535 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1160: 26 fields, fnv 96423def
{ 1160, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1161: 26 fields, fnv 5d6f7676
{ 1161, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 11 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 6552: 26 fields, fnv 4daf6710
{ 6552, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5246: 72 fields, fnv a314866f
{ 5246, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 20511 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 7 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 14 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 31 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 14 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.ImplicitTarget_1", 15 }, { "eff2.EffectIndex", 2 } } },
// 12295: 26 fields, fnv bec7db34
{ 12295, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2199023255552 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12678: 26 fields, fnv 70ec9969
{ 12678, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20511: 26 fields, fnv 67da24d9
{ 20511, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The fingerprints of Heroic Strike (78), Heroic Throw (57755), Intercept's stun (20253), Glyph of Intercept
        /// (94372), the
        /// glyphs of Long Charge (58097) and Rapid Charge (58355) and Charge (100), as prints.py writes them from the
        /// client data;
        /// the base prints come from WarriorPrints.
        std::vector<SpellPrint> const& ArmsQueuePrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 57755: 26 fields, fnv 0f6d1699
{ 57755, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20253: 49 fields, fnv 783ac60a
{ 20253, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 94372: 26 fields, fnv d44fc684
{ 94372, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags2", 4 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58097: 26 fields, fnv 1e9490d7
{ 58097, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 16777217 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58355: 49 fields, fnv c721035a
{ 58355, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 100: 49 fields, fnv e3496402
{ 100, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 36 }, { "eff1.EffectRadiusIndex_1", 36 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 20252: 49 fields, fnv 473bb6be
{ 20252, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 20253 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1882 `warrior-arms-kit`: a level 85 human warrior in Battle Stance, staged by eight Arms talents (War
         * Academy rank 3,
         * Field Dressing rank 2 and Blitz rank 2 are tier 0's seven points; Deep Wounds rank 3 and Drums of War rank 2
         * tier 1's
         * five; Impale rank 2, Taste for Blood rank 3 and Improved Hamstring rank 2 tier 2's), and a Camel. One step
         * reads each
         * talent's effect by call, with the talent and, where it can be taken off, without it:
         *  - Field Dressing (84580, effect 0, aura 118): his strongest healing-taken bonus, 6 with it, 0 without;
         *  - Drums of War (12963, effect 0, the cost of Demoralizing Shout 1160 and Challenging Shout 1161 cut by 100
         *    percent):
         *    the cost modifier on 100 is 0 with it and 100 without;
         *  - Impale (16494, effect 0, +20 percent critical strike damage of Mortal Strike 12294): the modifier on 1000
         *    is 1200
         *    with it, 1000 without (a crit of the spell does 2.2 times a hit, 2.0 without);
         *  - Taste for Blood (56638, effect 1, +60 critical strike chance of Overpower 7384): the modifier on 0 is 60;
         *  - Improved Hamstring (12668, effect 1, -500 ms of Hamstring's global cooldown): the modifier on 1500 is 1000
         *    with it,
         *    1500 without;
         *  - Two-Handed Weapon Specialization (12712, 12 percent of the physical damage done with a two-hander): his
         *    main-hand
         *    total damage multiplier with a two-hander over the one with a one-hander and a shield, in thousandths;
         *  - the primary tree's spells taught with the first talent: Mortal Strike, Anger Management, Two-Handed Weapon
         *    Specialization and Strikes of Opportunity known, and Anger Management's holder (12296) on him.
         * Read by call through the engine's own steps as well: a heal of 10000 on him (Flash Heal, he its healer)
         * through
         * Unit::SpellHealingBonusTaken (10600 with Field Dressing, 10000 without) and a crit of 10000 of Mortal Strike
         * through
         * Unit::SpellCriticalDamageBonus (22000 with Impale, 20000 without: 2.2 times a hit, 2.0 without). Last, the
         * reset of his
         * talents (Player::resetTalents, no cost): the primary tree's four spells are gone after it. Victory Rush's
         * modifier on
         * 1000 with Field Dressing (34428, printed in the detail text, not judged). Tactical Mastery (T1-1) and Anger
         * Management's rage (S-6) are read by scenarios 1810 and 1804.
         *
         * `armsKit`: `fieldDressing=<with>/<without>,drums=<1160 with>/<without>,<1161
         * with>/<without>,impale=<with>/<without>,
         * tasteForBlood=<mod>,hamstringGcd=<with>/<without>,twoHander=<thousandths>,taught=<count of 4>/<holder 1 or
         * 0>,reset=<taught before>/<after>`. OK at
         * `fieldDressing=6/0,drums=0/100,0/100,impale=1200/1000,tasteForBlood=60,hamstringGcd=1000/1500,twoHander=1120,taught=4/1,reset=4/0`
         * on both trees: the data's modifiers are the same on both and no class script reads them.
         */
        class WarriorArmsKit : public WarriorStrikeScenario
        {
        public:
            WarriorArmsKit() : WarriorStrikeScenario("warrior-arms-kit", 1882, "armsKit") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ArmsTalents({ kWarAcademyRank3, kFieldDressingRank2, kBlitzRank2, kDeepWoundsRank3, kDrumsOfWarRank2,
                                     kImpaleRank2, kTasteForBloodRank3, kImprovedHamstringRank2 });
            }

            std::vector<uint32> KitSpells() const override { return { kHamstring }; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override { return { Wait(500), Wait(1000) }; }

            std::vector<SpellPrint> Prints() const override { return ArmsKitPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (k != 1 || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["fd0"] = p->GetMaxPositiveAuraModifier(SPELL_AURA_MOD_HEALING_PCT);
                reads["drums1160"] = Mod(*p, 1160, SPELLMOD_COST, 100);
                reads["drums1161"] = Mod(*p, 1161, SPELLMOD_COST, 100);
                reads["impale0"] = Mod(*p, kMortalStrike, SPELLMOD_CRIT_DAMAGE_BONUS, 1000);
                reads["tfb"] = ModFloat(*p, kOverpower, SPELLMOD_CRITICAL_CHANCE, 0.0f);
                reads["gcd0"] = Mod(*p, kHamstring, SPELLMOD_GLOBAL_COOLDOWN, 1500);
                reads["taught"] = (p->HasSpell(12294) ? 1 : 0) + (p->HasSpell(12296) ? 1 : 0) + (p->HasSpell(12712) ? 1 : 0) +
                                  (p->HasSpell(76838) ? 1 : 0);
                reads["anger"] = Holds(p, 12296);
                // the events, by call through the engine's own steps: a heal of 10000 on him (healing taken), and a
                // crit of 10000
                // of Mortal Strike through the critical-bonus function
                reads["healFd0"] = HealTaken(*p, 10000);
                reads["crit0"] = CritOf(*p, camel, 10000);
                reads["vr0"] = Mod(*p, kVictoryRush, SPELLMOD_DAMAGE, 1000);

                // the same reads with the four talents taken off him by call
                p->RemoveAurasDueToSpell(kFieldDressingRank2);
                p->RemoveAurasDueToSpell(kDrumsOfWarRank2);
                p->RemoveAurasDueToSpell(kImpaleRank2);
                p->RemoveAurasDueToSpell(kImprovedHamstringRank2);
                reads["fd1"] = p->GetMaxPositiveAuraModifier(SPELL_AURA_MOD_HEALING_PCT);
                reads["drums1160w"] = Mod(*p, 1160, SPELLMOD_COST, 100);
                reads["drums1161w"] = Mod(*p, 1161, SPELLMOD_COST, 100);
                reads["impale1"] = Mod(*p, kMortalStrike, SPELLMOD_CRIT_DAMAGE_BONUS, 1000);
                reads["gcd1"] = Mod(*p, kHamstring, SPELLMOD_GLOBAL_COOLDOWN, 1500);
                reads["healFd1"] = HealTaken(*p, 10000);
                reads["crit1"] = CritOf(*p, camel, 10000);
                reads["vr1"] = Mod(*p, kVictoryRush, SPELLMOD_DAMAGE, 1000);

                // the two-hander, then the one-hander with the shield, in the multiplier of his main hand's damage
                bool const two = GiveTwoHander(*p) != NULL;
                double const twoHander = p->GetModifierValue(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT);
                bool const one = GiveOneHandAndShield(*p);
                double const oneHander = p->GetModifierValue(UNIT_MOD_DAMAGE_MAINHAND, TOTAL_PCT);
                reads["gear"] = two && one ? 1 : 0;
                reads["twoHander"] = oneHander > 0.0 ? int64(std::lround(twoHander / oneHander * 1000.0)) : -1;
                m_rec.Note("main hand total damage multiplier: two-hander " + Thousandths(twoHander) + ", one-hander with a shield " +
                           Thousandths(oneHander) + " (thousandths)");

                // last: the reset of his talents takes the primary tree's spells off him (it only removes spells and
                // clears the
                // primary tree on this path, and a recorded run calls it: scenario 1751)
                reads["resetRan"] = p->resetTalents(true) ? 1 : 0;
                reads["taughtAfter"] = (p->HasSpell(12294) ? 1 : 0) + (p->HasSpell(12296) ? 1 : 0) + (p->HasSpell(12712) ? 1 : 0) +
                                       (p->HasSpell(76838) ? 1 : 0);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                auto read = [&st](char const* name) { return Kept(st, 1, name); };
                std::string const value =
                    "fieldDressing=" + std::to_string(read("fd0")) + "/" + std::to_string(read("fd1")) +
                    ",drums=" + std::to_string(read("drums1160")) + "/" + std::to_string(read("drums1160w")) + "," +
                    std::to_string(read("drums1161")) + "/" + std::to_string(read("drums1161w")) +
                    ",impale=" + std::to_string(read("impale0")) + "/" + std::to_string(read("impale1")) +
                    ",tasteForBlood=" + std::to_string(read("tfb")) +
                    ",hamstringGcd=" + std::to_string(read("gcd0")) + "/" + std::to_string(read("gcd1")) +
                    ",twoHander=" + std::to_string(read("twoHander")) +
                    ",taught=" + std::to_string(read("taught")) + "/" + std::to_string(read("anger")) +
                    ",reset=" + std::to_string(read("taught")) + "/" + std::to_string(read("taughtAfter"));
                bool const ok = read("fd0") == 6 && read("fd1") == 0 && read("drums1160") == 0 && read("drums1160w") == 100 &&
                                read("drums1161") == 0 && read("drums1161w") == 100 && read("impale0") == 1200 &&
                                read("impale1") == 1000 && read("tfb") == 60 && read("gcd0") == 1000 && read("gcd1") == 1500 &&
                                read("gear") == 1 && read("twoHander") >= 1115 && read("twoHander") <= 1125 && read("taught") == 4 &&
                                read("anger") == 1 && read("resetRan") == 1 && read("taughtAfter") == 0 &&
                                Near(read("healFd0"), 10600) && Near(read("healFd1"), 10000) && Near(read("crit0"), 22000) &&
                                Near(read("crit1"), 20000);
                std::string const detail =
                    "the talents' modifiers read as the data holds them: Field Dressing 6, Drums of War's free shouts, Impale's 20 "
                    "percent, Taste for Blood's 60 on Overpower, Improved Hamstring's 1000 ms global cooldown, a 12 percent "
                    "two-hander, and the primary tree's four spells, gone with the reset; by call a heal of 10000 on him heals " +
                    std::to_string(read("healFd0")) + " with Field Dressing and " + std::to_string(read("healFd1")) +
                    " without, a crit of 10000 of Mortal Strike does " + std::to_string(read("crit0")) + " with Impale and " +
                    std::to_string(read("crit1")) + " without; Victory Rush's modifier on 1000 with Field Dressing is " +
                    std::to_string(read("vr0")) + " and " + std::to_string(read("vr1")) + " without (printed, not judged)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHamstring = 1715;
            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kOverpower = 7384;
            static constexpr uint32 kWarAcademyRank3 = 84572;
            static constexpr uint32 kFieldDressingRank2 = 84580;
            static constexpr uint32 kBlitzRank2 = 80977;
            static constexpr uint32 kDeepWoundsRank3 = 12867;
            static constexpr uint32 kDrumsOfWarRank2 = 12963;
            static constexpr uint32 kImpaleRank2 = 16494;
            static constexpr uint32 kTasteForBloodRank3 = 56638;
            static constexpr uint32 kImprovedHamstringRank2 = 12668;
            static constexpr uint32 kSteps = 2;
            static constexpr uint32 kVictoryRush = 34428;
            static constexpr uint32 kFlashHeal = 2061;

            /// Whether `value` lies within one of `want` (the float product the engine truncates).
            static bool Near(int64 value, int64 want)
            {
                return value >= want - 1 && value <= want + 1;
            }

            /// A heal of `amount` on him through the engine's healing-taken step (Flash Heal, he its healer); -1 for
            /// none.
            static int64 HealTaken(Player& p, int32 amount)
            {
                SpellEntry const* heal = sSpellStore.LookupEntry(kFlashHeal);
                return heal ? int64(p.SpellHealingBonusTaken(&p, heal, amount, HEAL, 1)) : -1;
            }

            /// A critical strike of `amount` of Mortal Strike through the engine's critical-bonus function; -1 for
            /// none.
            static int64 CritOf(Player& p, Creature* camel, uint32 amount)
            {
                SpellEntry const* strike = sSpellStore.LookupEntry(kMortalStrike);
                return strike ? int64(p.SpellCriticalDamageBonus(strike, amount, camel)) : -1;
            }

            /// What his spell modifiers of `op` make of `base` for `spell`, whole.
            static int64 Mod(Player& p, uint32 spell, SpellModOp op, int32 base)
            {
                int32 value = base;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spell, op, value);
                }
                return value;
            }

            /// The same on a float, rounded.
            static int64 ModFloat(Player& p, uint32 spell, SpellModOp op, float base)
            {
                float value = base;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spell, op, value);
                }
                return int64(std::lround(value));
            }
        };

        /**
         * S1884 `warrior-arms-queue`: a level 85 human warrior in Battle Stance with a two-hander and a Camel. He casts
         * Heroic
         * Strike (78: 8 and 0.60 of his attack power) and Heroic Throw (57755: 12 and 0.75), each with a plain hit
         * forced, at two
         * attack powers (kAddedAttackPower more is added as an item's stat adds it between the pairs). The armor and
         * the done
         * bonuses are the same for the four hits and neither spell holds a weapon term, so the rise of each amount over
         * the
         * added power is its coefficient times the same factor: the two rises are in the ratio of the coefficients,
         * 1.25 (Heroic
         * Throw's 0.75 is 1.25 times Heroic Strike's 0.60, the rule scenario 958 pinned). Then, by call:
         *  - Intercept's stun (20253) lasts 1500 ms; with Glyph of Intercept (94372, +1000 on its duration) 2500 ms;
         *  - Charge's range reads 25 yards; with Glyph of Long Charge (58097, +5) 30;
         *  - Charge's cooldown reads 15000 ms; with Glyph of Rapid Charge (58355, -1000) 14000 (Juggernaut's own -2 s
         *    is read by
         *    scenario 1815).
         * Heroic Throw's coefficient is a database row, not the client's data: it is judged by the ratio, not by its
         * value.
         *
         * `armsQueue`: `throw=<the ratio of the rises in
         * thousandths>,intercept=<plain>/<glyph>,range=<plain>/<glyph>,cooldown=
         * <plain>/<glyph>`. OK at a ratio within 2 percent of 1250,
         * `intercept=1500/2500,range=25/30,cooldown=15000/14000` on
         * both trees.
         */
        class WarriorArmsQueue : public WarriorStrikeScenario
        {
        public:
            WarriorArmsQueue() : WarriorStrikeScenario("warrior-arms-queue", 1884, "armsQueue") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kHeroicStrike, kHeroicThrow }; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                GiveTwoHander(p);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(500));
                for (uint32 pair = 0; pair < 2; ++pair)
                {
                    steps.push_back(CastStep(kHeroicStrike));
                    steps.push_back(CastStep(kHeroicThrow));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ArmsQueuePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !p)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    return;
                }
                if (k == kSteps - 1)
                {
                    ReadGlyphs(*p, reads);
                    return;
                }
                if (k == 0)
                {
                    SetRage(*p, 1000);
                    ForceCleanHit(*p);
                    return;
                }
                reads["ap"] = AttackPowerOf(*p);
                if (k == 2)
                {
                    // the second pair: more attack power
                    AddAttackPower(*p, kAddedAttackPower);
                }
                SetRage(*p, 1000);
                ForceCleanHit(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                int64 const strike1 = Amount(st, 1);
                int64 const throw1 = Amount(st, 2);
                int64 const strike2 = Amount(st, 3);
                int64 const throw2 = Amount(st, 4);
                int64 const rise = Kept(st, 3, "ap") - Kept(st, 2, "ap");
                double const strikeRise = double(strike2 - strike1);
                double const ratio = strikeRise > 0.0 ? double(throw2 - throw1) / strikeRise : 0.0;
                auto read = [&st](char const* name) { return Kept(st, kSteps - 1, name); };
                std::string const value =
                    "throw=" + Thousandths(ratio) + ",intercept=" + std::to_string(read("stun0")) + "/" + std::to_string(read("stun1")) +
                    ",range=" + std::to_string(read("range0")) + "/" + std::to_string(read("range1")) +
                    ",cooldown=" + std::to_string(read("cooldown0")) + "/" + std::to_string(read("cooldown1"));
                bool const ok = strike1 > 0 && throw1 > 0 && strike2 > strike1 && throw2 > throw1 && NearTo(ratio, 1.25, 2.0, 0.0) &&
                                read("stun0") == 1500 && read("stun1") == 2500 && read("range0") == 25 && read("range1") == 30 &&
                                read("cooldown0") == 15000 && read("cooldown1") == 14000;
                std::string const detail =
                    "Heroic Throw rises 1.25 times as fast as Heroic Strike with attack power (0.75 against 0.60), Intercept's stun is "
                    "1500 ms and 2500 ms with its glyph, Charge's range 25 and 30 yards with Long Charge and its cooldown 15 s and "
                    "14 s with Rapid Charge; the amounts were Heroic Strike " + std::to_string(strike1) + " then " +
                    std::to_string(strike2) + " and Heroic Throw " + std::to_string(throw1) + " then " + std::to_string(throw2) +
                    ", the attack power rising by " + std::to_string(rise);
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHeroicStrike = 78;
            static constexpr uint32 kHeroicThrow = 57755;
            static constexpr uint32 kIntercept = 20253;
            static constexpr uint32 kCharge = 100;
            static constexpr uint32 kGlyphOfIntercept = 94372;
            static constexpr uint32 kGlyphOfLongCharge = 58097;
            static constexpr uint32 kGlyphOfRapidCharge = 58355;
            static constexpr int32 kAddedAttackPower = 4000;
            static constexpr uint32 kSteps = 5;

            /// A cast of `spell` at the Camel with its cooldown taken off him first.
            static Step CastStep(uint32 spell)
            {
                Step step = Cast(spell, false);
                step.clearCooldown = true;
                return step;
            }

            /// The amount of the damage log of step k's cast; 0 when none came.
            static int64 Amount(St const& st, uint32 k)
            {
                return st.seen[k].logRead ? int64(st.seen[k].amount) : 0;
            }

            /// What `op` makes of `value` for `spell` through his spell modifiers, as a float, rounded.
            static int64 Read(Player& p, uint32 spell, SpellModOp op, float value)
            {
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spell, op, value);
                }
                return int64(std::lround(value));
            }

            /// The glyph reads, without and with each glyph put on him by call, he its caster.
            void ReadGlyphs(Player& p, std::map<std::string, int64>& reads)
            {
                reads["stun0"] = Read(p, kIntercept, SPELLMOD_DURATION, 1500.0f);
                reads["range0"] = Read(p, kCharge, SPELLMOD_RANGE, 25.0f);
                reads["cooldown0"] = Read(p, kCharge, SPELLMOD_COOLDOWN, 15000.0f);
                PutAura(&p, kGlyphOfIntercept, &p);
                PutAura(&p, kGlyphOfLongCharge, &p);
                PutAura(&p, kGlyphOfRapidCharge, &p);
                reads["stun1"] = Read(p, kIntercept, SPELLMOD_DURATION, 1500.0f);
                reads["range1"] = Read(p, kCharge, SPELLMOD_RANGE, 25.0f);
                reads["cooldown1"] = Read(p, kCharge, SPELLMOD_COOLDOWN, 15000.0f);
                m_rec.Note("the glyphs put on him by call: " + HolderOf(&p, kGlyphOfIntercept) + ", " + HolderOf(&p, kGlyphOfLongCharge) +
                           ", " + HolderOf(&p, kGlyphOfRapidCharge));
            }
        };
    }

    void RegisterWarriorArmsKitScenarios(Runner& r)
    {
        r.Register(new WarriorArmsKit());
        r.Register(new WarriorArmsQueue());
    }
}
