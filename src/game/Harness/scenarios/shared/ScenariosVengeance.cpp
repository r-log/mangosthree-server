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

#include <algorithm>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosVengeance.cpp
 * @brief The scenarios of Vengeance, the attack power the four tanks gain from the damage they take (1950 to 1955):
 * the warrior's decay, gain and sources (1950, 1951, 1952), the bear druid's (1953), the paladin's (1954) and the
 * death knight's (1955).
 *
 * Every hit is made by the engine's own path to its victim (a blow of the Camel's by call, a swing of the Camel's, an
 * environmental hit, the dispel path), and every read is made in the act of a step; the steps are 2000 ms apart, the
 * period of the buff's tick, so each read follows one tick. The buff is Vengeance 76691 (attack power, ranged attack
 * power and a 2 second periodic dummy), which the tank casts at himself: the first hit gives 33% of itself (a hit of 12
 * gave 4 in the retail 4.3.4 capture of 2012-05-28, a hit of 9 gave 3), a later hit adds 5% of itself and shows at the
 * next tick, which sets the buff to at least 33% of the damage taken since the last one, never above the tank's
 * Stamina plus a tenth of his base health; a tick with no damage takes 12% of the value at its last gain, shown rounded
 * up. The scenarios call no Shared:: leaf (they build on a base that has none): the numbers a leaf reckons are typed
 * below as judges, each quoting its source. On a base where no hit gives Vengeance every line reads 0 or gone.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the warrior scenarios stage and cast, as prints.py writes them from the client
        /// data: the Protection path's ranks and what they trigger (the same as the fixture's 1944), Vengeance's buff
        /// (76691) and Tranquilized (84958), Power Word: Shield (17) and Enraged Regeneration (55694). The primary
        /// tree's spells and the base (the stances, Defensive State) come from ProtectionPrints.
        std::vector<SpellPrint> const& WarriorVengeancePrints()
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
// 17: 26 fields, fnv bff13de9
{ 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84958: 26 fields, fnv 6d7ad7a4
{ 84958, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 25 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55694: 26 fields, fnv 7bcdccb5
{ 55694, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 20 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The fingerprints of what the druid scenario stages: Bear Form (5487), Cat Form (768), the passive (84840),
        /// the buff (76691) and Tranquilized (84958), and the Eclipse mastery driver (79577) every druid holds with
        /// the two spells it triggers (48517, 48518) and theirs (93430, 93431).
        std::vector<SpellPrint> const& DruidVengeancePrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84840: 26 fields, fnv 2a1aaa36
{ 84840, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76691: 72 fields, fnv 86c7b8fe
{ 76691, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 31 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 124 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84958: 26 fields, fnv 6d7ad7a4
{ 84958, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 25 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79577: 49 fields, fnv 18a81964
{ 79577, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 328 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectTriggerSpell", 48517 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 328 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 8 }, { "eff1.EffectMiscValue_1", 1 }, { "eff1.EffectTriggerSpell", 48518 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 48517: 49 fields, fnv a8458ac4
{ 48517, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 93430 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 48518: 49 fields, fnv ebe63150
{ 48518, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 64 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 93431 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 93430: 26 fields, fnv ba87eed9
{ 93430, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 93431: 26 fields, fnv ba87eed9
{ 93431, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /// The fingerprints of what the paladin scenario stages: the passive (84839), the buff (76691) and Tranquilized
        /// (84958).
        std::vector<SpellPrint> const& PaladinVengeancePrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 84839: 49 fields, fnv c9dc4be1
{ 84839, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectSpellClassMask.Flags2", 16384 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 76691: 72 fields, fnv 86c7b8fe
{ 76691, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 31 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 124 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84958: 26 fields, fnv 6d7ad7a4
{ 84958, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 25 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /// The fingerprints of what the death knight scenario stages: the passive (93099), the buff (76691) and
        /// Tranquilized (84958), and the passives a new death knight holds that can proc or sit beside them: Offensive
        /// State (45903) and its trigger (45904, which the spell store does not hold), Death Strike Enabler (89832),
        /// Rune Strike's passive (56816, taught by the skill-level spells at level 67) and its trigger (56817), Runic
        /// Return (61257) and its trigger (61258), and Frost Presence (48266).
        std::vector<SpellPrint> const& DeathKnightVengeancePrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 93099: 26 fields, fnv 2a1aaa36
{ 93099, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76691: 72 fields, fnv 86c7b8fe
{ 76691, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 31 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 124 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84958: 26 fields, fnv 6d7ad7a4
{ 84958, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 25 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 45903: 26 fields, fnv 666c5c65
{ 45903, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 45904 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 45904: absent from the 4.3.4 client data and the spell store
{ 45904, { { "absent", 1 } } },
// 89832: 26 fields, fnv ba87eed9
{ 89832, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56816: 26 fields, fnv 3c5ee47e
{ 56816, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 56817 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56817: 26 fields, fnv ba87eed9
{ 56817, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 61257: 26 fields, fnv a91b0ddb
{ 61257, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 512 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 61258: 26 fields, fnv 1a0c1530
{ 61258, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.EffectSpellClassMask.Flags", 34359746576 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 48266: 72 fields, fnv 175894d5
{ 48266, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 329 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 8 }, { "eff2.EffectSpellClassMask.Flags2", 32768 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            };
            return prints;
        }

        typedef StagedWarriorScenario::VengeanceState Veng;

        /// The buff, 76691.
        constexpr uint32 kBuff = 76691;

        /// Tranquilized, 84958: what a dispel of the buff casts at the tank (20000 ms).
        constexpr uint32 kTranquilized = 84958;

        /// The time from one step to the next, in milliseconds: the period of the buff's tick (76691's effect 2).
        constexpr uint32 kStepMs = 2000;

        /// The first hit's value, in hundredths of a point: 33% of the hit and the part its absorbs took, held to the
        /// cap (`cap` whole points: the tank's Stamina and a tenth of his base health). The notes of patch 4.3.0 and
        /// the retail 4.3.4 capture (2012-05-28): a hit of 12 gave 4 and a hit of 9 gave 3.
        int64 FirstValue(int64 hit, int64 cap)
        {
            return std::min<int64>(cap * 100, 33 * hit);
        }

        /// What the effects show for `value` hundredths of a point: the whole part rounded up; 0 when it is 0 or below.
        int64 ShownOf(int64 value)
        {
            return value > 0 ? (value + 99) / 100 : 0;
        }

        /// The amounts shown at the hit and at each update after it, `count` in all, for a first hit of `hit` that
        /// nothing follows: the value at the hit, then 12% of it taken off at each update (ruling P1: the fit of the
        /// two series of the capture, 16 integers), shown rounded up; 0 for an update at or below 0 and after it.
        std::vector<int64> DecaySeries(int64 hit, size_t count)
        {
            std::vector<int64> shown;
            int64 value = FirstValue(hit, 1000000);
            int64 const step = 12 * value / 100;
            for (size_t i = 0; i < count; ++i)
            {
                shown.push_back(ShownOf(value));
                value -= step;
            }
            return shown;
        }

        /// The cap of `unit`, in whole points: his Stamina and a tenth of his base health (UNIT_FIELD_BASE_HEALTH, not
        /// his maximum health): ruling P1.
        int64 CapOf(Unit const& unit)
        {
            return int64(unit.GetStat(STAT_STAMINA)) + int64(unit.GetCreateHealth() / 10);
        }

        /// The amount of the first effect a read found; "gone" for a buff that is not held.
        std::string ShownText(Veng const& read)
        {
            return read.held ? std::to_string(read.melee) : std::string("gone");
        }

        /// The amount of the first effect a read found; 0 for a buff that is not held.
        int64 Amount(Veng const& read)
        {
            return read.held ? int64(read.melee) : 0;
        }

        /// Whether the buff's three effects hold the one amount (or the buff is not held).
        bool OneAmount(Veng const& read)
        {
            return !read.held || (read.melee == read.ranged && read.melee == read.periodic);
        }

        /// `yes` or `no`, as a line prints a judged fact.
        char const* YesNo(bool value)
        {
            return value ? "yes" : "no";
        }

        /// He and `foe` held in combat with each other (threat on `foe`, combat both ways): the buff's reads follow a
        /// hit taken in combat.
        void HoldCombat(Player& p, Creature& foe)
        {
            foe.Combat().AddThreat(&p, 100.0f);
            p.Combat().SetInCombatWith(&foe);
            foe.Combat().SetInCombatWith(&p);
        }

        /// The series a list of reads makes: the amount at each, "gone" when the buff is not held, with commas.
        std::string SeriesText(std::vector<Veng> const& reads)
        {
            std::string text;
            for (size_t i = 0; i < reads.size(); ++i)
            {
                text += (i ? "," : "") + ShownText(reads[i]);
            }
            return text;
        }

        /// Whether `reads` are the series `want` (0 for the end of the buff), each read's effects holding one amount.
        bool IsSeries(std::vector<Veng> const& reads, std::vector<int64> const& want)
        {
            if (reads.size() != want.size())
            {
                return false;
            }
            for (size_t i = 0; i < reads.size(); ++i)
            {
                if (Amount(reads[i]) != want[i] || reads[i].held != (want[i] > 0) || !OneAmount(reads[i]))
                {
                    return false;
                }
            }
            return true;
        }

        /**
         * What the warrior scenarios share: a level 85 human warrior staged as a Protection warrior
         * (ProtectionTalents of ProtectionPath(): his primary tree is Protection, which teaches Vengeance 93098) and a
         * Camel three yards ahead. The steps are waits 2000 ms apart; the acts are in ReadOwn.
         */
        class VengeanceWarriorScenario : public WarriorProofScenario
        {
        public:
            VengeanceWarriorScenario(char const* name, int order, char const* category)
                : WarriorProofScenario(name, order, category) {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ProtectionTalents(ProtectionPath());
            }

            std::vector<SpellPrint> Prints() const override { return WarriorVengeancePrints(); }

            /// `count` waits, each kStepMs long.
            static std::vector<Step> Waits(size_t count)
            {
                return std::vector<Step>(count, Wait(kStepMs));
            }

            bool m_ran = false;
        };

        /**
         * S1950 `warrior-vengeance-decay`: a Protection warrior in Defensive Stance (71, entered by a triggered
         * self-cast), held in combat with the Camel, takes an environmental hit of 12 fire damage (the retail 4.3.4
         * capture's hit, packet 3046: a hit of 12 gave 4 and the buff fell away over about 18 seconds), and the buff's
         * three amounts are read at the hit and at each of the next nine ticks, one step each. The first hit gives 33%
         * of itself (396 hundredths of a point, shown 4), the ticks with no damage take 12% of that off each (47, shown
         * rounded up): 4, 4, 4, 3, 3, 2, 2, 1, 1, then the buff is gone. His attack power rises by the first amount.
         *
         * `vengeanceDecay`: `series=<10 reads>,ap=<attack power gained at the hit>`. OK at
         * `series=4,4,4,3,3,2,2,1,1,gone,ap=4`; on a base where no hit gives Vengeance every read is gone and the
         * attack power gain 0 (BUG).
         */
        class VengeanceDecay : public VengeanceWarriorScenario
        {
        public:
            VengeanceDecay() : VengeanceWarriorScenario("warrior-vengeance-decay", 1950, "vengeanceDecay") {}

        protected:
            std::vector<Step> Steps() const override { return Waits(kSteps); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                m_ran = true;
                HoldInCombat(*p, *camel);
                if (k == 0)
                {
                    m_stanceOk = EnterStance(*p, kDefensiveStance);
                    m_apBefore = VengeanceRead(*p).attackPower;
                    HitRead const hit = EnvironmentalHit(*p, DAMAGE_FIRE, kHit);
                    m_lost = hit.lost;
                    m_rec.Note("the environmental hit of " + U(kHit) + " took " + std::to_string(hit.lost) +
                               " of his health, in Defensive Stance " + (m_stanceOk ? "held" : "not held"));
                }
                Veng const read = VengeanceRead(*p);
                m_reads.push_back(read);
                if (k == 0)
                {
                    m_apGain = read.attackPower - m_apBefore;
                }
                m_rec.Note("read " + U(k) + ": the buff " + (read.held ? "held" : "gone") + ", amounts " +
                           std::to_string(read.melee) + ", " + std::to_string(read.ranged) + " and " +
                           std::to_string(read.periodic));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_ran || m_reads.size() != kSteps)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                std::string const value = "series=" + SeriesText(m_reads) + ",ap=" + std::to_string(m_apGain);
                if (!m_stanceOk || m_lost != int64(kHit))
                {
                    return value + "(INVALID: the staging did not hold: Defensive Stance " + YesNo(m_stanceOk) +
                           ", his health lost " + std::to_string(m_lost) + " of " + U(kHit) + ")";
                }
                bool const ok = IsSeries(m_reads, DecaySeries(int64(kHit), kSteps)) &&
                                m_apGain == Amount(m_reads[0]) && m_apGain > 0;
                std::string const detail =
                    "the first hit gives 33% of itself, shown rounded up, and each tick with no damage takes 12% of "
                    "that off: the buff is gone after nine ticks; the attack power rises by the first amount";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHit = 12;
            static constexpr size_t kSteps = 10;

            bool m_stanceOk = false;
            int64 m_lost = -1;
            int32 m_apBefore = 0;
            int32 m_apGain = 0;
            std::vector<Veng> m_reads;
        };

        /**
         * S1951 `warrior-vengeance-gain`: the same Protection warrior in Defensive Stance takes physical blows of the
         * Camel's by call (BlowAt: the `.damage` command's calls; his health is set to the maximum before each). Step
         * 0: a blow of 6000, read at once (the first hit gives 33% of it, 1980); then 2000 and 4000 inside the first
         * window (each adds 5% of itself to the value, 100 and 200, and shows at the next tick: read at once, still
         * 1980). Step 1, after the first tick: the buff is set to the most of the value the later hits made (2280) and
         * a third of the window's 6000 (1980): 2280; then a blow of 30000 in the next window. Step 2, after the next
         * tick: the value is 3780 against 33% of the window's 30000 (9900), which the cap holds: the cap is his Stamina
         * plus a tenth of his base health (UNIT_FIELD_BASE_HEALTH), read in the act and printed.
         *
         * `vengeanceGain`: `first=<v>,tick=<v>,big=<v>,cap=<cap>,ap=<the attack power rise with the last value>`. OK at
         * `first=1980,tick=2280,big=<the least of the cap and 9900>,cap=<cap>,ap=<big>`; on a base where no hit gives
         * Vengeance every value is 0 (BUG). The first and the tick are held to the cap too: a cap under 2280 shows in
         * them.
         */
        class VengeanceGain : public VengeanceWarriorScenario
        {
        public:
            VengeanceGain() : VengeanceWarriorScenario("warrior-vengeance-gain", 1951, "vengeanceGain") {}

        protected:
            std::vector<Step> Steps() const override { return Waits(kSteps); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                m_ran = true;
                HoldInCombat(*p, *camel);
                if (k == kFirstStep)
                {
                    m_stanceOk = EnterStance(*p, kDefensiveStance);
                    m_apBefore = VengeanceRead(*p).attackPower;
                    BlowAt(*camel, *p, kFirstBlow, SPELL_SCHOOL_MASK_NORMAL);
                    m_first = VengeanceRead(*p);
                    BlowAt(*camel, *p, kSmallBlow, SPELL_SCHOOL_MASK_NORMAL);
                    BlowAt(*camel, *p, kMiddleBlow, SPELL_SCHOOL_MASK_NORMAL);
                    m_lagging = VengeanceRead(*p);
                    m_rec.Note("the blow of " + U(kFirstBlow) + " gave " + std::to_string(m_first.melee) +
                               ", the blows of " + U(kSmallBlow) + " and " + U(kMiddleBlow) + " left it at " +
                               std::to_string(m_lagging.melee) + " until the next tick");
                }
                else if (k == kTickStep)
                {
                    m_tick = VengeanceRead(*p);
                    BlowAt(*camel, *p, kBigBlow, SPELL_SCHOOL_MASK_NORMAL);
                    m_laggingBig = VengeanceRead(*p);
                    m_rec.Note("after the first tick the buff reads " + std::to_string(m_tick.melee) +
                               "; the blow of " + U(kBigBlow) + " left it at " + std::to_string(m_laggingBig.melee) +
                               " until the next tick");
                }
                else
                {
                    m_big = VengeanceRead(*p);
                    m_cap = CapOf(*p);
                    m_rec.Note("after the next tick the buff reads " + std::to_string(m_big.melee) + ", the cap " +
                               std::to_string(m_cap) + " (Stamina " + std::to_string(int64(p->GetStat(STAT_STAMINA))) +
                               ", base health " + U(p->GetCreateHealth()) + ")");
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                int64 const ap = int64(m_big.attackPower) - int64(m_apBefore);
                std::string const value = "first=" + std::to_string(Amount(m_first)) + ",tick=" +
                                          std::to_string(Amount(m_tick)) + ",big=" + std::to_string(Amount(m_big)) +
                                          ",cap=" + std::to_string(m_cap) + ",ap=" + std::to_string(ap);
                if (!m_stanceOk || m_cap <= 0)
                {
                    return value + "(INVALID: the staging did not hold: Defensive Stance " + YesNo(m_stanceOk) +
                           ", the cap " + std::to_string(m_cap) + ")";
                }
                // each value held to the cap; the later hits show at the next tick, not at once
                int64 const first = ShownOf(FirstValue(kFirstBlow, m_cap));
                int64 const afterFirst = FirstValue(kFirstBlow, m_cap) + 5 * (kSmallBlow + kMiddleBlow);
                int64 const tick = std::min<int64>(m_cap, ShownOf(afterFirst));
                int64 const big = std::min<int64>(
                    m_cap, std::max<int64>(ShownOf(afterFirst + 5 * kBigBlow), ShownOf(33 * kBigBlow)));
                bool const ok = Amount(m_first) == first && Amount(m_lagging) == first && Amount(m_tick) == tick &&
                                Amount(m_laggingBig) == tick && Amount(m_big) == big && ap == big &&
                                OneAmount(m_first) && OneAmount(m_tick) && OneAmount(m_big);
                std::string const detail =
                    "the first hit gives 33% of itself, the later hits add 5% of themselves and show at the next "
                    "tick, which sets the buff to the most of that and 33% of the window's damage, never above the "
                    "cap (Stamina and a tenth of the base health: " + std::to_string(m_cap) + ")";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps that act: the blows of the first window, the read after its tick with the big blow, the read
            /// after the next tick.
            enum : uint32 { kFirstStep, kTickStep, kBigReadStep, kSteps };

            static constexpr uint32 kFirstBlow = 6000;
            static constexpr uint32 kSmallBlow = 2000;
            static constexpr uint32 kMiddleBlow = 4000;
            static constexpr uint32 kBigBlow = 30000;

            bool m_stanceOk = false;
            int32 m_apBefore = 0;
            int64 m_cap = 0;
            Veng m_first;
            Veng m_lagging;
            Veng m_tick;
            Veng m_laggingBig;
            Veng m_big;
        };

        /**
         * S1952 `warrior-vengeance-sources`: the same Protection warrior in no stance (the stance takes 10% off a
         * swing, which would move the Camel's pinned total), his maximum health staged at 150000, armor off, held in
         * combat, and what counts as damage taken. All in step 0's act:
         *  - a swing of the Camel's partly absorbed: Power Word: Shield (17, cast at himself by call, its amount S
         *    read from its holder) and the Camel's damage pinned to 2S (CamelDamage), a forced hit (CamelSwingsAt):
         *    the log shows S absorbed and S taken, and the buff gives 33% of the whole 2S (the absorbed part counts),
         *    held to the cap;
         *  - the buff taken off by call, a second shield (Weakened Soul 6788 taken off first) and a swing pinned to
         *    80% of its amount, fully absorbed: the buff is not cast (a fully absorbed hit gives none);
         *  - a blow of 6000 from a friend (a level 85 priest spawned beside him: BlowAt from a player): none (patch
         *    4.3.2);
         *  - a blow of 6000 from the Camel: the buff, his Enrage aura state still 0 (Vengeance sets no state:
         *    76691's text, "does not activate Enraged Regeneration"), and Enraged Regeneration (55694, in his kit,
         *    its cooldown taken off, cast through the cast handler) refused for its caster aura state (23,
         *    SPELL_FAILED_CASTER_AURASTATE);
         *  - the buff dispelled by call (UnitAuras::RemoveAuraHolderDueToSpellByDispel): Tranquilized 84958 on him with
         *    20000 ms left, and a blow of 6000 from the Camel under it: none.
         * The friend's blow and the blow under Tranquilized must each take 6000 health, so that "none" means no
         * Vengeance from a hit that landed; if either took another amount the line reads INVALID, not BUG.
         *
         * `vengeanceSources`: `absorbed=<amount>/<2S>,full=<amount>,player=<amount>,enrage=<0 or 1>,er=<the refusal's
         * number>,tranq=<ms left>,under=<amount>`. OK at `absorbed=<33% of 2S, up, or the cap>/<2S>,full=0,player=0,
         * enrage=0,er=23,tranq=20000,under=0`; on a base where no hit gives Vengeance the first value is 0 and the
         * dispel casts nothing, `tranq=-1` (BUG).
         */
        class VengeanceSources : public VengeanceWarriorScenario
        {
        public:
            VengeanceSources() : VengeanceWarriorScenario("warrior-vengeance-sources", 1952, "vengeanceSources") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kEnragedRegeneration }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kEndMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || k != kActStep || !p || !camel)
                {
                    return;
                }
                m_ran = true;
                m_maxHealthOk = StageMaxHealth(*p, uint32(kHealth)) == uint32(kHealth);
                HoldInCombat(*p, *camel);
                m_known = p->HasSpell(kEnragedRegeneration);
                ReadPartlyAbsorbed(*p, *camel);
                ReadFullyAbsorbed(*p, *camel);
                ReadPlayer(*p);
                ReadCamelBlow(*p, *camel);
                ReadDispel(*p, *camel);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                int32 const refusal = CastFailedResult(kActStep, kEnragedRegeneration);
                std::string const value = "absorbed=" + std::to_string(Amount(m_partly)) + "/" +
                                          std::to_string(m_partlySwing.total) + ",full=" +
                                          std::to_string(Amount(m_fully)) + ",player=" +
                                          std::to_string(Amount(m_friend)) + ",enrage=" + (m_enrage ? "1" : "0") +
                                          ",er=" + std::to_string(refusal) + ",tranq=" + std::to_string(m_tranqMs) +
                                          ",under=" + std::to_string(Amount(m_under));
                bool const stagedOk = m_maxHealthOk && m_known && m_shieldOne > 0 && m_shieldTwo > 0 && m_pinned &&
                                      m_partlySwing.answered && m_partlySwing.logged &&
                                      m_partlySwing.absorbed == m_shieldOne && m_partlySwing.total == 2 * m_shieldOne &&
                                      m_partlySwing.damage == m_shieldOne && m_fullySwing.answered &&
                                      m_fullySwing.logged && m_fullySwing.damage == 0 &&
                                      m_fullySwing.absorbed == m_shieldTwo * 4 / 5 && m_friendSpawned && m_cap > 0 &&
                                      m_friendHit.lost == kBlow && m_underHit.lost == kBlow;
                if (!stagedOk)
                {
                    return value + "(INVALID: the staging did not hold: maximum health " + YesNo(m_maxHealthOk) +
                           ", Enraged Regeneration known " + YesNo(m_known) + ", the shields " +
                           std::to_string(m_shieldOne) + " and " + std::to_string(m_shieldTwo) +
                           ", the Camel's damage pinned " + YesNo(m_pinned) + ", the first swing's log " +
                           YesNo(m_partlySwing.logged) + " (" + std::to_string(m_partlySwing.absorbed) + " absorbed, " +
                           std::to_string(m_partlySwing.damage) + " taken, " + std::to_string(m_partlySwing.total) +
                           " in all), the second swing's log " + YesNo(m_fullySwing.logged) + " (" +
                           std::to_string(m_fullySwing.absorbed) + " absorbed, " +
                           std::to_string(m_fullySwing.damage) + " taken), the friend " + YesNo(m_friendSpawned) +
                           " (his blow took " + std::to_string(m_friendHit.lost) + " health, the blow under "
                           "Tranquilized " + std::to_string(m_underHit.lost) + ", " + U(kBlow) + " each), the cap " +
                           std::to_string(m_cap) + ")";
                }
                int64 const partly = ShownOf(FirstValue(m_partlySwing.total, m_cap));
                int64 const blow = ShownOf(FirstValue(kBlow, m_cap));
                bool const ok = Amount(m_partly) == partly && OneAmount(m_partly) && Amount(m_fully) == 0 &&
                                Amount(m_friend) == 0 && Amount(m_afterBlow) == blow && !m_enrage &&
                                refusal == SPELL_FAILED_CASTER_AURASTATE && m_tranqMs == kTranquilizedMs &&
                                Amount(m_under) == 0;
                std::string const detail =
                    "a hit counts by its damage and its absorbed part (33% of 2S for a swing half absorbed, held to "
                    "the cap " + std::to_string(m_cap) + "), a fully absorbed hit and a hit by a player give none; "
                    "the buff sets no Enrage state and Enraged Regeneration is refused for it; a dispel casts "
                    "Tranquilized for 20 s, under which no hit gives it";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// What his Power Word: Shield still absorbs (the amount of its holder's first effect); 0 when he holds
            /// none.
            static int64 ShieldAmount(Player& p)
            {
                Aura const* shield = p.Auras().GetAura(kShieldSpell, EFFECT_INDEX_0);
                return shield ? int64(shield->GetModifier()->m_amount) : 0;
            }

            /// A fresh Power Word: Shield on him (its cooldown and Weakened Soul, which the first cast left, taken
            /// off first), cast at himself by call; its amount.
            static int64 ShieldHimself(Player& p)
            {
                p.Auras().RemoveAurasDueToSpell(kShieldSpell);
                p.Auras().RemoveAurasDueToSpell(kWeakenedSoul);
                p.Casting().RemoveSpellCooldown(kShieldSpell, true);
                p.CastSpell(&p, kShieldSpell, true);
                return ShieldAmount(p);
            }

            /// The swing of the Camel's pinned to `damage`, his armor off (both again just before it: a stat update
            /// writes them back), made as a forced plain hit.
            CamelSwing SwingOf(Player& p, Creature& camel, int64 damage)
            {
                m_pinned = NoArmor(p) && CamelDamage(camel, uint32(damage)) && (damage > 0) && m_pinned;
                return CamelSwingsAt(camel, p, Combat::ForcedOutcome::Hit, m_rec);
            }

            /// A shield of S and a swing pinned to 2S: S absorbed, S taken, the buff from the whole 2S; then the buff
            /// is taken off by call.
            void ReadPartlyAbsorbed(Player& p, Creature& camel)
            {
                m_pinned = true;
                m_shieldOne = ShieldHimself(p);
                m_partlySwing = SwingOf(p, camel, 2 * m_shieldOne);
                m_partly = VengeanceRead(p);
                m_cap = CapOf(p);
                m_rec.Note("Power Word: Shield " + std::to_string(m_shieldOne) + " on him, the swing pinned to " +
                           std::to_string(2 * m_shieldOne) + ": the log shows " +
                           std::to_string(m_partlySwing.absorbed) + " absorbed and " +
                           std::to_string(m_partlySwing.damage) + " taken; the buff " + ShownText(m_partly) +
                           ", the cap " + std::to_string(m_cap));
                p.Auras().RemoveAurasDueToSpell(kBuff);
                p.Auras().RemoveAurasDueToSpell(kShieldSpell);
            }

            /// A second shield and a swing pinned to 80% of it: all of it absorbed, none taken.
            void ReadFullyAbsorbed(Player& p, Creature& camel)
            {
                m_shieldTwo = ShieldHimself(p);
                m_fullySwing = SwingOf(p, camel, m_shieldTwo * 4 / 5);
                m_fully = VengeanceRead(p);
                m_rec.Note("a second shield " + std::to_string(m_shieldTwo) + ", the swing pinned to " +
                           std::to_string(m_shieldTwo * 4 / 5) + ": " + std::to_string(m_fullySwing.absorbed) +
                           " absorbed and " + std::to_string(m_fullySwing.damage) + " taken; the buff " +
                           ShownText(m_fully));
                p.Auras().RemoveAurasDueToSpell(kBuff);
                p.Auras().RemoveAurasDueToSpell(kShieldSpell);
            }

            /// A blow of 6000 from a friend, a level 85 priest beside him: a player's damage gives none.
            void ReadPlayer(Player& p)
            {
                float const y = P0.y + kSideYards;
                Player* mate = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_PRIEST);
                m_friendSpawned = mate != NULL;
                if (!mate)
                {
                    return;
                }
                mate->SetLevel(85);
                mate->InitStatsForLevel(true);
                m_friendHit = BlowAt(*mate, p, kBlow, SPELL_SCHOOL_MASK_NORMAL);
                m_friend = VengeanceRead(p);
                m_rec.Note("a blow of " + U(kBlow) + " from his friend took " + std::to_string(m_friendHit.lost) +
                           " health: the buff " + ShownText(m_friend));
            }

            /// A blow of 6000 from the Camel: the buff, his Enrage state, Enraged Regeneration cast through the cast
            /// handler.
            void ReadCamelBlow(Player& p, Creature& camel)
            {
                BlowAt(camel, p, kBlow, SPELL_SCHOOL_MASK_NORMAL);
                m_afterBlow = VengeanceRead(p);
                m_enrage = p.Auras().HasAuraState(AURA_STATE_ENRAGE);
                ReadyAgain(p, kEnragedRegeneration);
                CastAsHandler(&p, kEnragedRegeneration, &p, uint8(kActStep + 1));
                m_rec.Note("a blow of " + U(kBlow) + " from the Camel: the buff " + ShownText(m_afterBlow) +
                           ", his Enrage state " + (m_enrage ? "set" : "clear") + ", Enraged Regeneration " +
                           (p.Auras().HasAura(kEnragedRegeneration) ? "cast" : "not cast"));
            }

            /// The buff dispelled by call: Tranquilized with its time left; a blow of 6000 under it.
            void ReadDispel(Player& p, Creature& camel)
            {
                p.Auras().RemoveAuraHolderDueToSpellByDispel(kBuff, 1, p.GetObjectGuid(), &camel);
                SpellAuraHolder const* tranquilized = p.Auras().GetSpellAuraHolder(kTranquilized);
                m_tranqMs = tranquilized ? int64(tranquilized->GetAuraDuration()) : -1;
                m_underHit = BlowAt(camel, p, kBlow, SPELL_SCHOOL_MASK_NORMAL);
                m_under = VengeanceRead(p);
                m_rec.Note(std::string("the buff dispelled: Tranquilized ") + (tranquilized ? "held" : "not held") +
                           ", " + std::to_string(m_tranqMs) + " ms left; a blow of " + U(kBlow) + " under it took " +
                           std::to_string(m_underHit.lost) + " health: the buff " + ShownText(m_under));
            }

            static constexpr uint32 kShieldSpell = 17;               ///< Power Word: Shield
            static constexpr uint32 kWeakenedSoul = 6788;       ///< what its cast leaves on its target
            static constexpr uint32 kEnragedRegeneration = 55694;
            static constexpr uint32 kBlow = 6000;
            static constexpr int64 kTranquilizedMs = 20000;     ///< 84958's duration
            static constexpr int64 kHealth = 150000;
            static constexpr float kSideYards = 4.0f;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kActStep = 0;
            static constexpr size_t kSteps = 2;

            bool m_maxHealthOk = false;
            bool m_known = false;
            bool m_pinned = true;
            bool m_friendSpawned = false;
            bool m_enrage = false;
            int64 m_shieldOne = 0;
            int64 m_shieldTwo = 0;
            int64 m_cap = 0;
            int64 m_tranqMs = -1;
            CamelSwing m_partlySwing;
            CamelSwing m_fullySwing;
            Veng m_partly;
            Veng m_fully;
            Veng m_friend;
            Veng m_afterBlow;
            Veng m_under;
            HitRead m_friendHit;
            HitRead m_underHit;
        };

        /**
         * What the scenarios of the other three tanks share: a level 85 human (a night elf for the druid: StagedRace)
         * of the class, who knows the Vengeance passive of the class (the stage teaches it), and a Camel three yards
         * ahead. The paladin's and the death knight's passives carry no shapeshift mask, so learning them casts them
         * (Player::IsNeedCastPassiveLikeSpellAtLearn). The druid's does not: 84840 carries Bear Form's mask (16), so
         * learning it in caster form casts nothing, and it is cast when Bear Form applies (HandleShapeshiftBoosts,
         * IsNeedCastSpellAtFormApply) and taken off when the form is lost. The steps are waits kStepMs apart; the acts
         * are in ReadOwn. No outcome is forced: the hits are blows of the Camel's by call and an environmental hit.
         */
        class VengeanceTankScenario : public StagedCasterScenario
        {
        public:
            VengeanceTankScenario(char const* name, int order, char const* category, uint8 classId)
                : StagedCasterScenario(name, order, category, classId) {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            float TargetDistance() const override { return 3.0f; }

            /// `count` waits, each kStepMs long.
            static std::vector<Step> Waits(size_t count)
            {
                return std::vector<Step>(count, Wait(kStepMs));
            }

            /// Marks step k `ran` at its act and `read` at its read; false for a step the scenario does not have.
            static bool MarkStep(St& st, uint32 k, bool atRead)
            {
                if (k >= st.seen.size())
                {
                    return false;
                }
                st.seen[k].reads[atRead ? "read" : "ran"] = 1;
                return true;
            }

            /// Whether there are `steps` steps and every one of them ran and was read.
            static bool AllRan(St const& st, size_t steps)
            {
                if (st.steps.size() != steps || st.seen.size() != steps)
                {
                    return false;
                }
                for (size_t k = 0; k < st.seen.size(); ++k)
                {
                    std::map<std::string, int64>::const_iterator ran = st.seen[k].reads.find("ran");
                    std::map<std::string, int64>::const_iterator read = st.seen[k].reads.find("read");
                    if (ran == st.seen[k].reads.end() || read == st.seen[k].reads.end() || ran->second != 1 ||
                        read->second != 1)
                    {
                        return false;
                    }
                }
                return true;
            }

            bool m_ran = false;
        };

        /**
         * S1953 `druid-vengeance`: a level 85 night elf druid who knows Vengeance (84840), Bear Form (5487) and Cat
         * Form (768), a Camel three yards ahead, held in combat. Each form is a triggered self-cast made in one step
         * and read in the next step's act; the steps are 2000 ms apart:
         *  - Bear Form, then a blow of 12000 from the Camel by call: 33% of it, 3960 (held to his cap);
         *  - Cat Form (768): the buff is gone (the passive's text: "Entering Cat Form will cancel this effect");
         *  - Cat Form taken off by call, then a blow of 12000 in caster form: none (the passive gives Vengeance in Bear
         *    Form only).
         * The druid knows 84840 but holds no aura of it until Bear Form applies: its data (ShapeshiftID 1137, mask 16)
         * has the form's apply cast it, and the holder is taken off when the form is lost. So `caster=0` proves that
         * data (a druid in caster form has no holder for a hit to reach); it does not reach the row's own Bear Form
         * guard (`InBearForm` in `Vengeance.cpp`), a second fence that no step here exercises (none holds 84840
         * outside Bear Form) and no unit test reaches either: it stands on reading the code.
         *
         * `druidVengeance`: `bear=<amount>,cat=<amount or gone>,caster=<amount>`. OK at `bear=3960,cat=gone,caster=0`
         * (the first held to the cap, which is printed in a note); on a base where no hit gives Vengeance `bear=0`
         * (BUG).
         */
        class DruidVengeance : public VengeanceTankScenario
        {
        public:
            DruidVengeance() : VengeanceTankScenario("druid-vengeance", 1953, "druidVengeance", CLASS_DRUID) {}

        protected:
            /// His kit: the passive and the two forms (a form is cast by call, which needs it known).
            std::vector<uint32> Spells() const override { return { kPassive, kBearForm, kCatForm }; }

            std::vector<Step> Steps() const override { return Waits(kSteps); }

            std::vector<SpellPrint> Prints() const override { return DruidVengeancePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !MarkStep(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                m_ran = true;
                HoldCombat(*p, *camel);
                switch (k)
                {
                    case kBearStep:
                        p->CastSpell(p, kBearForm, true);
                        break;
                    case kBlowStep:
                        m_bearForm = p->GetShapeshiftForm();
                        StagedWarriorScenario::BlowAt(*camel, *p, kBlow, SPELL_SCHOOL_MASK_NORMAL);
                        m_bear = StagedWarriorScenario::VengeanceRead(*p);
                        m_cap = CapOf(*p);
                        m_rec.Note("in form " + U(uint32(m_bearForm)) + " a blow of " + U(kBlow) + ": the buff " +
                                   ShownText(m_bear) + ", the cap " + std::to_string(m_cap));
                        break;
                    case kCatStep:
                        p->Casting().RemoveSpellCooldown(kCatForm, true);
                        p->CastSpell(p, kCatForm, true);
                        break;
                    case kGoneStep:
                        m_catForm = p->GetShapeshiftForm();
                        m_cat = StagedWarriorScenario::VengeanceRead(*p);
                        p->Auras().RemoveAurasDueToSpell(kCatForm);
                        m_casterForm = p->GetShapeshiftForm();
                        m_rec.Note("in form " + U(uint32(m_catForm)) + ": the buff " + ShownText(m_cat) +
                                   "; Cat Form taken off by call, his form " + U(uint32(m_casterForm)));
                        break;
                    case kCasterStep:
                        StagedWarriorScenario::BlowAt(*camel, *p, kBlow, SPELL_SCHOOL_MASK_NORMAL);
                        m_caster = StagedWarriorScenario::VengeanceRead(*p);
                        m_rec.Note("in caster form a blow of " + U(kBlow) + ": the buff " + ShownText(m_caster));
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                std::string const value = "bear=" + std::to_string(Amount(m_bear)) + ",cat=" + ShownText(m_cat) +
                                          ",caster=" + std::to_string(Amount(m_caster));
                if (m_bearForm != FORM_BEAR || m_catForm != FORM_CAT || m_casterForm != FORM_NONE || m_cap <= 0)
                {
                    return value + "(INVALID: the forms did not hold: Bear Form " + U(uint32(m_bearForm)) +
                           ", Cat Form " + U(uint32(m_catForm)) + ", caster form " + U(uint32(m_casterForm)) +
                           ", the cap " + std::to_string(m_cap) + ")";
                }
                bool const ok = Amount(m_bear) == ShownOf(FirstValue(kBlow, m_cap)) && OneAmount(m_bear) &&
                                !m_cat.held && Amount(m_caster) == 0;
                std::string const detail =
                    "a druid in Bear Form gains 33% of a hit as attack power (held to the cap " +
                    std::to_string(m_cap) + "), entering Cat Form takes it off, and a hit in caster form gives none";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps that act: the form, the blow in it, the other form, its read, the blow out of form.
            enum : uint32 { kBearStep, kBlowStep, kCatStep, kGoneStep, kCasterStep, kEndStep, kSteps };

            static constexpr uint32 kPassive = 84840;           ///< Vengeance (druid)
            static constexpr uint32 kBearForm = 5487;
            static constexpr uint32 kCatForm = 768;
            static constexpr uint32 kBlow = 12000;

            ShapeshiftForm m_bearForm = FORM_NONE;
            ShapeshiftForm m_catForm = FORM_NONE;
            ShapeshiftForm m_casterForm = FORM_CAT;
            int64 m_cap = 0;
            Veng m_bear;
            Veng m_cat;
            Veng m_caster;
        };

        /**
         * S1954 `paladin-vengeance`: a level 85 human paladin who knows Vengeance (84839), held in combat with the
         * Camel, takes a blow of 12000 from it by call: 33% of it, 3960 (held to his cap), and his attack power rises
         * by that. The paladin's passive carries the rule by its own id: no family is read.
         *
         * `paladinVengeance`: `first=<amount>,ap=<the attack power rise>`. OK at `first=3960,ap=3960` (the first held
         * to the cap, printed in a note); on a base where no hit gives Vengeance `first=0,ap=0` (BUG).
         */
        class PaladinVengeance : public VengeanceTankScenario
        {
        public:
            PaladinVengeance() : VengeanceTankScenario("paladin-vengeance", 1954, "paladinVengeance", CLASS_PALADIN) {}

        protected:
            std::vector<uint32> Spells() const override { return { kPassive }; }

            std::vector<Step> Steps() const override { return Waits(kSteps); }

            std::vector<SpellPrint> Prints() const override { return PaladinVengeancePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !MarkStep(st, k, atRead) || atRead || k != kBlowStep || !p || !camel)
                {
                    return;
                }
                m_ran = true;
                HoldCombat(*p, *camel);
                m_apBefore = StagedWarriorScenario::VengeanceRead(*p).attackPower;
                StagedWarriorScenario::BlowAt(*camel, *p, kBlow, SPELL_SCHOOL_MASK_NORMAL);
                m_first = StagedWarriorScenario::VengeanceRead(*p);
                m_cap = CapOf(*p);
                m_rec.Note("a blow of " + U(kBlow) + ": the buff " + ShownText(m_first) + ", the cap " +
                           std::to_string(m_cap) + ", his attack power " +
                           std::to_string(m_first.attackPower - m_apBefore) + " higher");
            }

            std::string Own(St const& st) const override
            {
                if (!AllRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                int64 const ap = int64(m_first.attackPower) - int64(m_apBefore);
                std::string const value = "first=" + std::to_string(Amount(m_first)) + ",ap=" + std::to_string(ap);
                if (m_cap <= 0)
                {
                    return value + "(INVALID: the cap " + std::to_string(m_cap) + ")";
                }
                int64 const want = ShownOf(FirstValue(kBlow, m_cap));
                bool const ok = Amount(m_first) == want && OneAmount(m_first) && ap == want;
                std::string const detail =
                    "the paladin's passive gives 33% of a hit as attack power (held to the cap " +
                    std::to_string(m_cap) + "), the same rule as the warrior's";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            enum : uint32 { kBlowStep, kEndStep, kSteps };

            static constexpr uint32 kPassive = 84839;           ///< Vengeance (paladin)
            static constexpr uint32 kBlow = 12000;

            int32 m_apBefore = 0;
            int64 m_cap = 0;
            Veng m_first;
        };

        /**
         * S1955 `deathknight-vengeance`: a level 85 human death knight who knows Vengeance (93099, which carries the
         * warrior's class set in the client data: the rule reads its id, not a family), held in combat with the Camel,
         * takes an environmental hit of 9 fire damage (the retail 4.3.4 capture's hit, packet 2388: a hit of 9 gave 3),
         * and the buff is read at the hit and at each of the next nine ticks: 3, 3, 3, 2, 2, 2, 1, 1, 1, gone.
         *
         * `deathKnightVengeance`: `series=<10 reads>`. OK at `series=3,3,3,2,2,2,1,1,1,gone`; on a base where no hit
         * gives Vengeance every read is gone (BUG).
         */
        class DeathKnightVengeance : public VengeanceTankScenario
        {
        public:
            DeathKnightVengeance()
                : VengeanceTankScenario("deathknight-vengeance", 1955, "deathKnightVengeance", CLASS_DEATH_KNIGHT) {}

        protected:
            std::vector<uint32> Spells() const override { return { kPassive }; }

            std::vector<Step> Steps() const override { return Waits(kSteps); }

            std::vector<SpellPrint> Prints() const override { return DeathKnightVengeancePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !MarkStep(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                m_ran = true;
                HoldCombat(*p, *camel);
                if (k == 0)
                {
                    StagedWarriorScenario::HitRead const hit =
                        StagedWarriorScenario::EnvironmentalHit(*p, DAMAGE_FIRE, kHit);
                    m_lost = hit.lost;
                    m_rec.Note("the environmental hit of " + U(kHit) + " took " + std::to_string(hit.lost) +
                               " of his health");
                }
                Veng const read = StagedWarriorScenario::VengeanceRead(*p);
                m_reads.push_back(read);
                m_rec.Note("read " + U(k) + ": the buff " + (read.held ? "held" : "gone") + ", amounts " +
                           std::to_string(read.melee) + ", " + std::to_string(read.ranged) + " and " +
                           std::to_string(read.periodic));
            }

            std::string Own(St const& st) const override
            {
                if (!AllRan(st, kSteps) || !m_ran || m_reads.size() != kSteps)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                std::string const value = "series=" + SeriesText(m_reads);
                if (m_lost != int64(kHit))
                {
                    return value + "(INVALID: the environmental hit took " + std::to_string(m_lost) +
                           " of his health, not " + U(kHit) + ")";
                }
                bool const ok = IsSeries(m_reads, DecaySeries(int64(kHit), kSteps));
                std::string const detail =
                    "the death knight's passive gives 33% of a hit as attack power, shown rounded up, and each tick "
                    "with no damage takes 12% of that off: the buff is gone after nine ticks";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kPassive = 93099;           ///< Vengeance (death knight)
            static constexpr uint32 kHit = 9;
            static constexpr size_t kSteps = 10;

            int64 m_lost = -1;
            std::vector<Veng> m_reads;
        };
    }

    void RegisterVengeanceScenarios(Runner& r)
    {
        r.Register(new VengeanceDecay());
        r.Register(new VengeanceGain());
        r.Register(new VengeanceSources());
        r.Register(new DruidVengeance());
        r.Register(new PaladinVengeance());
        r.Register(new DeathKnightVengeance());
    }
}
