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

#include <algorithm>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinAvengersShield.cpp
 * @brief The scenarios of Avenger's Shield (31935): what can avoid it (2174) and Glyph of Dazing Shield (2176).
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /**
         * The prints of Avenger's Shield (31935), Judgement (20271) and its hits (54158, 31804), Grand Crusader
         * (85043), its buff (85416) and the Holy Power it gives (98057), Hammer of the Righteous (53595) and its wave
         * (88263), Crusader Strike (35395), Glyph of Dazing Shield (56414) and the daze it casts (63529), the ranks of
         * ProtPath (Divinity 63648, Seals of the Pure 20225, Eternal Glory 87164, Toughness 20145, Improved Hammer of
         * Justice 20488, Sanctuary 84629 and its trigger 84627, Wrath of the Lightbringer 84636, Hallowed Ground
         * 84633, Shield of the Righteous 53600, Holy Shield 20925, Guarded by the Light 85646, Divine Guardian
         * 70940), the primary spells the Protection tree teaches (84839, 53592, 31878) and its mastery (Divine
         * Bulwark 76671 with the Mastery passive 86474), as prints.py writes them from the client data.
         */
        std::vector<SpellPrint> const& AvengersShieldPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 31935: 72 fields, fnv ab649bd0
{ 31935, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 439 }, { "eff0.EffectBonusCoefficient", 1045891645 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 3 }, { "eff0.EffectDieSides", 97 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 68 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectChainTargets", 3 }, { "eff1.EffectMechanic", 26 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 27 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectChainTargets", 3 }, { "eff2.EffectMechanic", 9 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54158: 26 fields, fnv 78e37b50
{ 54158, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048576000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85043: 26 fields, fnv 946f02b5
{ 85043, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 140737488355328 }, { "eff0.EffectTriggerSpell", 85416 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85416: 26 fields, fnv 456549cc
{ 85416, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 16384 }, { "eff0.EffectTriggerSpell", 98057 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 98057: 26 fields, fnv aaddb678
{ 98057, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53595: 72 fields, fnv 075416f2
{ 53595, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 30 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 9 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 88263 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 88263: 26 fields, fnv 68916fb6
{ 88263, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35395: 72 fields, fnv 0a1bc219
{ 35395, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 56414: 26 fields, fnv 67258ee5
{ 56414, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2305843009213693952 }, { "eff0.EffectTriggerSpell", 63529 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63529: 26 fields, fnv 921fc7c0
{ 63529, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63648: 49 fields, fnv 7ada8d89
{ 63648, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 136 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 20225: 49 fields, fnv 3cdfc4a1
{ 20225, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2305851805306716160 }, { "eff0.EffectSpellClassMask.Flags2", 65536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 8796093022208 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 87164: 26 fields, fnv 8f28e88d
{ 87164, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20145: 26 fields, fnv d35965c6
{ 20145, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 142 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20488: 26 fields, fnv 6868a292
{ 20488, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -20000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84629: 72 fields, fnv 97dcd7e4
{ 84629, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 84627 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 187 }, { "eff2.EffectBasePoints", -6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84627: 26 fields, fnv ef2c783d
{ 84627, { { "eff0.present", 1 }, { "eff0.Effect", 137 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84636: 49 fields, fnv 5d6d6f11
{ 84636, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 140737496743936 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 9007749010554880 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84633: 49 fields, fnv afa0ef24
{ 84633, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 32 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53600: 72 fields, fnv bfe94a14
{ 53600, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 20925: 26 fields, fnv a8c1dd5d
{ 20925, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 150 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85646: 26 fields, fnv a107c03e
{ 85646, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 70940: 26 fields, fnv f35ef77c
{ 70940, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84839: 49 fields, fnv c9dc4be1
{ 84839, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectSpellClassMask.Flags2", 16384 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53592: 72 fields, fnv 27b1f64c
{ 53592, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 174 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 175 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 137 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_1", 4 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 31878: 72 fields, fnv 5f518357
{ 31878, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -1500 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 1266637395197952 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 55 }, { "eff2.EffectBasePoints", 8 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 76671: 49 fields, fnv 0a478e2f
{ 76671, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 51 }, { "eff0.EffectBonusCoefficient", 1074790400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 225 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 86474: 26 fields, fnv d7de8265
{ 86474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * What the two scenarios share: his stage (the Protection path, a one-hander and a shield) and a Camel held in
         * combat with him. A melee-class cast of his asks a hit roll, a block roll and a crit roll
         * (UnitCombat::MeleeSpellHitResult, IsSpellBlocked, IsSpellCrit).
         */
        class PaladinShieldScenario : public PaladinSealScenario
        {
        public:
            PaladinShieldScenario(char const* name, int order, char const* ownCategory)
                : PaladinSealScenario(name, order, ownCategory) {}

        protected:
            /// The path of the tree, then nothing: Avenger's Shield and Judgement come with the tree and the stage.
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(ProtPath());
            }

            /// The spells he casts besides the weapon skills, and the tree's mastery.
            std::vector<uint32> KitSpells() const override
            {
                return Appended({ kAvengersShield, kJudgement, kCrusaderStrike }, ProtMasteryKit());
            }

            /// A one-hander and a shield: Avenger's Shield wants a shield held.
            void AfterStage(Player& p) override
            {
                m_hands = GiveOneHandAndShield(p);
                m_rec.Note(std::string("his one-hander and shield: ") + (m_hands ? "equipped" : "not equipped"));
            }

            std::vector<SpellPrint> Prints() const override { return AvengersShieldPrints(); }

            /// Him and the Camel `camel` held in combat with each other, the Camel's armor off and its health full.
            static void Prime(Player& p, Creature& camel)
            {
                HoldInCombat(p, camel);
                NoArmor(camel);
                camel.SetHealth(camel.GetMaxHealth());
            }

            static constexpr uint32 kAvengersShield = 31935;
            static constexpr uint32 kCrusaderStrike = 35395;

            bool m_hands = false;
        };

        /**
         * S2174 `paladin-avengers-shield-avoidance`: a level 85 human paladin of the Protection path with a
         * one-hander and a shield, Seal of Truth entered at step 0, and a Camel three yards ahead, facing him. Eight
         * steps 2.5 s apart, each acting at its start and read 1.5 s later (the shield flies at 35 yards a second):
         *  - 1 to 4: Avenger's Shield (31935, made ready first, plain hit rolls armed but for the one forced) with the
         *    hit roll of the special attack forced to a dodge, to a parry, to a plain hit with the block roll forced to
         *    a block, and to a miss;
         *  - 5 and 6: Judgement (20271, made ready first) with the hit roll forced to a dodge and to a miss;
         *  - 7: the control: Crusader Strike (35395, which holds none of the three bits) at the same Camel with a plain
         *    hit and a block forced; the block roll must answer a block there. That proves the Camel can block (its
         *    creature_template holds no no-block flag and it faces him), so that a `1` at step 3 is the rule's doing.
         * The shield is read from its damage log (31935): none is `0`, one is `1`, one dealt while the cast's block
         * roll answered a block is `b`; Judgement from the damage log of Judgement of Truth (31804), as the seal's
         * judgement makes it. Every forced roll must be asked by the cast (the seam's log), else INVALID.
         *
         * `avengersShieldAvoidance`: `shield=<dodge>/<parry>/<block>/<miss>,judge=<dodge>/<miss>`. OK at
         * `shield=1/1/1/0,judge=1/0`: neither spell can be dodged, parried or blocked (the client data gives each of
         * the three single bits), and both can still miss. At the old rule (only the one attribute counts) the dodge,
         * the parry and the block avoid the shield and the dodge avoids Judgement: `shield=0/0/b/0,judge=0/0` (BUG).
         * INVALID when his gear, the seal, a cast or a forced roll did not hold.
         */
        class PaladinAvengersShieldAvoidance : public PaladinShieldScenario
        {
        public:
            PaladinAvengersShieldAvoidance()
                : PaladinShieldScenario("paladin-avengers-shield-avoidance", 2174, "avengersShieldAvoidance") {}

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(WaitRead(kStepMs, kReadMs));
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k != kSetupStep)
                    {
                        size_t const from = size_t(Kept(st, k, "asked"));
                        reads["hitRoll"] = TookRoll(*p, from, Combat::ForcedRoll::SpecialHit) ? 1 : 0;
                        reads["blockRoll"] = TookRoll(*p, from, Combat::ForcedRoll::SpecialBlock) ? 1 : 0;
                    }
                    DropForced();
                    return;
                }
                if (k == kSetupStep)
                {
                    SealsOff(*p);
                    reads["seal"] = EnterSeal(*p, kSealOfTruth) ? 1 : 0;
                    return;
                }
                uint32 const spell = k < kJudgementDodgeStep ? kAvengersShield
                                                              : (k == kControlStep ? kCrusaderStrike : kJudgement);
                Prime(*p, *camel);
                ReadyCast(*p, spell);
                Arm(*p, k);
                reads["asked"] = int64(ForcedOutcomes::LogSize());
                reads["cast"] = CastAsHandler(p, spell, camel, uint8(k + 1)) ? 1 : 0;
                p->Combat().AttackStop();
                m_rec.Note("step " + U(k + 1) + ": " + U(spell) + " cast, " + ForcedName(Forced(k)) +
                           " forced for its hit roll");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || Kept(st, kSetupStep, "seal") != 1)
                {
                    return "INVALID(his one-hander and shield or Seal of Truth did not hold; the notes name which)";
                }
                std::string shield;
                std::string judge;
                if (Kept(st, kControlStep, "cast") != 1 || Kept(st, kControlStep, "hitRoll") != 1 ||
                    Kept(st, kControlStep, "blockRoll") != 1)
                {
                    return "INVALID(the control Crusader Strike of step " + U(kControlStep + 1) + " was refused, or "
                           "the Camel did not answer the block roll forced for it: it cannot block, and the block "
                           "step proves nothing)";
                }
                for (uint32 k = kDodgeStep; k < kControlStep; ++k)
                {
                    if (Kept(st, k, "cast") != 1 || Kept(st, k, "hitRoll") != 1)
                    {
                        return "INVALID(the cast of step " + U(k + 1) + " was refused, or its hit roll did not "
                               "take the answer armed for it)";
                    }
                    bool const shieldStep = k < kJudgementDodgeStep;
                    size_t const hits = shieldStep ? HitAmounts(k, kAvengersShield).size()
                                                   : HitAmounts(k, kTruthJudgement).size();
                    if (hits > 1)
                    {
                        return "INVALID(" + U(uint32(hits)) + " damage logs came of the one target at step " +
                               U(k + 1) + ")";
                    }
                    std::string token = hits == 0 ? "0" : "1";
                    if (shieldStep && hits == 1 && Kept(st, k, "blockRoll") == 1)
                    {
                        token = "b";
                    }
                    std::string& line = shieldStep ? shield : judge;
                    line += (line.empty() ? "" : "/") + token;
                }
                std::string const value = "shield=" + shield + ",judge=" + judge;
                bool const ok = value == "shield=1/1/1/0,judge=1/0";
                std::string const detail =
                    "Avenger's Shield and Judgement hold the three attributes that say no dodge, parry or block can "
                    "avoid them (the client data), so only a miss does: the shield, with a dodge, a parry, a block "
                    "and a miss forced for its rolls, then Judgement with a dodge and a miss; a `b` is a hit the "
                    "block roll took";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The answer forced for the hit roll of step k.
            static Combat::ForcedOutcome Forced(uint32 k)
            {
                switch (k)
                {
                    case kDodgeStep:            return Combat::ForcedOutcome::Dodge;
                    case kParryStep:            return Combat::ForcedOutcome::Parry;
                    case kBlockStep:
                    case kControlStep:          return Combat::ForcedOutcome::Hit;
                    case kJudgementDodgeStep:   return Combat::ForcedOutcome::Dodge;
                    case kMissStep:
                    default:                    return Combat::ForcedOutcome::Miss;
                }
            }

            /// The rolls of step k's cast: the hit roll forced as Forced says, then plain hits for everything the cast
            /// and the spells it casts ask after it (a block roll that answers a block at the block step alone).
            static void Arm(Player& p, uint32 k)
            {
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialHit, Forced(k));
                Force(p, Combat::ForcedRoll::SpecialBlock,
                      (k == kBlockStep || k == kControlStep) ? Combat::ForcedOutcome::Block
                                                             : Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                for (uint32 set = 1; set < kRollSets; ++set)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                for (uint32 set = 0; set < kRollSets; ++set)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                }
            }

            /// Judgement of Truth, the damage of the seal's judgement.
            static constexpr uint32 kTruthJudgement = 31804;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kReadMs = 1500;
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kDodgeStep = 1;
            static constexpr uint32 kParryStep = 2;
            static constexpr uint32 kBlockStep = 3;
            static constexpr uint32 kMissStep = 4;
            static constexpr uint32 kJudgementDodgeStep = 5;
            static constexpr uint32 kControlStep = 7;
            static constexpr size_t kSteps = 8;
        };

        /**
         * S2176 `paladin-dazing-shield-glyph`: a level 85 human paladin of the Protection path with a one-hander and a
         * shield, Glyph of Dazing Shield (56414) put on him by call, and three Camels a yard beyond one another's
         * sides, all within 8 yards of him. Three steps 2.5 s apart, each acting at its start and read 1.5 s later:
         *  - 1: Avenger's Shield (31935, made ready first, plain hit rolls armed, the glyph's chance armed to land)
         *    at the first Camel, which hits all three; each Camel is read for the daze (63529) at the read;
         *  - 2: the daze taken off the Camels, Seal of Righteousness entered, one white swing forced to a plain hit,
         *    the glyph's chance armed to land: the Camel hit is read for the daze at the read.
         *
         * `dazingShieldGlyph`: `shield=<Camels dazed>/<damage logs of the shield>,seal=<0 or 1>`. OK at
         * `shield=3/3,seal=0`: each Camel the shield hits is dazed, the swing and the seal's strike (25742) daze none.
         * At the old row (the client's mask word of the seal's strike) the shield dazes none and the strike may:
         * `shield=0/3,seal=<0 or 1>` (BUG; the second number is fixed at the record run). INVALID when his gear, the
         * glyph, the three Camels, the cast or the swing did not hold.
         */
        class PaladinDazingShieldGlyph : public PaladinShieldScenario
        {
        public:
            PaladinDazingShieldGlyph()
                : PaladinShieldScenario("paladin-dazing-shield-glyph", 2176, "dazingShieldGlyph") {}

        protected:
            /// The two Camels after the first: a yard beyond it, at its two sides; all within 8 yards of him.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 1.0f, kCamelSide }, { 1.0f, -kCamelSide } };
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(WaitRead(kStepMs, kReadMs));
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel || st.targets.size() < kCamels)
                {
                    return;
                }
                std::vector<Creature*> camels;
                for (ObjectGuid const& guid : st.targets)
                {
                    camels.push_back(Get(guid));
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k != kSetupStep)
                    {
                        int64 dazed = 0;
                        for (Creature const* unit : camels)
                        {
                            dazed += Holds(unit, kDaze);
                        }
                        reads["dazed"] = dazed;
                        reads["first"] = Holds(camels[0], kDaze);
                    }
                    DropForced();
                    DropForcedProcs();
                    return;
                }
                switch (k)
                {
                    case kSetupStep:
                        SealsOff(*p);
                        PutAura(p, kGlyph, p);
                        reads["glyph"] = Holds(p, kGlyph);
                        break;
                    case kShieldStep:
                        reads["pack"] = int64(CamelPack(*p, camels, kCamels, kReachYards));
                        ReadyCast(*p, kAvengersShield);
                        ArmSealRolls(*p);
                        DropForcedProcs();
                        ForceProcs(*p, kGlyph, true);
                        reads["cast"] = CastAsHandler(p, kAvengersShield, camel, uint8(k + 1)) ? 1 : 0;
                        p->Combat().AttackStop();
                        m_rec.Note("step " + U(k + 1) + ": Avenger's Shield cast at the first of three Camels");
                        break;
                    case kSealStep:
                    {
                        for (Creature* unit : camels)
                        {
                            unit->Auras().RemoveAurasDueToSpell(kDaze);
                        }
                        reads["pack"] = int64(CamelPack(*p, camels, 1, kReachYards));
                        reads["seal"] = EnterSeal(*p, kSealOfRighteousness) ? 1 : 0;
                        DropForcedProcs();
                        ForceProcs(*p, kGlyph, true);
                        reads["from"] = int64(m_rec.Packets().size());
                        WhiteHit(*p, *camel);
                        reads["swings"] = int64(SwingsSince(m_rec, size_t(reads["from"]), *p));
                        m_rec.Note("step " + U(k + 1) + ": one white swing with Seal of Righteousness, " +
                                   U(uint32(reads["swings"])) + " swing(s) sent");
                        break;
                    }
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || st.targets.size() < kCamels || Kept(st, kSetupStep, "glyph") != 1 ||
                    Kept(st, kShieldStep, "pack") != int64(kCamels) || Kept(st, kShieldStep, "cast") != 1 ||
                    Kept(st, kSealStep, "seal") != 1 || Kept(st, kSealStep, "pack") != 1 ||
                    Kept(st, kSealStep, "swings") < 1)
                {
                    return "INVALID(his one-hander and shield, the glyph, the three Camels, Seal of Righteousness, the "
                           "cast or the swing did not hold; the notes name which)";
                }
                size_t const hits = HitAmounts(kShieldStep, kAvengersShield).size();
                if (hits != kCamels)
                {
                    return "INVALID(" + U(uint32(hits)) + " damage logs of the shield came of " + U(uint32(kCamels)) +
                           " Camels)";
                }
                if (HitAmounts(kSealStep, kSealStrike).empty())
                {
                    return "INVALID(the seal's strike (25742) did not hit at step 3)";
                }
                std::string const value = "shield=" + std::to_string(Kept(st, kShieldStep, "dazed")) + "/" +
                                          U(uint32(hits)) + ",seal=" + std::to_string(Kept(st, kSealStep, "first"));
                bool const ok = value == "shield=3/3,seal=0";
                std::string const detail =
                    "Glyph of Dazing Shield dazes (63529) each enemy a hit of Avenger's Shield strikes, and no other "
                    "attack: the three Camels the shield hits, then the Camel a white swing and the strike of Seal "
                    "of Righteousness hit";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kGlyph = 56414;
            static constexpr uint32 kDaze = 63529;
            static constexpr uint32 kSealStrike = 25742;
            static constexpr float kCamelSide = 3.0f;
            static constexpr float kReachYards = 8.0f;
            static constexpr uint32 kCamels = 3;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kReadMs = 1500;
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kShieldStep = 1;
            static constexpr uint32 kSealStep = 2;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterPaladinAvengersShieldScenarios(Runner& r)
    {
        r.Register(new PaladinAvengersShieldAvoidance());
        r.Register(new PaladinDazingShieldGlyph());
    }
}
