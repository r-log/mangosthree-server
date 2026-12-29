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
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorBladestorm.cpp
 * @brief The scenarios of Bladestorm: its ticks, rage, cooldown and cast refusal (1890), the procs a tick starts (1891)
 * and the disarm that ends it (1892).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of 1890: Bladestorm (46924), its whirlwind (50622) and the off-hand's (95738), Glyph of
        /// Bladestorm (63324), the Arms staging's Mortal Strike (12294), Anger Management (12296), Two-Handed Weapon
        /// Specialization (12712), Strikes of Opportunity (76838) and War Academy rank 3 (84572), as prints.py writes
        /// them from the client data; the base prints (the stances, Defensive State, Victorious State and Victorious)
        /// come from WarriorPrints.
        std::vector<SpellPrint> const& BladestormPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 46924: 72 fields, fnv c2b35dea
{ 46924, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 50622 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 147 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1733 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 263 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 17179869184 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 50622: 72 fields, fnv bc58aaac
{ 50622, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 95738 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.EffectIndex", 2 } } },
// 95738: 49 fields, fnv 9e31d5d1
{ 95738, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 63324: 26 fields, fnv 62ef2b4e
{ 63324, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -15000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 70368744177664 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
            });
            return prints;
        }

        /// The fingerprints of 1891: Bladestorm and its whirlwinds, Deep Wounds' three ranks (12834, 12849, 12867) and
        /// what they trigger (12162, 12850, 12868, the bleed 12721), Sudden Death rank 2 (29725) and its buff (52437),
        /// Sweeping Strikes (12328) and its copies (12723, 26654), the Arms staging (12294, 12296, 12712, 76838, 84572,
        /// Blitz rank 2 80977), the warrior's Mastery (86479) and Opportunity Strike (76858), as prints.py writes them.
        std::vector<SpellPrint> const& ProcsPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 46924: 72 fields, fnv c2b35dea
{ 46924, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 50622 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 147 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1733 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 263 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 17179869184 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 50622: 72 fields, fnv bc58aaac
{ 50622, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 95738 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.EffectIndex", 2 } } },
// 95738: 49 fields, fnv 9e31d5d1
{ 95738, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
// 80977: 49 fields, fnv 9d454427
{ 80977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12834: 26 fields, fnv 512292a5
{ 12834, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12162 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12162: 26 fields, fnv 486cb2c3
{ 12162, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12849: 26 fields, fnv c0d12ec3
{ 12849, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12850 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12850: 26 fields, fnv 486cb2c3
{ 12850, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12867: 26 fields, fnv c3b1a970
{ 12867, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12868 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12868: 26 fields, fnv 486cb2c3
{ 12868, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12721: 26 fields, fnv bff18737
{ 12721, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 29725: 49 fields, fnv 3fee29ef
{ 29725, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 34359746576 }, { "eff0.EffectTriggerSpell", 52437 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 34359746576 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 52437: 26 fields, fnv 52b7dd8c
{ 52437, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 4611686018427387904 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12328: 26 fields, fnv ba87eed9
{ 12328, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12723: 26 fields, fnv 96468cad
{ 12723, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 26654: 26 fields, fnv 56bff75c
{ 26654, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86479: 26 fields, fnv d7de8265
{ 86479, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76858: 49 fields, fnv 470e84f8
{ 76858, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The fingerprints of 1892: Bladestorm and its whirlwinds, the Camel's Disarm (676), Hamstring (1715) and
        /// Frost Nova (122), and the Arms staging (12294, 12296, 12712, 76838, 84572), as prints.py writes them.
        std::vector<SpellPrint> const& DisarmPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 46924: 72 fields, fnv c2b35dea
{ 46924, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 50622 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 147 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1733 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 263 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 17179869184 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 50622: 72 fields, fnv bc58aaac
{ 50622, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 95738 }, { "eff2.ImplicitTarget_0", 22 }, { "eff2.EffectIndex", 2 } } },
// 95738: 49 fields, fnv 9e31d5d1
{ 95738, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 676: 72 fields, fnv 73594f3d
{ 676, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 67 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 278 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1715: 26 fields, fnv 5ca4e43e
{ 1715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 122: 49 fields, fnv 2ec0d9e1
{ 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
            });
            return prints;
        }

        /// What the Bladestorm scenarios share: the Arms staging (War Academy rank 3 names the primary tree, the rest
        /// of the talents each scenario names), a two-hander in his main hand in Battle Stance with no rage, Bladestorm
        /// (46924, a talent whose prerequisite the stage does not ask for) taught with his kit. Each scenario names its
        /// Camels (NearCamels). A step that casts acts in its ReadOwn, after the step's own act: the step is a wait.
        class BladestormScenario : public WarriorStrikeScenario
        {
        public:
            BladestormScenario(char const* name, int order, char const* category) : WarriorStrikeScenario(name, order, category) {}

        protected:
            /// The talent rank spells staged, the first an Arms talent of the first tier.
            virtual std::vector<uint32> TalentRanks() const { return { kWarAcademyRank3 }; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents(TalentRanks()); }

            void AfterStage(Player& p) override
            {
                m_weapon = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his two-hander: ") + (m_weapon ? "equipped" : "not equipped"));
            }

            /// He and the Camel held in combat with each other (out of combat a decay tick could take rage before a
            /// cast).
            static void HoldInCombat(Player& p, Creature& camel)
            {
                camel.Combat().AddThreat(&p, 100.0f);
                p.Combat().SetInCombatWith(&camel);
                camel.Combat().SetInCombatWith(&p);
            }

            /// He and every Camel held in combat with each other.
            void HoldAllInCombat(St const& st, Player& p)
            {
                for (size_t i = 0; i < st.targets.size(); ++i)
                {
                    if (Creature* camel = Get(st.targets[i]))
                    {
                        HoldInCombat(p, *camel);
                    }
                }
            }

            /// One more set for the next special attack roll of his: a hit, no block, and a crit when `crit`, a plain
            /// hit otherwise; whatever is armed stays (ForceCleanHits drops it).
            static void ArmSet(Player& p, bool crit)
            {
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialCrit, crit ? Combat::ForcedOutcome::Crit : Combat::ForcedOutcome::Hit);
            }

            /// The cooldown of `spell` in milliseconds, from the stored entry's end and the clock read before and after
            /// the cast (the cast takes no second): `wantSeconds` seconds when the whole cooldown fits both, else the
            /// longer of the two; -1 for none. No wall-clock value is kept or printed.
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

            /// His cast of Bladestorm at `camel` as the cast handler takes it, its cooldown taken off first: the rage
            /// it spent (tenths) and its stored cooldown (milliseconds, counted from 75 seconds: 90 with Glyph of
            /// Bladestorm's 15 cut) kept in `reads`.
            void CastBladestorm(uint32 k, Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                p.Casting().RemoveSpellCooldown(kBladestorm, true);
                uint32 const rageBefore = p.GetPower(POWER_RAGE);
                int64 const before = WorldClock::NowUnixMs();
                uint32 const cast = CastAsHandler(&p, kBladestorm, &camel, uint8(k + 1));
                int64 const after = WorldClock::NowUnixMs();
                reads["cast"] = int64(cast);
                reads["spent"] = int64(rageBefore) - int64(p.GetPower(POWER_RAGE));
                reads["cooldown"] = StoredCooldownMs(p, kBladestorm, before, after, kGlyphedCooldownSeconds);
                m_rec.Note("his cast of " + U(kBladestorm) + " (spell " + U(cast) + "): rage spent " + std::to_string(reads["spent"]) +
                           ", stored cooldown " + std::to_string(reads["cooldown"]) + " ms, " + HolderOf(&p, kBladestorm));
            }

            /// Whether a SPELL_GO of `spell` in step k's windows names him in its list `list` (" hit=[" or " miss=[")
            /// as the entry `entry`: "self" in the hit list, "self:<SpellMissInfo>" in the miss list.
            bool GoNamesHim(uint32 k, uint32 spell, std::string const& list, std::string const& entry) const
            {
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> gos = m_rec.SeenIn(windows[w], SMSG_SPELL_GO);
                    for (size_t i = 0; i < gos.size(); ++i)
                    {
                        std::string go;
                        uint32 cast = 0;
                        if (gos[i]->payload.empty() ||
                            !Trace::DecodeSpellCast(true, &gos[i]->payload[0], gos[i]->payload.size(), m_rec.Roles(), go) ||
                            sscanf(go.c_str(), "spell=%u", &cast) != 1 || cast != spell)
                        {
                            continue;
                        }
                        size_t const at = go.find(list);
                        size_t const end = at == std::string::npos ? at : go.find(']', at);
                        if (end != std::string::npos &&
                            ("," + go.substr(at + list.size(), end - at - list.size()) + ",").find("," + entry + ",") != std::string::npos)
                        {
                            return true;
                        }
                    }
                }
                return false;
            }

            /// Whether a SPELL_GO of `spell` in step k's windows names him missed for an immunity: SPELL_MISS_IMMUNE
            /// (7), a whole-spell immunity (the spell's own mechanic, Unit::IsImmuneToSpell), or SPELL_MISS_IMMUNE2
            /// (8), every effect dropped for an effect immunity (Spell::AddUnitTarget, then
            /// Spell::ClassifyGoTargets). A cast that never went off names him in neither.
            bool ImmuneGo(uint32 k, uint32 spell) const
            {
                return GoNamesHim(k, spell, " miss=[", "self:" + U(uint32(SPELL_MISS_IMMUNE))) ||
                       GoNamesHim(k, spell, " miss=[", "self:" + U(uint32(SPELL_MISS_IMMUNE2)));
            }

            /// The hits of the whirlwind (50622) in step k's windows.
            size_t Whirlwinds(uint32 k) const { return HitAmounts(k, kWhirlwind).size(); }

            static constexpr uint32 kBladestorm = 46924;
            static constexpr uint32 kWhirlwind = 50622;                 ///< NORMALIZED_WEAPON_DMG and 150% weapon, 8 yd around him
            static constexpr uint32 kWarAcademyRank3 = 84572;           ///< the Arms tab's first talent (10134), rank 3
            static constexpr uint32 kBlitzRank2 = 80977;                ///< Blitz (9664), rank 2: with War Academy the five points of tier 0
            static constexpr uint32 kDeepWoundsRank3 = 12867;           ///< Deep Wounds (8176), rank 3
            static constexpr uint32 kMasteryPassive = 86479;            ///< the warrior's Mastery: aura 318 bp 8 (no talent: no points)
            static constexpr int64 kGlyphedCooldownSeconds = 75;        ///< 46924's 90000 ms less Glyph of Bladestorm's -15000

            bool m_weapon = false;
        };

        /**
         * S1890 `warrior-bladestorm`: the Arms staging with Glyph of Bladestorm (63324, put on him by call, he its
         * caster) and two Camels, 3 yards ahead and 3 yards to its side. He casts Bladestorm (46924: 6000 ms, a
         * whirlwind (50622) at his own place each second from the apply, 25 rage, 90 s less the glyph's 15) with 60
         * rage, each hit of its whirlwinds forced to a plain hit. Read over its seven seconds in steps of 500 ms: the
         * ticks (the steps whose windows hold a log of 50622, two to a tick: both Camels), the rage the cast spent and
         * the cooldown it stored; a Mortal Strike (12294) cast at 2000 ms is refused (the aura's effect 2 holds the
         * casts to the abilities its mask names); a white swing at 3000 ms gives him rage (his swings go on); the aura
         * is gone at 7000 ms.
         *
         * `bladestorm`: `ticks=<n>x<hits a tick>,first=<steps after the cast>,last=<steps after the
         * cast>,spent=<tenths>, cooldown=<ms>,mortalStrike=<refusal>/<hits>,swing=<rage before>><rage
         * after>,gone=<y/n>`. OK at `ticks=7x2` with the first tick in the cast's step or the next and the last five
         * and a half seconds or more after it, `spent=250` (25 rage), `cooldown=75000`, a refusal of Mortal Strike with
         * no hit of it, the swing's rage above what he had and the aura gone, on both trees (nothing of the master's
         * changes what a tick deals, spends or stores).
         */
        class WarriorBladestorm : public BladestormScenario
        {
        public:
            WarriorBladestorm() : BladestormScenario("warrior-bladestorm", 1890, "bladestorm") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBladestorm }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                 // k0: the glyph on him
                for (uint32 k = 1; k < kSteps; ++k)
                {
                    steps.push_back(Wait(500));             // k1: the cast; the others are 500 ms apart
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return BladestormPrints(); }

            std::vector<std::pair<float, float> > ExtraTargets() const override { return NearCamels(1); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == kSteps - 1)
                    {
                        reads["gone"] = p->Auras().HasAura(kBladestorm) ? 0 : 1;
                        m_rec.Note(std::string("Bladestorm on him at the last read: ") + (p->Auras().HasAura(kBladestorm) ? "held" : "gone"));
                    }
                    return;
                }
                if (k == 0)
                {
                    PutAura(p, kGlyph, p);
                    m_rec.Note("Glyph of Bladestorm put on him by call, he its caster: " + HolderOf(p, kGlyph));
                }
                else if (k == kCast)
                {
                    HoldAllInCombat(st, *p);
                    SetRage(*p, 600);
                    ForceCleanHits(*p, kSets);
                    CastBladestorm(k, *p, *camel, reads);
                }
                else if (k == kMortalStrikeStep)
                {
                    p->Casting().RemoveSpellCooldown(kMortalStrike, true);
                    reads["rageBefore"] = int64(p->GetPower(POWER_RAGE));
                    reads["cast"] = int64(CastAsHandler(p, kMortalStrike, camel, uint8(k + 1)));
                    m_rec.Note("his cast of Mortal Strike inside Bladestorm: spell " + std::to_string(reads["cast"]) + ", rage " +
                               U(uint32(reads["rageBefore"])));
                }
                else if (k == kSwingStep)
                {
                    Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    reads["rageBefore"] = int64(p->GetPower(POWER_RAGE));
                    StrikeAt(*p, camel);
                    reads["rageAfter"] = int64(p->GetPower(POWER_RAGE));
                    m_rec.Note("his white swing inside Bladestorm: rage " + std::to_string(reads["rageBefore"]) + " -> " +
                               std::to_string(reads["rageAfter"]));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_weapon)
                {
                    return "INVALID(his two-hander did not hold in his main hand; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                uint32 ticks = 0;
                uint32 hits = 0;
                int32 first = -1;
                int32 last = -1;
                bool even = true;
                for (uint32 k = kCast; k < kSteps; ++k)
                {
                    uint32 const n = uint32(Whirlwinds(k));
                    if (n)
                    {
                        ++ticks;
                        first = first < 0 ? int32(k - kCast) : first;
                        last = int32(k - kCast);
                        hits = hits ? hits : n;
                        even = even && n == hits;
                    }
                }
                int64 const spent = Kept(st, kCast, "spent");
                int64 const cooldown = Kept(st, kCast, "cooldown");
                int32 const refused = CastFailedResult(kMortalStrikeStep, kMortalStrike);
                size_t const strikes = AmountsIn(kMortalStrikeStep, kMortalStrike).size();
                int64 const rageBefore = Kept(st, kSwingStep, "rageBefore");
                int64 const rageAfter = Kept(st, kSwingStep, "rageAfter");
                bool const gone = Kept(st, kSteps - 1, "gone") == 1;
                std::string const value = "ticks=" + U(ticks) + "x" + U(hits) + ",first=" + std::to_string(first) + ",last=" + std::to_string(last) +
                                          ",spent=" + std::to_string(spent) + ",cooldown=" + std::to_string(cooldown) + ",mortalStrike=" +
                                          RefusalName(refused) + "/" + U(uint32(strikes)) + ",swing=" + std::to_string(rageBefore) + ">" +
                                          std::to_string(rageAfter) + ",gone=" + (gone ? "y" : "n");
                bool const ok = ticks == 7 && hits == 2 && even && first >= 0 && first <= 1 && last >= 11 && spent == 250 &&
                                cooldown == 75000 && refused >= 0 && strikes == 0 && rageAfter > rageBefore && gone;
                std::string const detail =
                    "Bladestorm (46924) casts its whirlwind (50622) at both Camels at the apply and each second after, seven ticks in six "
                    "seconds, spends 25 rage and stores 75 seconds with Glyph of Bladestorm; Mortal Strike is refused inside it, his white "
                    "swings give rage, and the aura is gone after six seconds";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kGlyph = 63324;                     ///< Glyph of Bladestorm: aura 107 bp -15000, cooldown
            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kCast = 1;
            static constexpr uint32 kMortalStrikeStep = 5;              ///< 2000 ms after the cast
            static constexpr uint32 kSwingStep = 7;                     ///< 3000 ms after the cast
            static constexpr uint32 kSets = 20;                         ///< sets of plain hits armed: eight ticks of two Camels and some
            static constexpr uint32 kSteps = 16;                        ///< 7500 ms of 500 ms steps after the cast
        };

        /**
         * S1891 `warrior-bladestorm-procs`: the Arms staging with Deep Wounds rank 3 (12867), Sudden Death rank 2
         * (29725, put on him by call, he its caster: a tier-4 talent), Sweeping Strikes (12328, put on him by call as a
         * cast leaves it), the mastery (a rating of 1000 and the warrior's Mastery passive) and three Camels within
         * five yards of each other. He casts Bladestorm; its first tick (at the apply) is armed to fail the mastery's
         * one roll; after it the second tick is armed: the first Camel's hit a crit and the other two plain hits, and
         * two lands for the mastery. The aura is taken off him before the third tick. Judged over the two ticks'
         * windows: the hits of 50622 (six, one a crit), the Camels that hold his Deep Wounds bleed (12721), the strikes
         * of the mastery (76858), the Sweeping Strikes copies (26654, the weapon strike a tick makes, and 12723, the
         * copy of a cast's damage: the mastery's strike is a melee attack of his own, which starts the procs of the
         * warrior as the tick does, so Sweeping Strikes copies it once), and how many of the mastery's two armed lands the
         * seam answered (one: a tick rolls its chance once however many Camels it hits). Sudden Death stays staged, but it
         * is neither judged nor printed and no land or fail is armed for it: a tick and the strike now start it (WR17), by
         * a chance the scenario does not force.
         *
         * `bladestormProcs`: `hits=<n>/<crits>,bleeds=<Camels>,strikes=<n>,copies=<26654>/<12723>,asks=<mastery lands
         * answered>`. OK at `hits=6/1,bleeds=1,strikes=1,copies=2/1,asks=1` (a tick starts the warrior's procs, as a
         * cast of his own does: the 50622 row of the table of triggered casts that start procs). The master's tick
         * starts none (an aura-triggered cast cannot proc): `hits=6/1,bleeds=0,strikes=0,copies=0/0,asks=0` (BUG).
         */
        class WarriorBladestormProcs : public BladestormScenario
        {
        public:
            WarriorBladestormProcs() : BladestormScenario("warrior-bladestorm-procs", 1891, "bladestormProcs") {}

        protected:
            std::vector<uint32> TalentRanks() const override { return { kWarAcademyRank3, kBlitzRank2, kDeepWoundsRank3 }; }

            int32 MasteryRating() const override { return kMasteryRating; }

            std::vector<uint32> KitSpells() const override { return { kBladestorm, kMasteryPassive }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override { return NearCamels(2); }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                 // k0: Sweeping Strikes and Sudden Death on him
                steps.push_back(Wait(500));                 // k1: the cast and the first tick; its read arms the second
                steps.push_back(Wait(500));                 // k2
                steps.push_back(Wait(500));                 // k3: the second tick falls about its start
                steps.push_back(Wait(500));                 // k4: both ticks are over; the reads, and the aura goes
                steps.push_back(Wait(500));                 // k5
                steps.push_back(Wait(800));                 // k6
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ProcsPrints(); }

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
                    if (k == kCast)
                    {
                        // the first tick is over: the second armed, the first Camel's hit a crit and two lands for the
                        // mastery; plain hits armed past them for the copy and the strike the second tick starts
                        DropForced();
                        DropForcedProcs();
                        ArmSet(*p, true);
                        for (uint32 set = 0; set < kCamels - 1 + kSpare; ++set)
                        {
                            ArmSet(*p, false);
                        }
                        ForceProc(*p, kMastery, true);
                        ForceProc(*p, kMastery, true);
                        m_askFrom = ForcedProcs::LogSize();
                        m_rec.Note("the second tick armed: a crit for the first Camel, two lands for the mastery; the first "
                                   "tick's asks " + U(uint32(m_askFrom)));
                    }
                    return;
                }
                if (k == 0)
                {
                    PutAura(p, kSuddenDeath, p);
                    PutReadyAura(p, kSweepingStrikes, kMinuteMs, p);
                    HoldAllInCombat(st, *p);
                    m_rec.Note("Sudden Death put on him by call, he its caster: " + HolderOf(p, kSuddenDeath) +
                               "; Sweeping Strikes: " + HolderOf(p, kSweepingStrikes) + "; his mastery " + MasteryText(*p));
                }
                else if (k == kCast)
                {
                    // the first tick: plain hits for the three Camels and the copy, the mastery's roll (once a tick)
                    // armed to fail, so that it starts nothing by chance
                    HoldAllInCombat(st, *p);
                    SetRage(*p, 600);
                    ForceCleanHits(*p, kCamels + kSpare);
                    DropForcedProcs();
                    ForceProc(*p, kMastery, false);
                    CastBladestorm(k, *p, *camel, reads);
                }
                else if (k == kReadStep)
                {
                    uint32 bleeds = 0;
                    for (size_t i = 0; i < st.targets.size(); ++i)
                    {
                        Creature* const hit = Get(st.targets[i]);
                        bleeds += hit && BleedView(*hit, p->GetObjectGuid(), kBleed).found ? 1 : 0;
                    }
                    reads["bleeds"] = int64(bleeds);
                    uint32 answered = 0;
                    std::vector<ForcedProcs::Asked> const asks = ForcedProcs::LogFrom(m_askFrom);
                    for (size_t i = 0; i < asks.size(); ++i)
                    {
                        answered += asks[i].aura == kMastery && asks[i].answered ? 1 : 0;
                    }
                    reads["asks"] = int64(answered);
                    m_rec.Note("the Deep Wounds bleed on " + U(bleeds) + " Camel(s); the mastery's lands answered " +
                               U(answered) + " of its " + U(uint32(asks.size())) + " ask(s) since the first tick");
                    p->Auras().RemoveAurasDueToSpell(kBladestorm);
                    ClearForced();
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_weapon)
                {
                    return "INVALID(his two-hander did not hold in his main hand; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                uint32 hits = 0;
                uint32 crits = 0;
                uint32 strikes = 0;
                uint32 copies = 0;
                uint32 oldCopies = 0;
                for (uint32 k = kCast; k < kSteps; ++k)
                {
                    std::vector<std::string> const whirlwinds = HitAmounts(k, kWhirlwind);
                    hits += uint32(whirlwinds.size());
                    for (size_t i = 0; i < whirlwinds.size(); ++i)
                    {
                        crits += !whirlwinds[i].empty() && whirlwinds[i][whirlwinds[i].size() - 1] == 'c' ? 1 : 0;
                    }
                    strikes += uint32(HitAmounts(k, kOpportunityStrike).size());
                    copies += uint32(HitAmounts(k, kWeaponStrikeCopy).size());
                    oldCopies += uint32(HitAmounts(k, kDamageCopy).size());
                }
                int64 const bleeds = Kept(st, kReadStep, "bleeds");
                int64 const asks = Kept(st, kReadStep, "asks");
                std::string const value = "hits=" + U(hits) + "/" + U(crits) + ",bleeds=" + std::to_string(bleeds) + ",strikes=" +
                                          U(strikes) + ",copies=" + U(copies) + "/" + U(oldCopies) + ",asks=" + std::to_string(asks);
                bool const ok = hits == 6 && crits == 1 && bleeds == 1 && strikes == 1 && copies == 2 && oldCopies == 1 && asks == 1;
                std::string const detail =
                    "a tick of Bladestorm starts the warrior's procs as a cast of his own does: the crit of its first Camel starts Deep "
                    "Wounds (one bleed), the mastery rolls once for the tick's three hits and its land casts one Opportunity Strike, and "
                    "Sweeping Strikes copies each tick once as a weapon strike (26654) and the mastery's strike once as a copy of its damage "
                    "(12723); the master's tick, an aura-triggered cast, starts none of them";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSuddenDeath = 29725;               ///< Sudden Death rank 2 (talent 8214, tier 4)
            static constexpr uint32 kSweepingStrikes = 12328;
            static constexpr uint32 kDamageCopy = 12723;                ///< Sweeping Strikes' copy of a cast's damage
            static constexpr uint32 kWeaponStrikeCopy = 26654;          ///< NORMALIZED_WEAPON_DMG: the copy a tick makes
            static constexpr uint32 kMastery = 76838;
            static constexpr uint32 kOpportunityStrike = 76858;
            static constexpr uint32 kBleed = 12721;
            static constexpr int32 kMasteryRating = 1000;
            static constexpr int32 kMinuteMs = 60000;
            static constexpr uint32 kCamels = 3;
            static constexpr uint32 kSpare = 6;                         ///< plain hits armed past a tick's own, for its copies, the strike and its copy
            static constexpr uint32 kCast = 1;
            static constexpr uint32 kReadStep = 4;                      ///< 1500 ms after the cast: both ticks are over, the third is due
            static constexpr size_t kSteps = 7;

            size_t m_askFrom = 0;
        };

        /**
         * S1892 `warrior-bladestorm-disarm`: the Arms staging and two Camels. He casts Bladestorm; 400 ms in (the first
         * tick, at the apply, is over) the Camel casts its Disarm (676, mechanic 3) at him, as its own cast; at 1400 ms
         * he is read, and at 8400 ms, with the aura run out on both trees, a fresh Bladestorm is cast, and 500 ms after
         * it the Camel casts Hamstring (1715, mechanic 11) and Frost Nova (122, a root) at him. The disarm is not among
         * the mechanics Bladestorm makes him immune to ("cannot be stopped unless killed or disarmed";
         * the mask Spells::ImmunityMaskOf gives it holds no disarm), and the aura ends at the tick after the disarm
         * lands (the retail 4.3.4 sniff, build 15595, 2012-05-28: the disarm 109 ms in, the aura gone at 999 ms, the
         * second tick): the whirlwinds of that tick are never cast. The snare and the root stay immune.
         *
         * `bladestormDisarm`: `disarm=<y/n>,ticks=<whirlwind ticks until the fresh cast>,gone=<y/n at 1400 ms>,
         * snare=<y/n>/<immune or none>,root=<y/n>/<immune or none>` (the second word: for the snare, whether its
         * SPELL_GO names him missed for an immunity, 7 or 8 (its one effect dropped); for the root, whether Frost
         * Nova's SPELL_GO names him hit (its damage, under no mechanic) with no root on him (its root effect dropped);
         * a cast that never reached him reads `none`). The Camel's Frost Nova damages him: the plan takes damage. OK at
         * `disarm=y,ticks=1,gone=y,snare=n/immune,root=n/immune` on the head. The master's aura makes him immune to the
         * disarm and runs its seven ticks: `disarm=n,ticks=7,gone=n,snare=n/immune,root=n/immune` (BUG).
         */
        class WarriorBladestormDisarm : public BladestormScenario
        {
        public:
            WarriorBladestormDisarm() : BladestormScenario("warrior-bladestorm-disarm", 1892, "bladestormDisarm") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBladestorm }; }

            /// Frost Nova's damage effect is under no mechanic: it lands on him through Bladestorm (1870 declares the
            /// same cast).
            bool TakesDamage() const override { return true; }

            std::vector<std::pair<float, float> > ExtraTargets() const override { return NearCamels(1); }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                 // k0
                steps.push_back(Wait(400));                 // k1: the cast and the first tick
                steps.push_back(Wait(1000));                // k2: 400 ms in, the Camel's Disarm
                steps.push_back(Wait(1000));                // k3: 1400 ms: the aura is read
                for (uint32 k = kFirstQuiet; k < kFresh; ++k)
                {
                    steps.push_back(Wait(1000));            // k4 to k9: the rest of the first aura's time, to 8400 ms
                }
                steps.push_back(Wait(500));                 // k10: 8400 ms: the fresh cast
                steps.push_back(Wait(500));                 // k11: the Camel's Hamstring and Frost Nova
                steps.push_back(Wait(800));                 // k12
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return DisarmPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    return;
                }
                if (k == kCast)
                {
                    HoldAllInCombat(st, *p);
                    SetRage(*p, 600);
                    ForceCleanHits(*p, kSets);
                    CastBladestorm(k, *p, *camel, reads);
                }
                else if (k == kDisarmStep)
                {
                    EnemyCastsAt(*camel, *p, kDisarm);
                    reads["disarm"] = Holds(p, kDisarm);
                    m_rec.Note(std::string("the Camel's Disarm on him: ") + (Holds(p, kDisarm) ? "held" : "not held") + "; Bladestorm: " +
                               HolderOf(p, kBladestorm));
                }
                else if (k == kGoneStep)
                {
                    reads["gone"] = p->Auras().HasAura(kBladestorm) ? 0 : 1;
                    m_rec.Note(std::string("Bladestorm on him 1400 ms in: ") + (p->Auras().HasAura(kBladestorm) ? "held" : "gone"));
                }
                else if (k == kFresh)
                {
                    // a fresh Bladestorm, the disarm off him, plain hits armed again
                    p->Auras().RemoveAurasDueToSpell(kDisarm);
                    p->Auras().RemoveAurasDueToSpell(kBladestorm);
                    HoldAllInCombat(st, *p);
                    SetRage(*p, 600);
                    ForceCleanHits(*p, kSets);
                    CastBladestorm(k, *p, *camel, reads);
                }
                else if (k == kFresh + 1)
                {
                    EnemyCastsAt(*camel, *p, kSnare);
                    EnemyCastsAt(*camel, *p, kRoot);
                    reads["snare"] = Holds(p, kSnare);
                    reads["root"] = Holds(p, kRoot);
                    m_rec.Note(std::string("the Camel's Hamstring on him: ") + (Holds(p, kSnare) ? "held" : "not held") +
                               ", Frost Nova: " + (Holds(p, kRoot) ? "held" : "not held") + "; Bladestorm: " + HolderOf(p, kBladestorm));
                    p->Auras().RemoveAurasDueToSpell(kSnare);
                    p->Auras().RemoveAurasDueToSpell(kRoot);
                    p->Auras().RemoveAurasDueToSpell(kBladestorm);
                    ClearForced();
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_weapon)
                {
                    return "INVALID(his two-hander did not hold in his main hand; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                uint32 ticks = 0;
                for (uint32 k = kCast; k < kFresh; ++k)
                {
                    ticks += Whirlwinds(k) ? 1 : 0;
                }
                bool const disarm = Kept(st, kDisarmStep, "disarm") == 1;
                bool const gone = Kept(st, kGoneStep, "gone") == 1;
                bool const snare = Kept(st, kFresh + 1, "snare") == 1;
                bool const root = Kept(st, kFresh + 1, "root") == 1;
                // the snare reached him and met the immunity: its SPELL_GO names him missed for it
                bool const snareImmune = ImmuneGo(kFresh + 1, kSnare);
                // Frost Nova's damage effect hits him (its SPELL_GO names him hit) while its root effect (mechanic 7)
                // is dropped for the immunity: the root reads immune when the cast reached him and no root is on him
                bool const rootImmune = GoNamesHim(kFresh + 1, kRoot, " hit=[", "self") && !root;
                std::string const value = std::string("disarm=") + (disarm ? "y" : "n") + ",ticks=" + U(ticks) + ",gone=" + (gone ? "y" : "n") +
                                          ",snare=" + (snare ? "y" : "n") + (snareImmune ? "/immune" : "/none") + ",root=" + (root ? "y" : "n") +
                                          (rootImmune ? "/immune" : "/none");
                bool const ok = disarm && ticks == 1 && gone && !snare && snareImmune && !root && rootImmune;
                std::string const detail =
                    "a Disarm (676) lands on a Bladestorming warrior, whose aura ends at its next tick with no whirlwind of that tick (one "
                    "tick in all), while the snare (1715) and the root (122) stay immune; the master's aura is immune to the disarm and runs "
                    "its seven ticks";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDisarm = 676;                      ///< aura 67: his main hand and ranged weapon, mechanic 3
            static constexpr uint32 kSnare = 1715;                      ///< Hamstring: aura 33, mechanic 11
            static constexpr uint32 kRoot = 122;                        ///< Frost Nova: aura 26 on its second effect, mechanic 7
            static constexpr uint32 kCast = 1;
            static constexpr uint32 kDisarmStep = 2;                    ///< 400 ms after the cast
            static constexpr uint32 kGoneStep = 3;                      ///< 1400 ms after the cast
            static constexpr uint32 kFirstQuiet = 4;
            static constexpr uint32 kFresh = 10;                        ///< 8400 ms after the cast: the first aura has run out on both trees
            static constexpr uint32 kSets = 20;
            static constexpr size_t kSteps = 13;
        };

        /**
         * S3951 `warrior-bladestorm-breaks-sheep`: Bladestorm's whirlwind (50622) ends a crowd control that damage
         * breaks, as a retail 4.3.4 capture shows. Polymorph (118) is put on the Camel 3 yards ahead and he casts
         * Bladestorm, each hit forced to a plain hit.
         *
         * `stormSheep`: `before=<sheep held before the cast>,whirl=<a whirlwind hit logged>,sheep=<held 1.5 s later>`.
         * OK at `before=1,whirl=1,sheep=0`.
         */
        class WarriorBladestormBreaksSheep : public BladestormScenario
        {
        public:
            WarriorBladestormBreaksSheep() : BladestormScenario("warrior-bladestorm-breaks-sheep", 3951, "stormSheep") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBladestorm }; }

            std::vector<Step> Steps() const override { return { WaitRead(3000, 1500) }; }

            std::vector<SpellPrint> Prints() const override { return BladestormPrints(); }

            std::vector<std::pair<float, float> > ExtraTargets() const override { return NearCamels(1); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["sheep"] = camel->Auras().HasAura(kPolymorph) ? 1 : 0;
                    return;
                }
                HoldAllInCombat(st, *p);
                SetRage(*p, 600);
                ForceCleanHits(*p, kSets);
                PutReadyAura(camel, kPolymorph, kLongMs, p);
                reads["before"] = camel->Auras().HasAura(kPolymorph) ? 1 : 0;
                CastBladestorm(k, *p, *camel, reads);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_weapon)
                {
                    return "INVALID(his two-hander did not hold in his main hand; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                std::string const value = "before=" + std::to_string(Kept(st, 0, "before")) + ",whirl=" + (Whirlwinds(0) ? "1" : "0") +
                                          ",sheep=" + std::to_string(Kept(st, 0, "sheep"));
                return value + (value == "before=1,whirl=1,sheep=0" ? "(OK: " : "(BUG: ") + "the whirlwind ends the Polymorph)";
            }

        private:
            static constexpr uint32 kPolymorph = 118;
            static constexpr int32 kLongMs = 50000;
            static constexpr uint32 kSets = 8;
        };
    }

    void RegisterWarriorBladestormScenarios(Runner& r)
    {
        r.Register(new WarriorBladestorm());
        r.Register(new WarriorBladestormProcs());
        r.Register(new WarriorBladestormDisarm());
        r.Register(new WarriorBladestormBreaksSheep());
    }
}
