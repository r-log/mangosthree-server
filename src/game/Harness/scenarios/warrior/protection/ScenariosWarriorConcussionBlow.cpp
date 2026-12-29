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

#include <cstdio>
#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorConcussionBlow.cpp
 * @brief The scenario of Concussion Blow (1961): 75 percent of his attack power as damage, a 5 s stun, a 30 s cooldown.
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
        /// 84621, Gag Order 12958, Last Stand 12975, Concussion Blow 12809 (the spell cast, and the stun it puts on the
        /// Camel), Warbringer 57499, Improved Revenge 12799, Devastate 20243, Impending Victory 80129, Thunderstruck
        /// 80980, Vigilance 50720, Heavy Repercussions 86896, Safeguard 46949, Sword and Board 46953, Shockwave 46968)
        /// and what they trigger (76691, 18498, 46947, 50227, 50725, 82368, 84620, 84993, 86627, 87096, 97954) follow.
        std::vector<SpellPrint> const& ConcussionBlowPrints()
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
            });
            return prints;
        }

        /**
         * S1961 `warrior-concussion-blow`: a level 85 human warrior in Defensive Stance, staged as a Protection warrior
         * (ProtectionPath(): Concussion Blow 12809 is a talent of its second tier), his one-hander and shield in his
         * hands, and a Camel three yards ahead, its armor taken to 0 by call at each act. He casts Concussion Blow
         * twice at it, each cast made by call in the act of a wait (so that nothing runs between the rage set, the hit
         * armed and the cast): his rage set to the cost, 150 tenths (12809's power cost, 15 rage), him and the Camel
         * held in combat, the cooldown off (ReadyAgain), a plain hit forced (a hit, no block, no critical), the stun of
         * the first cast off the Camel before the second. 2000 more attack power is added before the first cast as an
         * item's stat adds it, 3000 more before the second:
         *  - the damage: the logged damage over his attack power, over the done step of his stance (what the engine's
         *    melee damage bonus makes of 10000, read at each act: Defensive Stance's passive 7376 holds a damage taken
         *    and a threat effect and none of damage done, so 1.00), is the text's 0.75 (the third effect's 75 over a
         *    hundred: ${$m3/100*$AP}) at both attack powers, whatever armor and rating do (the armor is 0, no mastery
         *    is taught, no crit is forced);
         *  - the stun: the holder of 12809 on the Camel after the first cast, its duration, 5000 ms (the first effect,
         *    a stun of mechanic 12); the second stun (under diminishing returns) is read and not judged;
         *  - the cooldown: the cast stores its own entry for 30000 ms (the spell's own recovery; no category), read
         *    from the stored entry against the clock read before and after the cast.
         * No hit is made on him: no Vengeance (WR28) and no rage from damage taken (WR27) enter the reads.
         *
         * `concussionBlow`: `share=<first>/<second>,stance=<the done step>,stun=<ms>,cd=<stored ms>`. OK at
         * `share=0.75/0.75,stance=1.00,stun=5000,cd=30000` on both trees: the master adds the 75 percent of attack
         * power to the school damage effect's 0 at the dummy effect (SpellEffectDummy.cpp, the warrior family's case),
         * the head puts it in the school damage effect's value (warrior/protection/ConcussionBlow.cpp), and the hit
         * takes the done step and the Camel's armor after either the same way. The shares are judged within 1% of 0.75,
         * the amounts are printed in the notes.
         */
        class WarriorConcussionBlow : public WarriorStrikeScenario
        {
        public:
            WarriorConcussionBlow() : WarriorStrikeScenario("warrior-concussion-blow", 1961, "concussionBlow") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ProtectionTalents(ProtectionPath());
            }

            // Block (107; taught at creation, listed so that a stage change cannot lose it)
            std::vector<uint32> KitSpells() const override { return { kBlockSpell }; }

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
                // the two casts are made by call in the acts of steps 1 and 2, so these are waits of a cast's length
                return { Wait(kPrepMs), Wait(kCastGapMs), Wait(kCastGapMs) };
            }

            std::vector<SpellPrint> Prints() const override { return ConcussionBlowPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                bool const noArmor = NoArmor(*camel);
                if (k == kPrepStep)
                {
                    AddAttackPower(*p, kFirstAttackPower);
                    m_rec.Note(std::string("the Camel's armor taken to 0 by call: ") + (noArmor ? "yes" : "no") +
                               "; his attack power raised by " + U(uint32(kFirstAttackPower)) + " to " +
                               U(uint32(AttackPowerOf(*p))));
                    return;
                }
                if (k == kSecondStep)
                {
                    AddAttackPower(*p, kMoreAttackPower);
                    // the first cast's stun comes off the Camel by call, so that the second hit lands on a unit that is
                    // not stunned (the stun's own reads are the first cast's)
                    camel->Auras().RemoveAurasDueToSpell(kConcussionBlow);
                }
                // in one act, so that no regeneration or decay tick runs between the set and the spend: held in combat,
                // the cooldown off, the rage at the cost, a plain hit armed, the clock read around the cast
                HoldInCombat(*p, *camel);
                ReadyAgain(*p, kConcussionBlow);
                SetRage(*p, kCostRage);
                ForceCleanHit(*p);
                int64 const before = WorldClock::NowUnixMs();
                reads["cast"] = int64(CastAsHandler(p, kConcussionBlow, camel, uint8(k + 1)));
                int64 const after = WorldClock::NowUnixMs();
                p->Combat().AttackStop();
                SpellAuraHolder const* stun = camel->Auras().GetSpellAuraHolder(kConcussionBlow);
                reads["stunMs"] = stun ? int64(stun->GetAuraMaxDuration()) : -1;
                reads["rage"] = int64(kCostRage) - int64(p->GetPower(POWER_RAGE));
                reads["cooldownMs"] = StoredCooldownMs(*p, kConcussionBlow, before, after, kCooldownSeconds);
                reads["ap"] = AttackPowerOf(*p);
                reads["done"] = DoneStepOf(*p, camel);
                m_rec.Note("his Concussion Blow at the Camel (armor " + U(camel->GetArmor()) + "): cast " +
                           std::to_string(reads["cast"]) + ", attack power " + std::to_string(reads["ap"]) +
                           ", the done step of " + U(kDoneDamage) + " damage " + std::to_string(reads["done"]) +
                           ", rage spent " + std::to_string(reads["rage"]) + ", stun " +
                           std::to_string(reads["stunMs"]) + " ms, cooldown stored " +
                           std::to_string(reads["cooldownMs"]) + " ms");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                std::vector<int64> const firstHits = AmountsIn(kFirstStep, kConcussionBlow);
                std::vector<int64> const secondHits = AmountsIn(kSecondStep, kConcussionBlow);
                int64 const first = firstHits.empty() ? 0 : firstHits[0];
                int64 const second = secondHits.empty() ? 0 : secondHits[0];
                int64 const apFirst = Kept(st, kFirstStep, "ap");
                int64 const apSecond = Kept(st, kSecondStep, "ap");
                int64 const doneFirst = Kept(st, kFirstStep, "done");
                int64 const doneSecond = Kept(st, kSecondStep, "done");
                double const stanceFirst = double(doneFirst) / double(kDoneDamage);
                double const stanceSecond = double(doneSecond) / double(kDoneDamage);
                double const shareFirst = apFirst > 0 && stanceFirst > 0.0
                    ? double(first) / (double(apFirst) * stanceFirst) : 0.0;
                double const shareSecond = apSecond > 0 && stanceSecond > 0.0
                    ? double(second) / (double(apSecond) * stanceSecond) : 0.0;
                int64 const stun = Kept(st, kFirstStep, "stunMs");
                int64 const cooldown = Kept(st, kFirstStep, "cooldownMs");
                std::string const value = "share=" + HundredthsText(shareFirst) + "/" + HundredthsText(shareSecond) +
                                          ",stance=" + HundredthsText(stanceFirst) + ",stun=" + std::to_string(stun) +
                                          ",cd=" + std::to_string(cooldown);
                bool const staged = m_shield && m_stance && doneFirst == int64(kDoneDamage) &&
                                    doneSecond == int64(kDoneDamage) && apFirst > 0 && apSecond > apFirst &&
                                    Kept(st, kFirstStep, "cast") == int64(kConcussionBlow) &&
                                    Kept(st, kSecondStep, "cast") == int64(kConcussionBlow) &&
                                    CastFailedResult(kFirstStep, kConcussionBlow) < 0 &&
                                    CastFailedResult(kSecondStep, kConcussionBlow) < 0;
                if (!staged)
                {
                    return value + "(INVALID: his staging " + (m_shield && m_stance ? "held" : "did not hold") +
                           ", the done steps " + std::to_string(doneFirst) + "/" + std::to_string(doneSecond) + " of " +
                           U(kDoneDamage) + ", the casts' refusals " +
                           RefusalName(CastFailedResult(kFirstStep, kConcussionBlow)) + "/" +
                           RefusalName(CastFailedResult(kSecondStep, kConcussionBlow)) + ")";
                }
                bool const ok = first > 0 && second > 0 && NearTo(shareFirst, kShare, 1.0, 0.0) &&
                                NearTo(shareSecond, kShare, 1.0, 0.0) && stun == kStunMs &&
                                cooldown == kCooldownSeconds * 1000;
                std::string const detail =
                    "Concussion Blow (12809) hits for 75% of his attack power as the client's text reads, times his "
                    "stance's done step (1.00 in Defensive Stance): " + std::to_string(first) + " at attack power " +
                    std::to_string(apFirst) + " and " + std::to_string(second) + " at " + std::to_string(apSecond) +
                    "; the first cast stuns the Camel for 5 s (the second's, under diminishing returns, " +
                    std::to_string(Kept(st, kSecondStep, "stunMs")) + " ms) and stores the 30 s cooldown";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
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
                SpellEntry const* info = sSpellStore.LookupEntry(kConcussionBlow);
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
            static constexpr uint32 kConcussionBlow = 12809;        ///< effect 0 a stun (5000 ms), 2 a dummy of 75
            static constexpr int64 kCostRage = 150;                 ///< 12809's power cost in tenths: 15 rage
            static constexpr int64 kCooldownSeconds = 30;           ///< 12809's own recovery, 30000 ms (no category)
            static constexpr int64 kStunMs = 5000;                  ///< 12809's duration
            static constexpr double kShare = 0.75;                  ///< the third effect's 75 over a hundred
            static constexpr uint32 kDoneDamage = 10000;            ///< the damage the done step is read on
            static constexpr int32 kFirstAttackPower = 2000;
            static constexpr int32 kMoreAttackPower = 3000;
            static constexpr uint32 kPrepMs = 500;
            static constexpr uint32 kCastGapMs = 2500;
            static constexpr uint32 kPrepStep = 0;
            static constexpr uint32 kFirstStep = 1;
            static constexpr uint32 kSecondStep = 2;
            static constexpr uint32 kSteps = 3;

            bool m_shield = false;
            bool m_stance = false;
        };
    }

    void RegisterWarriorConcussionBlowScenarios(Runner& r)
    {
        r.Register(new WarriorConcussionBlow());
    }
}
