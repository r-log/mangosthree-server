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
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorShieldMastery.cpp
 * @brief The scenario of Shield Mastery (1957): the magic reduction from Shield Block alone, and the two cooldowns.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Protection staging puts on him, as prints.py writes them from the client data
        /// (the same ranks and triggers as the fixture's 1944), and of what the shield talents' scenarios stage or
        /// cast: Shield Specialization's three ranks (12298, 12724, 12725) and their energizes (23602, 84994, 84993),
        /// Spell Reflection (23920), Shield Mastery's three ranks (29598, 84607, 84608) and its buff (97954), Hold the
        /// Line's two ranks (84604, 84621) and their buffs (84619, 84620), Shield Block (2565), Shield Wall (871) and
        /// its exclusion (98836), Heroic Strike (78), Revenge (6572) and the Camel's Spark (32110). The primary tree's
        /// Shield Slam (23922), Sentinel (29144), Vengeance (93098), Critical Block (76857) and the Mastery passive
        /// (86479) come first; the path's other ranks (Incite rank 2 50686, Toughness 12762, Gag Order 12958, Last
        /// Stand 12975, Concussion Blow 12809, Warbringer 57499, Improved Revenge 12799, Devastate 20243, Impending
        /// Victory 80129, Thunderstruck 80980, Vigilance 50720, Heavy Repercussions 86896, Safeguard 46949, Sword and
        /// Board 46953, Shockwave 46968) and what they trigger (76691, 18498, 46947, 50227, 50725, 82368, 86627, 87096)
        /// follow.
        std::vector<SpellPrint> const& ShieldTalentPrints()
        {
            static std::vector<SpellPrint> const prints = ProtectionPrints(
            {
// 50686: 49 fields, fnv 576a6385
{ 50686, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 86627 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12762: 26 fields, fnv d35965c6
{ 12762, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 142 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12298: 26 fields, fnv ce3aa172
{ 12298, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 23602 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12724: 26 fields, fnv 85d6ca4b
{ 12724, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 84994 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12725: 26 fields, fnv 746dd74c
{ 12725, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 84993 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 23602: 26 fields, fnv 55577244
{ 23602, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84994: 26 fields, fnv 1d8162a0
{ 84994, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84993: 26 fields, fnv 89f57e27
{ 84993, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 29598: 72 fields, fnv e0243a23
{ 29598, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -10000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -60000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 231 }, { "eff2.EffectBasePoints", -7 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 97954 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84607: 72 fields, fnv 92198755
{ 84607, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -20000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -120000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 231 }, { "eff2.EffectBasePoints", -14 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 97954 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84608: 72 fields, fnv 8bb5af33
{ 84608, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -30000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -180000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 231 }, { "eff2.EffectBasePoints", -20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 97954 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 97954: 26 fields, fnv ce4bdfd1
{ 97954, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84604: 26 fields, fnv 3b41683a
{ 84604, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.EffectTriggerSpell", 84619 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84621: 26 fields, fnv e1aae4a6
{ 84621, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.EffectTriggerSpell", 84620 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84619: 49 fields, fnv b9d0d174
{ 84619, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 52 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 253 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84620: 49 fields, fnv b9d0d174
{ 84620, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 52 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 253 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
// 86627: 26 fields, fnv 43f4dfba
{ 86627, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 200 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87096: 26 fields, fnv 92f09351
{ 87096, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 140737488355328 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 23920: 26 fields, fnv 77d199e0
{ 23920, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 28 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2565: 72 fields, fnv 646b01bf
{ 2565, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 51 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 2199023255552 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 253 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 871: 26 fields, fnv 97c2b77b
{ 871, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 98836: 26 fields, fnv ba87eed9
{ 98836, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32110: 26 fields, fnv 56b50723
{ 32110, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 6572: 26 fields, fnv 34f81a20
{ 6572, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 88 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 19 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The cooldown of `spell` in milliseconds, from the stored entry's end and the clock read before and after the
        /// cast (the cast takes no second): `wantSeconds` seconds when the whole cooldown fits both, else the longer of
        /// the two; -1 for none. No wall-clock value is kept or printed.
        int64 StoredCooldownMs(Player& p, uint32 spell, int64 before, int64 after, int64 wantSeconds)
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

        /**
         * S1957 `warrior-shield-mastery`: a level 85 human warrior staged as a Protection warrior (ProtectionPath():
         * Shield Mastery rank 3, 84608), a one-hander and a shield in his hands, Defensive Stance, held in combat with
         * the Camel. Each cast is the cast handler's (his cooldown, its category's and the global cooldown taken off by
         * call first, his rage set), his stored cooldown read from the entry the cast made. Shield Block (2565) is cast
         * at himself: Spell Block (97954) on him, its holder's maximum duration and its amount. Shield Wall (871) is
         * cast at himself, and its stored cooldown read. Then 97954 is taken off by call and Shield Slam (23922),
         * Heroic Strike (78) and Revenge (6572) are each cast at the Camel (a plain hit armed, so each lands; Revenge
         * after the Camel's swing at him forced to a dodge in the step before, which sets the defense state at the next
         * update): each is read for 97954 at the cast and a step's read later, and for the hit it dealt.
         * A hit on him gives Vengeance (WR28) and rage from damage taken (WR27); the one swing at him is a dodge, so
         * neither is given here.
         *
         * `shieldMastery`: `block=<97954's holder/maximum duration/amount, or none>,others=<the spells whose cast left
         * 97954 on him, joined by +, or none>,cd=<Shield Block's stored cooldown>/<Shield Wall's>` in milliseconds. OK
         * at `block=97954/6000/-20,others=none,cd=30000/120000` on both trees on world 22.16.043 (DB-WR6's row names
         * Shield Block alone; Shield Mastery's two cooldown cuts, 84608's effects 0 and 1, are -30 s of Shield Block's
         * 60 and -180 s of Shield Wall's 300). On world 22.16.042 (no 29598 row: effect 2's empty class mask takes any
         * hit that deals damage) 97954 comes from his damaging abilities and never from Shield Block, whose own hit
         * deals none: `block=none,others=23922+78+6572,cd=30000/120000`.
         */
        class WarriorShieldMastery : public WarriorProofScenario
        {
        public:
            WarriorShieldMastery() : WarriorProofScenario("warrior-shield-mastery", 1957, "shieldMastery") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ProtectionTalents(ProtectionPath());
            }

            // Block (107; its effect sets Player::m_canBlock) and the spells he casts: Shield Block, Shield Wall,
            // Heroic Strike and Revenge (Shield Slam is the primary tree's, taught with the stage)
            std::vector<uint32> KitSpells() const override
            {
                return { kBlockSpell, kShieldBlock, kShieldWall, kHeroicStrike, kRevenge };
            }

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
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(k + 1 == kSteps ? kEndMs : kCastMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ShieldTalentPrints(); }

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
                if (atRead)
                {
                    ReadCastAt(k, *p);
                    return;
                }
                switch (k)
                {
                    case kShieldBlockStep:
                        m_ran = true;
                        m_canBlock = p->CanBlock();
                        m_blockCooldown = CastReady(*p, *camel, kShieldBlock, p, k, kShieldBlockSeconds, false);
                        m_blockHeld = Holds(p, kShieldBlock) == 1;
                        m_buff = ReadBuff(*p);
                        m_rec.Note(std::string("Shield Block ") + (m_blockHeld ? "held" : "not held") +
                                   ", Spell Block " + (m_buff.held ? "held" : "not held") +
                                   ", its maximum duration " + std::to_string(m_buff.duration) +
                                   " ms, its amount " + std::to_string(m_buff.amount));
                        break;
                    case kShieldWallStep:
                        m_wallCooldown = CastReady(*p, *camel, kShieldWall, p, k, kShieldWallSeconds, false);
                        m_wallHeld = Holds(p, kShieldWall) == 1;
                        m_rec.Note(std::string("Shield Wall ") + (m_wallHeld ? "held" : "not held"));
                        p->Auras().RemoveAurasDueToSpell(kShieldWall);
                        p->Auras().RemoveAurasDueToSpell(kExcluded);
                        break;
                    case kShieldSlamStep:
                        CastOther(*p, *camel, kShieldSlam, k, m_slam);
                        break;
                    case kHeroicStrikeStep:
                        CastOther(*p, *camel, kHeroicStrike, k, m_strike);
                        break;
                    case kDodgeStep:
                        // the Camel's swing at him dodged: the state Revenge asks for, set at the next update
                        p->Combat().ClearAllReactives();
                        DropForced();
                        p->SetHealth(p->GetMaxHealth());
                        m_dodge = CamelSwingsAt(*camel, *p, Combat::ForcedOutcome::Dodge, m_rec);
                        m_rec.Note(std::string("the Camel's swing: ") +
                                   (m_dodge.logged ? SwingName(m_dodge.outcome) : "not logged"));
                        break;
                    case kRevengeStep:
                        m_state = p->Auras().HasAuraState(AURA_STATE_DEFENSE);
                        CastOther(*p, *camel, kRevenge, k, m_revenge);
                        break;
                    default:
                        break;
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
                std::string others;
                AddOther(others, kShieldSlam, m_slam);
                AddOther(others, kHeroicStrike, m_strike);
                AddOther(others, kRevenge, m_revenge);
                std::string const block =
                    m_buff.held ? U(kBuff) + "/" + std::to_string(m_buff.duration) + "/" + std::to_string(m_buff.amount)
                                : std::string("none");
                std::string const value = "block=" + block + ",others=" +
                                          (others.empty() ? std::string("none") : others) + ",cd=" +
                                          std::to_string(m_blockCooldown) + "/" + std::to_string(m_wallCooldown);
                bool const staged = m_shield && m_stance && m_canBlock && m_blockHeld && m_wallHeld && m_state &&
                                    m_dodge.answered && m_dodge.logged && m_dodge.outcome == MELEE_HIT_DODGE;
                bool const cast = m_slam.hit && m_strike.hit && m_revenge.hit;
                if (!staged || !cast)
                {
                    return value + "(INVALID: his staging " + (staged ? "held" : "did not hold") + ", Shield Slam " +
                           (m_slam.hit ? "hit" : "did not hit") + ", Heroic Strike " +
                           (m_strike.hit ? "hit" : "did not hit") + ", Revenge " +
                           (m_revenge.hit ? "hit" : "did not hit") + ")";
                }
                bool const ok = value == "block=97954/6000/-20,others=none,cd=30000/120000";
                std::string const detail =
                    "Shield Block starts Spell Block (97954: -20% magic damage taken for 6 s at rank 3) and no other "
                    "ability of his does, and Shield Mastery takes 30 s off Shield Block's 60 s cooldown and 180 s off "
                    "Shield Wall's 300 s";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// What Spell Block (97954) is on him: held, its holder's maximum duration (ms) and the amount of its
            /// effect.
            struct BuffRead
            {
                bool held = false;
                int64 duration = 0;
                int64 amount = 0;
            };

            /// What one of his casts at the Camel left: the handler took the cast, Spell Block was on him at the cast
            /// and at the step's read, and the cast's damage log came.
            struct Other
            {
                uint32 spell = 0;
                bool made = false;
                bool atCast = false;
                bool atRead = false;
                bool hit = false;
            };

            /// Spell Block on him and what its holder and first effect hold.
            static BuffRead ReadBuff(Player& p)
            {
                BuffRead read;
                if (SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(kBuff))
                {
                    read.held = true;
                    read.duration = int64(holder->GetAuraMaxDuration());
                }
                if (Aura const* aura = p.Auras().GetAura(kBuff, EFFECT_INDEX_0))
                {
                    read.amount = int64(aura->GetModifier()->m_amount);
                }
                return read;
            }

            /// His cast of `spell` at `target` as the cast handler takes it, in combat with the Camel with his rage
            /// full (a cast regenerates first, and rage decays out of combat), the spell made ready first (its
            /// cooldown, its category's and the global cooldown: each is stored on a clock the stepped harness never
            /// runs out), a plain hit armed first when `cleanHit` (what no roll took is dropped after). The stored
            /// cooldown the cast made, in milliseconds, counted from `wantSeconds` seconds; -1 when it stored none.
            int64 CastReady(Player& p, Creature& camel, uint32 spell, Unit* target, uint32 k, int64 wantSeconds,
                            bool cleanHit)
            {
                HoldInCombat(p, camel);
                SetRage(p, kRage);
                ReadyAgain(p, spell);
                if (cleanHit)
                {
                    ForceCleanHit(p);
                }
                int64 const before = WorldClock::NowUnixMs();
                uint32 const cast = CastAsHandler(&p, spell, target, uint8(k + 1));
                int64 const after = WorldClock::NowUnixMs();
                p.Combat().AttackStop();
                DropForced();
                m_rec.Note("his cast of " + U(spell) + ": the handler took " + U(cast));
                return StoredCooldownMs(p, spell, before, after, wantSeconds);
            }

            /// His cast of `spell` at the Camel with Spell Block taken off first, a plain hit armed; whether it was on
            /// him right after the cast is kept.
            void CastOther(Player& p, Creature& camel, uint32 spell, uint32 k, Other& read)
            {
                p.Auras().RemoveAurasDueToSpell(kBuff);
                read.spell = spell;
                CastReady(p, camel, spell, &camel, k, 0, true);
                read.made = true;
                read.atCast = Holds(&p, kBuff) == 1;
                m_rec.Note("after the cast of " + U(spell) + " Spell Block is " +
                           (read.atCast ? "on him" : "not on him"));
            }

            /// The read of step k: Spell Block on him at the step's read after the cast of the step, and whether the
            /// cast's damage log came in the step's windows.
            void ReadCastAt(uint32 k, Player& p)
            {
                Other* read = k == kShieldSlamStep ? &m_slam : k == kHeroicStrikeStep ? &m_strike
                            : k == kRevengeStep ? &m_revenge : NULL;
                if (!read || !read->made)
                {
                    return;
                }
                read->atRead = Holds(&p, kBuff) == 1;
                read->hit = !HitAmounts(k, read->spell).empty();
                m_rec.Note("at the read of the cast of " + U(read->spell) + " Spell Block is " +
                           (read->atRead ? "on him" : "not on him") + ", its damage log " +
                           (read->hit ? "came" : "did not come"));
            }

            /// `spell` added to `others` when its cast left Spell Block on him.
            static void AddOther(std::string& others, uint32 spell, Other const& read)
            {
                if (read.atCast || read.atRead)
                {
                    others += (others.empty() ? "" : "+") + U(spell);
                }
            }

            /// The steps, in order: Shield Block, Shield Wall, Shield Slam, Heroic Strike, the Camel's dodged swing,
            /// Revenge, the end.
            enum : uint32
            {
                kShieldBlockStep, kShieldWallStep, kShieldSlamStep, kHeroicStrikeStep, kDodgeStep, kRevengeStep,
                kEndStep,
                kSteps
            };

            static constexpr uint32 kBlockSpell = 107;
            static constexpr uint32 kShieldBlock = 2565;
            static constexpr uint32 kShieldWall = 871;
            static constexpr uint32 kExcluded = 98836;          ///< Shield Wall's exclusion of the other disciplines
            static constexpr uint32 kShieldSlam = 23922;
            static constexpr uint32 kHeroicStrike = 78;
            static constexpr uint32 kRevenge = 6572;
            static constexpr uint32 kBuff = 97954;              ///< Spell Block: effect 0, -20% magic damage taken, 6 s
            static constexpr int64 kShieldBlockSeconds = 30;    ///< 60 s less Shield Mastery's 30 (84608 effect 0)
            static constexpr int64 kShieldWallSeconds = 120;    ///< 300 s less Shield Mastery's 180 (84608 effect 1)
            static constexpr uint32 kRage = 1000;               ///< full, in the engine's tenths
            static constexpr uint32 kCastMs = 2500;             ///< past the global cooldown, inside the defense state
            static constexpr uint32 kEndMs = 500;

            bool m_ran = false;
            bool m_shield = false;
            bool m_stance = false;
            bool m_canBlock = false;
            bool m_blockHeld = false;
            bool m_wallHeld = false;
            bool m_state = false;
            int64 m_blockCooldown = -1;
            int64 m_wallCooldown = -1;
            BuffRead m_buff;
            CamelSwing m_dodge;
            Other m_slam;
            Other m_strike;
            Other m_revenge;
        };
    }

    void RegisterWarriorShieldMasteryScenarios(Runner& r)
    {
        r.Register(new WarriorShieldMastery());
    }
}
