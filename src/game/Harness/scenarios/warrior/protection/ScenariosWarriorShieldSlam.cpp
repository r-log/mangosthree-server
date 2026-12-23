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
#include "spells/SpellModMgr.h"
#include "data/dbc/DBCStores.h"

#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorShieldSlam.cpp
 * @brief The scenario of Shield Slam (1966): its damage at two attack powers, the magic effect it dispels, Glyph of
 * Shield Slam, Cruelty's critical modifier, Battle Trance's free special attack, Toughness, and the primary tree's
 * spells a talent reset takes away.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Protection staging puts on him, as prints.py writes them from the client data
        /// (the same ranks and triggers as the shield talents' scenarios, 1956 to 1959): Incite rank 2 (50686) and its
        /// buff (86627), Toughness (12762), Shield Specialization's three ranks (12298, 12724, 12725) and their
        /// energizes (23602, 84994, 84993), Shield Mastery's three ranks (29598, 84607, 84608) and its buff (97954),
        /// Hold the Line's two ranks (84604, 84621) and their buffs (84619, 84620), Gag Order rank 2 (12958) and its
        /// silence (18498), Last Stand (12975), Concussion Blow (12809), Warbringer (57499), Improved Revenge rank 2
        /// (12799), Devastate (20243), Impending Victory rank 2 (80129) and its state (82368), Thunderstruck rank 2
        /// (80980) and its buff (87096), Vigilance (50720) and its 50725, Heavy Repercussions rank 2 (86896), Safeguard
        /// rank 2 (46949) and its 46947, Sword and Board rank 3 (46953) and its buff (50227), Shockwave (46968),
        /// Vengeance's buff (76691), and Heroic Strike (78); then what this scenario adds: the Glyph of Shield Slam
        /// (58375), Cruelty rank 2 (12852), Battle Trance rank 3 (85742) and the buff it casts (12964), and the magic
        /// buff on the Camel (Shadow Protection's aura, 79107). The primary tree's Shield Slam (23922), Sentinel
        /// (29144), Vengeance (93098), Critical Block (76857) and the Mastery passive (86479) come first, from
        /// ProtectionPrints.
        std::vector<SpellPrint> const& ShieldSlamPrints()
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
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58375: 26 fields, fnv f04adc3f
{ 58375, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2199023255552 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12852: 26 fields, fnv aa1478c8
{ 12852, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 6597103321088 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85742: 26 fields, fnv 8757486b
{ 85742, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12964 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12964: 26 fields, fnv 5fc04b5d
{ 12964, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 5782875239358677218 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 79107: 26 fields, fnv ee9ffcc1
{ 79107, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 143 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1966 `warrior-shield-slam`: a level 85 human warrior staged as a Protection warrior (ProtectionPath();
         * Shield Slam 23922, Sentinel 29144 and Vengeance 93098 are the primary tree's, taught with the first
         * talent), a one-hander (70229) and a shield (73446) in his hands, Defensive Stance (its passive 7376 takes 10%
         * off the damage he takes and adds nothing to the damage he does: the done factor is read and printed apart,
         * 1000), a Camel three yards ahead whose armor is set to 0 in each act that casts (NoArmor) and whose damage
         * taken is read from the log. He and the Camel are held in combat before each act, his rage is set in the act
         * and Shield Slam's cooldown (its own, its category 971 and the global cooldown) is taken off by ReadyAgain
         * before every cast. Every cast is a plain hit forced through the fixture's seam (a hit, no block, no crit).
         * Shield Slam never hits him, so Vengeance (WR28) is never on him: the attack power each read is made at is
         * printed.
         * Sword and Board's row (46953: class mask word 0 0x400, word 1 0x40) and its critical modifier (word 1 0x40)
         * do not take Shield Slam's mask (word 1 0x200): its roll needs no forcing here, and it is printed as a holder.
         * Nine steps of 2.2 s, each acting once:
         *  0. Shield Slam at the Camel, a magic buff (Shadow Protection's aura 79107, dispel type 1, put on by the
         *     Camel) on it first: the damage minus 0.6 of his attack power lies inside 1872 to 1968 (SpellScaling class
         *     1, coefficient 1.706, variance 0.05: 1920 at level 85, plus or minus 48; Spell.BonusCoefficient 0.6 is
         *     the attack power share), and the buff is gone after the hit (effect 0, dispel, misc 1, base points 1);
         *  1. 4000 more attack power added as an item's stat adds it, Shield Slam again: the same range;
         *  2. Glyph of Shield Slam (58375, +10% on the damage operation of Shield Slam's mask) put on him by call, he
         *     the caster, Shield Slam again: the damage over 1.10 minus 0.6 of his attack power lies inside the range,
         *     and the glyph's modifier turns 1000 into 1100 (read through his spell modifiers, 1000 again once the
         *     glyph is taken off). The master's SpellCast.cpp held a branch for this glyph that cast 58374 for a
         *     category 1209 that Shield Slam (971) never has: it never ran, and this step reads the same on both trees;
         *  3. Toughness (12762, aura 142 on armor, +10): the armor's base percent modifier (UNIT_MOD_ARMOR, BASE_PCT)
         *     reads 1100 thousandths with it and 1000 once it is taken off by call; Heroic Strike's critical modifier
         *     is read (Incite rank 2, 50686: +10 on word 0 0x40, which is Heroic Strike's 78), then Cruelty rank 2
         *     (12852) taught (TeachRank, listed in SpellsLearnedLater) and read in the next step;
         *  4. Cruelty's critical modifier on Shield Slam (op 7, +10, mask word 0 0x2000000 and word 1 0x600, which
         *     holds Shield Slam's 0x200) reads 10 (0 before it was taught); Heroic Strike's (word 0 0x40, outside that
         *     mask) reads what it read before, Incite's +10 in both, so Cruelty changes it by 0; Battle Trance rank 3
         *     (85742) taught;
         *  5. Shield Slam with Battle Trance's two proc answers forced to land (the hit asks one and the cast end
         *     another): the buff 12964 (one charge, -100% on the cost operation) is on him at the read;
         *  6. Heroic Strike (78, 30 rage), his rage set to 60 first, its proc answers armed to fail: the rage left is
         *     60, the buff having made the cast cost nothing (the Battle Trance scenario 1904 reads the same);
         *  7. the reset of his talents (Player::resetTalents, no cost): the three primary tree spells known before it
         *     (23922, 29144, 93098) and none after it;
         *  8. a read-only step.
         *
         * `shieldSlam`: `hits=<ok or off>/<ok or off>,dispel=<the buff held before>/<after>,glyph=<ok or
         * off>/<the modifier's 1000 with it>,cruelty=<Shield Slam's critical modifier>/<the change Cruelty makes to
         * Heroic Strike's>,trance=<12964 held>/<rage before>/<rage after the Heroic Strike>,armor=<thousandths with
         * Toughness>/<without it>,reset=<known before>/<after>`. OK at `hits=ok/ok,dispel=1/0,glyph=ok/1100,
         * cruelty=10/0,trance=1/600/600,armor=1100/1000,reset=3/0` on both trees (the rage in tenths: 60 rage).
         * Heroic Strike's own modifier is 10 before and after Cruelty (Incite rank 2's +10, the staging's, on word 0
         * 0x40): the line prints the change Cruelty makes to it, 0, never the 10 Incite holds. A hit is `ok` when it
         * was logged, was no critical and its amount over its factor minus 0.6 of the attack power read in its act
         * lies inside 1872 to 1968, less two for the truncations of the share and of the glyph's factor and plus one
         * for the share's float product.
         */
        class WarriorShieldSlam : public WarriorStrikeScenario
        {
        public:
            WarriorShieldSlam() : WarriorStrikeScenario("warrior-shield-slam", 1966, "shieldSlam") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ProtectionTalents(ProtectionPath());
            }

            // Heroic Strike (78) is a spell of his kit, cast in step 6
            std::vector<uint32> KitSpells() const override { return { kStrikeSpell }; }

            // the two ranks a step teaches by call (TeachRank), counted with the staged ones by the achievement plan
            std::vector<uint32> SpellsLearnedLater() const override { return { kCruelty, kBattleTrance }; }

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
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ShieldSlamPrints(); }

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
                    if (k == kTranceStep)
                    {
                        reads["trance"] = Holds(p, kTranceBuff);
                        m_rec.Note(std::string("Battle Trance's buff ") + (reads["trance"] ? "on him" : "not on him"));
                    }
                    return;
                }
                switch (k)
                {
                    case kFirstStep:
                        ActFirst(*p, *camel, reads);
                        break;
                    case kSecondStep:
                        AddAttackPower(*p, kAddedAttackPower);
                        Slam(*p, *camel, k, reads);
                        break;
                    case kGlyphStep:
                        ActGlyph(*p, *camel, reads);
                        break;
                    case kToughnessStep:
                        ActToughness(*p, reads);
                        break;
                    case kCrueltyStep:
                        ActCruelty(*p, reads);
                        break;
                    case kTranceStep:
                        ActTrance(*p, *camel, reads);
                        break;
                    case kFreeStep:
                        ActFree(*p, *camel, reads);
                        break;
                    case kResetStep:
                        ActReset(*p, reads);
                        break;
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
                auto read = [&st](uint32 k, char const* name) { return Kept(st, k, name); };
                bool const staged = m_shield && m_stance && read(kFirstStep, "known") == 1 &&
                                    read(kFirstStep, "buffBefore") == 1 && read(kFirstStep, "armorOff") == 1 &&
                                    read(kSecondStep, "armorOff") == 1 && read(kGlyphStep, "armorOff") == 1 &&
                                    read(kFirstStep, "factor") == 1000 && read(kToughnessStep, "toughness") == 1 &&
                                    read(kToughnessStep, "taught") == 1 && read(kCrueltyStep, "taught") == 1;
                bool const cast = read(kFirstStep, "cast") == int64(kShieldSlam) &&
                                  read(kSecondStep, "cast") == int64(kShieldSlam) &&
                                  read(kGlyphStep, "cast") == int64(kShieldSlam) &&
                                  read(kTranceStep, "cast") == int64(kShieldSlam) &&
                                  read(kFreeStep, "cast") == int64(kStrikeSpell);
                if (!staged || !cast)
                {
                    return std::string("INVALID(his staging ") + (staged ? "held" : "did not hold") + ", his casts " +
                           (cast ? "were made" : "were not all made") + "; the notes name each read)";
                }

                // Heroic Strike's critical modifier holds Incite's +10 before and after Cruelty is taught: the control
                // is the change Cruelty makes (both reads were made in acts the staging guard above found taught)
                int64 const strikeChange = read(kCrueltyStep, "strikeAfter") - read(kToughnessStep, "strikeBefore");
                SlamRead const first = ReadSlam(kFirstStep, double(m_attackPower[kFirstStep]), 1.0);
                SlamRead const second = ReadSlam(kSecondStep, double(m_attackPower[kSecondStep]), 1.0);
                SlamRead const glyph = ReadSlam(kGlyphStep, double(m_attackPower[kGlyphStep]), kGlyphFactor);
                std::string const hits = std::string("hits=") + Word(first) + "/" + Word(second);
                std::string const value =
                    hits + ",dispel=" + std::to_string(read(kFirstStep, "buffBefore")) + "/" +
                    std::to_string(read(kFirstStep, "buffAfter")) + ",glyph=" + Word(glyph) + "/" +
                    std::to_string(read(kGlyphStep, "modWith")) + ",cruelty=" +
                    std::to_string(read(kCrueltyStep, "cruelty")) + "/" + std::to_string(strikeChange) + ",trance=" +
                    std::to_string(read(kTranceStep, "trance")) + "/" + std::to_string(read(kFreeStep, "before")) +
                    "/" + std::to_string(read(kFreeStep, "after")) + ",armor=" +
                    std::to_string(read(kToughnessStep, "armorWith")) + "/" +
                    std::to_string(read(kToughnessStep, "armorWithout")) + ",reset=" +
                    std::to_string(read(kResetStep, "knownBefore")) + "/" +
                    std::to_string(read(kResetStep, "knownAfter"));
                bool const ok = Inside(first) && Inside(second) && Inside(glyph) &&
                                read(kFirstStep, "buffBefore") == 1 && read(kFirstStep, "buffAfter") == 0 &&
                                read(kGlyphStep, "modBefore") == 1000 && read(kGlyphStep, "modWith") == 1100 &&
                                read(kGlyphStep, "modAfter") == 1000 && read(kToughnessStep, "crueltyBefore") == 0 &&
                                read(kCrueltyStep, "cruelty") == 10 && strikeChange == 0 &&
                                read(kTranceStep, "trance") == 1 && read(kFreeStep, "before") == kFreeRage &&
                                read(kFreeStep, "after") == kFreeRage && read(kToughnessStep, "armorWith") == 1100 &&
                                read(kToughnessStep, "armorWithout") == 1000 && read(kResetStep, "resetRan") == 1 &&
                                read(kResetStep, "knownBefore") == 3 && read(kResetStep, "knownAfter") == 0;
                std::string const detail =
                    "Shield Slam deals its scaled 1872 to 1968 and 0.6 of his attack power (read at " +
                    std::to_string(read(kFirstStep, "ap")) + " and " + std::to_string(read(kSecondStep, "ap")) +
                    ") and dispels the magic buff of the Camel; Glyph of Shield Slam makes the damage operation 1.10; "
                    "Cruelty adds 10 to its critical chance and none to Heroic Strike's; a Shield Slam hit that gives "
                    "Battle Trance makes the next Heroic Strike free; Toughness is +10% of the armor from items; a "
                    "talent reset takes the primary tree's three spells away";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// What one Shield Slam's log read: its first damage log in its step's windows.
            struct SlamRead
            {
                bool logged = false;                ///< a damage log of Shield Slam came
                bool crit = false;                  ///< it was a critical (a forced plain hit makes none)
                bool inside = false;                ///< its scaled part lies inside the data's range
            };

            /// `ok` when the hit was logged, plain and inside the range; `off` for any other; the amounts are not
            /// printed (the scaled part is a draw between 1872 and 1968).
            static char const* Word(SlamRead const& read) { return Inside(read) ? "ok" : "off"; }

            static bool Inside(SlamRead const& read) { return read.logged && !read.crit && read.inside; }

            /// The log of Shield Slam in step k's windows: its amount over `factor` (the glyph's 1.10, else 1) minus
            /// 0.6 of the attack power `attackPower` it was cast at, against 1872 to 1968: the scaled effect's value
            /// (1.706 times the level 85 scaling, 1920, and the variance 0.05 half each way) is the part left. The
            /// share and the glyph's factor are truncated by the engine, so the lower bound is two lower and the
            /// float product of the share makes the upper one higher by one.
            SlamRead ReadSlam(uint32 k, double attackPower, double factor) const
            {
                SlamRead read;
                std::vector<std::string> const hits = HitAmounts(k, kShieldSlam);
                if (hits.empty())
                {
                    return read;
                }
                read.logged = true;
                read.crit = hits[0][hits[0].size() - 1] == 'c';
                double const excess = double(AmountOf(hits[0])) / factor - kAttackPowerShare * attackPower;
                read.inside = excess >= kRangeLow - kTruncation && excess <= kRangeHigh + kFloatSlack;
                return read;
            }

            /// The first Shield Slam: the magic buff put on the Camel (cast by it) first, held before and not after;
            /// the done factor of the stance read apart.
            void ActFirst(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                reads["known"] = p.HasSpell(kShieldSlam) ? 1 : 0;
                reads["factor"] = int64(std::llround(
                    1000.0 * p.Auras().GetTotalAuraMultiplierByMiscMask(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE,
                                                                  SPELL_SCHOOL_MASK_NORMAL)));
                PutAura(&camel, kMagicBuff, &camel);
                reads["buffBefore"] = Holds(&camel, kMagicBuff);
                Slam(p, camel, kFirstStep, reads);
                reads["buffAfter"] = Holds(&camel, kMagicBuff);
                m_rec.Note("the Camel's " + U(kMagicBuff) + " held before the hit: " +
                           std::to_string(reads["buffBefore"]) + ", after it: " + std::to_string(reads["buffAfter"]) +
                           "; the done factor of Defensive Stance " + std::to_string(reads["factor"]) +
                           " thousandths");
            }

            /// The Shield Slam with the glyph: his spell modifiers' answer for the damage operation before, with and
            /// after the glyph, the glyph put on him by call (he the caster) and taken off after the cast.
            void ActGlyph(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                reads["modBefore"] = Mod(p, kShieldSlam, SPELLMOD_DAMAGE, 1000);
                PutAura(&p, kGlyph, &p);
                reads["modWith"] = Mod(p, kShieldSlam, SPELLMOD_DAMAGE, 1000);
                Slam(p, camel, kGlyphStep, reads);
                p.Auras().RemoveAurasDueToSpell(kGlyph);
                reads["modAfter"] = Mod(p, kShieldSlam, SPELLMOD_DAMAGE, 1000);
                m_rec.Note("the damage modifier of Shield Slam for 1000: " + std::to_string(reads["modBefore"]) +
                           " before the glyph, " + std::to_string(reads["modWith"]) + " with it, " +
                           std::to_string(reads["modAfter"]) + " after it was taken off");
            }

            /// Toughness: the armor's base percent modifier with the talent and after it is taken off by call, then
            /// Cruelty rank 2 taught, its modifier on Shield Slam and Heroic Strike's (Incite's +10) read before.
            void ActToughness(Player& p, std::map<std::string, int64>& reads)
            {
                reads["toughness"] = Holds(&p, kToughness);
                reads["armorWith"] = ArmorPercent(p);
                int64 const armorStatWith = int64(p.GetArmor());
                p.Auras().RemoveAurasDueToSpell(kToughness);
                reads["armorWithout"] = ArmorPercent(p);
                int64 const armorStatWithout = int64(p.GetArmor());
                reads["crueltyBefore"] = ModFloat(p, kShieldSlam, SPELLMOD_CRITICAL_CHANCE, 0.0f);
                reads["strikeBefore"] = ModFloat(p, kStrikeSpell, SPELLMOD_CRITICAL_CHANCE, 0.0f);
                reads["taught"] = TeachRank(p, kCruelty) ? 1 : 0;
                m_rec.Note("his armor's base percent modifier " + std::to_string(reads["armorWith"]) +
                           " thousandths with Toughness (his armor " + std::to_string(armorStatWith) + "), " +
                           std::to_string(reads["armorWithout"]) + " without it (" + std::to_string(armorStatWithout) +
                           "); the critical modifier before Cruelty: Shield Slam's " +
                           std::to_string(reads["crueltyBefore"]) + ", Heroic Strike's " +
                           std::to_string(reads["strikeBefore"]) + " (Incite's); Cruelty " +
                           (reads["taught"] ? "taught" : "not taught"));
            }

            /// Cruelty's critical modifier on Shield Slam and on Heroic Strike (after it was taught: the change is
            /// the difference with the read before it); Battle Trance rank 3 taught.
            void ActCruelty(Player& p, std::map<std::string, int64>& reads)
            {
                reads["cruelty"] = ModFloat(p, kShieldSlam, SPELLMOD_CRITICAL_CHANCE, 0.0f);
                reads["strikeAfter"] = ModFloat(p, kStrikeSpell, SPELLMOD_CRITICAL_CHANCE, 0.0f);
                reads["taught"] = TeachRank(p, kBattleTrance) ? 1 : 0;
                m_rec.Note("Cruelty's critical modifier on Shield Slam " + std::to_string(reads["cruelty"]) +
                           ", Heroic Strike's after it " + std::to_string(reads["strikeAfter"]) + "; Battle Trance " +
                           (reads["taught"] ? "taught" : "not taught"));
            }

            /// The Shield Slam whose hit gives Battle Trance: both of its proc answers forced to land.
            void ActTrance(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                DropForcedProcs();
                ForceProc(p, kBattleTrance, true);
                ForceProc(p, kBattleTrance, true);
                Slam(p, camel, kTranceStep, reads);
                DropForcedProcs();
            }

            /// The Heroic Strike after it: his rage set to 60, the proc answers armed to fail, the rage before the cast
            /// and after it.
            void ActFree(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                HoldInCombat(p, camel);
                ReadyAgain(p, kStrikeSpell);
                SetRage(p, kFreeRage);
                reads["armorOff"] = NoArmor(camel) ? 1 : 0;
                ForceCleanHit(p);
                DropForcedProcs();
                ForceProc(p, kBattleTrance, false);
                ForceProc(p, kBattleTrance, false);
                reads["before"] = int64(p.GetPower(POWER_RAGE));
                reads["cast"] = int64(CastAsHandler(&p, kStrikeSpell, &camel, uint8(kFreeStep + 1)));
                p.Combat().AttackStop();
                reads["after"] = int64(p.GetPower(POWER_RAGE));
                DropForced();
                DropForcedProcs();
                m_rec.Note(std::string("his Heroic Strike with Battle Trance's buff ") +
                           (Holds(&p, kTranceBuff) ? "held" : "gone") + " after it: rage " +
                           std::to_string(reads["before"]) + " before the cast, " + std::to_string(reads["after"]) +
                           " after it");
            }

            /// The reset of his talents: the primary tree's three spells known before and after it.
            void ActReset(Player& p, std::map<std::string, int64>& reads)
            {
                reads["knownBefore"] = TreeSpellsKnown(p);
                reads["resetRan"] = p.resetTalents(true) ? 1 : 0;
                reads["knownAfter"] = TreeSpellsKnown(p);
                m_rec.Note("the primary tree's spells known before the reset " + std::to_string(reads["knownBefore"]) +
                           ", after it " + std::to_string(reads["knownAfter"]));
            }

            /// One Shield Slam at the Camel by call, in the act of step k: he and the Camel held in combat, the
            /// cooldown taken off, his rage set to the most, the Camel's armor off, a plain hit forced, the attack
            /// power read (printed, kept for the judge), the cast made as the cast handler makes it and his own attack
            /// stopped after it. Vengeance is not on him: nothing has hit him.
            void Slam(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                HoldInCombat(p, camel);
                ReadyAgain(p, kShieldSlam);
                SetRage(p, kFullRage);
                reads["armorOff"] = NoArmor(camel) ? 1 : 0;
                ForceCleanHit(p);
                m_attackPower[k] = p.GetTotalAttackPowerValue(BASE_ATTACK);
                reads["ap"] = AttackPowerOf(p);
                VengeanceState const vengeance = VengeanceRead(p);
                reads["cast"] = int64(CastAsHandler(&p, kShieldSlam, &camel, uint8(k + 1)));
                p.Combat().AttackStop();
                DropForced();
                m_rec.Note("his Shield Slam at the Camel in step " + U(k + 1) + ": attack power " +
                           std::to_string(reads["ap"]) + ", Vengeance " + (vengeance.held ? "held" : "not held") +
                           ", cast " + std::to_string(reads["cast"]) + ", rage left " +
                           std::to_string(int64(p.GetPower(POWER_RAGE))));
            }

            /// The primary tree's three spells known.
            static int64 TreeSpellsKnown(Player const& p)
            {
                int64 known = 0;
                for (uint32 spell : { kShieldSlam, kSentinel, kVengeance })
                {
                    known += p.HasSpell(spell) ? 1 : 0;
                }
                return known;
            }

            /// His armor's base percent modifier in thousandths (UNIT_MOD_ARMOR, BASE_PCT: Toughness is +10 on it).
            static int64 ArmorPercent(Player const& p)
            {
                return int64(std::llround(1000.0 * double(p.GetModifierValue(UNIT_MOD_ARMOR, BASE_PCT))));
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
                return int64(std::llround(value));
            }

            static constexpr uint32 kShieldSlam = 23922;
            static constexpr uint32 kSentinel = 29144;
            static constexpr uint32 kVengeance = 93098;
            static constexpr uint32 kStrikeSpell = 78;          ///< Heroic Strike
            static constexpr uint32 kGlyph = 58375;             ///< Glyph of Shield Slam: +10 on its damage operation
            static constexpr uint32 kCruelty = 12852;           ///< rank 2: +10 critical chance on Shield Slam
            static constexpr uint32 kToughness = 12762;         ///< aura 142 on armor, +10
            static constexpr uint32 kBattleTrance = 85742;      ///< rank 3: the proc of 12964
            static constexpr uint32 kTranceBuff = 12964;
            static constexpr uint32 kMagicBuff = 79107;         ///< Shadow Protection's aura, dispel type 1, helpful
            static constexpr int32 kAddedAttackPower = 4000;
            static constexpr double kAttackPowerShare = 0.6;    ///< Shield Slam's Spell.BonusCoefficient
            static constexpr double kRangeLow = 1872.0;         ///< 1920 less 48: 1.706 times the level 85 scaling
            static constexpr double kRangeHigh = 1968.0;        ///< 1920 plus 48 (variance 0.05, half each way)
            static constexpr double kTruncation = 2.0;          ///< the truncated share and glyph factor
            static constexpr double kFloatSlack = 1.0;          ///< the float product of the share
            static constexpr double kGlyphFactor = 1.10;        ///< 58375: ADD_PCT_MODIFIER, +10
            static constexpr uint32 kFullRage = 1000;
            static constexpr int64 kFreeRage = 600;             ///< 60 rage in tenths
            static constexpr uint32 kStepMs = 2200;
            static constexpr uint32 kFirstStep = 0;
            static constexpr uint32 kSecondStep = 1;
            static constexpr uint32 kGlyphStep = 2;
            static constexpr uint32 kToughnessStep = 3;
            static constexpr uint32 kCrueltyStep = 4;
            static constexpr uint32 kTranceStep = 5;
            static constexpr uint32 kFreeStep = 6;
            static constexpr uint32 kResetStep = 7;
            static constexpr uint32 kSteps = 9;

            bool m_shield = false;
            bool m_stance = false;
            float m_attackPower[kSteps] = { 0, 0, 0, 0, 0, 0, 0, 0, 0 };   ///< his attack power in each slam's act
        };
    }

    void RegisterWarriorShieldSlamScenarios(Runner& r)
    {
        r.Register(new WarriorShieldSlam());
    }
}
