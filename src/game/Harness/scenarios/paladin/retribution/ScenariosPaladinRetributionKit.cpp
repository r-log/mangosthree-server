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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"
#include "entities/player/PlayerRegistry.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinRetributionKit.cpp
 * @brief The scenario of the Retribution talents that work on the engine's data alone (2076): Crusade's damage and its
 * Holy Light buff on a kill, Rule of Law's crit chance, Guardian's Favor's cooldown and duration, Two-Handed Weapon
 * Specialization's physical damage, and Sheath of Light's spell power and spell hit.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2076 casts, learns or puts on him beyond the base prints: Crusader Strike
        /// (35395), Templar's Verdict (85256), Divine Storm (53385) and Hand of Light (76672) with its hit (96172), the
        /// Mastery passive (86474), the three ranks of Crusade (31866 to 31868) and its trigger (94686), Improved
        /// Judgement (87175), the ranks of Rule of Law (85457, 85458, 87461) and of Guardian's Favor (20174, 20175),
        /// the primary spells the Retribution tree teaches (Sheath of Light 53503, Two-Handed Weapon Specialization
        /// 20113, Judgements of the Bold 89901 and its mana 89906), Holy Light (635), Hand of Protection (1022) with
        /// Forbearance (25771) and its companion aura (61988), Hand of Freedom (1044) and Judgement (20271) with the
        /// judgements it casts (31804, 20187, 54158), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& RetributionKitPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 35395: 72 fields, fnv 0a1bc219
{ 35395, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 85256: 26 fields, fnv a7931d17
{ 85256, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53385: 72 fields, fnv cd0267ed
{ 53385, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 14 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.ImplicitTarget_1", 15 }, { "eff2.EffectIndex", 2 } } },
// 76672: 49 fields, fnv 553e62a0
{ 76672, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1074161254 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 210 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96172: 26 fields, fnv 35fff313
{ 96172, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86474: 26 fields, fnv d7de8265
{ 86474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31866: 72 fields, fnv 4955eb12
{ 31866, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1548112374005760 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1548112374005760 }, { "eff1.EffectSpellClassMask.Flags2", 532480 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 231 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 94686 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 31867: 72 fields, fnv 7ae9b626
{ 31867, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1548112374005760 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1548112374005760 }, { "eff1.EffectSpellClassMask.Flags2", 532480 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 231 }, { "eff2.EffectBasePoints", 200 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 94686 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 31868: 72 fields, fnv dc3f4837
{ 31868, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1548112374005760 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1548112374005760 }, { "eff1.EffectSpellClassMask.Flags2", 532480 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 231 }, { "eff2.EffectBasePoints", 300 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 94686 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 94686: 26 fields, fnv 14bec0ba
{ 94686, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2147483648 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87175: 26 fields, fnv d89d18bb
{ 87175, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85457: 26 fields, fnv 84e80e7a
{ 85457, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 1266637395197952 }, { "eff0.EffectSpellClassMask.Flags2", 540672 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85458: 26 fields, fnv 46e3868c
{ 85458, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 1266637395197952 }, { "eff0.EffectSpellClassMask.Flags2", 540672 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87461: 26 fields, fnv fe60eb15
{ 87461, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 1266637395197952 }, { "eff0.EffectSpellClassMask.Flags2", 540672 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20174: 49 fields, fnv 56b76c31
{ 20174, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -60000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 2000 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 16 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 20175: 49 fields, fnv 84097c7e
{ 20175, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -120000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 4000 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 16 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53503: 72 fields, fnv eb4c5ec7
{ 53503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 237 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 238 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 55 }, { "eff2.EffectBasePoints", 8 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 20113: 26 fields, fnv 4beee85b
{ 20113, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89901: 26 fields, fnv 54f2d9cc
{ 89901, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89906: 26 fields, fnv 72e26b0b
{ 89906, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 635: 26 fields, fnv 5cada969
{ 635, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1054682907 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1022: 49 fields, fnv c60df797
{ 1022, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 39 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1044: 49 fields, fnv 77cb6288
{ 1044, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 25771: 26 fields, fnv 997a9aaa
{ 25771, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 25 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 61988: the companion aura is a server spell (spell_template, Rel22_16_045_Paladin_Class_Rows), which the client data
// lacks, so prints.py writes no effect for it. Its one effect is an aura (6) of the dummy kind (4) at the target kind
// 25, as the row's columns hold it. The entry is on several lines: reach_check.py reads the client data's shape and
// compares only a one-line entry.
{ 61988,
    { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.ImplicitTarget_0", 25 },
      { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20187: 49 fields, fnv 9cdb474d
{ 20187, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050924810 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 108 }, { "eff2.EffectBonusCoefficient", 1030590824 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1099956224 }, { "eff2.EffectIndex", 2 } } },
// 54158: 26 fields, fnv 78e37b50
{ 54158, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048576000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The amount of a damage log as HitAmounts writes it (`<amount>`, `c` added for a crit).
        uint32 AmountOf(std::string const& log)
        {
            return uint32(std::strtoul(log.c_str(), NULL, 10));
        }

        /// `on` over `off` as a ratio of two places, `1.30`; `-` when `off` is 0 or less.
        std::string RatioText(int64 on, int64 off)
        {
            if (off <= 0)
            {
                return "-";
            }
            char text[32];
            std::snprintf(text, sizeof(text), "%.2f", double(on) / double(off));
            return text;
        }

        /**
         * S2076 `paladin-retribution-kit`: a level 85 human paladin who has learned the Retribution path (RetPath:
         * Crusade rank 3, Improved Judgement rank 2, Guardian's Favor rank 2, Rule of Law rank 3, five points a tier),
         * so that the tree names Retribution his primary one and teaches Templar's Verdict, Sheath of Light and
         * Two-Handed Weapon Specialization; taught Crusader Strike, Judgement, Holy Light, Hand of Protection and Hand
         * of Freedom, a two-hander (3.6 s) in his hands, and two Camels (the second three yards to the first one's
         * side); a friend (a priest of level 85) in his group. Twelve steps 2.5 s apart (the Holy Light's is 4.5 s,
         * the kill is the harness's kill step), each acting at its start: every roll of a cast of his made a plain hit
         * (ArmSealRolls), the Camel's armor off, his main hand's damage held to one value, the spell ready and his
         * mana full, and each cast made as the cast handler makes it. Every talent a number is read against is taken
         * off him by call and put back by call (PutAura, he its caster) once the number without it is read; the
         * scenario judges the difference the talent makes:
         *  - steps 0 to 3: Crusader Strike at 0 Holy Power and Templar's Verdict at 3, with Crusade on him (steps 0
         *    and 1) and off him (2 and 3): each damage log is 1.30 times the log without Crusade (+30 percent at
         *    rank 3);
         *  - step 4: Rule of Law's added crit chance for Crusader Strike read from his spell modifiers (SPELLMOD_
         *    CRITICAL_CHANCE) with the aura and without; his Holy spell power at an attack power of 10040 with Sheath
         *    of Light and without (30 percent of the attack power) and his spell hit chance (8 more with it); a white
         *    swing, forced to a plain hit, with Two-Handed Weapon Specialization and without (1.25 times: +25 percent
         *    of physical damage);
         *  - step 5: Hand of Freedom at the friend, its holder's length (6000 ms and Guardian's Favor's 4000: 10000);
         *    step 6: Hand of Protection at the friend, his stored cooldown (300 s, less Guardian's Favor's 120: 180);
         *  - steps 7 and 8: Seal of Justice entered, Judgement at the Camel with Two-Handed Weapon Specialization on
         *    him and off him: the same damage (a Holy spell: 1.00 times);
         *  - step 9: the second Camel dealt its whole health as plain damage, a kill that gives experience: Crusade's
         *    trigger 94686 stands on him afterwards with the value of rank 3 (300 percent) and Holy Light's modifier
         *    for 1000 reads 4000 (4.00 times); step 10: Holy Light at the friend (at half health); step 11: 94686 is
         *    gone (its one charge spent by the cast).
         *
         * `retributionKit`: `crusade=x<strike>/x<verdict>,buff=<amount>/x<Holy Light>/<spent or held>,rule=<added
         * with>/<added without>,favor=cd<seconds>/hof<ms>,twohand=x<swing>/x<judgement>,sheath=sp<percent of attack
         * power>pct/hit<chance>` (a seconds value of 179 reads 180: the clock second turns). OK at
         * `crusade=x1.30/x1.30,buff=300/x4.00/spent,rule=15/0,favor=cd180/hof10000,twohand=x1.25/x1.00,
         * sheath=sp30pct/hit8` (one line) on both trees: every talent here works on the client's data and nothing in
         * PL13 moves it. INVALID when the spellbook refuses a cast, a read-back of a talent put on again differs from
         * the first, a damage log is not one plain hit, or a Camel, the friend or his spell modifiers are missing.
         */
        class PaladinRetributionKit : public PaladinSealScenario
        {
        public:
            PaladinRetributionKit() : PaladinSealScenario("paladin-retribution-kit", 2076, "retributionKit") {}

        protected:
            /// The spells he casts: his stage teaches them.
            std::vector<uint32> KitSpells() const override
            {
                return { kCrusaderStrike, kTemplarsVerdict, kJudgement, kHolyLight, kHandOfProtection,
                         kHandOfFreedom };
            }

            /// The path's ranks: Crusade, Improved Judgement, Guardian's Favor and Rule of Law.
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(RetPath()); }

            /// Holy Light heals the friend.
            bool Heals() const override { return true; }

            /// The second Camel: three yards to the first one's side.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kSecondCamelSide } };
            }

            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
                m_rec.Note(std::string("his two-hander: ") + (m_hands ? "equipped" : "not equipped"));
                m_friend = ObjectGuid();
                if (Player* mate = FriendCaster(CLASS_PRIEST, kFriendLevel))
                {
                    m_friend = mate->GetObjectGuid();
                }
                m_rec.Note(std::string("a friend in his group: ") + (m_friend ? "staged" : "NOT staged"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (k == kKillStep)
                    {
                        Step kill = Kill(kStepMs);
                        kill.target = 1;
                        steps.push_back(kill);
                    }
                    else
                    {
                        steps.push_back(Wait(k == kHolyLightStep ? kHolyLightMs : kStepMs));
                    }
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return RetributionKitPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == kKillStep)
                    {
                        ReadBuff(st, *p, reads);
                    }
                    else if (k == kLastStep)
                    {
                        reads["spent"] = Holds(p, kCrusadeBuff) == 0 ? 1 : 0;
                        GroupBreak(*p);
                    }
                    return;
                }
                if (!camel || k == kKillStep)
                {
                    return;
                }
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                reads["friend"] = mate ? 1 : 0;
                switch (k)
                {
                    case kStrikeOnStep:
                    case kStrikeOffStep:
                        if (k == kStrikeOffStep)
                        {
                            p->Auras().RemoveAurasDueToSpell(kCrusade);
                        }
                        reads["crusade"] = Holds(p, kCrusade);
                        Strike(*p, *camel, kCrusaderStrike, 0, k, reads);
                        break;
                    case kVerdictOnStep:
                    case kVerdictOffStep:
                        reads["crusade"] = Holds(p, kCrusade);
                        Strike(*p, *camel, kTemplarsVerdict, kMaxHolyPower, k, reads);
                        if (k == kVerdictOffStep)
                        {
                            PutAura(p, kCrusade, p);
                            reads["crusadeBack"] = Holds(p, kCrusade);
                        }
                        break;
                    case kProbeStep:
                        Probe(*p, *camel, reads);
                        break;
                    case kFreedomStep:
                        if (mate)
                        {
                            Cast(k, *p, kHandOfFreedom, *mate, reads);
                            reads["held"] = Holds(mate, kHandOfFreedom);
                            reads["ms"] = int64(HolderDuration(mate, kHandOfFreedom));
                            TakeOff(*mate, kHandOfFreedom);
                        }
                        break;
                    case kProtectionStep:
                        if (mate)
                        {
                            Cast(k, *p, kHandOfProtection, *mate, reads);
                            reads["held"] = Holds(mate, kHandOfProtection);
                            reads["cd"] = int64(p->GetSpellCooldownDelay(kHandOfProtection));
                            TakeOff(*mate, kHandOfProtection);
                        }
                        break;
                    case kJudgementOnStep:
                    case kJudgementOffStep:
                        JudgementAct(*p, *camel, k, reads);
                        break;
                    case kHolyLightStep:
                        if (mate)
                        {
                            StageMaxHealth(*mate, kMateHealth);
                            mate->SetHealth(kMateHealth / 2);
                            reads["held"] = Holds(p, kCrusadeBuff);
                            Cast(k, *p, kHolyLight, *mate, reads);
                        }
                        break;
                    default:
                        break;
                }
                m_rec.Note("step " + U(k + 1) + (reads.count("cast") ? (reads["cast"] ? ": the cast was taken"
                                                                                       : ": the cast was refused by "
                                                                                         "the spellbook")
                                                                      : std::string()));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || st.targets.size() < 2 || !m_friend)
                {
                    return "INVALID(his two-hander did not hold, the second Camel was not spawned or the friend was "
                           "not staged; the notes name which)";
                }
                for (uint32 k : { kStrikeOnStep, kVerdictOnStep, kStrikeOffStep, kVerdictOffStep, kFreedomStep,
                                  kProtectionStep, kJudgementOnStep, kJudgementOffStep, kHolyLightStep })
                {
                    if (Kept(st, k, "friend") != 1 || Kept(st, k, "cast") == 0)
                    {
                        return "INVALID(the spellbook refused a cast at step " + U(k + 1) + ", or the friend was not "
                               "there)";
                    }
                }
                if (Kept(st, kProbeStep, "mods") != 1 || Kept(st, kProbeStep, "swingOn") < 0 ||
                    Kept(st, kProbeStep, "swingOff") < 0 || Kept(st, kProbeStep, "swingBack") < 0)
                {
                    return "INVALID(his spell modifiers were not there at step " + U(kProbeStep + 1) + ", or a white "
                           "swing of the step was not the plain hit it was armed to be)";
                }
                if (Kept(st, kProbeStep, "lawBack") != Kept(st, kProbeStep, "lawOn") ||
                    Kept(st, kProbeStep, "spBack") != Kept(st, kProbeStep, "spOn") ||
                    Kept(st, kProbeStep, "hitBack") != Kept(st, kProbeStep, "hitOn") ||
                    Kept(st, kVerdictOffStep, "crusadeBack") != 1)
                {
                    return "INVALID(a talent put on him again did not read as it did at the stage)";
                }

                // Crusade: the strike and the verdict with it and without it
                int64 const strikeOn = Damage(kStrikeOnStep, kCrusaderStrike);
                int64 const strikeOff = Damage(kStrikeOffStep, kCrusaderStrike);
                int64 const verdictOn = Damage(kVerdictOnStep, kTemplarsVerdict);
                int64 const verdictOff = Damage(kVerdictOffStep, kTemplarsVerdict);
                if (strikeOn < 0 || strikeOff < 0 || verdictOn < 0 || verdictOff < 0)
                {
                    return "INVALID(a Crusader Strike or a Templar's Verdict of steps 1 to 4 is not one plain hit)";
                }
                bool const crusadeHeld = Kept(st, kStrikeOnStep, "crusade") == 1 &&
                                         Kept(st, kStrikeOffStep, "crusade") == 0 &&
                                         Kept(st, kVerdictOnStep, "crusade") == 1 &&
                                         Kept(st, kVerdictOffStep, "crusade") == 0;
                bool const strikeFits = Fits(strikeOn, strikeOff, kCrusadePercent);
                bool const verdictFits = Fits(verdictOn, verdictOff, kCrusadePercent);
                std::string const crusade = "x" + (strikeFits ? std::string("1.30") : RatioText(strikeOn, strikeOff)) +
                                            "/x" + (verdictFits ? std::string("1.30")
                                                                : RatioText(verdictOn, verdictOff));

                // Crusade's buff after the kill, the Holy Light modifier it gives, and the cast that spent it
                int64 const amount = Kept(st, kKillStep, "amount");
                int64 const probe = Kept(st, kKillStep, "probe");
                bool const spent = Kept(st, kLastStep, "spent") == 1;
                std::string const buff = std::to_string(amount) + "/x" + RatioText(probe, kProbeBase) + "/" +
                                         (spent ? "spent" : "held");

                // Rule of Law, Guardian's Favor
                int64 const lawOn = Kept(st, kProbeStep, "lawOn");
                int64 const lawOff = Kept(st, kProbeStep, "lawOff");
                int64 const delay = Kept(st, kProtectionStep, "cd");
                std::string const seconds = delay == 179 || delay == 180 ? std::string("180")
                                                                          : std::to_string(delay);
                int64 const freedom = Kept(st, kFreedomStep, "ms");
                std::string const favor = "cd" + seconds + "/hof" + std::to_string(freedom);

                // Two-Handed Weapon Specialization: a white swing and a Judgement with it and without it
                int64 const swingOn = Kept(st, kProbeStep, "swingOn");
                int64 const swingOff = Kept(st, kProbeStep, "swingOff");
                int64 const judgeOn = Judged(kJudgementOnStep);
                int64 const judgeOff = Judged(kJudgementOffStep);
                if (judgeOn < 0 || judgeOff < 0)
                {
                    return "INVALID(a Judgement of steps 8 and 9 is not one plain hit of Judgement of Justice)";
                }
                bool const swingFits = Fits(swingOn, swingOff, kTwoHandPercent);
                bool const judgeFits = std::llabs(judgeOn - judgeOff) <= kJudgeSlack;
                std::string const twoHand = "x" + (swingFits ? std::string("1.25") : RatioText(swingOn, swingOff)) +
                                            "/x" + (judgeFits ? std::string("1.00") : RatioText(judgeOn, judgeOff));

                // Sheath of Light: 30 percent of his attack power as spell power, and 8 spell hit
                int64 const ap = Kept(st, kProbeStep, "ap");
                int64 const gain = Kept(st, kProbeStep, "spOn") - Kept(st, kProbeStep, "spOff");
                int64 const wantedGain = int64(float(ap) * float(kSheathPercent) / 100.0f);
                bool const sheathFits = ap > 0 && std::llabs(gain - wantedGain) <= kSlack;
                int64 const hit = Kept(st, kProbeStep, "hitOn") - Kept(st, kProbeStep, "hitOff");
                std::string const sheath = "sp" + (sheathFits ? std::to_string(kSheathPercent)
                                                              : std::to_string(ap > 0 ? gain * 100 / ap : -1)) +
                                           "pct/hit" + std::to_string(hit / 100);

                std::string const value = "crusade=" + crusade + ",buff=" + buff + ",rule=" + std::to_string(lawOn) +
                                          "/" + std::to_string(lawOff) + ",favor=" + favor + ",twohand=" + twoHand +
                                          ",sheath=" + sheath;
                bool const ok = crusadeHeld && strikeFits && verdictFits && amount == kCrusadeBuffPercent &&
                                probe == int64(kProbeBase) * (100 + kCrusadeBuffPercent) / 100 && spent &&
                                lawOn == kRuleOfLawChance && lawOff == 0 && seconds == "180" &&
                                freedom == kFreedomMs && swingFits && judgeFits && sheathFits &&
                                hit == int64(kSheathHit) * 100 && Kept(st, kKillStep, "slain") == 1 &&
                                Kept(st, kKillStep, "buff") == 1;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Crusade adds 30 percent to Crusader Strike and Templar's Verdict (" +
                       std::to_string(strikeOff) + " to " + std::to_string(strikeOn) + " and " +
                       std::to_string(verdictOff) + " to " + std::to_string(verdictOn) + ") and, after a kill that "
                       "gives experience, 300 percent to his next Holy Light (94686: " +
                       std::to_string(probe) + " for " + std::to_string(kProbeBase) + ", one charge); Rule of Law "
                       "adds 15 to the crit chance of Crusader Strike; Guardian's Favor takes 120 s off Hand of "
                       "Protection's cooldown and adds 4 s to Hand of Freedom's length; Two-Handed Weapon "
                       "Specialization adds 25 percent to a white swing (" + std::to_string(swingOff) + " to " +
                       std::to_string(swingOn) + ") and none to a Judgement (" + std::to_string(judgeOn) + " and " +
                       std::to_string(judgeOff) + "); Sheath of Light gives spell power of 30 percent of his attack "
                       "power (" + std::to_string(gain) + " of " + std::to_string(ap) + ") and 8 spell hit)";
            }

        private:
            /// What `on` is against `off` when the talent adds `percent` percent: within a point of that many percent
            /// more, whole (the engine truncates the product of its percents).
            static bool Fits(int64 on, int64 off, int64 percent)
            {
                return off > 0 && std::llabs(on - off * (100 + percent) / 100) <= kSlack;
            }

            /// The damage of step k's one hit of `spell`: its log's amount; -1 when the step holds no log, more than
            /// one, or a log that crit or lost anything to an absorb or a resist.
            int64 Damage(uint32 k, uint32 spell) const
            {
                std::vector<HitLog> const logs = HitLogs(k, spell);
                if (logs.size() != 1 || logs[0].crit || logs[0].absorb || logs[0].resist)
                {
                    return -1;
                }
                return int64(logs[0].damage);
            }

            /// The damage of the Judgement of step k: the log of Judgement of Justice, a plain hit; -1 for none.
            int64 Judged(uint32 k) const
            {
                std::vector<std::string> const logs = HitAmounts(k, kJusticeJudgement);
                if (logs.size() != 1 || logs[0].find('c') != std::string::npos)
                {
                    return -1;
                }
                return int64(AmountOf(logs[0]));
            }

            /// One act of Crusader Strike or Templar's Verdict at `camel`: its health full and its armor off, his
            /// combat with it held, his main hand's damage held to one value, `spell` ready and his mana full, his
            /// Holy Power set to `holyPower`, every roll of the cast a plain hit, and the cast made as the handler
            /// makes it; what he held and the cast are kept.
            void Strike(Player& p, Creature& camel, uint32 spell, uint32 holyPower, uint32 k,
                        std::map<std::string, int64>& reads)
            {
                camel.SetHealth(camel.GetMaxHealth());
                NoArmor(camel);
                HoldInCombat(p, camel);
                reads["held"] = int64(HoldWeaponDamage(p));
                ReadyCast(p, spell);
                reads["before"] = int64(SetHolyPower(p, holyPower));
                ArmSealRolls(p);
                reads["cast"] = int64(CastAsHandler(&p, spell, &camel, uint8(k + 1)));
                DropForced();
                p.Combat().AttackStop();
            }

            /// One act of Judgement at `camel` under Seal of Justice, with Two-Handed Weapon Specialization on him
            /// (step 7) or taken off him for the cast and put back (step 8); his attack power staged first.
            void JudgementAct(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                SealsOff(p);
                reads["entered"] = EnterSeal(p, kSealOfJustice) ? 1 : 0;
                if (k == kJudgementOffStep)
                {
                    p.Auras().RemoveAurasDueToSpell(kTwoHand);
                }
                camel.SetHealth(camel.GetMaxHealth());
                HoldInCombat(p, camel);
                StageAttackPower(p);
                reads["twoHand"] = Holds(&p, kTwoHand);
                ReadyCast(p, kJudgement);
                ArmSealRolls(p);
                reads["cast"] = int64(CastAsHandler(&p, kJudgement, &camel, uint8(k + 1)));
                DropForced();
                p.Combat().AttackStop();
                if (k == kJudgementOffStep)
                {
                    PutAura(&p, kTwoHand, &p);
                }
            }

            /// His attack power written to the fields the engine reads (as scenario 2053 does) and read back.
            static int64 StageAttackPower(Player& p)
            {
                p.SetInt32Value(UNIT_FIELD_ATTACK_POWER, kAttackPower);
                p.SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
                p.SetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER, 0.0f);
                return int64(p.GetTotalAttackPowerValue(BASE_ATTACK));
            }

            /// The reads of the spell modifiers and auras the talents of the step give, each with the talent and
            /// without it, the talent put back after (PutAura, he its caster): Rule of Law's crit chance added to
            /// Crusader Strike, Sheath of Light's Holy spell power and spell hit chance at the attack power staged,
            /// and a white swing with Two-Handed Weapon Specialization and without it. A white swing is one forced
            /// plain hit of his main hand at `camel` (its health full, its armor off, held in combat), the damage the
            /// Camel lost; -1 for a swing the seam did not answer as a hit.
            void Probe(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                SpellModMgr* mods = p.GetSpellMods();
                if (!mods)
                {
                    return;
                }
                reads["mods"] = 1;
                reads["lawOn"] = CritAdded(*mods, kCrusaderStrike);
                p.Auras().RemoveAurasDueToSpell(kRuleOfLaw);
                reads["lawOff"] = CritAdded(*mods, kCrusaderStrike);
                PutAura(&p, kRuleOfLaw, &p);
                reads["lawBack"] = CritAdded(*mods, kCrusaderStrike);

                reads["ap"] = StageAttackPower(p);
                reads["spOn"] = int64(std::max(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY), 0));
                reads["hitOn"] = int64(std::lround(p.Combat().m_modSpellHitChance * 100.0f));
                p.Auras().RemoveAurasDueToSpell(kSheathOfLight);
                reads["spOff"] = int64(std::max(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY), 0));
                reads["hitOff"] = int64(std::lround(p.Combat().m_modSpellHitChance * 100.0f));
                PutAura(&p, kSheathOfLight, &p);
                reads["spBack"] = int64(std::max(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY), 0));
                reads["hitBack"] = int64(std::lround(p.Combat().m_modSpellHitChance * 100.0f));

                reads["held"] = int64(HoldWeaponDamage(p));
                reads["swingOn"] = Swing(p, camel);
                p.Auras().RemoveAurasDueToSpell(kTwoHand);
                reads["swingOff"] = Swing(p, camel);
                PutAura(&p, kTwoHand, &p);
                reads["swingBack"] = Swing(p, camel);
                m_rec.Note("step " + U(kProbeStep + 1) + ": attack power " + U(uint32(reads["ap"])) +
                           ", the swings " + std::to_string(reads["swingOn"]) + " with Two-Handed Weapon "
                           "Specialization, " + std::to_string(reads["swingOff"]) + " without and " +
                           std::to_string(reads["swingBack"]) + " with it put back");
            }

            /// One white swing of his main hand at `camel`, forced to a plain hit, and the health the Camel lost to it.
            int64 Swing(Player& p, Creature& camel)
            {
                camel.SetHealth(camel.GetMaxHealth());
                NoArmor(camel);
                HoldInCombat(p, camel);
                ArmSealRolls(p);
                Force(p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                SwingRead const swing = StrikeRead(p, &camel);
                DropForced();
                return swing.answered && swing.forced == Combat::ForcedOutcome::Hit ? swing.damage : -1;
            }

            /// The cast of `spell` at `at` as the cast handler takes it, his mana full and the spell's cooldowns off
            /// first; the cast is kept.
            void Cast(uint32 k, Player& p, uint32 spell, Unit& at, std::map<std::string, int64>& reads)
            {
                ReadyAgain(p, spell);
                SetMana(p, p.GetMaxPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(&p, spell, &at, uint8(k + 1)));
            }

            /// The reads of Crusade's trigger after the kill: whether the second Camel is dead, whether the trigger
            /// (94686) stands on him, its amount, and what his spell modifiers make of `kProbeBase` for Holy Light.
            void ReadBuff(St const& st, Player& p, std::map<std::string, int64>& reads)
            {
                Creature* second = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                reads["slain"] = !second || !second->IsAlive() ? 1 : 0;
                reads["buff"] = Holds(&p, kCrusadeBuff);
                reads["amount"] = int64(FirstAmount(p, kCrusadeBuff));
                int32 value = kProbeBase;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(kHolyLight, SPELLMOD_DAMAGE, value);
                }
                reads["probe"] = int64(value);
                m_rec.Note("after the kill: Crusade's trigger " + std::string(reads["buff"] ? "stands" : "is gone") +
                           " with amount " + std::to_string(reads["amount"]) + ", Holy Light's modifier makes " +
                           U(uint32(kProbeBase)) + " " + std::to_string(reads["probe"]));
            }

            /// The critical strike chance the spell modifiers add to `spell`, in whole points.
            static int64 CritAdded(SpellModMgr& mods, uint32 spell)
            {
                float added = 0.0f;
                mods.ApplySpellMod(spell, SPELLMOD_CRITICAL_CHANCE, added);
                return int64(std::lround(added));
            }

            /// `spell`'s holder, Forbearance and the companion aura off `unit`.
            static void TakeOff(Unit& unit, uint32 spell)
            {
                for (uint32 aura : { spell, kForbearance, kMarker })
                {
                    unit.Auras().RemoveAurasDueToSpell(aura);
                }
            }

            static constexpr uint32 kCrusaderStrike = 35395;
            static constexpr uint32 kTemplarsVerdict = 85256;
            static constexpr uint32 kCrusade = 31868;
            static constexpr uint32 kCrusadeBuff = 94686;
            static constexpr uint32 kRuleOfLaw = 87461;
            static constexpr uint32 kSheathOfLight = 53503;
            static constexpr uint32 kTwoHand = 20113;
            static constexpr uint32 kHolyLight = 635;
            static constexpr uint32 kHandOfProtection = 1022;
            static constexpr uint32 kHandOfFreedom = 1044;
            static constexpr uint32 kForbearance = 25771;
            static constexpr uint32 kMarker = 61988;
            static constexpr uint32 kJusticeJudgement = 54158;
            /// The percents of the talents' data: Crusade rank 3 (+30 on its strikes) and the buff it makes (+300 on
            /// Holy Light), Rule of Law rank 3 (+15 crit), Hand of Freedom's length with Guardian's Favor rank 2 (6000
            /// and 4000), Sheath of Light (30 percent of attack power as spell power, 8 spell hit) and Two-Handed
            /// Weapon Specialization (+25).
            static constexpr int64 kCrusadePercent = 30;
            static constexpr int64 kCrusadeBuffPercent = 300;
            static constexpr int64 kRuleOfLawChance = 15;
            static constexpr int64 kFreedomMs = 10000;
            static constexpr int64 kSheathPercent = 30;
            static constexpr int64 kSheathHit = 8;
            static constexpr int64 kTwoHandPercent = 25;
            /// The value Holy Light's modifier is read at, and the points a ratio may be off the engine's truncation.
            static constexpr int32 kProbeBase = 1000;
            static constexpr int64 kSlack = 2;
            static constexpr int64 kJudgeSlack = 1;
            static constexpr int32 kAttackPower = 10040;
            static constexpr float kSecondCamelSide = 3.0f;
            static constexpr uint32 kFriendLevel = 85;
            static constexpr uint32 kMateHealth = 200000;
            static constexpr size_t kSteps = 12;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kHolyLightMs = 4500;
            static constexpr uint32 kStrikeOnStep = 0;
            static constexpr uint32 kVerdictOnStep = 1;
            static constexpr uint32 kStrikeOffStep = 2;
            static constexpr uint32 kVerdictOffStep = 3;
            static constexpr uint32 kProbeStep = 4;
            static constexpr uint32 kFreedomStep = 5;
            static constexpr uint32 kProtectionStep = 6;
            static constexpr uint32 kJudgementOnStep = 7;
            static constexpr uint32 kJudgementOffStep = 8;
            static constexpr uint32 kKillStep = 9;
            static constexpr uint32 kHolyLightStep = 10;
            static constexpr uint32 kLastStep = 11;

            bool m_hands = false;
            ObjectGuid m_friend;
        };
    }

    void RegisterPaladinRetributionKitScenarios(Runner& r)
    {
        r.Register(new PaladinRetributionKit());
    }
}
