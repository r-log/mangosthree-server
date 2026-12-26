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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"

#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidStampede.cpp
 * @brief Stampede (2479 to 2481): the Ravage! a Feral Charge (Cat) buys, the haste of a Feral Charge (Bear) and Tiger's
 * Fury with four pieces of tier 13.
 */

namespace Harness
{
    namespace
    {
        std::vector<SpellPrint> const& StampedePrints()
        {
            static std::vector<SpellPrint> const prints = DruidPrints(
            {
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 17002: 49 fields, fnv 3b176d67
{ 17002, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84735: 26 fields, fnv 378feae0
{ 84735, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 166 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.EffectSpellClassMask.Flags", 54465425174699648 }, { "eff0.EffectSpellClassMask.Flags2", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84840: 26 fields, fnv 2a1aaa36
{ 84840, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33917: 49 fields, fnv a54d713d
{ 33917, { { "eff0.present", 1 }, { "eff0.Effect", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 33878 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 36 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 33876 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 87335: 26 fields, fnv cbaba6e5
{ 87335, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 154 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 54465425174699648 }, { "eff0.EffectSpellClassMask.Flags2", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78892: 49 fields, fnv 4f5f29d8
{ 78892, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1099511627776 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 78893: 49 fields, fnv 884008e1
{ 78893, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1099511627776 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 81016: 26 fields, fnv 19d5be4b
{ 81016, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 138 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81017: 26 fields, fnv 78c42cec
{ 81017, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 138 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81021: 49 fields, fnv ba662a55
{ 81021, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 333 }, { "eff0.EffectBasePoints", 81170 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 65536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 65536 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 81022: 49 fields, fnv 261532cd
{ 81022, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 332 }, { "eff0.EffectBasePoints", 81170 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 65536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 65536 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 109881: 26 fields, fnv 5a90d8ae
{ 109881, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81170: 72 fields, fnv 47137434
{ 81170, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 625 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1085494264 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 80 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 6785: 72 fields, fnv 47137434
{ 6785, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 625 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1085494264 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 80 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 49376: 49 fields, fnv 37d95e14
{ 49376, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 50259 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 42 }, { "eff1.EffectAmplitude", 1082130432 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectMiscValue_1", 150 }, { "eff1.ImplicitTarget_0", 65 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50259: 26 fields, fnv 921fc7c0
{ 50259, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16979: 49 fields, fnv 0c8912f5
{ 16979, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 45334 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 45334: 26 fields, fnv 2e31d0d3
{ 45334, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 105735: 49 fields, fnv ab6ab19e
{ 105735, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5217: 26 fields, fnv 14a3c88a
{ 5217, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16870: 26 fields, fnv 0f08cd48
{ 16870, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 4512125146085997 }, { "eff0.EffectSpellClassMask.Flags2", 465830912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16864: 26 fields, fnv 18976111
{ 16864, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 16870 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 107994: 26 fields, fnv ba33ee99
{ 107994, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4027 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 2015 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33876: 72 fields, fnv 1ec77a41
{ 33876, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 255 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 285 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1080633065 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 33878: 72 fields, fnv 86178738
{ 33878, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 75 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 255 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1073741824 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /// What the three scenarios share: a Feral druid with Stampede's second rank, the Camel beyond the charges'
        /// minimum range, and the reads and acts they make of the charges.
        class DruidStampedeScenario : public DruidProofScenario
        {
        public:
            DruidStampedeScenario(char const* name, int order, char const* ownCategory)
                : DruidProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kRank1 = 78892;
            static constexpr uint32 kRank2 = 78893;
            static constexpr uint32 kCatCharge = 49376;
            static constexpr uint32 kBearCharge = 16979;
            static constexpr uint32 kRavage = 6785;
            static constexpr uint32 kRavageStampede = 81170;
            static constexpr uint32 kStrike1 = 81021;
            static constexpr uint32 kStrike2 = 81022;
            static constexpr uint32 kHaste1 = 81016;
            static constexpr uint32 kHaste2 = 81017;
            static constexpr uint32 kMarker = 109881;
            static constexpr uint32 kTigersFury = 5217;
            static constexpr uint32 kTier13 = 105735;
            static constexpr uint32 kClearcasting = 16870;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr float kStartYards = 15.0f;

            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kFeral, { kRank2 }); }
            std::vector<uint32> KitSpells() const override
            {
                return { kCatCharge, kBearCharge, kRavage, kTigersFury };
            }
            float TargetDistance() const override { return kStartYards; }
            bool TakesDamage() const override { return true; }
            std::vector<SpellPrint> Prints() const override { return StampedePrints(); }

            /// The Camel moved by call to the charges' distance ahead of him on +x, with health for every hit.
            void MoveAhead(Player& p, Creature& camel)
            {
                float const x = p.Where().X() + kStartYards;
                float const y = p.Where().Y();
                camel.NearTeleportTo(x, y, Ground(x, y, P0.z), camel.Where().Facing());
                p.SetInFront(&camel);
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
            }

            /// His charge `spell` of the form `form` at the Camel as the client casts it, its auto-attack stopped.
            void Charge(Player& p, Creature& camel, uint32 form, uint32 spell)
            {
                MoveAhead(p, camel);
                EnterForm(p, form);
                HoldInCombat(p, camel);
                ReadyCast(p, spell);
                CastAsClient(&p, spell, &camel, 1);
                p.Combat().AttackStop();
            }

            /// The talent's aura of one rank in place of the other's.
            static void HoldRank(Player& p, uint32 rank)
            {
                p.Auras().RemoveAurasDueToSpell(kRank1);
                p.Auras().RemoveAurasDueToSpell(kRank2);
                if (rank)
                {
                    p.CastSpell(&p, rank, true);
                }
            }
        };

        /**
         * S2479 `druid-stampede`: a level 85 druid with Stampede rank 2 (78893) in Cat Form charges the Camel from 15
         * yards with Feral Charge (Cat); then the Camel is turned to face him and he casts Ravage (6785) as the client
         * does, through the cast handler, which swaps in the buff's spell. Before that first Ravage a trinket's melee
         * proc (107994, a spell without class options) is cast triggered at the Camel. The same again with the Ravage
         * forced to miss (81170 cannot be dodged), then with Clearcasting (16870) put on him before the Ravage, then
         * with rank 1 (78892) in place of rank 2. Every Ravage is cast from the front, unprowled.
         *
         * `marker=<yes|no>,trinket=<kept|spent|none>,ravage=<casts of 81170>,cost=<energy it took, -1 for none>,
         * left=<yes|no>,missed=<casts>/<left>,clearcasting=<kept|spent|none>,rank1=<its cost>`; `trinket` is the buff
         * after 107994, `none` when he held none, and `clearcasting` is `none` without a cast of 81170. OK at
         * `marker=yes,trinket=kept,ravage=1,cost=0,left=no,missed=1/no,clearcasting=kept,rank1=30`: the buff's 100% and
         * 50% off the 60 energy. A tree without the talent's scripts reads
         * `marker=no,trinket=none,ravage=0,cost=-1,left=no,missed=0/no,clearcasting=none,rank1=-1`.
         */
        class DruidStampede : public DruidStampedeScenario
        {
        public:
            DruidStampede() : DruidStampedeScenario("druid-stampede", 2479, "druidStampede") {}

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 n = 0; n < kRounds; ++n)
                {
                    steps.push_back(WaitRead(2500, 1500));      // the charge
                    steps.push_back(WaitRead(2000, 500));       // the Ravage
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                // a charge carries him to the Camel
                PlanExploration(st, *camel);
                PlanExploration(st, *p);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                uint32 const round = k / 2;
                if (k % 2 == 0)
                {
                    if (!atRead)
                    {
                        if (round == kRankOneRound)
                        {
                            HoldRank(*p, kRank1);
                        }
                        Charge(*p, *camel, kCat, kCatCharge);
                    }
                    else
                    {
                        float const yards = (camel->Where().Pos() - p->Where().Pos()).magnitude();
                        reads["near"] = yards < 6.0f ? 1 : 0;
                        reads["marker"] = Holds(p, kMarker);
                        reads["strike"] = Holds(p, round == kRankOneRound ? kStrike1 : kStrike2);
                        m_rec.Note("after the charge: " + std::to_string(yards) + " yd, marker " +
                                   Word(reads["marker"] == 1) + ", buff " + Word(reads["strike"] == 1));
                    }
                }
                else if (!atRead)
                {
                    Ravage(reads, *p, *camel, round);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 2 * kRounds))
                {
                    return "BUG(the steps did not all run)";
                }
                for (uint32 n = 0; n < kRounds; ++n)
                {
                    if (Kept(st, 2 * n, "near") != 1 || Kept(st, 2 * n + 1, "front") != 1)
                    {
                        return "INVALID(the charge did not take him there, or he did not stand in front)";
                    }
                }
                if (Kept(st, 2 * kHitRound + 1, "trinketHits") < 1)
                {
                    return "INVALID(the trinket's proc did not land)";
                }
                if (Kept(st, 2 * kMissRound + 1, "casts") > 0 &&
                    (Kept(st, 2 * kMissRound + 1, "rolled") != 1 || Kept(st, 2 * kMissRound + 1, "hits") != 0))
                {
                    return "INVALID(his missed Ravage did not take the forced roll, or it dealt damage)";
                }
                if (Kept(st, 2 * kClearRound + 1, "held") != 1)
                {
                    return "INVALID(he did not hold Clearcasting before the Ravage)";
                }
                uint32 const first = 2 * kHitRound;
                int64 const trinket = Kept(st, first + 1, "trinket");
                std::string const clearcasting = Kept(st, 2 * kClearRound + 1, "casts") == 0 ? "none"
                    : (Kept(st, 2 * kClearRound + 1, "clear") == 1 ? "kept" : "spent");
                std::string const value =
                    std::string("marker=") + Word(Kept(st, first, "marker") == 1) +
                    ",trinket=" + (trinket < 0 ? "none" : (trinket == 1 ? "kept" : "spent")) +
                    ",ravage=" + std::to_string(Kept(st, first + 1, "casts")) +
                    ",cost=" + std::to_string(Kept(st, first + 1, "cost")) +
                    ",left=" + Word(Kept(st, first + 1, "left") == 1) +
                    ",missed=" + std::to_string(Kept(st, 2 * kMissRound + 1, "casts")) + "/" +
                    Word(Kept(st, 2 * kMissRound + 1, "left") == 1) +
                    ",clearcasting=" + clearcasting +
                    ",rank1=" + std::to_string(Kept(st, 2 * kRankOneRound + 1, "cost"));
                bool const ok = value ==
                    "marker=yes,trinket=kept,ravage=1,cost=0,left=no,missed=1/no,clearcasting=kept,rank1=30";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Feral Charge (Cat) buys one Ravage! from any side that leaves Clearcasting alone)";
            }

        private:
            static constexpr uint32 kHitRound = 0;
            static constexpr uint32 kMissRound = 1;
            static constexpr uint32 kClearRound = 2;
            static constexpr uint32 kRankOneRound = 3;
            static constexpr uint32 kRounds = kRankOneRound + 1;
            static constexpr uint32 kTrinketProc = 107994;  ///< Vial of Shadows' Lightning Strike: no class options

            /// A trinket's melee proc at the Camel, its hit forced to land. Kept: `trinket` the buff is still on him
            /// afterwards (-1 when he held none), `trinketHits` the proc's damage lines.
            void Trinket(std::map<std::string, int64>& reads, Player& p, Creature& camel)
            {
                bool const held = Holds(&p, kStrike2) != 0;
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kTrinketProc, true);
                DropForced();
                p.Combat().AttackStop();
                reads["trinket"] = held ? Holds(&p, kStrike2) : -1;
                reads["trinketHits"] = HitsSince(m_rec, from, kTrinketProc);
                m_rec.Note("the trinket's proc: damage lines " + std::to_string(reads["trinketHits"]) +
                           ", buff before " + Word(held) + ", after " + Word(Holds(&p, kStrike2) == 1));
            }

            /// The Camel turned to face him, then his Ravage as the client casts it. Kept: `front` he stands in the
            /// Camel's front arc, `casts` of 81170, `cost` what it took (-1 without a cast), `left` the buff or the
            /// marker is still on him, `rolled` the forced roll was asked, `hits` the damage lines of 81170, `held` and
            /// `clear` Clearcasting before and after.
            void Ravage(std::map<std::string, int64>& reads, Player& p, Creature& camel, uint32 round)
            {
                float const angle = std::atan2(p.Where().Y() - camel.Where().Y(), p.Where().X() - camel.Where().X());
                camel.NearTeleportTo(camel.Where().X(), camel.Where().Y(), camel.Where().Z(), angle);
                p.SetInFront(&camel);
                reads["front"] = camel.Where().HasInArc(p.Where(), M_PI_F) ? 1 : 0;
                if (round == kHitRound)
                {
                    Trinket(reads, p, camel);
                }
                ReadyCast(p, kRavage);
                if (round == kClearRound)
                {
                    p.CastSpell(&p, kClearcasting, true);
                    reads["held"] = Holds(&p, kClearcasting);
                }
                Combat::ForcedOutcome const hit =
                    round == kMissRound ? Combat::ForcedOutcome::Miss : Combat::ForcedOutcome::Hit;
                ArmStrike(p, hit);
                size_t const logged = ForcedOutcomes::LogSize();
                size_t const from = m_rec.Packets().size();
                uint32 const before = p.GetPower(POWER_ENERGY);
                CastAsClient(&p, kRavage, &camel, 1);
                uint32 const after = p.GetPower(POWER_ENERGY);
                for (ForcedOutcomes::Asked const& ask : ForcedOutcomes::LogFrom(logged))
                {
                    if (ask.attacker == p.GetObjectGuid().GetRawValue() &&
                        ask.roll == Combat::ForcedRoll::SpecialHit && ask.answered && ask.outcome == hit)
                    {
                        reads["rolled"] = 1;
                    }
                }
                DropForced();
                p.Combat().AttackStop();
                reads["casts"] = CastsSince(m_rec, from, p, kRavageStampede);
                reads["hits"] = HitsSince(m_rec, from, kRavageStampede);
                reads["cost"] = reads["casts"] ? int64(before) - int64(after) : -1;
                reads["left"] = Holds(&p, kStrike1) || Holds(&p, kStrike2) || Holds(&p, kMarker) ? 1 : 0;
                reads["clear"] = Holds(&p, kClearcasting);
                m_rec.Note("his Ravage: casts of 81170 " + std::to_string(reads["casts"]) + ", energy " +
                           std::to_string(before) + " to " + std::to_string(after));
                p.Auras().RemoveAurasDueToSpell(kClearcasting);
                p.Auras().RemoveAurasDueToSpell(kStrike1);
                p.Auras().RemoveAurasDueToSpell(kStrike2);
            }
        };

        /**
         * S2480 `druid-stampede-bear`: a level 85 druid with Stampede rank 2 in Bear Form charges the Camel with Feral
         * Charge (Bear); then the same with rank 1 in place of rank 2.
         *
         * `rank1=<haste percent>,rank2=<haste percent>,secs=<seconds of the buff>`. OK at `rank1=15,rank2=30,secs=8`
         * (81016, 81017); a tree without the talent's scripts reads `rank1=0,rank2=0`.
         */
        class DruidStampedeBear : public DruidStampedeScenario
        {
        public:
            DruidStampedeBear() : DruidStampedeScenario("druid-stampede-bear", 2480, "druidStampedeBear") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(2500, 1500), WaitRead(2500, 1500) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                // a charge carries him to the Camel
                PlanExploration(st, *camel);
                PlanExploration(st, *p);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                uint32 const buff = k == 0 ? kHaste2 : kHaste1;
                if (!atRead)
                {
                    p->Auras().RemoveAurasDueToSpell(kHaste2);
                    if (k == 1)
                    {
                        HoldRank(*p, kRank1);
                    }
                    Charge(*p, *camel, kBear, kBearCharge);
                    return;
                }
                SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(buff);
                reads["haste"] = holder ? AmountOf(*p, buff, EFFECT_INDEX_0) : 0;
                reads["secs"] = holder ? holder->GetAuraMaxDuration() / 1000 : 0;
                reads["near"] = (camel->Where().Pos() - p->Where().Pos()).magnitude() < 6.0f ? 1 : 0;
                m_rec.Note("after the charge: haste " + std::to_string(reads["haste"]) + " for " +
                           std::to_string(reads["secs"]) + " s");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 2))
                {
                    return "BUG(the steps did not all run)";
                }
                if (Kept(st, 0, "near") != 1 || Kept(st, 1, "near") != 1)
                {
                    return "INVALID(a charge did not take him to the Camel)";
                }
                std::string value = "rank1=" + std::to_string(Kept(st, 1, "haste")) +
                                    ",rank2=" + std::to_string(Kept(st, 0, "haste"));
                if (Kept(st, 0, "haste") || Kept(st, 1, "haste"))
                {
                    int64 const secs = Kept(st, 0, "secs");
                    value += ",secs=" + (secs == Kept(st, 1, "secs")
                                             ? std::to_string(secs)
                                             : std::to_string(Kept(st, 1, "secs")) + "/" + std::to_string(secs));
                }
                return value + (value == "rank1=15,rank2=30,secs=8" ? "(OK: " : "(BUG: ") +
                       "Feral Charge (Bear) hastes his swings for 8 s)";
            }
        };

        /**
         * S2481 `druid-stampede-tier13`: a level 85 druid in Cat Form with four pieces of tier 13 (105735) casts
         * Tiger's Fury as the client does: with Stampede rank 2, with rank 1, and without the talent.
         *
         * `<buff>/<buff>/<buff>`: the Ravage! buff he holds after each, 0 for none, `-unmarked` after one held without
         * its marker 109881. OK at `81022/81021/0`; a tree without the set's script reads `0/0/0`.
         */
        class DruidStampedeTier13 : public DruidStampedeScenario
        {
        public:
            DruidStampedeTier13() : DruidStampedeScenario("druid-stampede-tier13", 2481, "druidStampedeTier13") {}

        protected:
            void AfterStage(Player& p) override
            {
                StagedDruidScenario::AfterStage(p);
                EnterForm(p, kCat);
                p.CastSpell(&p, kTier13, true);
            }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(2000, 500), WaitRead(2000, 500), WaitRead(2000, 500) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead) || atRead)
                {
                    return;
                }
                // a charge carries him to the Camel
                PlanExploration(st, *camel);
                PlanExploration(st, *p);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                p->Auras().RemoveAurasDueToSpell(kStrike1);
                p->Auras().RemoveAurasDueToSpell(kStrike2);
                p->Auras().RemoveAurasDueToSpell(kTigersFury);
                if (k > 0)
                {
                    HoldRank(*p, k == 1 ? kRank1 : 0);
                }
                reads["set"] = Holds(p, kTier13);
                ReadyCast(*p, kTigersFury);
                CastAsClient(p, kTigersFury, p, 1);
                reads["fury"] = Holds(p, kTigersFury);
                reads["buff"] = Holds(p, kStrike2) ? kStrike2 : Holds(p, kStrike1) ? kStrike1 : 0;
                reads["marker"] = Holds(p, kMarker);
                m_rec.Note("after Tiger's Fury: buff " + std::to_string(reads["buff"]) + ", marker " +
                           Word(reads["marker"] == 1));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 3))
                {
                    return "BUG(the steps did not all run)";
                }
                std::string value;
                for (uint32 k = 0; k < 3; ++k)
                {
                    if (Kept(st, k, "set") != 1 || Kept(st, k, "fury") != 1)
                    {
                        return "INVALID(he did not hold the set bonus, or Tiger's Fury was not cast)";
                    }
                    value += (k ? "/" : "") + std::to_string(Kept(st, k, "buff"));
                    if (Kept(st, k, "marker") != (Kept(st, k, "buff") ? 1 : 0))
                    {
                        value += Kept(st, k, "buff") ? "-unmarked" : "-marked";
                    }
                }
                return value + (value == "81022/81021/0" ? "(OK: " : "(BUG: ") +
                       "with four pieces of tier 13 Tiger's Fury triggers Stampede for the rank he has)";
            }
        };
    }

    void RegisterDruidStampedeScenarios(Runner& r)
    {
        r.Register(new DruidStampede());
        r.Register(new DruidStampedeBear());
        r.Register(new DruidStampedeTier13());
    }
}
