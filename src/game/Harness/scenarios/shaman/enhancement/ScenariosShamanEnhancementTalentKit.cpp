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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "Opcodes.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/PlayerRegistry.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <iterator>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanEnhancementTalentKit.cpp
 * @brief The Enhancement talent kit (1748): the first two tiers of the Enhancement tree and Toughness as he holds them with
 * eighteen points in it, each judged against the client's numbers by the logs of his casts and swings, the modifiers and auras he
 * holds and the engine's own reckoning.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of what the talent kit casts, holds and triggers, as prints.py writes them from the client data: the
        /// seven staged talents (Focused Strikes rank 3 77538, Elemental Weapons rank 2 29079, Improved Shields rank 3 51881,
        /// Elemental Devastation rank 3 29180 with the aura it casts 29178, Flurry rank 3 16282 with 16278, Ancestral Swiftness rank 2
        /// 16287, Totemic Reach rank 2 86936), Toughness rank 3 (16307, learned by call), Lightning Bolt (403), Lightning Shield (324)
        /// with its orb (26364), Earth Shield (974) with its heal (379), Flametongue Weapon (8024) with its equip spell (10400) and
        /// its hit (10444), Windfury Weapon (8232) with its passive (33757) and its two attacks (25504, 33750), Unleash Elements
        /// (73680) with the two unleashes its imbues cast (73681 Unleash Wind, 73683 Unleash Flame), Strength of Earth Totem (8075)
        /// with its aura (8076), Earth Shock (8042), Ghost Wolf (2645) with its speed floor (67116), Primal Strike (73899), Stormstrike
        /// (17364) with its two hits (32175, 32176) and Earthbind (3600), the snare Toughness shortens.
        std::vector<SpellPrint> const& TalentKitPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 77538: 26 fields, fnv 51c139af
                { 77538, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 135168 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 29079: 72 fields, fnv f5d91502
                { 29079, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 4503599629467648 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags2", 100925440 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 40 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 8388608 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 51881: 49 fields, fnv 8a248063
                { 51881, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1024 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags", 4535485464576 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 29180: 26 fields, fnv f21deab8
                { 29180, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1073741824 }, { "eff0.EffectTriggerSpell", 29178 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 29178: 26 fields, fnv fc0a46b9
                { 29178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 52 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1073741824 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 16282: 26 fields, fnv 74657796
                { 16282, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 16278 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 16278: 26 fields, fnv 58aadc13
                { 16278, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 319 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 16287: 49 fields, fnv 96b9b17a
                { 16287, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -2000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 2048 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 86936: 49 fields, fnv 57374f74
                { 86936, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.EffectSpellClassMask.Flags", 9008304236118020 }, { "eff0.EffectSpellClassMask.Flags2", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 1073741824 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 16307: 49 fields, fnv d1fa3230
                { 16307, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 232 }, { "eff1.EffectBasePoints", -30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 403: 26 fields, fnv f4bb39fb
                { 403, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1060554932 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 324: 26 fields, fnv 93c3c97a
                { 324, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 26364 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 26364: 26 fields, fnv f29e2e12
                { 26364, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 974: 49 fields, fnv cc4e5d79
                { 974, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 149 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.EffectMiscValue_1", 15 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 379: 26 fields, fnv 9f4b84ba
                { 379, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8024: 49 fields, fnv 16c92a72
                { 8024, { { "eff0.present", 1 }, { "eff0.Effect", 54 }, { "eff0.EffectBasePoints", 1800 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 10400: 72 fields, fnv 808ec768
                { 10400, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 326 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1100480512 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 57 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 10444: 26 fields, fnv 3284c579
                { 10444, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8232: 49 fields, fnv 9a9efdaf
                { 8232, { { "eff0.present", 1 }, { "eff0.Effect", 54 }, { "eff0.EffectBasePoints", 1800 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 283 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 46 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 33757: 26 fields, fnv 2441ab93
                { 33757, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 46 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1088841318 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 25504: 26 fields, fnv 7bac6bf5
                { 25504, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 33750: 26 fields, fnv 7bac6bf5
                { 33750, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 73680: 26 fields, fnv ece5df3e
                { 73680, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 73681: 72 fields, fnv 692dddba
                { 73681, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 319 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 175 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 73683: 72 fields, fnv 181fa482
                { 73683, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 457 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 85 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1143492361322496 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 268435456 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 8075: 26 fields, fnv edca673d
                { 8075, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5874 }, { "eff0.EffectMiscValue_1", 81 }, { "eff0.ImplicitTarget_0", 41 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8076: 49 fields, fnv 4f1c8918
                { 8076, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 29 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectRadiusIndex_0", 23 }, { "eff1.EffectRadiusIndex_1", 23 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 8042: 49 fields, fnv f993f465
                { 8042, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 342 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 8 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 16 }, { "eff1.EffectBonusCoefficient", 1053139403 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 3 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 2645: 49 fields, fnv 75c06644
                { 2645, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAmplitude", 1065353216 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 67116: 26 fields, fnv af65552c
                { 67116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 305 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 73899: 26 fields, fnv 2194ba6e
                { 73899, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 17364: 72 fields, fnv 1dd9e448
                { 17364, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 308 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1049603 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 32175 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 32176 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 32175: 26 fields, fnv b4df0a15
                { 32175, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 225 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 32176: 26 fields, fnv b4df0a15
                { 32176, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 225 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 3600: 26 fields, fnv 77354e88
                { 3600, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /// The ends of the scaled effect `eff` of `spell` at his level before any modifier: the table's value at his level (cut by the
        /// spell's cast-time and nerf rules), the integer of the coefficient times it, and the spread; `known` is false for an effect
        /// that is not a scaled one.
        struct ScaledBand
        {
            bool known = false;
            int64 low = 0;
            int64 high = 0;
        };

        ScaledBand ScaledOf(Player& p, uint32 spell, SpellEffectIndex eff)
        {
            ScaledBand band;
            SpellEntry const* info = sSpellStore.LookupEntry(spell);
            SpellScalingEntry const* scaling = info ? info->GetSpellScaling() : NULL;
            if (!scaling || !scaling->IsScalableEffect(eff))
            {
                return band;
            }
            uint32 const level = p.getLevel();
            uint32 const row = int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : scaling->Class - 1;
            GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(row * GT_MAX_LEVEL + level - 1);
            if (!gt)
            {
                return band;
            }
            float const scale = ScaleAtLevel(gt->value, int32(scaling->CastTimeMin), int32(scaling->CastTimeMax), int32(scaling->CastTimeMaxLevel),
                                             scaling->NerfFactor, int32(scaling->NerfMaxLevel), int32(level));
            ScaledEnds const ends = ScaledEndsOf(scaling->Coefficient[eff], scaling->Variance[eff], scale);
            band.low = ends.low;
            band.high = ends.high;
            band.known = true;
            return band;
        }

        /// The value `base` becomes under the modifiers he holds of the operation `op` for `spell`.
        int64 ModOf(Player& p, uint32 spell, SpellModOp op, float base)
        {
            float value = base;
            if (SpellModMgr* mods = p.GetSpellMods())
            {
                mods->ApplySpellMod(spell, op, value);
            }
            return int64(std::lround(value));
        }

        /// What the engine's done-damage path makes of 100000 more damage of a spell than of none: 100000 times the damage-done
        /// percent that reaches it (the spell power term cancels in the difference). Probed on a spell of another class, so that no
        /// talent of his modifies it.
        int64 DonePercentProbe(Player& p, Unit& target, uint32 spell)
        {
            SpellEntry const* info = sSpellStore.LookupEntry(spell);
            if (!info)
            {
                return -1;
            }
            int64 const big = int64(p.Combat().SpellDamageBonusDone(&target, info, 100000, SPELL_DIRECT_DAMAGE));
            int64 const none = int64(p.Combat().SpellDamageBonusDone(&target, info, 0, SPELL_DIRECT_DAMAGE));
            return big - none;
        }

        /**
         * S1748 `shaman-enhancement-talent-kit`: the Enhancement stage (a level 85 dwarf shaman at 3000 spell power, the crit aura at
         * -100, a hit rating and an expertise rating that keep his melee from missing) with seven talents taught in the order the
         * client's tiers allow: Focused Strikes rank 3 (5560, first, so the tree is his primary one: it teaches the mastery 77223 and
         * the primary spells 60103, 30814, 86629 and 51522), Elemental Weapons rank 2 (611), Improved Shields rank 3 (607), Elemental
         * Devastation rank 3 (11216), Flurry rank 3 (602), Ancestral Swiftness rank 2 (605) and Totemic Reach rank 2 (11432): eighteen
         * points, five a tier asked of the tree by Player::LearnTalent (PlayerTalent.cpp:164) for the tier above. Toughness (615) is
         * learned by call in its key, Stormstrike and Primal Strike, Earth Shock and the rest of his spells are learnt as spells. His
         * off hand holds a mace (the shield of his start outfit goes), the Camel stands 3 yards ahead, a friend of his group 46 yards on
         * his side and a second one 58 yards (a player is never moved by a teleport: the pair stands where the totem's reach is judged; the totem
         * itself stands 3.0 yards from him on the side away from them, so their distances from the totem are read and printed).
         * He is in combat from the first step (the Camel strikes back at nothing: it has no AI and never leaves it), so no step's cast
         * changes his combat state; every cast and swing is an act, made with his mana full, at the start of a step, and is read in the
         * logs of its step's windows or in the act of the step after. Each act's cast is made as the cast handler makes it. The steps:
         *  stage; imbue (Flametongue Weapon on the main hand, Windfury Weapon on the off hand); Unleash Elements; the unleash read;
         *  three Primal Strikes and three Stormstrikes under Focused Strikes and a Primal Strike in the next step with no cooldown taken
         *  off him (refused); Focused Strikes taken off him; the same six; Focused Strikes put on again; Earth Shock; Lightning Shield and
         *  three swings of the Camel at him; Earth Shield on himself and three swings; a certain Lightning Bolt crit and its read; a
         *  certain Stormstrike crit, then his swings at the Camel until one charge of Flurry is gone; Ghost Wolf and its read; Strength
         *  of Earth Totem and its read; Toughness learned and the snare Earthbind cast at him; the snare read; Windfury Weapon on the
         *  main hand and sixty swings at the Camel with its armor taken to 0; the end.
         *
         * Eleven keys (`enhancementTalentKit=<ok|off>,keys=<n>/11,off=<the keys that failed joined by +, or ->`; OK when all hold):
         *  weapons: Flametongue Weapon's passive 10400 reads 7 on its effect 1 (5 with Elemental Weapons' 40 on effect 2: 29079's
         *    first effect), Unleash Elements leaves Unleash Wind (73681) on him with 60 on its haste (40 and the 50 percent of 29079's
         *    second effect) and his off hand's swing time reads 1900 / 1.60 within a millisecond, the main hand's too (the field the haste scales: GetAttackTime divides it back);
         *  strikes: the damage modifier reads 1450 of 1000 on the main-hand hit of Stormstrike (32175) and on Primal Strike (29079's
         *    neighbour 77538: +45 on the third class mask word 0x21000), and the mean of the non-crit hits of each under the talent over the
         *    mean of the same hits with the talent taken off him lies in 1.42 to 1.48 (1.45: attack power 2000 added, so that the weapon's
         *    roll weighs under 2 percent of a hit);
         *  shields: Lightning Shield's orb (26364) lies in the band the client gives, the scaled base and the spell power term through
         *    the damage-done percent and Improved Shields' 15 on the damage operation (51881's first effect: 1150 of 1000);
         *  earthShield: Earth Shield's heal (379) on himself equals the engine's done-healing reckoning of the scaled points 1416 raised
         *    by Improved Shields' 15 to 1628 (51881's second effect: operation 3, the points of 974's effect 0, its class mask names 974)
         *    plus 0.1949 of his Nature healing power (not raised: the talent names the points, as every first-effect modifier does), and
         *    the base is seen above 1416;
         *  devastation: a certain Lightning Bolt crit raises his melee crit field by 9 (29178: amount 9, ten seconds);
         *  flurry: a certain Stormstrike crit leaves 16278 at three charges (30 haste), one swing of his takes one;
         *  swiftness: Ghost Wolf's casting time reads 0 (16287: -2000 on 2645) and it goes off as an instant cast, his run speed is
         *    7.0 x 1.15 = 8.05 out of the form and 7.0 x 1.30 = 9.1 in it (the maximum rule);
         *  reach: Strength of Earth's radius reads 52 (40 and Totemic Reach's 30 percent), the friend 46 yards from him holds its aura
         *    and the one 58 yards from him does not (their distances from the totem: the near one inside 52 and beyond the untalented 40);
         *  toughness: his Stamina rises by 10 percent when rank 3 (16307: 10) is learned, and Earthbind (3600, 5000 ms, mechanic 11)
         *    cast at him by the Camel lasts 3500 ms (the aura's -30 on the mechanic; the Camel is made hostile, faction 14, for the casts alone: Earthbind's
         *    area fill keeps the units its caster is hostile to);
         *  stormstrike: 17364 at the Camel leaves its aura (308, +25 on his crit against it, 15 000 ms) on it, both hits are logged
         *    (32175 and 32176), Primal Strike in the next step is refused as NOT_READY (the shared category 1254, 8 s), the cost is 8
         *    percent of his base mana paid in full (the engine's, the client's rule and the fall of mana in the act agree: Stormstrike
         *    is outside Mental Quickness's mask) and Earth Shock, which is inside it, costs 0.25 of its 18 percent (30814's third
         *    effect: -75); Primal Wisdom (51522) is taken off him around those casts, since a strike's hit gives 5 percent of his base mana
         *    back inside the act and would shrink the fall. The brief's Lightning Shield has no cost in the client's data (324 holds none), so Earth Shock stands for it;
         *  windfury: one Windfury Attack (25504) hit of a non-crit swing deals at least the bonus of Windfury Weapon's 4430 attack power
         *    raised by 40 percent (6202 over 14 times his 1.9 s swing: Elemental Weapons' third effect, +40 on the damage of 25504):
         *    841, with the part the Camel blocked added back to each hit (the log's blocked amount), where the same hit without the talent is at most 601 and his weapon's own part (his attack power taken back to its stage
         *    value first, so that a hit without the talent could not reach the wanted one).
         */
        class ShamanEnhancementTalentKit : public EnhancementProofScenario
        {
        public:
            ShamanEnhancementTalentKit() : EnhancementProofScenario("shaman-enhancement-talent-kit", 1748, "enhancementTalentKit") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kFocusedStrikesTalent, 2 }, { kElementalWeaponsTalent, 1 }, { kImprovedShieldsTalent, 2 }, { kDevastationTalent, 2 },
                         { kFlurryTalent, 2 }, { kSwiftnessTalent, 1 }, { kReachTalent, 1 } };
            }

            std::vector<uint32> Spells() const override
            {
                return { kLightningBolt, kLightningShield, kEarthShield, kFlametongueWeapon, kWindfuryWeapon, kUnleashElements, kGhostWolf,
                         kStrengthOfEarthSpell, kPrimalStrike, kStormstrike, kEarthShock };
            }

            std::vector<uint32> SpellsLearnedLater() const override { return { kToughnessRankThree }; }

            bool TakesDamage() const override { return true; }
            bool Heals() const override { return true; }
            float TargetDistance() const override { return 3.0f; }

            /// The stage's crit aura and ratings, the two friends (46 and 58 yards from him), and 2000 attack power added as an item's stat
            /// adds it, so that a weapon's roll weighs little beside it.
            void AfterStage(Player& p) override
            {
                EnhancementProofScenario::AfterStage(p);
                m_staged = StageFriend(p, kNearYards);
                m_farGuid = ObjectGuid();
                if (m_staged)
                {
                    float const y = P0.y + kFarYards;
                    Player* farFriend = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_MAGE);
                    if (farFriend)
                    {
                        m_farGuid = farFriend->GetObjectGuid();
                        farFriend->SetLevel(kFriendLevel);
                        farFriend->InitStatsForLevel(true);
                        farFriend->SetGroup(m_group.get(), 0);
                    }
                }
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, float(kAttackPower), true);
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER_RANGED, TOTAL_VALUE, float(kAttackPower), true);
                m_rec.Note("his attack power " + std::to_string(int64(p.GetTotalAttackPowerValue(BASE_ATTACK))) + " with " + U(uint32(kAttackPower)) + " added; the friends " +
                           (m_staged ? "staged" : "NOT staged") + ", the far one " + (m_farGuid ? "staged" : "NOT staged"));
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EnhancementPrintsFor({});
                prints.insert(prints.end(), TalentKitPrints().begin(), TalentKitPrints().end());
                return prints;
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(MsOf(k)));
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k == kEnd)
                    {
                        if (Player* farFriend = Far())
                        {
                            farFriend->SetGroup(NULL);
                        }
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                camel->SetHealth(camel->GetMaxHealth());
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                switch (k)
                {
                    case kStage:
                        StageAct(*p, *camel, reads);
                        break;
                    case kImbue:
                        ImbueAct(*p, reads);
                        break;
                    case kUnleash:
                        PutPrecision(*p);
                        reads["cast"] = int64(CastAsHandler(p, kUnleashElements, camel, uint8(k + 1)));
                        m_rec.Note("Unleash Elements cast at the Camel: cast " + std::to_string(reads["cast"]));
                        break;
                    case kUnleashRead:
                        UnleashRead(*p, reads);
                        break;
                    case kFsOff:
                        p->Auras().RemoveAurasDueToSpell(kFocusedStrikesRankThree);
                        reads["held"] = Holds(p, kFocusedStrikesRankThree);
                        reads["mod"] = ModOf(*p, kStormstrikeMainHit, SPELLMOD_DAMAGE, 1000.0f);
                        m_rec.Note("Focused Strikes taken off him: " + std::string(reads["held"] ? "still held" : "not held") + ", the damage modifier of Stormstrike's hit reads " + std::to_string(reads["mod"]));
                        break;
                    case kFsOn:
                        PutAura(p, kFocusedStrikesRankThree, p);
                        reads["held"] = Holds(p, kFocusedStrikesRankThree);
                        reads["mod"] = ModOf(*p, kStormstrikeMainHit, SPELLMOD_DAMAGE, 1000.0f);
                        m_rec.Note("Focused Strikes put on him again: " + std::string(reads["held"] ? "held" : "not held") + ", the damage modifier reads " + std::to_string(reads["mod"]));
                        break;
                    case kRefuse:
                        StrikeAct(*p, *camel, k, kPrimalStrike, false, reads);
                        break;
                    case kShock:
                        ShockAct(*p, *camel, k, reads);
                        break;
                    case kShield:
                        ShieldAct(*p, *camel, reads);
                        break;
                    case kEarth:
                        EarthAct(*p, *camel, reads);
                        break;
                    case kBolt:
                        BoltAct(*p, *camel, k, reads);
                        break;
                    case kBoltRead:
                        BoltRead(*p, reads);
                        break;
                    case kFlurryCast:
                        FlurryCast(*p, *camel, k, reads);
                        break;
                    case kFlurryRead:
                        FlurryRead(*p, *camel, reads);
                        break;
                    case kWolf:
                        WolfAct(*p, k, reads);
                        break;
                    case kWolfRead:
                        WolfRead(*p, reads);
                        break;
                    case kTotem:
                        TotemAct(*p, reads);
                        break;
                    case kTotemRead:
                        TotemRead(*p, reads);
                        break;
                    case kTough:
                        ToughAct(*p, *camel, reads);
                        break;
                    case kToughRead:
                        ToughRead(*p, reads);
                        break;
                    case kWind:
                        WindAct(*p, *camel, reads);
                        break;
                    default:
                        if ((k >= kPsFs0 && k < kPsFs0 + 3) || (k >= kPsPlain0 && k < kPsPlain0 + 3))
                        {
                            StrikeAct(*p, *camel, k, kPrimalStrike, true, reads);
                        }
                        else if ((k >= kSsFs0 && k < kSsFs0 + 3) || (k >= kSsPlain0 && k < kSsPlain0 + 3))
                        {
                            StrikeAct(*p, *camel, k, kStormstrike, true, reads);
                        }
                        else if ((k >= kOrb0 && k < kOrb0 + 3) || (k >= kHeal0 && k < kHeal0 + 3))
                        {
                            SwingAtHim(*p, *camel, k, reads);
                        }
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, kStage, "ok") != 1)
                {
                    return "BUG(staging: the steps did not all run, or his seven talents, the tree's spells, the two weapons, the friends, the Camel or his combat were not staged as wanted)";
                }
                std::vector<std::pair<std::string, bool> > keys;
                std::string detail;
                keys.push_back(std::make_pair("weapons", WeaponsKey(st, detail)));
                keys.push_back(std::make_pair("strikes", StrikesKey(st, detail)));
                keys.push_back(std::make_pair("shields", ShieldsKey(st, detail)));
                keys.push_back(std::make_pair("earthShield", EarthShieldKey(st, detail)));
                keys.push_back(std::make_pair("devastation", DevastationKey(st, detail)));
                keys.push_back(std::make_pair("flurry", FlurryKey(st, detail)));
                keys.push_back(std::make_pair("swiftness", SwiftnessKey(st, detail)));
                keys.push_back(std::make_pair("reach", ReachKey(st, detail)));
                keys.push_back(std::make_pair("toughness", ToughnessKey(st, detail)));
                keys.push_back(std::make_pair("stormstrike", StormstrikeKey(st, detail)));
                keys.push_back(std::make_pair("windfury", WindfuryKey(st, detail)));
                return KitLine("enhancementTalentKit", keys, detail);
            }

        private:
            static constexpr uint32 kElementalWeaponsTalent = 611;
            static constexpr uint32 kImprovedShieldsTalent = 607;
            static constexpr uint32 kDevastationTalent = 11216;
            static constexpr uint32 kFlurryTalent = 602;
            static constexpr uint32 kSwiftnessTalent = 605;
            static constexpr uint32 kReachTalent = 11432;
            static constexpr uint32 kToughnessTalent = 615;
            static constexpr uint32 kFocusedStrikesRankThree = 77538;
            static constexpr uint32 kElementalWeaponsRankTwo = 29079;
            static constexpr uint32 kImprovedShieldsRankThree = 51881;
            static constexpr uint32 kDevastationRankThree = 29180;
            static constexpr uint32 kDevastationAura = 29178;           ///< the melee crit aura its proc casts, the amount 9 on its effect 0
            static constexpr uint32 kFlurryRankThree = 16282;
            static constexpr uint32 kFlurryAura = 16278;                ///< 30 haste, three charges, 15 s, one charge for each of his swings
            static constexpr uint32 kSwiftnessRankTwo = 16287;
            static constexpr uint32 kReachRankTwo = 86936;
            static constexpr uint32 kToughnessRankThree = 16307;
            static constexpr uint32 kLightningBolt = 403;
            static constexpr uint32 kEarthShield = 974;
            static constexpr uint32 kEarthShieldHeal = 379;
            static constexpr uint32 kEarthShock = 8042;
            static constexpr uint32 kFlametongueWeapon = 8024;
            static constexpr uint32 kFlametonguePassive = 10400;
            static constexpr uint32 kWindfuryWeapon = 8232;
            static constexpr uint32 kWindfuryAttack = 25504;
            static constexpr uint32 kUnleashElements = 73680;
            static constexpr uint32 kUnleashWind = 73681;
            static constexpr uint32 kUnleashFlame = 73683;
            static constexpr uint32 kGhostWolf = 2645;
            static constexpr uint32 kGhostWolfFloor = 67116;
            static constexpr uint32 kStrengthOfEarthSpell = 8075;
            static constexpr uint32 kStrengthOfEarthAura = 8076;
            static constexpr uint32 kEarthbind = 3600;
            static constexpr uint32 kPrimalWisdomPassive = 51522;      ///< the stage's holder: its 5 percent energize (63375) lands inside a strike's act
            static constexpr uint32 kHostileFaction = 14;               ///< Monster: hostile to players, for Earthbind's area fill
            static constexpr uint32 kWrath = 5176;                      ///< a Nature spell of the druid, a probe of the done percent
            static constexpr int32 kAttackPower = 2000;
            static constexpr float kNearYards = 46.0f;
            static constexpr float kFarYards = 58.0f;
            static constexpr int64 kFlametongueEnchantment = 5;
            static constexpr int64 kWindfuryEnchantment = 283;

            /// The steps, in order.
            enum : uint32
            {
                kStage = 0,
                kImbue,
                kUnleash,
                kUnleashRead,
                kPsFs0,                         ///< three Primal Strikes under Focused Strikes
                kSsFs0 = kPsFs0 + 3,            ///< three Stormstrikes under it
                kRefuse = kSsFs0 + 3,           ///< a Primal Strike with no cooldown taken off him
                kFsOff,
                kPsPlain0,                      ///< three Primal Strikes without it
                kSsPlain0 = kPsPlain0 + 3,
                kFsOn = kSsPlain0 + 3,
                kShock,
                kShield,
                kOrb0,                          ///< three swings of the Camel at him under Lightning Shield
                kEarth = kOrb0 + 3,
                kHeal0,                         ///< three swings under Earth Shield
                kBolt = kHeal0 + 3,
                kBoltRead,
                kFlurryCast,
                kFlurryRead,
                kWolf,
                kWolfRead,
                kTotem,
                kTotemRead,
                kTough,
                kToughRead,
                kWind,
                kEnd,
                kSteps
            };

            /// How long each step lasts: the time its act needs to be read, a bolt's 2.5 s cast and flight, the totem's aura update, the
            /// snare's own, a swing's 3 s proc cooldown, the sixty swings' logs.
            static uint32 MsOf(uint32 k)
            {
                switch (k)
                {
                    case kStage:
                    case kImbue:
                    case kUnleashRead:
                    case kFsOn:
                    case kShield:
                    case kEarth:
                    case kBoltRead:
                    case kTotemRead:
                    case kTough:
                    case kEnd:
                        return 1500;
                    case kFsOff:
                        return 1000;
                    case kBolt:
                        return 3600;
                    case kTotem:
                        return 3500;
                    case kWind:
                        return 4000;
                    default:
                        break;
                }
                if ((k >= kOrb0 && k < kOrb0 + 3) || (k >= kHeal0 && k < kHeal0 + 3))
                {
                    return 3300;
                }
                return 2500;
            }

            ObjectGuid m_farGuid;
            bool m_staged = false;

            Player* Far() const { return m_farGuid ? sPlayerRegistry.Find(m_farGuid) : NULL; }

            /// 1 when `p` holds `spell` known, as a spell.
            static int64 Knows(Player const& p, uint32 spell) { return p.HasSpell(spell) ? 1 : 0; }

            /// The total of one log: damage with what was absorbed and resisted.
            static int64 TotalOf(HitLog const& hit)
            {
                return int64(hit.damage) + int64(hit.absorbed) + int64(hit.resisted);
            }

            /// His melee crit made certain (`on`) or taken off again, by the base modifier the crit auras of the engine write
            /// (CRIT_PERCENTAGE of both hands): 100 percent on top of what he has.
            static void MeleeCrit(Player& p, bool on)
            {
                p.HandleBaseModValue(CRIT_PERCENTAGE, FLAT_MOD, 100.0f, on);
                p.HandleBaseModValue(OFFHAND_CRIT_PERCENTAGE, FLAT_MOD, 100.0f, on);
            }

            /// What the stage holds: the seven talents, the tree's spells, both weapons, the friends and the Camel, his combat begun.
            void StageAct(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                Item* main = MainHandWeapon(p);
                uint32 shield = 0;
                Item* off = OffHandWeapon(p, shield);
                PutPrecision(p);
                p.Combat().DealDamage(&camel, 1, NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                camel.SetHealth(camel.GetMaxHealth());
                reads["weapons"] = main && off ? 1 : 0;
                reads["mainDelay"] = main ? int64(main->GetProto()->Delay) : 0;
                reads["offDelay"] = off ? int64(off->GetProto()->Delay) : 0;
                reads["combat"] = p.IsInCombat() ? 1 : 0;
                reads["talents"] = Holds(&p, kFocusedStrikesRankThree) + Holds(&p, kElementalWeaponsRankTwo) + Holds(&p, kImprovedShieldsRankThree) + Holds(&p, kDevastationRankThree) +
                                   Holds(&p, kFlurryRankThree) + Holds(&p, kSwiftnessRankTwo) + Holds(&p, kReachRankTwo);
                reads["tree"] = Knows(p, 77223) + Knows(p, kLavaLash) + Knows(p, kStormstrike) + Knows(p, kPrimalStrike);
                reads["toughnessOff"] = p.HasSpell(kToughnessRankThree) || Holds(&p, kToughnessRankThree) ? 0 : 1;
                reads["yards"] = int64(std::lround(p.Where().DistanceTo(camel.Where()) * 100.0f));
                Player* nearFriend = Friend();
                Player* farFriend = Far();
                reads["near"] = nearFriend ? int64(std::lround(p.Where().DistanceTo(nearFriend->Where()))) : -1;
                reads["far"] = farFriend ? int64(std::lround(p.Where().DistanceTo(farFriend->Where()))) : -1;
                reads["nearZ"] = nearFriend ? int64(std::lround(nearFriend->Where().Z() * 100.0f)) : 0;
                reads["farZ"] = farFriend ? int64(std::lround(farFriend->Where().Z() * 100.0f)) : 0;
                reads["standZ"] = int64(std::lround(p.Where().Z() * 100.0f));
                reads["grouped"] = nearFriend && farFriend && nearFriend->GetGroup() == p.GetGroup() && farFriend->GetGroup() == p.GetGroup() ? 1 : 0;
                reads["ok"] = reads["weapons"] == 1 && reads["mainDelay"] == 1900 && reads["offDelay"] == 1900 && reads["combat"] == 1 && reads["talents"] == 7 && reads["tree"] == 4 &&
                              reads["toughnessOff"] == 1 && reads["grouped"] == 1 && reads["near"] >= 45 && reads["near"] <= 47 && reads["far"] >= 57 && reads["far"] <= 59 && m_staged ? 1 : 0;
                reads["ew0"] = AmountOf(&p, kElementalWeaponsRankTwo, EFFECT_INDEX_0);
                reads["ew1"] = AmountOf(&p, kElementalWeaponsRankTwo, EFFECT_INDEX_1);
                reads["ew2"] = AmountOf(&p, kElementalWeaponsRankTwo, EFFECT_INDEX_2);
                reads["fs"] = AmountOf(&p, kFocusedStrikesRankThree, EFFECT_INDEX_0);
                reads["modSs"] = ModOf(p, kStormstrikeMainHit, SPELLMOD_DAMAGE, 1000.0f);
                reads["modPs"] = ModOf(p, kPrimalStrike, SPELLMOD_DAMAGE, 1000.0f);
                reads["modOrb"] = ModOf(p, kLightningShieldOrb, SPELLMOD_DAMAGE, 1000.0f);
                reads["modWf"] = ModOf(p, kWindfuryAttack, SPELLMOD_DAMAGE, 1000.0f);
                reads["is0"] = AmountOf(&p, kImprovedShieldsRankThree, EFFECT_INDEX_0);
                reads["is1"] = AmountOf(&p, kImprovedShieldsRankThree, EFFECT_INDEX_1);
                reads["ed"] = AmountOf(&p, kDevastationRankThree, EFFECT_INDEX_0);
                reads["swift0"] = AmountOf(&p, kSwiftnessRankTwo, EFFECT_INDEX_0);
                reads["swift1"] = AmountOf(&p, kSwiftnessRankTwo, EFFECT_INDEX_1);
                reads["reach0"] = AmountOf(&p, kReachRankTwo, EFFECT_INDEX_0);
                reads["reach1"] = AmountOf(&p, kReachRankTwo, EFFECT_INDEX_1);
                reads["timeWolf"] = ModOf(p, kGhostWolf, SPELLMOD_CASTING_TIME, 2000.0f);
                reads["radius"] = ModOf(p, kStrengthOfEarthAura, SPELLMOD_RADIUS, 40.0f);
                m_rec.Note("his main hand " + std::to_string(reads["mainDelay"]) + " ms, his off hand " + std::to_string(reads["offDelay"]) + " ms; the seven talents held " +
                           std::to_string(reads["talents"]) + ", the tree's four spells " + std::to_string(reads["tree"]) + "; the Camel " + std::to_string(reads["yards"]) +
                           " hundredths of a yard away, the friends " + std::to_string(reads["near"]) + " and " + std::to_string(reads["far"]) + " yards (heights " + std::to_string(reads["nearZ"]) + " and " +
                           std::to_string(reads["farZ"]) + " hundredths against his " + std::to_string(reads["standZ"]) + "); he is " +
                           (reads["combat"] ? "in" : "not in") + " combat");
                m_rec.Note("Elemental Weapons " + std::to_string(reads["ew0"]) + "/" + std::to_string(reads["ew1"]) + "/" + std::to_string(reads["ew2"]) + ", Focused Strikes " + std::to_string(reads["fs"]) +
                           ", Improved Shields " + std::to_string(reads["is0"]) + "/" + std::to_string(reads["is1"]) + ", Elemental Devastation " + std::to_string(reads["ed"]) +
                           ", Ancestral Swiftness " + std::to_string(reads["swift0"]) + "/" + std::to_string(reads["swift1"]) + ", Totemic Reach " + std::to_string(reads["reach0"]) + "/" +
                           std::to_string(reads["reach1"]));
                m_rec.Note("modifiers on 1000: Stormstrike's hit " + std::to_string(reads["modSs"]) + ", Primal Strike " + std::to_string(reads["modPs"]) + ", Lightning Shield's orb " +
                           std::to_string(reads["modOrb"]) + ", Windfury Attack " + std::to_string(reads["modWf"]) + "; Ghost Wolf's casting time " + std::to_string(reads["timeWolf"]) +
                           " of 2000; Strength of Earth's radius " + std::to_string(reads["radius"]) + " of 40");
            }

            /// Flametongue Weapon on his main hand and Windfury Weapon on his off hand (the Unit imbue casts), what each left read at once.
            void ImbueAct(Player& p, std::map<std::string, int64>& reads)
            {
                Item* main = p.GetWeaponForAttack(BASE_ATTACK, true, true);
                Item* off = p.GetWeaponForAttack(OFF_ATTACK, true, true);
                reads["castMain"] = main && Imbue(p, main, kFlametongueWeapon) ? 1 : 0;
                reads["castOff"] = off && Imbue(p, off, kWindfuryWeapon) ? 1 : 0;
                reads["enchantMain"] = TemporaryEnchantOf(main);
                reads["enchantOff"] = TemporaryEnchantOf(off);
                reads["passive"] = Holds(&p, kFlametonguePassive);
                reads["pct"] = AmountOf(&p, kFlametonguePassive, EFFECT_INDEX_1);
                m_rec.Note("Flametongue Weapon on his main hand (enchantment " + std::to_string(reads["enchantMain"]) + ") and Windfury Weapon on his off hand (enchantment " +
                           std::to_string(reads["enchantOff"]) + "); 10400 " + (reads["passive"] ? "held" : "not held") + " with " + std::to_string(reads["pct"]) + " on its effect 1");
            }

            /// Unleash Wind on him: its haste, and his two swing times, then both unleash auras taken off him again.
            void UnleashRead(Player& p, std::map<std::string, int64>& reads)
            {
                reads["wind"] = Holds(&p, kUnleashWind);
                reads["haste"] = AmountOf(&p, kUnleashWind, EFFECT_INDEX_1);
                // the hasted time lives in the base attack time field alone (GetAttackTime divides the field and the percent by the same haste)
                reads["offTime"] = int64(std::lround(p.GetFloatValue(UNIT_FIELD_BASEATTACKTIME + OFF_ATTACK)));
                reads["mainTime"] = int64(std::lround(p.GetFloatValue(UNIT_FIELD_BASEATTACKTIME + BASE_ATTACK)));
                reads["cast"] = CastFailedResult(kUnleash, kUnleashElements);
                m_rec.Note("Unleash Wind " + std::string(reads["wind"] ? "held" : "not held") + " with " + std::to_string(reads["haste"]) + " on its haste; his off hand swings in " +
                           std::to_string(reads["offTime"]) + " ms, his main hand in " + std::to_string(reads["mainTime"]) + " ms");
                p.Auras().RemoveAurasDueToSpell(kUnleashWind);
                p.Auras().RemoveAurasDueToSpell(kUnleashFlame);
            }

            /// Primal Wisdom (51522) taken off him around a cast whose cost is read as the fall of his mana in the act: a strike's hit gives
            /// 5 percent of his base mana back (63375, 40 percent a hit) inside the same act and would shrink the fall; the cast cannot take it
            /// into account, so the holder is off for the cast and put back after (as the stage holds it). Answers whether he held it.
            int64 WisdomOff(Player& p)
            {
                int64 const held = Holds(&p, kPrimalWisdomPassive);
                p.Auras().RemoveAurasDueToSpell(kPrimalWisdomPassive);
                m_rec.Note(std::string("Primal Wisdom taken off him for the cost read (it was ") + (held ? "held" : "not held") + ")");
                return held;
            }

            void WisdomOn(Player& p)
            {
                PutAura(&p, kPrimalWisdomPassive, &p);
                m_rec.Note(std::string("Primal Wisdom put back on him: ") + (Holds(&p, kPrimalWisdomPassive) ? "held" : "not held"));
            }

            /// One Primal Strike or Stormstrike at the Camel: his mana before and after in the act (nothing regenerates between), the engine's
            /// cost and the client's rule, then the cast as the cast handler makes it; `clear` takes the strikes' cooldowns off him first.
            void StrikeAct(Player& p, Creature& camel, uint32 k, uint32 spell, bool clear, std::map<std::string, int64>& reads)
            {
                PutPrecision(p);
                if (clear)
                {
                    ClearStrikeCooldowns(p);
                }
                reads["cooling"] = p.HasSpellCooldown(spell) ? 1 : 0;
                if (spell == kStormstrike)
                {
                    SpellAuraHolder* holder = camel.Auras().GetSpellAuraHolder(kStormstrike, p.GetObjectGuid());
                    reads["stormAura"] = holder ? 1 : 0;
                    reads["stormAmount"] = AmountOf(&camel, kStormstrike, EFFECT_INDEX_0);
                    reads["stormDuration"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                }
                reads["costEngine"] = CostEngineOf(p, spell);
                reads["costRule"] = CostRuleOf(p, spell);
                reads["wisdom"] = WisdomOff(p);
                int64 const before = int64(p.GetPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(&p, spell, &camel, uint8(k + 1)));
                reads["spent"] = before - int64(p.GetPower(POWER_MANA));
                WisdomOn(p);
                m_rec.Note(U(spell) + " cast at the Camel: cast " + std::to_string(reads["cast"]) + ", his cooldown of it " + (reads["cooling"] ? "running" : "not running") + ", the cost " +
                           std::to_string(reads["costEngine"]) + " by the engine, " + std::to_string(reads["costRule"]) + " by the client's rule, the mana it took " + std::to_string(reads["spent"]));
            }

            /// Earth Shock at the Camel (its cooldown off him): the cost both ways and the mana the cast took in the act.
            void ShockAct(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                PutPrecision(p);
                p.Casting().RemoveSpellCooldown(kEarthShock, true);
                reads["costEngine"] = CostEngineOf(p, kEarthShock);
                reads["costRule"] = CostRuleOf(p, kEarthShock);
                reads["wisdom"] = WisdomOff(p);
                int64 const before = int64(p.GetPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(&p, kEarthShock, &camel, uint8(k + 1)));
                reads["spent"] = before - int64(p.GetPower(POWER_MANA));
                WisdomOn(p);
                m_rec.Note("Earth Shock cast: cast " + std::to_string(reads["cast"]) + ", the cost " + std::to_string(reads["costEngine"]) + " by the engine, " + std::to_string(reads["costRule"]) +
                           " by the client's rule, the mana it took " + std::to_string(reads["spent"]));
            }

            /// The orb's band, by the client's rule and by the engine's, kept, then Lightning Shield on him (a triggered self-cast).
            void ShieldAct(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                p.Auras().RemoveAurasDueToSpell(kLightningShield);
                SpellEntry const* orb = sSpellStore.LookupEntry(kLightningShieldOrb);
                SpellEffectEntry const* effect = orb ? orb->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                ScaledBand const ends = ScaledOf(p, kLightningShieldOrb, EFFECT_INDEX_0);
                DamageBand const engine = DamageBandOf(p, camel, kLightningShieldOrb, EFFECT_INDEX_0, SPELL_DIRECT_DAMAGE);
                int64 const done = DonePercentProbe(p, camel, kWrath);
                int32 const power = p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE);
                int64 lo = 0;
                int64 hi = 0;
                if (effect && ends.known && done > 0)
                {
                    int32 const share = int32(float(power) * effect->EffectBonusCoefficient);
                    float const factor = float(done) / 100000.0f * 1.15f;
                    lo = int64(float(ends.low + share) * factor);
                    hi = int64(float(ends.high + share) * factor);
                }
                reads["lo"] = engine.known ? engine.low : 0;
                reads["hi"] = engine.known ? engine.high : 0;
                reads["clo"] = lo;
                reads["chi"] = hi;
                reads["done"] = done;
                p.CastSpell(&p, kLightningShield, true);
                reads["held"] = Holds(&p, kLightningShield);
                m_rec.Note("Lightning Shield cast at himself, triggered: " + std::string(reads["held"] ? "held" : "not held") + "; the orb's band " + std::to_string(reads["lo"]) + " to " +
                           std::to_string(reads["hi"]) + " by the engine, " + std::to_string(lo) + " to " + std::to_string(hi) + " by the client's numbers (the scaled ends " +
                           std::to_string(ends.low) + " to " + std::to_string(ends.high) + ", his Nature spell power " + std::to_string(power) + ", the done percent " +
                           std::to_string(done) + " of 100000)");
            }

            /// Earth Shield on him in place of Lightning Shield (one elemental shield stands on a target), the heal wanted kept: the scaled
            /// points of effect 0 through his modifiers of all effects and of the first effect (Improved Shields' 15: 1416 to 1628), plus the
            /// 0.1949 share of his Nature healing power, through the engine's done-healing reckoning (EarthShield.cpp), as the aura fixes it at
            /// the cast. The talent modifies the points of the dummy that holds the heal (operation 3), not the share.
            void EarthAct(Player& p, Creature& /*camel*/, std::map<std::string, int64>& reads)
            {
                p.Auras().RemoveAurasDueToSpell(kLightningShield);
                p.Auras().RemoveAurasDueToSpell(kEarthShield);
                p.Casting().RemoveSpellCooldown(kEarthShield, true);
                SpellEntry const* shield = sSpellStore.LookupEntry(kEarthShield);
                ScaledBand const ends = ScaledOf(p, kEarthShield, EFFECT_INDEX_0);
                int32 const power = p.Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE);
                int32 const share = power > 0 ? int32(float(power) * kShieldCoefficient) : 0;
                int32 base = ends.known ? int32(ends.low) : 0;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(kEarthShield, SPELLMOD_ALL_EFFECTS, base);
                    mods->ApplySpellMod(kEarthShield, SPELLMOD_EFFECT1, base);
                }
                int64 want = 0;
                if (shield && ends.known)
                {
                    want = int64(p.Combat().SpellHealingBonusDone(&p, shield, base + share, SPELL_DIRECT_DAMAGE));
                    want = int64(p.Combat().SpellHealingBonusTaken(&p, shield, uint32(want), SPELL_DIRECT_DAMAGE));
                }
                reads["power"] = power;
                reads["share"] = share;
                reads["base"] = base;
                reads["clo"] = want;
                reads["chi"] = want;
                reads["ends"] = ends.known ? ends.low : 0;
                p.CastSpell(&p, kEarthShield, true);
                reads["held"] = Holds(&p, kEarthShield);
                m_rec.Note("Earth Shield cast at himself, triggered: " + std::string(reads["held"] ? "held" : "not held") + ", Lightning Shield " + (Holds(&p, kLightningShield) ? "still held" : "gone") +
                           "; his Nature healing power " + std::to_string(power) + " (share " + std::to_string(share) + "), the scaled base " + std::to_string(reads["ends"]) + " raised to " +
                           std::to_string(base) + " by his modifiers, the heal wanted " + std::to_string(want));
            }

            /// The Camel strikes him once (his health made half first, so that a heal is not all overheal; the shields' own cooldowns taken off him).
            void SwingAtHim(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                p.Casting().RemoveSpellCooldown(kLightningShieldOrb, true);
                p.Casting().RemoveSpellCooldown(kEarthShieldHeal, true);
                p.SetHealth(p.GetMaxHealth() / 2);
                camel.Combat().AttackerStateUpdate(&p);
                reads["charges"] = ChargesOf(&p, k < kEarth ? kLightningShield : kEarthShield);
                m_rec.Note("the Camel swings at him; his shield holds " + std::to_string(reads["charges"]) + " charge(s)");
            }

            /// His melee crit field, Elemental Devastation's aura, then a certain Lightning Bolt crit at the Camel.
            void BoltAct(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                p.Auras().RemoveAurasDueToSpell(kDevastationAura);
                p.Auras().RemoveAurasDueToSpell(kEarthShield);
                reads["critBefore"] = int64(std::lround(p.GetFloatValue(PLAYER_CRIT_PERCENTAGE) * 1000.0f));
                reads["heldBefore"] = Holds(&p, kDevastationAura);
                SetCrit(p, true);
                PutPrecision(p);
                p.Casting().RemoveSpellCooldown(kLightningBolt, true);
                reads["cast"] = int64(CastAsHandler(&p, kLightningBolt, &camel, uint8(k + 1)));
                m_rec.Note("his melee crit " + std::to_string(reads["critBefore"]) + " thousandths of a percent, his spell crit made certain, Lightning Bolt cast: cast " + std::to_string(reads["cast"]));
            }

            /// The aura the bolt's crit gave: held, its amount and time, his melee crit field; the spell crit taken to none again.
            void BoltRead(Player& p, std::map<std::string, int64>& reads)
            {
                SetCrit(p, false);
                SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(kDevastationAura);
                reads["held"] = holder ? 1 : 0;
                reads["amount"] = AmountOf(&p, kDevastationAura, EFFECT_INDEX_0);
                reads["duration"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                reads["critAfter"] = int64(std::lround(p.GetFloatValue(PLAYER_CRIT_PERCENTAGE) * 1000.0f));
                m_rec.Note("Elemental Devastation's aura " + std::string(reads["held"] ? "held" : "not held") + " with " + std::to_string(reads["amount"]) + " for " + std::to_string(reads["duration"]) +
                           " ms; his melee crit " + std::to_string(reads["critAfter"]) + " thousandths of a percent");
                p.Auras().RemoveAurasDueToSpell(kDevastationAura);
            }

            /// A Stormstrike with his melee crit certain (it is taken off him in the same act: the hits are made in the cast).
            void FlurryCast(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                p.Auras().RemoveAurasDueToSpell(kFlurryAura);
                PutPrecision(p);
                ClearStrikeCooldowns(p);
                MeleeCrit(p, true);
                reads["cast"] = int64(CastAsHandler(&p, kStormstrike, &camel, uint8(k + 1)));
                MeleeCrit(p, false);
                m_rec.Note("his melee crit made certain, Stormstrike cast: cast " + std::to_string(reads["cast"]) + ", his crit then taken off him again");
                // No time passes inside an act, so his own auto-attack cannot take a charge between the cast and these reads: the charges and the
                // haste are read at once and his swings are made by call, until one charge is gone (a swing may miss: up to eight).
                reads["charges"] = ChargesOf(&p, kFlurryAura);
                reads["haste"] = AmountOf(&p, kFlurryAura, EFFECT_INDEX_0);
                uint32 swings = 0;
                while (swings < 8 && ChargesOf(&p, kFlurryAura) >= 3)
                {
                    camel.SetHealth(camel.GetMaxHealth());
                    p.Combat().AttackerStateUpdate(&camel);
                    ++swings;
                }
                reads["swings"] = int64(swings);
                reads["after"] = ChargesOf(&p, kFlurryAura);
                m_rec.Note("Flurry " + std::to_string(reads["charges"]) + " charge(s) with " + std::to_string(reads["haste"]) + " haste after the crit; " + U(swings) + " swing(s) of his later " +
                           std::to_string(reads["after"]) + " charge(s)");
            }

            /// The step after the crit judges nothing of Flurry: its charges and its swings were read in the cast's own act (his auto-attack swings
            /// in the wait between and takes charges). What is left of it is noted.
            void FlurryRead(Player& p, Creature& /*camel*/, std::map<std::string, int64>& reads)
            {
                reads["laterCharges"] = ChargesOf(&p, kFlurryAura);
            }

            /// Ghost Wolf's casting time and his run speed out of the form, then the cast at himself.
            void WolfAct(Player& p, uint32 k, std::map<std::string, int64>& reads)
            {
                p.Auras().RemoveAurasDueToSpell(kFlurryAura);
                reads["time"] = CastTimeOf(p, kGhostWolf);
                reads["speedOut"] = int64(std::lround(p.GetSpeed(MOVE_RUN) * 1000.0f));
                reads["formOut"] = int64(p.GetShapeshiftForm());
                p.Casting().RemoveSpellCooldown(kGhostWolf, true);
                reads["cast"] = int64(CastAsHandler(&p, kGhostWolf, &p, uint8(k + 1)));
                m_rec.Note("Ghost Wolf's casting time to come " + std::to_string(reads["time"]) + " ms, his run speed " + std::to_string(reads["speedOut"]) + " thousandths of a yard a second out of the form; cast " +
                           std::to_string(reads["cast"]));
            }

            /// What the cast left: the form and its two holders, his run speed in it; then the form taken off him.
            void WolfRead(Player& p, std::map<std::string, int64>& reads)
            {
                reads["form"] = int64(p.GetShapeshiftForm());
                reads["holds"] = Holds(&p, kGhostWolf);
                reads["floor"] = Holds(&p, kGhostWolfFloor);
                reads["speedIn"] = int64(std::lround(p.GetSpeed(MOVE_RUN) * 1000.0f));
                m_rec.Note("Ghost Wolf: form " + std::to_string(reads["form"]) + ", " + (reads["holds"] ? "held" : "not held") + ", its floor " + (reads["floor"] ? "held" : "not held") +
                           ", his run speed " + std::to_string(reads["speedIn"]) + " thousandths in it");
                p.Auras().RemoveAurasDueToSpell(kGhostWolf);
                p.Auras().RemoveAurasDueToSpell(kGhostWolfFloor);
            }

            /// Strength of Earth Totem dropped; the friends' groups kept.
            void TotemAct(Player& p, std::map<std::string, int64>& reads)
            {
                EndTotems(&p);
                DropTotem(p, kStrengthOfEarthSpell);
                Totem* totem = FirstTotem(p);
                reads["totem"] = totem && totem->GetEntry() == kStrengthOfEarthTotem ? 1 : 0;
                m_rec.Note(std::string("Strength of Earth Totem dropped: ") + (reads["totem"] ? "standing" : "not standing"));
            }

            /// Who holds the totem's aura: him, the friend 46 yards from him, the one 58; then the totem ended. The totem stands 3.0
            /// yards from him on the side away from the friends (the slot's angle, the exact point), so each friend's
            /// distance from the totem itself is read and printed with the friends' heights.
            void TotemRead(Player& p, std::map<std::string, int64>& reads)
            {
                reads["self"] = Holds(&p, kStrengthOfEarthAura);
                reads["near"] = Holds(Friend(), kStrengthOfEarthAura);
                reads["far"] = Holds(Far(), kStrengthOfEarthAura);
                Totem* totem = FirstTotem(p);
                reads["totem"] = totem ? 1 : 0;
                reads["nearD"] = totem && Friend() ? int64(std::lround(totem->Where().DistanceTo(Friend()->Where()) * 100.0f)) : -1;
                reads["farD"] = totem && Far() ? int64(std::lround(totem->Where().DistanceTo(Far()->Where()) * 100.0f)) : -1;
                reads["totemD"] = totem ? int64(std::lround(totem->Where().DistanceTo(p.Where()) * 100.0f)) : -1;
                m_rec.Note("Strength of Earth's aura: on him " + std::string(reads["self"] ? "yes" : "no") + ", on the friend 46 yards from him " + (reads["near"] ? "yes" : "no") +
                           ", on the one 58 yards from him " + (reads["far"] ? "yes" : "no") + ", the totem " + (reads["totem"] ? "standing" : "gone") + "; the totem stands " +
                           std::to_string(reads["totemD"]) + " hundredths of a yard from him, " + std::to_string(reads["nearD"]) + " from the near friend and " + std::to_string(reads["farD"]) +
                           " from the far one (their heights " + std::to_string(Friend() ? int64(std::lround(Friend()->Where().Z() * 100.0f)) : 0) + " and " +
                           std::to_string(Far() ? int64(std::lround(Far()->Where().Z() * 100.0f)) : 0) + ")");
                EndTotems(&p);
            }

            /// Toughness rank 3 learned (LearnTalent: the third tier asks ten points of the tree, he holds eighteen), his Stamina read before
            /// and after; Earthbind then cast at him by the Camel until it lands (a harmful spell may miss: up to six casts).
            void ToughAct(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                reads["before"] = int64(p.GetStat(STAT_STAMINA));
                reads["learned"] = p.LearnTalent(kToughnessTalent, 2) && p.HasSpell(kToughnessRankThree) ? 1 : 0;
                reads["after"] = int64(p.GetStat(STAT_STAMINA));
                reads["pct"] = AmountOf(&p, kToughnessRankThree, EFFECT_INDEX_0);
                reads["mech"] = AmountOf(&p, kToughnessRankThree, EFFECT_INDEX_1);
                // Earthbind's targets are the area around its caster that the caster is hostile to (SpellTargeting.cpp), and the Camel (faction 7)
                // has no enemy group: it is made hostile (faction 14, Monster) for the casts alone and put back, so that no other key reads it so.
                uint32 const native = camel.getFaction();
                camel.setFaction(kHostileFaction);
                uint32 casts = 0;
                while (casts < 6 && !p.Auras().HasAura(kEarthbind))
                {
                    camel.CastSpell(&p, kEarthbind, true);
                    ++casts;
                }
                camel.setFaction(native);
                reads["casts"] = int64(casts);
                reads["faction"] = int64(native);
                reads["factionBack"] = int64(camel.getFaction());
                SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(kEarthbind);
                reads["snare"] = holder ? 1 : 0;
                reads["maxDuration"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                m_rec.Note("Toughness " + std::string(reads["learned"] ? "learned" : "NOT learned") + ": Stamina " + std::to_string(reads["before"]) + " then " + std::to_string(reads["after"]) + ", amounts " +
                           std::to_string(reads["pct"]) + "/" + std::to_string(reads["mech"]) + "; the Camel's faction " + std::to_string(reads["faction"]) + " made " + U(kHostileFaction) + " for the casts and back to " + std::to_string(reads["factionBack"]) +
                           "; Earthbind cast at him " + U(casts) + " time(s): " + (reads["snare"] ? "held" : "not held") +
                           " for " + std::to_string(reads["maxDuration"]) + " ms");
            }

            void ToughRead(Player& p, std::map<std::string, int64>& reads)
            {
                reads["still"] = Holds(&p, kEarthbind);
                p.Auras().RemoveAurasDueToSpell(kEarthbind);
            }

            /// Windfury Weapon on his main hand, his added attack power taken back, the Camel's armor taken to 0 and the haste auras off, then
            /// sixty swings at the Camel, the proc's cooldown taken off him before each (as 1641 does).
            void WindAct(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                p.Auras().RemoveAurasDueToSpell(kUnleashWind);
                p.Auras().RemoveAurasDueToSpell(kFlurryAura);
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, float(kAttackPower), false);
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER_RANGED, TOTAL_VALUE, float(kAttackPower), false);
                camel.SetArmor(0);
                Item* main = p.GetWeaponForAttack(BASE_ATTACK, true, true);
                reads["cast"] = main && Imbue(p, main, kWindfuryWeapon) ? 1 : 0;
                reads["enchant"] = TemporaryEnchantOf(main);
                reads["armor"] = int64(camel.GetArmor());
                reads["time"] = int64(p.GetAttackTime(BASE_ATTACK));
                reads["maxField"] = int64(p.GetFloatValue(UNIT_FIELD_MAXDAMAGE));
                reads["mod"] = ModOf(p, kWindfuryAttack, SPELLMOD_DAMAGE, 1000.0f);
                SpellEntry const* imbue = sSpellStore.LookupEntry(kWindfuryWeapon);
                SpellEffectEntry const* bonusEffect = imbue ? imbue->GetSpellEffect(EFFECT_INDEX_1) : NULL;
                int64 bonusPower = 0;
                if (bonusEffect)
                {
                    int32 points = bonusEffect->EffectBasePoints;
                    bonusPower = int64(p.Combat().CalculateSpellDamage(&camel, imbue, EFFECT_INDEX_1, &points));
                }
                int64 const plain = int64(float(bonusPower) / 14.0f * float(reads["time"]) / 1000.0f);
                reads["power"] = bonusPower;
                reads["plain"] = plain;
                reads["want"] = int64(float(plain) * float(reads["mod"]) / 1000.0f);
                for (uint32 swing = 0; swing < kWindfurySwings; ++swing)
                {
                    p.Casting().RemoveSpellCooldown(kWindfuryAttack, true);
                    p.Casting().RemoveSpellCooldown(33750, true);
                    camel.SetHealth(camel.GetMaxHealth());
                    p.Combat().AttackerStateUpdate(&camel);
                }
                m_rec.Note("Windfury Weapon on his main hand (enchantment " + std::to_string(reads["enchant"]) + "), his swing " + std::to_string(reads["time"]) + " ms, the Camel's armor " +
                           std::to_string(reads["armor"]) + "; the bonus attack power " + std::to_string(reads["power"]) + " gives " + std::to_string(reads["plain"]) + " a hit, " +
                           std::to_string(reads["want"]) + " with the talent (the damage modifier reads " + std::to_string(reads["mod"]) + " of 1000); his weapon's highest roll with the attack power " +
                           "taken back " + std::to_string(reads["maxField"]) + "; " + U(kWindfurySwings) + " swings of his");
            }

            static constexpr uint32 kWindfurySwings = 60;
            static constexpr float kShieldCoefficient = 0.1949f;     ///< Earth Shield's coefficient of his Nature healing power (SH23's coefficient)

            /// One melee-class hit's log with the part the Camel blocked added back (a creature blocks at 5 percent and a block takes 30
            /// percent off: the log's damage is the cut hit and `blocked` the 30 percent, so the sum is the hit before the block).
            struct MeleeLog
            {
                int64 total = 0;        ///< damage, absorbed, resisted and blocked
                uint32 blocked = 0;
                bool crit = false;
            };

            /// The damage logs of `spell` he dealt in step k's windows, in order, with the blocked part of each.
            std::vector<MeleeLog> MeleeLogsOf(uint32 k, uint32 spell) const
            {
                std::vector<MeleeLog> out;
                std::vector<std::string> const windows = StepWindows(k);
                for (size_t w = 0; w < windows.size(); ++w)
                {
                    std::vector<Recorder::Seen const*> seen = m_rec.SeenIn(windows[w], SMSG_SPELLNONMELEEDAMAGELOG);
                    for (size_t i = 0; i < seen.size(); ++i)
                    {
                        Trace::SpellDamageLog log;
                        if (seen[i]->payload.empty() || !Trace::ReadSpellDamageLog(&seen[i]->payload[0], seen[i]->payload.size(), log) || log.spell != spell)
                        {
                            continue;
                        }
                        MeleeLog entry;
                        entry.total = int64(log.damage) + int64(log.absorb) + int64(log.resist) + int64(log.blocked);
                        entry.blocked = log.blocked;
                        entry.crit = (log.hitInfo & 0x2) != 0;
                        out.push_back(entry);
                    }
                }
                return out;
            }

            /// The mean of the non-crit hits of `spell` landed in the steps `first` to `first + 2` (each with its blocked part added back,
            /// `blocked` the sum of those parts), and how many there were.
            void MeanOf(uint32 first, uint32 spell, int64& mean, uint32& count, int64& blocked) const
            {
                int64 sum = 0;
                count = 0;
                blocked = 0;
                for (uint32 k = first; k < first + 3; ++k)
                {
                    std::vector<MeleeLog> const logs = MeleeLogsOf(k, spell);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        if (logs[i].crit)
                        {
                            continue;
                        }
                        sum += logs[i].total;
                        blocked += int64(logs[i].blocked);
                        ++count;
                    }
                }
                mean = count ? sum / int64(count) : 0;
            }

            /// How many hits of `spell` landed in the steps `first` to `first + 2` (crit or not).
            uint32 LandedIn(uint32 first, uint32 spell) const
            {
                uint32 count = 0;
                for (uint32 k = first; k < first + 3; ++k)
                {
                    count += uint32(DamageLogsOf(k, spell).size());
                }
                return count;
            }

            bool WeaponsKey(St const& st, std::string& detail) const
            {
                bool const flametongue = Kept(st, kImbue, "castMain") == 1 && Kept(st, kImbue, "enchantMain") == kFlametongueEnchantment && Kept(st, kImbue, "passive") == 1 &&
                                         Kept(st, kImbue, "pct") == 7 && Kept(st, kStage, "ew0") == 40;
                bool const windfury = Kept(st, kImbue, "castOff") == 1 && Kept(st, kImbue, "enchantOff") == kWindfuryEnchantment;
                bool const wind = Kept(st, kUnleashRead, "wind") == 1 && Kept(st, kUnleashRead, "haste") == 60 && Kept(st, kStage, "ew1") == 50 && CastFailedResult(kUnleash, kUnleashElements) == -1;
                bool const times = std::llabs(Kept(st, kUnleashRead, "offTime") - 1188) <= 1 && std::llabs(Kept(st, kUnleashRead, "mainTime") - 1188) <= 1;
                detail += std::string(detail.empty() ? "" : "; ") + "weapons: 10400's effect 1 reads " + std::to_string(Kept(st, kImbue, "pct")) + " (wanted 7), the enchantments " +
                          std::to_string(Kept(st, kImbue, "enchantMain")) + "/" + std::to_string(Kept(st, kImbue, "enchantOff")) + ", Unleash Wind " + (Kept(st, kUnleashRead, "wind") ? "held" : "not held") +
                          " with " + std::to_string(Kept(st, kUnleashRead, "haste")) + " (wanted 60), the swing times " + std::to_string(Kept(st, kUnleashRead, "offTime")) + "/" +
                          std::to_string(Kept(st, kUnleashRead, "mainTime")) + " ms (wanted 1188)";
                return flametongue && windfury && wind && times;
            }

            bool StrikesKey(St const& st, std::string& detail) const
            {
                int64 meanSs = 0, meanSsPlain = 0, meanPs = 0, meanPsPlain = 0;
                int64 blockedSs = 0, blockedSsPlain = 0, blockedPs = 0, blockedPsPlain = 0;
                uint32 nSs = 0, nSsPlain = 0, nPs = 0, nPsPlain = 0;
                MeanOf(kSsFs0, kStormstrikeMainHit, meanSs, nSs, blockedSs);
                MeanOf(kSsPlain0, kStormstrikeMainHit, meanSsPlain, nSsPlain, blockedSsPlain);
                MeanOf(kPsFs0, kPrimalStrike, meanPs, nPs, blockedPs);
                MeanOf(kPsPlain0, kPrimalStrike, meanPsPlain, nPsPlain, blockedPsPlain);
                float const ratioSs = meanSsPlain > 0 ? float(meanSs) / float(meanSsPlain) : 0.0f;
                float const ratioPs = meanPsPlain > 0 ? float(meanPs) / float(meanPsPlain) : 0.0f;
                bool const mods = Kept(st, kStage, "fs") == 45 && Kept(st, kStage, "modSs") == 1450 && Kept(st, kStage, "modPs") == 1450 && Kept(st, kFsOff, "held") == 0 &&
                                  Kept(st, kFsOff, "mod") == 1000 && Kept(st, kFsOn, "held") == 1 && Kept(st, kFsOn, "mod") == 1450;
                bool const landed = nSs >= 1 && nSsPlain >= 1 && nPs >= 1 && nPsPlain >= 1;
                bool const ratios = ratioSs >= 1.42f && ratioSs <= 1.48f && ratioPs >= 1.42f && ratioPs <= 1.48f;
                char buf[400];
                snprintf(buf, sizeof(buf), "strikes: Stormstrike's hit %u hits (mean %lld) over %u without the talent (mean %lld) is %.3f, Primal Strike %u (mean %lld) over %u (mean %lld) is %.3f (wanted 1.45); modifiers %lld/%lld; the blocked parts added back %lld/%lld and %lld/%lld",
                         nSs, (long long)meanSs, nSsPlain, (long long)meanSsPlain, double(ratioSs), nPs, (long long)meanPs, nPsPlain, (long long)meanPsPlain, double(ratioPs),
                         (long long)Kept(st, kStage, "modSs"), (long long)Kept(st, kStage, "modPs"), (long long)blockedSs, (long long)blockedSsPlain, (long long)blockedPs,
                         (long long)blockedPsPlain);
                detail += std::string(detail.empty() ? "" : "; ") + buf;
                return mods && landed && ratios;
            }

            bool ShieldsKey(St const& st, std::string& detail) const
            {
                int64 const lo = Kept(st, kShield, "lo");
                int64 const hi = Kept(st, kShield, "hi");
                int64 const clo = Kept(st, kShield, "clo");
                int64 const chi = Kept(st, kShield, "chi");
                uint32 orbs = 0;
                bool orbBand = clo > 0 && chi >= clo && std::llabs(lo - clo) <= 3 + lo / 300 && std::llabs(hi - chi) <= 3 + hi / 300;
                std::string amounts;
                for (uint32 k = kOrb0; k < kOrb0 + 3; ++k)
                {
                    std::vector<HitLog> const logs = HitLogsOf(k, kLightningShieldOrb);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        ++orbs;
                        int64 const amount = TotalOf(logs[i]);
                        orbBand = orbBand && !logs[i].crit && WithinBand(amount, clo, chi) && WithinBand(amount, lo, hi);
                        amounts += std::string(amounts.empty() ? "" : "+") + std::to_string(amount);
                    }
                }
                bool const mod = Kept(st, kStage, "modOrb") == 1150 && Kept(st, kStage, "is0") == 15 && Kept(st, kStage, "is1") == 15;
                detail += std::string(detail.empty() ? "" : "; ") + "shields: " + U(orbs) + " orb(s) (" + (amounts.empty() ? std::string("none") : amounts) + ") against the client's " + std::to_string(clo) +
                          " to " + std::to_string(chi) + " and the engine's " + std::to_string(lo) + " to " + std::to_string(hi) + ", the modifier " + std::to_string(Kept(st, kStage, "modOrb")) +
                          " of 1000 (the done percent " + std::to_string(Kept(st, kShield, "done")) + " of 100000)";
                return mod && orbs >= 1 && orbBand && Kept(st, kShield, "held") == 1;
            }

            bool EarthShieldKey(St const& st, std::string& detail) const
            {
                int64 const want = Kept(st, kEarth, "clo");
                int64 const ends = Kept(st, kEarth, "ends");
                int64 const base = Kept(st, kEarth, "base");
                uint32 heals = 0;
                bool healBand = want > 0;
                std::string healAmounts;
                for (uint32 k = kHeal0; k < kHeal0 + 3; ++k)
                {
                    std::vector<uint32> const amountsOf = HealsOn(k, kEarthShieldHeal, st.player);
                    for (size_t i = 0; i < amountsOf.size(); ++i)
                    {
                        ++heals;
                        healBand = healBand && WithinBand(int64(amountsOf[i]), want, want);
                        healAmounts += std::string(healAmounts.empty() ? "" : "+") + U(amountsOf[i]);
                    }
                }
                bool const seen = ends > 0 && base == ends * 115 / 100 && base > ends;
                detail += std::string(detail.empty() ? "" : "; ") + "earthShield: " + U(heals) + " heal(s) (" + (healAmounts.empty() ? std::string("none") : healAmounts) + ") of Earth Shield against " +
                          std::to_string(want) + " (the scaled base " + std::to_string(ends) + " raised to " + std::to_string(base) + " by Improved Shields' 15 on the points, plus " +
                          std::to_string(Kept(st, kEarth, "share")) + ", " + std::to_string(kShieldCoefficient) + " of his Nature healing power " + std::to_string(Kept(st, kEarth, "power")) +
                          ", through the engine's done-healing reckoning)";
                return Kept(st, kEarth, "held") == 1 && seen && heals >= 1 && healBand;
            }

            bool DevastationKey(St const& st, std::string& detail) const
            {
                int64 const delta = Kept(st, kBoltRead, "critAfter") - Kept(st, kBolt, "critBefore");
                std::vector<HitLog> const bolt = HitLogsOf(kBolt, kLightningBolt);
                bool const crit = !bolt.empty() && bolt[0].crit;
                bool const aura = Kept(st, kBoltRead, "held") == 1 && Kept(st, kBoltRead, "amount") == 9 && Kept(st, kBoltRead, "duration") == 10000 && Kept(st, kBolt, "heldBefore") == 0;
                detail += std::string(detail.empty() ? "" : "; ") + "devastation: the bolt " + (bolt.empty() ? "did not land" : crit ? "crit" : "did not crit") + ", 29178 " +
                          (Kept(st, kBoltRead, "held") ? "held" : "not held") + " with " + std::to_string(Kept(st, kBoltRead, "amount")) + " for " + std::to_string(Kept(st, kBoltRead, "duration")) +
                          " ms, his melee crit rose by " + std::to_string(delta) + " thousandths of a percent (wanted 9000)";
                return crit && aura && std::llabs(delta - 9000) <= 60 && Kept(st, kStage, "ed") == 9;
            }

            bool FlurryKey(St const& st, std::string& detail) const
            {
                uint32 crits = 0;
                for (uint32 spell : { kStormstrikeMainHit, kStormstrikeOffHit })
                {
                    std::vector<DamageLog> const logs = DamageLogsOf(kFlurryCast, spell);
                    for (size_t i = 0; i < logs.size(); ++i)
                    {
                        crits += logs[i].crit ? 1 : 0;
                    }
                }
                int64 const charges = Kept(st, kFlurryCast, "charges");
                int64 const after = Kept(st, kFlurryCast, "after");
                detail += std::string(detail.empty() ? "" : "; ") + "flurry: " + U(crits) + " crit hit(s) of the Stormstrike, 16278 at " + std::to_string(charges) + " charge(s) with " +
                          std::to_string(Kept(st, kFlurryCast, "haste")) + " haste, " + std::to_string(Kept(st, kFlurryCast, "swings")) + " swing(s) later " + std::to_string(after) + " (wanted 3, 30, 2)";
                return crits >= 1 && charges == 3 && Kept(st, kFlurryCast, "haste") == 30 && after == 2;
            }

            bool SwiftnessKey(St const& st, std::string& detail) const
            {
                int64 const out = Kept(st, kWolf, "speedOut");
                int64 const in = Kept(st, kWolfRead, "speedIn");
                CastPath const path = CastPathOf(kWolf);
                bool const instant = path.go == kGhostWolf && CastFailedResult(kWolf, kGhostWolf) == -1;
                bool const mods = Kept(st, kStage, "swift0") == -2000 && Kept(st, kStage, "swift1") == 15 && Kept(st, kStage, "timeWolf") == 0 && Kept(st, kWolf, "time") == 0;
                detail += std::string(detail.empty() ? "" : "; ") + "swiftness: the casting time reads " + std::to_string(Kept(st, kWolf, "time")) + " ms (wanted 0), the cast " + (instant ? "went off at once" : "did not go off at once") +
                          ", his run speed " + std::to_string(out) + " out of the form (wanted 8050) and " + std::to_string(in) + " in it (wanted 9100), form " + std::to_string(Kept(st, kWolfRead, "form")) +
                          ", its floor " + (Kept(st, kWolfRead, "floor") ? "held" : "not held");
                return mods && instant && Kept(st, kWolfRead, "holds") == 1 && Kept(st, kWolfRead, "floor") == 1 && std::llabs(out - 8050) <= 50 && std::llabs(in - 9100) <= 50;
            }

            bool ReachKey(St const& st, std::string& detail) const
            {
                bool const radius = Kept(st, kStage, "radius") == 52 && Kept(st, kStage, "reach0") == 30;
                bool const reached = Kept(st, kTotem, "totem") == 1 && Kept(st, kTotemRead, "self") == 1 && Kept(st, kTotemRead, "near") == 1 && Kept(st, kTotemRead, "far") == 0;
                // the near friend lies beyond the untalented 40 and inside the 52, the far one beyond it: the talent is what reaches the one
                bool const placed = Kept(st, kTotemRead, "nearD") > 4000 && Kept(st, kTotemRead, "nearD") < 5200 && Kept(st, kTotemRead, "farD") > 5200;
                detail += std::string(detail.empty() ? "" : "; ") + "reach: the radius reads " + std::to_string(Kept(st, kStage, "radius")) + " (wanted 52), the aura on him " + (Kept(st, kTotemRead, "self") ? "yes" : "no") +
                          ", on the friend 46 yards from him " + (Kept(st, kTotemRead, "near") ? "yes" : "no") + ", on the one 58 yards from him " + (Kept(st, kTotemRead, "far") ? "yes" : "no") +
                          "; from the totem " + std::to_string(Kept(st, kTotemRead, "nearD")) + " and " + std::to_string(Kept(st, kTotemRead, "farD")) + " hundredths of a yard";
                return radius && reached && placed;
            }

            bool ToughnessKey(St const& st, std::string& detail) const
            {
                int64 const before = Kept(st, kTough, "before");
                int64 const after = Kept(st, kTough, "after");
                bool const stamina = before > 0 && std::llabs(after - before * 110 / 100) <= 2;
                bool const snare = Kept(st, kTough, "snare") == 1 && std::llabs(Kept(st, kTough, "maxDuration") - 3500) <= 1;
                detail += std::string(detail.empty() ? "" : "; ") + "toughness: Stamina " + std::to_string(before) + " then " + std::to_string(after) + " (wanted " + std::to_string(before * 110 / 100) +
                          "), amounts " + std::to_string(Kept(st, kTough, "pct")) + "/" + std::to_string(Kept(st, kTough, "mech")) + ", Earthbind " + std::to_string(Kept(st, kTough, "maxDuration")) +
                          " ms (wanted 3500)";
                return Kept(st, kTough, "factionBack") == Kept(st, kTough, "faction") && Kept(st, kTough, "learned") == 1 && Kept(st, kTough, "pct") == 10 && Kept(st, kTough, "mech") == -30 && stamina && snare;
            }

            bool StormstrikeKey(St const& st, std::string& detail) const
            {
                uint32 const first = kSsFs0;
                int64 const spent = Kept(st, first, "spent");
                int64 const engine = Kept(st, first, "costEngine");
                int64 const rule = Kept(st, first, "costRule");
                bool const cost = Kept(st, first, "cast") == int64(kStormstrike) && rule > 0 && std::llabs(engine - rule) <= 1 && std::llabs(spent - engine) <= 1;
                int64 const shockSpent = Kept(st, kShock, "spent");
                int64 const shockEngine = Kept(st, kShock, "costEngine");
                int64 const shockRule = Kept(st, kShock, "costRule");
                bool const shock = Kept(st, kShock, "cast") == int64(kEarthShock) && shockRule > 0 && std::llabs(shockEngine - shockRule * 25 / 100) <= 1 && std::llabs(shockSpent - shockEngine) <= 1;
                bool const hits = LandedIn(kSsFs0, kStormstrikeMainHit) >= 1 && LandedIn(kSsFs0, kStormstrikeOffHit) >= 1;
                bool const refused = CastFailedResult(kRefuse, kPrimalStrike) == int32(SPELL_FAILED_NOT_READY) && DamageLogsOf(kRefuse, kPrimalStrike).empty();
                bool const aura = Kept(st, kSsFs0 + 1, "stormAura") == 1 && Kept(st, kSsFs0 + 1, "stormAmount") == 25 && Kept(st, kSsFs0 + 1, "stormDuration") == 15000;
                detail += std::string(detail.empty() ? "" : "; ") + "stormstrike: its aura " + (Kept(st, kSsFs0 + 1, "stormAura") ? "on" : "not on") + " the Camel with " + std::to_string(Kept(st, kSsFs0 + 1, "stormAmount")) + " for " +
                          std::to_string(Kept(st, kSsFs0 + 1, "stormDuration")) + " ms, " + U(LandedIn(kSsFs0, kStormstrikeMainHit)) + " main-hand and " + U(LandedIn(kSsFs0, kStormstrikeOffHit)) +
                          " off-hand hit(s), Primal Strike next " + (refused ? "refused as NOT_READY" : "not refused as NOT_READY") + ", the cost " + std::to_string(engine) + " by the engine, " + std::to_string(rule) +
                          " by the client's rule, " + std::to_string(spent) + " taken; Earth Shock " + std::to_string(shockEngine) + " by the engine, " + std::to_string(shockRule) + " by the rule (wanted a quarter), " +
                          std::to_string(shockSpent) + " taken";
                return cost && shock && hits && refused && aura;
            }

            bool WindfuryKey(St const& st, std::string& detail) const
            {
                std::vector<MeleeLog> const logs = MeleeLogsOf(kWind, kWindfuryAttack);
                int64 const want = Kept(st, kWind, "want");
                int64 const plain = Kept(st, kWind, "plain");
                int64 const maxField = Kept(st, kWind, "maxField");
                uint32 landed = 0;
                bool all = want > 0;
                int64 lowest = -1;
                int64 blockedSum = 0;
                for (size_t i = 0; i < logs.size(); ++i)
                {
                    if (logs[i].crit)
                    {
                        continue;
                    }
                    ++landed;
                    int64 const amount = logs[i].total;
                    blockedSum += int64(logs[i].blocked);
                    lowest = lowest < 0 ? amount : std::min(lowest, amount);
                    all = all && amount >= want - 2;
                }
                bool const staged = Kept(st, kWind, "enchant") == kWindfuryEnchantment && Kept(st, kWind, "armor") == 0 && Kept(st, kWind, "time") == 1900 && Kept(st, kWind, "mod") == 1400 &&
                                    Kept(st, kWind, "power") == 4430 && plain + maxField + 5 < want;
                detail += std::string(detail.empty() ? "" : "; ") + "windfury: " + U(landed) + " non-crit Windfury Attack hit(s), the lowest " + std::to_string(lowest) + " against the bonus " + std::to_string(want) +
                          " (" + std::to_string(plain) + " without the talent, the weapon's highest roll " + std::to_string(maxField) + ": a plain hit is at most " + std::to_string(plain + maxField) +
                          "), the blocked parts added back to each hit " + std::to_string(blockedSum) + ", the bonus attack power " + std::to_string(Kept(st, kWind, "power")) + ", his swing " + std::to_string(Kept(st, kWind, "time")) + " ms";
                return staged && landed >= 3 && all;
            }
        };
    }

    void RegisterShamanEnhancementTalentKitScenarios(Runner& r)
    {
        r.Register(new ShamanEnhancementTalentKit());
    }
}
