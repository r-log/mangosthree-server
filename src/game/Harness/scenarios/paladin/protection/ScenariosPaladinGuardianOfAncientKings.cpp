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
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinGuardianOfAncientKings.cpp
 * @brief The scenario of Guardian of Ancient Kings (2061): the spell casts the form of the paladin's primary tree
 * (Retribution's 86698, Holy's 86669, Protection's 86659) and starts its 5 minute cooldown, and is refused for a
 * paladin with no tree; the Retribution form's guardian stands in front of the paladin and assists him.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2061 casts, teaches or puts on him beyond the base prints (the seals, the
        /// auras and what they trigger): Guardian of Ancient Kings (86150) and its three forms (86698, 86669, 86659)
        /// with the spell the Retribution form triggers (86760: the client data has no spell of that id, so its entry
        /// is `absent`) and the auras the forms put on him and on the Retribution guardian (Ancient Crusader 86701 and
        /// 86703, and Ancient Power 86700, which their procs cast; the Holy form's 86674 and the heal 86678 its procs
        /// cast), and what each tree teaches with its first talent: the
        /// Holy tree's Holy Shock (20473), Walk in the Light (85102), Meditation (95859), the mastery Illuminated
        /// Healing (76669) and the first talent's rank 1 (Arbiter of the Light, 20359); the Protection tree's
        /// Avenger's Shield (31935), Vengeance (84839), Touched by the Light (53592), Judgements of the Wise (31878),
        /// the mastery Divine Bulwark (76671) and Divinity rank 1 (63646); the Retribution tree's Templar's Verdict
        /// (85256), Sheath of Light (53503), Two-Handed Weapon Specialization (20113), Judgements of the Bold
        /// (89901), the mastery Hand of Light (76672) and Improved Judgement rank 1 (87174), as prints.py writes them
        /// from the client data. Every proc-capable one is printed though the scenario learns it by call.
        std::vector<SpellPrint> const& GuardianPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 86150: 26 fields, fnv 0eb4e195
{ 86150, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86698: 72 fields, fnv 83203fab
{ 86698, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 46506 }, { "eff0.EffectMiscValue_1", 3158 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 64 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 86760 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 86669: 49 fields, fnv 24d0bb4d
{ 86669, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 46499 }, { "eff0.EffectMiscValue_1", 3158 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 64 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 86674: 26 fields, fnv 9b50fda6
{ 86674, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86678: 49 fields, fnv d3d9c6d0
{ 86678, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 10 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.ImplicitTarget_0", 31 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 86659: 72 fields, fnv 2b3af90f
{ 86659, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 46490 }, { "eff0.EffectMiscValue_1", 3158 }, { "eff0.EffectRadiusIndex_0", 7 }, { "eff0.ImplicitTarget_0", 64 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectBasePoints", -50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 86760: the client data holds no spell of this id: the Retribution form (86698) names it as the spell its second
// effect triggers.
{ 86760, { { "absent", 1 } } },
// 86701: 26 fields, fnv 9b50fda6
{ 86701, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86703: 26 fields, fnv 9b50fda6
{ 86703, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86700: 26 fields, fnv 6870d2d0
{ 86700, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20473: 26 fields, fnv 94077600
{ 20473, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85102: 72 fields, fnv cbfff129
{ 85102, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 351847076331520 }, { "eff0.EffectSpellClassMask.Flags2", 280064 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 281478198198272 }, { "eff1.EffectSpellClassMask.Flags2", 17920 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -20000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.EffectSpellClassMask.Flags2", 16384 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 95859: 49 fields, fnv 032b6dae
{ 95859, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 134 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags2", 16384 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 76669: 49 fields, fnv 0c0aeecf
{ 76669, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1069547520 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 20359: 49 fields, fnv e8d716d6
{ 20359, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.EffectSpellClassMask.Flags2", 8192 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 33 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 31935: 72 fields, fnv ab649bd0
{ 31935, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 439 }, { "eff0.EffectBonusCoefficient", 1045891645 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 3 }, { "eff0.EffectDieSides", 97 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 68 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectChainTargets", 3 }, { "eff1.EffectMechanic", 26 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 27 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectChainTargets", 3 }, { "eff2.EffectMechanic", 9 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 84839: 49 fields, fnv c9dc4be1
{ 84839, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectSpellClassMask.Flags2", 16384 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53592: 72 fields, fnv 27b1f64c
{ 53592, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 174 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 175 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 137 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_1", 4 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 31878: 72 fields, fnv 5f518357
{ 31878, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -1500 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 1266637395197952 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 55 }, { "eff2.EffectBasePoints", 8 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 76671: 49 fields, fnv 0a478e2f
{ 76671, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 51 }, { "eff0.EffectBonusCoefficient", 1074790400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 225 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 63646: 49 fields, fnv 97e6b6e1
{ 63646, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 136 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85256: 26 fields, fnv a7931d17
{ 85256, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53503: 72 fields, fnv eb4c5ec7
{ 53503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 237 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 238 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 55 }, { "eff2.EffectBasePoints", 8 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 20113: 26 fields, fnv 4beee85b
{ 20113, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89901: 26 fields, fnv 54f2d9cc
{ 89901, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76672: 49 fields, fnv 553e62a0
{ 76672, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1074161254 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 210 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 87174: 26 fields, fnv 371e2cae
{ 87174, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// One tree of the paladin: its first talent (a talent id, rank index 0) with that talent's rank 1 spell, the
        /// primary spells the tree teaches with its first point (the first of them is the one Guardian of Ancient
        /// Kings' text is keyed on) and its mastery, the form Guardian of Ancient Kings casts for it and the creature
        /// that form summons.
        struct Tree
        {
            char const* name;
            uint32 talent;
            uint32 rankOne;
            std::vector<uint32> primary;
            uint32 mastery;
            uint32 form;
            uint32 guardian;
        };

        /// The three trees, in the order the scenario's steps take them.
        std::vector<Tree> const& Trees()
        {
            static std::vector<Tree> const trees =
            {
                { "retribution", 11612, 87174, { 85256, 53503, 20113, 89901 }, 76672, 86698, 46506 },
                { "holy", 10099, 20359, { 20473, 85102, 95859 }, 76669, 86669, 46499 },
                { "protection", 12198, 63646, { 31935, 84839, 53592, 31878 }, 76671, 86659, 46490 },
            };
            return trees;
        }

        /**
         * S2061 `paladin-guardian-of-ancient-kings`: the plain stage (a level 85 human paladin with no talent, taught
         * Guardian of Ancient Kings, 86150) and five wait steps whose acts do the work, one for each state of his
         * primary tree and a last read, every act reading what it did in the same act:
         *  - 0: no primary tree: the cast (his cooldown of it taken off first, as the cast handler makes it) and the
         *    form auras he holds;
         *  - 1, 2 and 3: the first talent of the Retribution, the Holy and the Protection tree learned
         *    (Player::LearnTalent: the first point in a tree names it his primary one and teaches the tree's primary
         *    spells and mastery), the cast, the form aura he holds and the cooldown the cast stored, then the form's
         *    aura taken off and the talents reset (Player::resetTalents, which takes the tree's spells away);
         *  - 4: the tree reset: the cast again.
         * Each tree's first primary spell is the one the spell's text is keyed on (20473 Holy Shock, 31935 Avenger's
         * Shield, 85256 Templar's Verdict). He has no victim and nothing selected at any cast. The Retribution form's
         * guardian (46506) is read in the act that casts it (where it stands and its stance), then ended with the
         * auras the form put on him (Ancient Crusader, Ancient Power); the Holy and Protection forms' guardians
         * (46499, 46490) are read the same way and ended, but noted, not judged: where each stands and its stance.
         *
         * `guardianOfAncientKings`: `none=<cast>,retribution=<form>/<cooldown>,holy=<form>/<cooldown>,
         * protection=<form>/<cooldown>,reset=<cast>,guardian=<place>/<stance>` (one line): `cast` is `taken` or the
         * refusal, `form` the id of the form aura he holds after the cast or `none`, `cooldown` the stored cooldown
         * in seconds; `place` the Retribution guardian's (`front` when it stands between 2 and 4.5 yards from him,
         * under 45 degrees off the way he faces; `other` anywhere else, `none` when it was not summoned) and
         * `stance` its stance (`assist`, `aggressive`, ...). OK at `none=not-known,retribution=86698/300,
         * holy=86669/300,protection=86659/300,reset=not-known,guardian=front/assist`: the spell is refused for a
         * paladin with no tree, casts the form of the tree he chose and starts its 300 s cooldown, and the Retribution
         * form's guardian is summoned with no victim and no selection, in front of him (the form is cast at the
         * paladin, so Spells::SummonsBeforeCaster takes the cast), and assists him. At the W3 master the summon needs a
         * victim or a selection and none is staged, so no guardian comes (BUG):
         * `none=not-known,retribution=86698/300,holy=86669/300,protection=86659/300,reset=not-known,
         * guardian=none/none`.
         */
        class PaladinGuardianOfAncientKings : public PaladinProofScenario
        {
        public:
            PaladinGuardianOfAncientKings()
                : PaladinProofScenario("paladin-guardian-of-ancient-kings", 2061, "guardianOfAncientKings") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kGuardian }; }

            /// The spells the acts learn, so that the plan knows them.
            std::vector<uint32> SpellsLearnedLater() const override
            {
                std::vector<uint32> spells;
                for (Tree const& tree : Trees())
                {
                    spells.push_back(tree.rankOne);
                    spells.push_back(tree.mastery);
                    spells.insert(spells.end(), tree.primary.begin(), tree.primary.end());
                }
                return spells;
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return GuardianPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                bool const treeStep = k >= kFirstTreeStep && k < kFirstTreeStep + Trees().size();
                if (treeStep)
                {
                    Tree const& tree = Trees()[k - kFirstTreeStep];
                    reads["learned"] = p->LearnTalent(tree.talent, 0) ? 1 : 0;
                    reads["known"] = p->HasSpell(tree.primary[0]) ? 1 : 0;
                }
                reads["cd"] = CastGuardian(k, *p);
                reads["forms"] = 0;
                for (Tree const& tree : Trees())
                {
                    reads["forms"] += Holds(p, tree.form);
                }
                if (treeStep)
                {
                    Tree const& tree = Trees()[k - kFirstTreeStep];
                    reads["form"] = Holds(p, tree.form);
                    GuardianRead const guardian = GuardianOf(*p, tree.guardian);
                    reads["summon"] = guardian.guardian ? 1 : 0;
                    reads["place"] = std::string(GuardianPlace(guardian)) == "front" ? 1 : 0;
                    reads["stance"] = int64(guardian.reactState);
                    m_rec.Note(std::string(tree.name) + ": the first talent " +
                        (reads["learned"] ? "learned" : "REFUSED") +
                               ", his first primary spell " + (reads["known"] ? "known" : "unknown") + ", the form " +
                               U(tree.form) + " " + Word(reads["form"] == 1) + ", its guardian creature " +
                               (reads["summon"] ? "summoned" : "not found") + " (place " + GuardianPlace(guardian) +
                               ", stance " + GuardianStance(guardian) + ")");
                    // the form's guardian ends here (an Aggressive one of the other forms would strike the Camel in
                    // the steps after), and with the Retribution form's the auras it put on him (Ancient Crusader,
                    // Ancient Power), so that no proc holder of theirs stands on him later
                    EndGuardiansOf(*p, tree.guardian);
                    if (k == kFirstTreeStep)
                    {
                        for (uint32 aura : { 86701u, 86700u })
                        {
                            p->Auras().RemoveAurasDueToSpell(aura);
                        }
                    }
                    p->Auras().RemoveAurasDueToSpell(tree.form);
                    reads["reset"] = p->resetTalents(true) ? 1 : 0;
                    reads["after"] = p->HasSpell(tree.primary[0]) ? 1 : 0;
                }
                else
                {
                    m_rec.Note(std::string("no primary tree: forms held ") + std::to_string(reads["forms"]) +
                               ", the cooldown stored " + std::to_string(reads["cd"]) + " s");
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !st.staged)
                {
                    return "BUG(the steps did not all run, or he was not staged)";
                }
                bool staged = true;
                for (size_t i = 0; i < Trees().size(); ++i)
                {
                    uint32 const k = kFirstTreeStep + uint32(i);
                    staged = staged && Kept(st, k, "learned") == 1 && Kept(st, k, "known") == 1 &&
                             Kept(st, k, "reset") == 1 && Kept(st, k, "after") == 0;
                }
                if (!staged)
                {
                    return "INVALID(a tree's first talent was refused, its first primary spell was not known with it, "
                           "or "
                           "the reset left it)";
                }
                std::string const place = Kept(st, kFirstTreeStep, "summon") != 1
                    ? std::string("none") : Kept(st, kFirstTreeStep, "place") == 1 ? "front" : "other";
                GuardianRead stance;
                stance.reactState = int(Kept(st, kFirstTreeStep, "stance"));
                std::string const value =
                    "none=" + Cast(st, kNoTreeStep) + ",retribution=" + TreeRead(st, 0) + ",holy=" + TreeRead(st, 1) +
                    ",protection=" + TreeRead(st, 2) + ",reset=" + Cast(st, kLastStep) + ",guardian=" + place + "/" +
                    GuardianStance(stance);
                bool const ok = value == kWanted;
                std::string const detail =
                    "Guardian of Ancient Kings is refused for a paladin with no primary tree, casts the form of the "
                    "tree he chose (Retribution's 86698, Holy's 86669, Protection's 86659) and stores its 300 s "
                    "cooldown with each cast that is taken; the Retribution form's guardian is summoned in front of "
                    "him, with no victim and no selection, and assists him; the guardians of the other two forms are "
                    "noted, not judged";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// Guardian of Ancient Kings cast at himself as the cast handler makes it, his cooldown of it and the
            /// global cooldown off first; the cooldown the cast stored, in seconds (0 for none).
            int64 CastGuardian(uint32 k, Player& p)
            {
                ReadyAgain(p, kGuardian);
                SetMana(p, p.GetMaxPower(POWER_MANA));
                int64 const before = WorldClock::NowUnixMs();
                CastAsHandler(&p, kGuardian, &p, uint8(k + 1));
                int64 const after = WorldClock::NowUnixMs();
                auto const& stored = p.Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                auto const entry = stored.find(kGuardian);
                if (entry == stored.end())
                {
                    return 0;
                }
                int64 const upTo = (entry->second.endMs - before) / 1000;
                int64 const from = (entry->second.endMs - after) / 1000;
                return (from <= kCooldownSeconds && kCooldownSeconds <= upTo) ? kCooldownSeconds : upTo;
            }

            /// The cast of step `k` as the line prints it: `taken`, `not-known` or the refusal.
            std::string Cast(St const& /*st*/, uint32 k) const
            {
                int32 const result = CastFailedResult(k, kGuardian);
                if (result == -1)
                {
                    return "taken";
                }
                return result == SPELL_FAILED_NOT_KNOWN ? std::string("not-known") : RefusalName(result);
            }

            /// `<form>/<cooldown>` of tree `i`'s step: the id of its form's aura when held (`none` for none), and the
            /// cooldown the cast stored. A cast that was refused (a spellbook that does not know the spell included)
            /// stores none and holds none.
            std::string TreeRead(St const& st, size_t i) const
            {
                uint32 const k = kFirstTreeStep + uint32(i);
                return std::string(Kept(st, k, "form") == 1 ? U(Trees()[i].form) : std::string("none")) + "/" +
                       std::to_string(Kept(st, k, "cd"));
            }

            static constexpr uint32 kGuardian = 86150;
            static constexpr uint32 kStepMs = 2500;
            static constexpr int64 kCooldownSeconds = 300;
            static constexpr uint32 kNoTreeStep = 0;
            static constexpr uint32 kFirstTreeStep = 1;
            static constexpr uint32 kLastStep = 4;
            static constexpr size_t kSteps = 5;

            /// The value the line reads at the head.
            static constexpr char const* kWanted =
                "none=not-known,retribution=86698/300,holy=86669/300,protection=86659/300,reset=not-known,"
                "guardian=front/assist";
        };
    }

    void RegisterPaladinGuardianOfAncientKingsScenarios(Runner& r)
    {
        r.Register(new PaladinGuardianOfAncientKings());
    }
}
