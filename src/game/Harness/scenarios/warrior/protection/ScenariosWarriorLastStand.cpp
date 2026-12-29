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
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorLastStand.cpp
 * @brief The scenario of Last Stand (1960): 30 percent of his maximum health for 20 s, and its 3 minute cooldown.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Protection staging puts on him, as prints.py writes them from the client data
        /// (the same ranks and triggers as the fixture's 1944), and of Last Stand's aura (12976). The primary tree's
        /// Shield Slam (23922), Sentinel (29144), Vengeance (93098), Critical Block (76857) and the Mastery passive
        /// (86479) come first; the path's ranks (Incite rank 2 50686, Toughness 12762, Shield Specialization 12725,
        /// Shield Mastery 84608, Hold the Line 84621, Gag Order 12958, Last Stand 12975, Concussion Blow 12809,
        /// Warbringer 57499, Improved Revenge 12799, Devastate 20243, Impending Victory 80129, Thunderstruck 80980,
        /// Vigilance 50720, Heavy Repercussions 86896, Safeguard 46949, Sword and Board 46953, Shockwave 46968) and
        /// what they trigger (76691, 18498, 46947, 50227, 50725, 82368, 84620, 84993, 86627, 87096, 97954) follow.
        std::vector<SpellPrint> const& LastStandPrints()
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
// 12976: 26 fields, fnv bf1320f0
{ 12976, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 34 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1960 `warrior-last-stand`: a level 85 human warrior in Defensive Stance, staged as a Protection warrior
         * (ProtectionPath(): Last Stand 12975 is a talent of its second tier), his one-hander and shield in his hands,
         * held in combat with the Camel three yards ahead, his maximum health staged to 150000 by a flat health
         * modifier (UNIT_MOD_HEALTH, TOTAL_VALUE: the engine's own maximum health update keeps it, as it keeps the
         * 45000 the aura adds), his current health full. Steps:
         *  1. his staging read: Last Stand known, Defensive Stance entered, the shield and one-hander held, the maximum
         *     health staged;
         *  2. Last Stand cast at himself (12975's category cooldown taken off by call first, ReadyAgain), his maximum
         *     and current health read at once (the aura 12976 is an instant cast at himself), the holder's duration,
         *     the stored cooldown against the clock read before and after the cast; then the aura taken off by call and
         *     the maximum and current health read again;
         *  3. a wait of half a second.
         * No hit is made on him: no Vengeance (WR28) and no rage from damage taken (WR27) enter the reads.
         *
         * `lastStand`: `max=<his maximum health with the aura>,gain=<his current health with it over before it>,
         * dur=<the aura's duration in ms>,after=<his maximum health once the aura is off>,cd=<the stored cooldown in
         * ms>`. OK at `max=195000,gain=45000,dur=20000,after=150000,cd=180000` on both trees: the effect's 30 (12975
         * effect 0, a dummy of 30, the percent) of his 150000 maximum health, 45000, is cast at himself as the first
         * effect of 12976 (a maximum health aura of 20000 ms, whose own value is 0), which raises the maximum and the
         * current health together, and the category 1251 cooldown of 180000 ms starts with the cast. The master's
         * arm (SpellEffectDummyHandlers.cpp, the warrior dummy site) computes `GetMaxHealth() * 0.3`, which is 45000
         * exactly for 150000 (the double product rounds to it); the head's class row takes the effect's value, so the
         * line reads the same on both trees and the value is now the client's rather than typed.
         */
        class WarriorLastStand : public WarriorProofScenario
        {
        public:
            WarriorLastStand() : WarriorProofScenario("warrior-last-stand", 1960, "lastStand") {}

        protected:
            /// The aura raises his current health with the maximum (noPersistence reads that, as Rallying Cry's does).
            bool Heals() const override { return true; }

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
                return { Wait(kPrepMs), Wait(kCastMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return LastStandPrints(); }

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
                if (k == kPrepStep)
                {
                    reads["known"] = p->HasSpell(kLastStand) ? 1 : 0;
                    reads["stance"] = p->GetShapeshiftForm() == FORM_DEFENSIVESTANCE ? 1 : 0;
                    reads["max"] = int64(StageHealth(*p));
                    m_rec.Note("Last Stand known " + std::to_string(reads["known"]) + ", Defensive Stance " +
                               std::to_string(reads["stance"]) + ", his maximum health staged to " +
                               std::to_string(reads["max"]) + " (current " + U(p->GetHealth()) + ")");
                    return;
                }
                if (k != kCastStep)
                {
                    return;
                }
                HoldInCombat(*p, *camel);
                p->SetHealth(p->GetMaxHealth());
                ReadyAgain(*p, kLastStand);
                reads["maxBefore"] = int64(p->GetMaxHealth());
                reads["lifeBefore"] = int64(p->GetHealth());
                int64 const before = WorldClock::NowUnixMs();
                reads["cast"] = int64(CastAsHandler(p, kLastStand, p, uint8(k + 1)));
                int64 const after = WorldClock::NowUnixMs();
                reads["maxWith"] = int64(p->GetMaxHealth());
                reads["lifeWith"] = int64(p->GetHealth());
                reads["held"] = Holds(p, kLastStandAura);
                SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kLastStandAura);
                reads["durationMs"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                reads["cooldownMs"] = StoredCooldownMs(*p, kLastStand, before, after, kCooldownSeconds);
                m_rec.Note("his Last Stand at himself: maximum health " + std::to_string(reads["maxBefore"]) +
                           " -> " + std::to_string(reads["maxWith"]) + ", current health " +
                           std::to_string(reads["lifeBefore"]) + " -> " + std::to_string(reads["lifeWith"]) +
                           ", the aura held " + std::to_string(reads["held"]) + " for " +
                           std::to_string(reads["durationMs"]) + " ms, the cooldown stored " +
                           std::to_string(reads["cooldownMs"]) + " ms");
                p->Auras().RemoveAurasDueToSpell(kLastStandAura);
                reads["maxAfter"] = int64(p->GetMaxHealth());
                reads["lifeAfter"] = int64(p->GetHealth());
                reads["heldAfter"] = Holds(p, kLastStandAura);
                m_rec.Note("the aura taken off by call: maximum health " + std::to_string(reads["maxAfter"]) +
                           ", current health " + std::to_string(reads["lifeAfter"]) + ", the aura held " +
                           std::to_string(reads["heldAfter"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                int64 const maxBefore = Kept(st, kCastStep, "maxBefore");
                int64 const maxWith = Kept(st, kCastStep, "maxWith");
                int64 const gain = Kept(st, kCastStep, "lifeWith") - Kept(st, kCastStep, "lifeBefore");
                int64 const duration = Kept(st, kCastStep, "durationMs");
                int64 const maxAfter = Kept(st, kCastStep, "maxAfter");
                int64 const cooldown = Kept(st, kCastStep, "cooldownMs");
                std::string const value = "max=" + std::to_string(maxWith) + ",gain=" + std::to_string(gain) +
                                          ",dur=" + std::to_string(duration) + ",after=" + std::to_string(maxAfter) +
                                          ",cd=" + std::to_string(cooldown);
                bool const staged = m_shield && m_stance && Kept(st, kPrepStep, "known") == 1 &&
                                    Kept(st, kPrepStep, "stance") == 1 && Kept(st, kPrepStep, "max") == kHealth &&
                                    maxBefore == kHealth && Kept(st, kCastStep, "lifeBefore") == kHealth &&
                                    CastFailedResult(kCastStep, kLastStand) < 0 &&
                                    Kept(st, kCastStep, "cast") == int64(kLastStand);
                if (!staged)
                {
                    return value + "(INVALID: his staging did not hold: the maximum " +
                           std::to_string(maxBefore) + " of " + std::to_string(kHealth) + ", Last Stand known " +
                           std::to_string(Kept(st, kPrepStep, "known")) + ", the cast's refusal " +
                           RefusalName(CastFailedResult(kCastStep, kLastStand)) + ")";
                }
                bool const ok = maxWith == kHealth + kGain && gain == kGain && Kept(st, kCastStep, "held") == 1 &&
                                duration == kDurationMs && maxAfter == kHealth &&
                                Kept(st, kCastStep, "lifeAfter") == kHealth && Kept(st, kCastStep, "heldAfter") == 0 &&
                                cooldown == kCooldownSeconds * 1000;
                std::string const detail =
                    "Last Stand (12975) casts 12976 at him with 30 percent of his maximum health, " +
                    std::to_string(kGain) + " of " + std::to_string(kHealth) + ": his maximum and his current health "
                    "rise by it for 20 s (a maximum health aura), the aura's end takes it back (" +
                    std::to_string(Kept(st, kCastStep, "lifeAfter")) + " of " + std::to_string(maxAfter) +
                    "), and the cast stores the 180 s cooldown of category 1251; the arm and the class row give the "
                    "same value";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// His maximum health set to kHealth by a flat modifier of the stat (the engine's own update keeps it, as
            /// it keeps the aura's flat amount), corrected once more should a percent modifier move it, his current
            /// health full; the maximum afterwards.
            static uint32 StageHealth(Player& p)
            {
                for (uint32 pass = 0; pass < 2 && int64(p.GetMaxHealth()) != kHealth; ++pass)
                {
                    float const delta = float(kHealth - int64(p.GetMaxHealth()));
                    p.HandleStatModifier(UNIT_MOD_HEALTH, TOTAL_VALUE, delta, true);
                }
                p.SetHealth(p.GetMaxHealth());
                return p.GetMaxHealth();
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

            static constexpr uint32 kBlockSpell = 107;
            static constexpr uint32 kLastStand = 12975;             ///< the cast (effect 0: a dummy of 30, the percent)
            static constexpr uint32 kLastStandAura = 12976;         ///< the aura it casts (aura 34, 20000 ms)
            static constexpr int64 kHealth = 150000;                ///< his staged maximum health
            static constexpr int64 kGain = 45000;                   ///< 30 percent of kHealth (12975 effect 0)
            static constexpr int64 kDurationMs = 20000;             ///< 12976's duration
            static constexpr int64 kCooldownSeconds = 180;          ///< 12975's category 1251 recovery, 180000 ms
            static constexpr uint32 kPrepMs = 500;
            static constexpr uint32 kCastMs = 1500;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kPrepStep = 0;
            static constexpr uint32 kCastStep = 1;
            static constexpr uint32 kSteps = 3;

            bool m_shield = false;
            bool m_stance = false;
        };
    }

    void RegisterWarriorLastStandScenarios(Runner& r)
    {
        r.Register(new WarriorLastStand());
    }
}
