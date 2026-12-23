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
#include "data/world/ObjectMgr.h"
#include "entities/player/talents/TalentMgr.h"
#include "spells/data/SpellMgr.h"

#include <algorithm>
#include <cmath>
#include <cstdlib>
#include <iterator>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanTotemKit.cpp
 * @brief The totem kit (1742): the totems' bodies, lifetimes and costs under Totemic Focus rank 2, the auras the totems put
 * on him and his group, the four slots Call of the Elements fills, and what Searing, Magma and Earthbind do to a Camel, each
 * judged against the client's rule.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of what the totem kit drops and what each totem casts or carries, as prints.py writes them from the
        /// client data: the totem spells (Searing 3599, Strength of Earth 8075, Stoneskin 8071, Flametongue 8227, Wrath of Air
        /// 3738, Mana Spring 5675, Earthbind 2484, Grounding 8177, Magma 8190, Windfury 8512, Fire Elemental 2894) with Call of
        /// the Elements (66842) and Totemic Focus rank 2 (16222), and their creatures' spells: Searing Bolt (3606), the auras
        /// (8076, 8072, 52109, 2895, 5677, 8515), Magma's passive and pulse (8188, 8187), Earthbind's passive and slow (6474,
        /// 3600), Grounding's effect (8178), the Fire Elemental's summon (32982, its trigger 32186 absent from the data), Fire
        /// Blast (57984), Fire Nova (12470), Fire Shield (13376) and Hit Me (100446). Healing Stream's, Elemental Resistance's
        /// and Mana Tide's come from the totem table.
        std::vector<SpellPrint> const& TotemKitPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 3599: 26 fields, fnv 16f6ada6
                { 3599, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2523 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.ImplicitTarget_0", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8075: 26 fields, fnv edca673d
                { 8075, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5874 }, { "eff0.EffectMiscValue_1", 81 }, { "eff0.ImplicitTarget_0", 41 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8071: 26 fields, fnv 6bbf0c66
                { 8071, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5873 }, { "eff0.EffectMiscValue_1", 81 }, { "eff0.ImplicitTarget_0", 41 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8227: 26 fields, fnv 86f027a1
                { 8227, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5950 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.ImplicitTarget_0", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 3738: 26 fields, fnv f409b3b0
                { 3738, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15447 }, { "eff0.EffectMiscValue_1", 83 }, { "eff0.ImplicitTarget_0", 43 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 5675: 26 fields, fnv ac229b37
                { 5675, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3573 }, { "eff0.EffectMiscValue_1", 82 }, { "eff0.ImplicitTarget_0", 42 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 2484: 26 fields, fnv 0dc5573a
                { 2484, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2630 }, { "eff0.EffectMiscValue_1", 81 }, { "eff0.ImplicitTarget_0", 41 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8177: 26 fields, fnv c1474072
                { 8177, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5925 }, { "eff0.EffectMiscValue_1", 83 }, { "eff0.ImplicitTarget_0", 43 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8190: 26 fields, fnv 5ee68945
                { 8190, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5929 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.ImplicitTarget_0", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8512: 26 fields, fnv 176a4c9d
                { 8512, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6112 }, { "eff0.EffectMiscValue_1", 83 }, { "eff0.ImplicitTarget_0", 43 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 2894: 26 fields, fnv 1dbabb52
                { 2894, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 3888 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15439 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.EffectRadiusIndex_1", 8 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 66842: 26 fields, fnv 367b9c66
                { 66842, { { "eff0.present", 1 }, { "eff0.Effect", 97 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.EffectSpellClassMask.Flags", 2 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 16222: 49 fields, fnv d9f688c7
                { 16222, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 537399320 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 537399320 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 3606: 26 fields, fnv 12de2463
                { 3606, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1043005964 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8076: 49 fields, fnv 4f1c8918
                { 8076, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 29 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectRadiusIndex_0", 23 }, { "eff1.EffectRadiusIndex_1", 23 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 8072: 26 fields, fnv a88460d3
                { 8072, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", 95 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 52109: 26 fields, fnv 76cd4814
                { 52109, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 317 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 2895: 26 fields, fnv 85ee716c
                { 2895, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 5677: 26 fields, fnv 4c6e0e8a
                { 5677, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 85 }, { "eff0.EffectBasePoints", 16 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8515: 49 fields, fnv d2f26f2b
                { 8515, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 319 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 320 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 23 }, { "eff1.EffectRadiusIndex_1", 23 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 8188: 26 fields, fnv adfba97c
                { 8188, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 8187 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8187: 26 fields, fnv 9fb092bf
                { 8187, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 38 }, { "eff0.EffectBonusCoefficient", 1032402764 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 6474: 26 fields, fnv cfeeefc2
                { 6474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 3600 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 3600: 26 fields, fnv 77354e88
                { 3600, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8178: 26 fields, fnv aa82cfcd
                { 8178, { { "eff0.present", 1 }, { "eff0.Effect", 35 }, { "eff0.EffectAura", 96 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 32982: 72 fields, fnv b5ac8653
                { 32982, { { "eff0.present", 1 }, { "eff0.Effect", 46 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 32186 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 28 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 15438 }, { "eff2.EffectMiscValue_1", 61 }, { "eff2.EffectRadiusIndex_0", 8 }, { "eff2.ImplicitTarget_0", 32 }, { "eff2.EffectIndex", 2 } } },
                { 32186, { { "absent", 1 } } },
                // 57984: 26 fields, fnv b1b17d3d
                { 57984, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 23 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 6 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 12470: 26 fields, fnv e26378a3
                { 12470, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 48 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 10 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13376: 26 fields, fnv 0347e55e
                { 13376, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1023611503 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 8 }, { "eff0.EffectRealPointsPerLevel", 1067030938 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 100446: 72 fields, fnv d831e1e8
                { 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            };
            return prints;
        }

        /// One totem drop of the kit: the spell he casts (triggered, as a totem is put down), the creature it sets down, the
        /// type the retail capture gives it (-1 for none judged: 0 passive, 1 active), its health (-1: a tenth of his
        /// maximum, Mana Tide Totem's rule of 1604), the aura it casts on him and his group (0 for none) with the amounts
        /// of its effects 0 and 1 (-1 for no second), the step's length, and whether the kit judges its body and its cost.
        struct TotemDrop
        {
            uint32 spell;
            uint32 entry;
            int32 type;
            int64 health;
            uint32 aura;
            int64 amount0;
            int64 amount1;
            uint32 ms;
            bool body;
            bool cost;
        };

        /// The drops, in the order of the steps. The amounts are the client's scaling at level 85, worked from the data:
        /// Strength of Earth 8076's two effects 1.24 x 443.0 (the table's row for the spells with no class, 443.0 at level 85)
        /// is 549, Stoneskin 8072 9.2 x 443.0 is 4075.6, held as the aura's amount rounded to the nearest whole number
        /// (CW16), 4076 armor, Flametongue 52109 6 percent, Wrath of Air 2895 5 percent, Mana Spring 5677 0.736 x 443.0
        /// is 326, Windfury 8515 10 and 10, Elemental Resistance 8185 195 (1602's level formula).
        constexpr TotemDrop kDrops[] =
        {
            { 3599, 2523, 1, 5, 0, 0, -1, 6500, true, true },          // Searing Totem: type 1, active
            { 8075, 5874, -1, 5, 8076, 549, 549, 6000, true, true },   // Strength of Earth
            { 8071, 5873, -1, 5, 8072, 4076, -1, 6000, false, true },  // Stoneskin
            { 8227, 5950, -1, 5, 52109, 6, -1, 6000, false, true },    // Flametongue
            { 3738, 15447, -1, 5, 2895, 5, -1, 6000, false, true },    // Wrath of Air
            { 5675, 3573, -1, 5, 5677, 326, -1, 6000, false, true },   // Mana Spring
            { 8512, 6112, -1, 5, 8515, 10, 10, 6000, true, true },     // Windfury
            { 8184, 5927, -1, 5, 8185, 195, -1, 6000, false, false },  // Elemental Resistance (not in the spellbook)
            { 5394, 3527, -1, 5, 0, 0, -1, 2500, true, true },         // Healing Stream
            { 8177, 5925, 0, 5, 0, 0, -1, 2500, true, true },          // Grounding: type 0, passive
            { 8190, 5929, -1, 5, 0, 0, -1, 5600, true, true },         // Magma
            { 2484, 2630, -1, 5, 0, 0, -1, 4400, false, true },        // Earthbind
            { 16190, 10467, -1, -1, 0, 0, -1, 2500, true, false },     // Mana Tide: a tenth of his health
            { 2894, 15439, -1, 3888, 0, 0, -1, 2500, true, true },     // Fire Elemental Totem: the summon's value
        };
        constexpr uint32 kDropCount = uint32(std::size(kDrops));

        /**
         * S1742 `shaman-totem-kit`: the Restoration stage with Tidal Focus rank 1 (593) and Totemic Focus rank 2 (16222, a
         * tier-2 talent put on him by call: -30 percent to the cost and +40 percent to the duration of every totem spell), at 3000 spell power with his
         * crit at none, a friend of his group 25 yards from him (the totems' radius is 40 yards, Elemental Resistance's 30) and
         * a Camel 8 yards ahead with Hit Me (100446) so that no totem's spell misses it. Seventeen steps, each acting at its
         * start; the act reads what the drop before it left (the auras on him and his group, the Camel's slow), ends the totems
         * and the elemental, and drops the next:
         *  0. the stage read (1.5 s);
         *  1-14. a drop each, in the order of the table above: Searing, Strength of Earth, Stoneskin, Flametongue, Wrath of Air,
         *     Mana Spring, Windfury, Elemental Resistance, Healing Stream, Grounding, Magma, Earthbind, Mana Tide, Fire Elemental
         *     Totem (2.5 to 6.5 s each, long enough for an area aura to land and for the pulses to come);
         *  15. the bar of four totem spells set as 1732 sets it (Searing, Stoneskin, Healing Stream, Windfury), Call of the
         *     Elements cast as his client casts it, the four slots read at once (2 s);
         *  16. what is left read and ended (1 s).
         * The cost of a drop is the engine's own Spell::CalculatePowerCost, read in the act before the drop and judged against
         * the client's rule (the spell's percent of his base mana) times 0.70, to a point; a body, a lifetime and an aura are
         * read in the act of the drop or of the step after it.
         *
         * Eight keys (OK when every one holds):
         *  bodies: Searing, Strength of Earth, Windfury, Healing Stream, Grounding, Magma, Mana Tide and Fire Elemental Totem each
         *    set down their creature at his level, his faction, with the unit flag 0x8 the engine sets (the whole word printed), the health the retail capture gives
         *    (5 of 5; a tenth of his maximum for Mana Tide, 3888 for the elemental totem), time left, and the type of Searing
         *    (active) and Grounding (passive);
         *  lifetime: Strength of Earth's totem has 1.4 times the spell's duration (300 000 to 420 000 ms) within 200 ms;
         *  cost: each drop costs its percent of his base mana times 0.70, to a point, and his cost modifiers of it are 70 percent;
         *  auras: the totem auras are on him and on the friend with the client's amounts;
         *  slots: Call of the Elements sets the four totems of the bar in their four slots;
         *  searing: the Searing Bolts that landed are each in the band of the bolt (8 + 3 scaled, 0.167 of his fire spell power);
         *  magma: the pulses that landed are each in the band of the pulse (38 scaled, 0.067 of his fire spell power);
         *  earthbind: the Camel holds Earthbind's slow (3600) with half its run speed and the aura's 5000 ms.
         *
         * `totemKit`: `totemKit=<ok|off>,keys=<n>/8,off=<the keys that failed, joined by +, or ->`. OK at
         * `totemKit=ok,keys=8/8,off=-` on both trees (nothing of it is changed by the wave); a key off on the master names a defect.
         */
        class ShamanTotemKit : public RestorationProofScenario
        {
        public:
            ShamanTotemKit() : RestorationProofScenario("shaman-totem-kit", 1742, "totemKit") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kTidalFocusTalent, 0 } };
            }

            std::vector<uint32> Spells() const override
            {
                return { 3599, 8075, 8071, 8227, 3738, 5675, 2484, 8177, 8190, 5394, 8512, 16190, 2894, 66842 };
            }

            float TargetDistance() const override { return kCamelYards; }
            uint32 TargetAura() const override { return kHitMe; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({ 5394, 5672, 52041, 52042, 98856, 8185, 8184, 16190, 16191, 39610 });
                prints.insert(prints.end(), TotemKitPrints().begin(), TotemKitPrints().end());
                return prints;
            }

            /// The friend of his group, 25 yards from him.
            void AfterStage(Player& p) override
            {
                RestorationProofScenario::AfterStage(p);
                // Totemic Focus rank 2 is a tier-2 talent (5 points in the tree before it): put on him by call, as 1619 does
                PutAura(&p, kTotemicFocusRankTwo);
                m_rec.Note("his " + U(kTotemicFocusRankTwo) + " put on him by call: " + HolderOf(&p, kTotemicFocusRankTwo));
                m_staged = StageFriend(p, kFriendYards);
                m_rec.Note(std::string("the friend, a level ") + U(kFriendLevel) + " mage, " + (m_staged ? "spawned" : "was not spawned") +
                           " in his group, " + std::to_string(int(kFriendYards)) + " yards away");
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(StepMs(k)));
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
                    if (k == 1)
                    {
                        reads["combatRead"] = p->IsInCombat() ? 1 : 0;
                        m_rec.Note(std::string("at the read he is ") + (reads["combatRead"] ? "in" : "out of") + " combat");
                    }
                    if (k == kSteps - 1)
                    {
                        EndTotems(p);
                        EndGuardians(p, kFireElemental);
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                Player* a = Friend();
                if (k == kStageStep)
                {
                    ReadTheStage(*p, a, reads);
                    return;
                }
                // what the drop before this step left: the auras on him and on the friend, the Camel's slow
                if (k >= 2 && k - 2 < kDropCount)
                {
                    ReadLeft(*p, a, camel, kDrops[k - 2], reads);
                }
                EndTotems(p);
                EndGuardians(p, kFireElemental);
                if (k <= kDropCount)
                {
                    DropRow(*p, *camel, kDrops[k - 1], reads);
                }
                else if (k == kCallStep)
                {
                    CallTheElements(*p, k, reads);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, kStageStep, "ok") != 1)
                {
                    return "BUG(staging: the steps did not all run, the friend, Tidal Focus or Totemic Focus rank 2 were not staged as wanted, or his cost modifier was not 70 percent)";
                }
                std::vector<std::pair<std::string, bool> > keys;
                std::string detail;

                // bodies
                bool bodies = true;
                for (uint32 i = 0; i < kDropCount; ++i)
                {
                    TotemDrop const& drop = kDrops[i];
                    uint32 const k = i + 1;
                    if (!drop.body)
                    {
                        continue;
                    }
                    int64 const wantHealth = drop.health < 0 ? Kept(st, kStageStep, "maxHealth") * kManaTidePercent / 100 : drop.health;
                    bool const ok = Kept(st, k, "present") == 1 && Kept(st, k, "entry") == int64(drop.entry) && Kept(st, k, "level") == int64(kFriendLevel) &&
                                    Kept(st, k, "faction") == Kept(st, kStageStep, "faction") && (Kept(st, k, "flags") & kTotemFlag) == kTotemFlag &&
                                    Kept(st, k, "health") == wantHealth && Kept(st, k, "maxHealth") == wantHealth && Kept(st, k, "timeLeft") == 1 &&
                                    (drop.type < 0 || Kept(st, k, "type") == int64(drop.type));
                    bodies = bodies && ok;
                    detail += std::string(detail.empty() ? "" : "; ") + U(drop.entry) + ": type " + std::to_string(Kept(st, k, "type")) + ", level " +
                              std::to_string(Kept(st, k, "level")) + ", flags 0x" + HexOf(Kept(st, k, "flags")) + ", health " +
                              std::to_string(Kept(st, k, "health")) + " of " + std::to_string(Kept(st, k, "maxHealth")) + " (wanted " + std::to_string(wantHealth) + ")" +
                              (ok ? "" : " NOT AS WANTED");
                }
                keys.push_back(std::make_pair("bodies", bodies));

                // lifetime: Strength of Earth's totem, step 2
                int64 const duration = Kept(st, 2, "duration");
                int64 const dataDuration = Kept(st, 2, "dataDuration");
                bool const lifetime = dataDuration == kStrengthOfEarthMs && std::llabs(duration - dataDuration * 14 / 10) <= 200 && duration > dataDuration;
                keys.push_back(std::make_pair("lifetime", lifetime));
                detail += "; Strength of Earth's totem has " + std::to_string(duration) + " ms of the spell's " + std::to_string(dataDuration) + " (times 1.4 is " +
                          std::to_string(dataDuration * 14 / 10) + ")";

                // cost
                bool cost = true;
                std::string costs;
                for (uint32 i = 0; i < kDropCount; ++i)
                {
                    if (!kDrops[i].cost)
                    {
                        continue;
                    }
                    uint32 const k = i + 1;
                    int64 const engine = Kept(st, k, "costEngine");
                    int64 const rule = Kept(st, k, "costRule");
                    bool const ok = engine > 0 && rule > 0 && std::llabs(engine - rule * kCostPercent / 100) <= 1 && engine < rule && Kept(st, k, "costPct") == kCostPercent;
                    cost = cost && ok;
                    costs += std::string(costs.empty() ? "" : ",") + U(kDrops[i].spell) + ":" + std::to_string(engine) + "/" + std::to_string(rule) + (ok ? "" : "!");
                }
                keys.push_back(std::make_pair("cost", cost));
                detail += "; costs (the engine's / the percent of his base mana, wanted at 70 percent) " + costs;

                // auras
                bool auras = true;
                std::string held;
                for (uint32 i = 0; i < kDropCount; ++i)
                {
                    TotemDrop const& drop = kDrops[i];
                    if (!drop.aura)
                    {
                        continue;
                    }
                    uint32 const k = i + 2;
                    bool const second = drop.amount1 >= 0;
                    bool const ok = Kept(st, k, "lHim") == 1 && Kept(st, k, "lFriend") == 1 && Kept(st, k, "lHim0") == drop.amount0 && Kept(st, k, "lFriend0") == drop.amount0 &&
                                    (!second || (Kept(st, k, "lHim1") == drop.amount1 && Kept(st, k, "lFriend1") == drop.amount1));
                    auras = auras && ok;
                    held += std::string(held.empty() ? "" : ",") + U(drop.aura) + ":" + std::to_string(Kept(st, k, "lHim0")) + "/" + std::to_string(Kept(st, k, "lFriend0")) +
                            (second ? "+" + std::to_string(Kept(st, k, "lHim1")) + "/" + std::to_string(Kept(st, k, "lFriend1")) : std::string()) +
                            " (wanted " + std::to_string(drop.amount0) + ")" + (ok ? "" : "!");
                }
                keys.push_back(std::make_pair("auras", auras));
                detail += "; auras on him / the friend " + held;

                // slots
                bool const slots = Kept(st, kCallStep, "cast") == int64(kCall) && Kept(st, kCallStep, "standing") == 4;
                keys.push_back(std::make_pair("slots", slots));
                detail += "; Call of the Elements: cast " + std::to_string(Kept(st, kCallStep, "cast")) + ", " + std::to_string(Kept(st, kCallStep, "standing")) + " of the four slots hold their totem";

                // searing, magma
                keys.push_back(std::make_pair("searing", BoltKey(st, 1, kSearingBolt, "searing", detail)));
                detail += "; his combat state for the Searing Totem: " + std::to_string(Kept(st, 1, "combatBefore")) + " before the drop, " + std::to_string(Kept(st, 1, "combatDrop")) +
                          " at it, " + std::to_string(Kept(st, 1, "combatRead")) + " at the read";
                keys.push_back(std::make_pair("magma", BoltKey(st, 11, kMagmaPulse, "magma", detail)));

                // earthbind
                int64 const before = Kept(st, 12, "rateBefore");
                int64 const after = Kept(st, 13, "ebRate");
                bool const earthbind = Kept(st, 13, "ebHolds") == 1 && before > 0 && std::llabs(after * 2 - before) <= before / 50 + 2 && Kept(st, 13, "ebMax") == kEarthbindMs;
                keys.push_back(std::make_pair("earthbind", earthbind));
                detail += "; the Camel's run speed rate " + std::to_string(before) + " before and " + std::to_string(after) + " after Earthbind's pulse (millionths), the slow " +
                          (Kept(st, 13, "ebHolds") == 1 ? "held" : "not held") + " for " + std::to_string(Kept(st, 13, "ebMax")) + " ms";

                return KitLine("totemKit", keys, detail);
            }

        private:
            static constexpr uint32 kTotemicFocusRankTwo = 16222;      ///< the Restoration tree's totem talent, rank 2 (rank 1 is 16173): -30 percent cost, +40 percent duration
            static constexpr uint32 kHitMe = 100446;
            static constexpr uint32 kCall = 66842;
            static constexpr uint32 kSearingBolt = 3606;
            static constexpr uint32 kMagmaPulse = 8187;
            static constexpr uint32 kEarthbindSlow = 3600;
            static constexpr float kCamelYards = 8.0f;
            static constexpr float kFriendYards = 25.0f;
            static constexpr int64 kCostPercent = 70;                  ///< 100 and Totemic Focus rank 2's -30
            static constexpr int64 kManaTidePercent = 10;              ///< 16190's effect 1: the percent of his health the totem has
            /// The unit flag the engine sets on a totem (UNIT_FLAG_PVP_ATTACKABLE, 0x8: the sniffed totems' whole word). The world rows carry
            /// more bits (UnitFlags 0x10 on the templates, 0x8000 for InhabitType 3 on 15439): a data finding filed on #950.
            static constexpr int64 kTotemFlag = 0x8;
            static constexpr int64 kStrengthOfEarthMs = 300000;
            static constexpr int64 kEarthbindMs = 5000;
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kCallStep = kDropCount + 1;
            static constexpr uint32 kSteps = kDropCount + 3;
            /// The four totem spells of the bar, in the order of his slots (fire, earth, water, air), and what each sets down.
            static constexpr uint32 kBarSpells[4] = { 3599, 8071, 5394, 8512 };
            static constexpr uint32 kBarEntries[4] = { kSearingTotem, kStoneskinTotem, kHealingStreamTotem, kWindfuryTotem };

            bool m_staged = false;

            /// `value` in hexadecimal.
            static std::string HexOf(int64 value)
            {
                char buf[24];
                snprintf(buf, sizeof(buf), "%llx", (unsigned long long)value);
                return buf;
            }

            /// The length of step k.
            static uint32 StepMs(uint32 k)
            {
                if (k == kStageStep)
                {
                    return 1500;
                }
                if (k <= kDropCount)
                {
                    return kDrops[k - 1].ms;
                }
                return k == kCallStep ? 2000 : 1000;
            }

            /// What the stage holds: the friend, his two talents, his faction and maximum health, his cost modifier of a totem spell.
            void ReadTheStage(Player& p, Player* a, std::map<std::string, int64>& reads)
            {
                reads["friend"] = a && m_staged && a->GetGroup() == m_group.get() ? 1 : 0;
                reads["tidal"] = Holds(&p, 16179);
                reads["totemic"] = Holds(&p, 16222);
                reads["faction"] = int64(p.getFaction());
                reads["maxHealth"] = int64(p.GetMaxHealth());
                reads["baseMana"] = int64(p.GetCreateMana());
                reads["costPct"] = ModifiedPercent(p, kBarSpells[0], SPELLMOD_COST);
                reads["durationPct"] = ModifiedPercent(p, kBarSpells[0], SPELLMOD_DURATION);
                reads["ok"] = reads["friend"] == 1 && reads["tidal"] == 1 && reads["totemic"] == 1 && reads["maxHealth"] > 0 && reads["baseMana"] > 0 &&
                              reads["costPct"] == kCostPercent && reads["durationPct"] == 140 ? 1 : 0;
                m_rec.Note("the friend " + std::string(reads["friend"] ? "in" : "not in") + " his group; Tidal Focus " + std::string(reads["tidal"] ? "held" : "not held") +
                           ", Totemic Focus rank 2 " + (reads["totemic"] ? "held" : "not held") + "; his cost modifier of a totem " + std::to_string(reads["costPct"]) +
                           " percent and his duration modifier " + std::to_string(reads["durationPct"]) + " percent; his base mana " + std::to_string(reads["baseMana"]) +
                           ", maximum health " + std::to_string(reads["maxHealth"]));
            }

            /// The aura of `drop` on him and on the friend, with the amounts of its effects 0 and 1, and Earthbind's slow on the Camel.
            void ReadLeft(Player& p, Player* a, Creature* camel, TotemDrop const& drop, std::map<std::string, int64>& reads)
            {
                if (drop.aura)
                {
                    reads["lHim"] = Holds(&p, drop.aura);
                    reads["lFriend"] = Holds(a, drop.aura);
                    reads["lHim0"] = AmountOf(&p, drop.aura, EFFECT_INDEX_0);
                    reads["lFriend0"] = AmountOf(a, drop.aura, EFFECT_INDEX_0);
                    reads["lHim1"] = drop.amount1 >= 0 ? AmountOf(&p, drop.aura, EFFECT_INDEX_1) : -9999;
                    reads["lFriend1"] = drop.amount1 >= 0 ? AmountOf(a, drop.aura, EFFECT_INDEX_1) : -9999;
                    m_rec.Note("the totem's " + U(drop.aura) + " on him " + std::to_string(reads["lHim"]) + " (amount " + std::to_string(reads["lHim0"]) + "), on the friend " +
                               std::to_string(reads["lFriend"]) + " (amount " + std::to_string(reads["lFriend0"]) + ")");
                }
                if (drop.spell == 2484 && camel)
                {
                    SpellAuraHolder* holder = camel->Auras().GetSpellAuraHolder(kEarthbindSlow);
                    reads["ebHolds"] = holder ? 1 : 0;
                    reads["ebMax"] = holder ? int64(holder->GetAuraMaxDuration()) : -1;
                    reads["ebRate"] = int64(std::lround(camel->GetSpeedRate(MOVE_RUN) * 1000000.0f));
                    m_rec.Note("the Camel's " + U(kEarthbindSlow) + ": " + (holder ? "held" : "not held") + ", its run speed rate " + std::to_string(reads["ebRate"]) + " millionths");
                }
            }

            /// The drop of `drop`: his mana full, its cost read both ways, the bands of what it will hit read, then the drop, the
            /// totem read in its slot and what the spell gives it.
            void DropRow(Player& p, Creature& camel, TotemDrop const& drop, std::map<std::string, int64>& reads)
            {
                p.SetPower(POWER_MANA, p.GetMaxPower(POWER_MANA));
                SpellEntry const* info = sSpellStore.LookupEntry(drop.spell);
                reads["costEngine"] = CostEngineOf(p, drop.spell);
                reads["costRule"] = CostRuleOf(p, drop.spell);
                reads["costPct"] = ModifiedPercent(p, drop.spell, SPELLMOD_COST);
                reads["dataDuration"] = info ? int64(GetSpellDuration(info)) : -1;
                if (drop.spell == 3599 || drop.spell == 8190)
                {
                    uint32 const hit = drop.spell == 3599 ? kSearingBolt : kMagmaPulse;
                    DamageBand const band = DamageBandOf(p, camel, hit, EFFECT_INDEX_0, SPELL_DIRECT_DAMAGE);
                    reads["lo"] = band.known ? band.low : 0;
                    reads["hi"] = band.known ? band.high : 0;
                    m_rec.Note("the band of " + U(hit) + ": " + std::to_string(reads["lo"]) + " to " + std::to_string(reads["hi"]) + " (scaled base " + std::to_string(band.points) +
                               ", spread " + std::to_string(band.spread) + ", his fire spell power " + std::to_string(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_FIRE)) + ")");
                }
                if (drop.spell == 2484)
                {
                    reads["rateBefore"] = int64(std::lround(camel.GetSpeedRate(MOVE_RUN) * 1000000.0f));
                }
                if (drop.spell == 3599)
                {
                    // Searing Totem picks no victim while its owner and it are out of combat (SearingTotem.cpp, PickSearingVictim): he and the
                    // Camel are put in combat with each other before the drop. No other key reads a combat state or needs him out of combat.
                    reads["combatBefore"] = p.IsInCombat() ? 1 : 0;
                    camel.Combat().AddThreat(&p);
                    camel.Combat().SetInCombatWith(&p);
                    p.Combat().SetInCombatWith(&camel);
                    reads["combatDrop"] = p.IsInCombat() ? 1 : 0;
                    m_rec.Note(std::string("he and the Camel put in combat for the Searing Totem: he was ") + (reads["combatBefore"] ? "in" : "out of") + " combat, now " +
                               (reads["combatDrop"] ? "in" : "out of") + " it");
                }
                DropTotem(p, drop.spell);
                Totem* totem = FirstTotem(p);
                TotemRead const read = ReadTotem(totem);
                reads["present"] = read.present ? 1 : 0;
                reads["entry"] = int64(read.entry);
                reads["type"] = int64(read.type);
                reads["level"] = int64(read.level);
                reads["faction"] = int64(read.faction);
                reads["flags"] = int64(read.flags);
                reads["health"] = int64(read.health);
                reads["maxHealth"] = int64(read.maxHealth);
                reads["timeLeft"] = read.hasTimeLeft ? 1 : 0;
                reads["duration"] = totem ? int64(totem->GetTotemDuration()) : -1;
                m_rec.Note(U(drop.spell) + " dropped: cost " + std::to_string(reads["costEngine"]) + " (the percent of his base mana " + std::to_string(reads["costRule"]) +
                           ", his modifiers " + std::to_string(reads["costPct"]) + " percent), duration " + std::to_string(reads["duration"]) + " of the spell's " +
                           std::to_string(reads["dataDuration"]) + "; " + TotemText(read));
            }

            /// The bar of four totem spells (Player::addActionButton, as 1732 sets it) and Call of the Elements cast as his client casts it;
            /// the four slots read at once.
            void CallTheElements(Player& p, uint32 k, std::map<std::string, int64>& reads)
            {
                int64 placed = 0;
                for (uint32 i = 0; i < std::size(kBarSpells); ++i)
                {
                    placed += p.addActionButton(p.GetTalentMgr().ActiveSpec(), uint8(ACTION_BUTTON_SHAMAN_TOTEMS_BAR + i), kBarSpells[i], ACTION_BUTTON_SPELL) ? 1 : 0;
                }
                reads["buttons"] = placed;
                p.SetPower(POWER_MANA, p.GetMaxPower(POWER_MANA));
                p.Casting().RemoveSpellCooldown(kCall, true);
                reads["cast"] = int64(CastAsHandler(&p, kCall, &p, uint8(k + 1)));
                int64 standing = 0;
                for (uint32 slot = 0; slot < std::size(kBarEntries); ++slot)
                {
                    Totem* totem = TotemIn(p, slot);
                    standing += totem && totem->GetEntry() == kBarEntries[slot] ? 1 : 0;
                }
                reads["standing"] = standing;
                m_rec.Note("Call of the Elements: " + std::to_string(placed) + " buttons placed, cast " + std::to_string(reads["cast"]) + ", " + std::to_string(standing) +
                           " of the four slots hold the bar's totem");
            }

            /// Whether the damage logs of `spell` the totem dealt the Camel in step k's windows are each in the band the drop read: at
            /// least one landed, a plain one in the band, a critical one in half as much again (a spell crit). `detail` takes the numbers.
            bool BoltKey(St const& st, uint32 k, uint32 spell, char const* name, std::string& detail) const
            {
                int64 const lo = Kept(st, k, "lo");
                int64 const hi = Kept(st, k, "hi");
                std::vector<DamageLog> const logs = DamageLogsOf(k, spell);
                uint32 landed = 0;
                bool inBand = lo > 0 && hi >= lo;
                std::string amounts;
                for (size_t i = 0; i < logs.size(); ++i)
                {
                    if (logs[i].target != st.target.GetRawValue())
                    {
                        continue;
                    }
                    ++landed;
                    int64 const amount = int64(logs[i].damage) + int64(logs[i].absorbed) + int64(logs[i].resisted);
                    bool const fits = logs[i].crit ? WithinBand(amount, lo + lo / 2, hi + hi / 2) : WithinBand(amount, lo, hi);
                    inBand = inBand && fits;
                    amounts += std::string(amounts.empty() ? "" : "+") + std::to_string(amount) + (logs[i].crit ? "c" : "");
                }
                detail += std::string("; ") + name + ": " + U(landed) + " hits (" + (amounts.empty() ? std::string("none") : amounts) + ") against " + std::to_string(lo) + " to " + std::to_string(hi);
                return landed >= 1 && inBand;
            }
        };
    }

    void RegisterShamanTotemKitScenarios(Runner& r)
    {
        r.Register(new ShamanTotemKit());
    }
}
