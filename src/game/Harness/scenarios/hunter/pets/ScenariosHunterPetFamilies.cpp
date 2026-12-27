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

#include "Harness/StagedHunterPet.h"
#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"
#include "spells/data/SpellAuraDefines.h"

#include <string>
#include <vector>

/**
 * @file ScenariosHunterPetFamilies.cpp
 * @brief The scenario of the abilities of the pet families (2695): every ability that leaves an aura, by its aura type
 * and amount.
 */

namespace Harness
{
    namespace
    {
        /// Who the ability is cast at and who holds what it leaves.
        enum On { ON_PET, ON_CAMEL, ON_HUNTER };

        /// One effect an ability leaves: the aura's spell (0 ends the list), its effect, its type and its amount (all
        /// stacks together), from the 4.3.4 client data.
        struct Left
        {
            uint32 aura;
            uint8 effect;
            uint32 type;
            int32 amount;
        };

        struct Ability
        {
            uint32 spell;
            On cast;                                    ///< ON_PET or ON_CAMEL: the unit it is cast at
            On holds;                                   ///< the unit that holds what it leaves
            uint8 casts;                                ///< casts in a row, for a debuff that stacks
            Left left[3];
        };

        // 90364 and 93435 scale: coefficient 1.32 and 1.24 by 443, the value of level 85. 90363's resistance is the
        // shared raid buffs' formula at 85, halved. Not here: the abilities that leave no aura (26090, 50318 and
        // 50479 interrupt, 93434 throws back).
        constexpr Ability kAbilities[] =
        {
            { 24604, ON_PET, ON_HUNTER, 1, { { 24604, 0, 290, 5 } } },
            { 93435, ON_PET, ON_HUNTER, 1, { { 93435, 0, 29, 549 }, { 93435, 1, 29, 549 } } },
            { 90364, ON_PET, ON_HUNTER, 1, { { 90364, 0, 29, 585 } } },
            { 50498, ON_CAMEL, ON_CAMEL, 3, { { 95467, 0, 101, -12 } } },
            { 35387, ON_CAMEL, ON_CAMEL, 1, { { 95466, 0, 101, -4 } } },
            { 50285, ON_CAMEL, ON_CAMEL, 1, { { 54404, 0, 342, -20 } } },
            { 90314, ON_CAMEL, ON_CAMEL, 1, { { 90315, 0, 342, -20 } } },
            { 50256, ON_PET, ON_CAMEL, 1, { { 50256, 0, 79, -10 } } },
            { 24423, ON_PET, ON_CAMEL, 1, { { 24423, 1, 79, -10 } } },
            { 34889, ON_CAMEL, ON_CAMEL, 1, { { 34889, 0, 87, 8 } } },
            { 24844, ON_CAMEL, ON_CAMEL, 1, { { 24844, 0, 87, 8 } } },
            { 35290, ON_CAMEL, ON_CAMEL, 1, { { 35290, 0, 255, 30 } } },
            { 50271, ON_CAMEL, ON_CAMEL, 1, { { 50271, 0, 255, 30 } } },
            { 50518, ON_CAMEL, ON_CAMEL, 1, { { 50518, 0, 87, 4 } } },
            { 55749, ON_CAMEL, ON_CAMEL, 1, { { 55749, 0, 87, 4 } } },
            { 50274, ON_CAMEL, ON_CAMEL, 1, { { 50274, 0, 216, -30 } } },
            { 58604, ON_CAMEL, ON_CAMEL, 1, { { 58604, 0, 216, -25 } } },
            { 54680, ON_CAMEL, ON_CAMEL, 1, { { 54680, 0, 118, -25 } } },
            { 90339, ON_PET, ON_PET, 1, { { 90339, 0, 87, -50 } } },
            { 26064, ON_PET, ON_PET, 1, { { 26064, 0, 87, -50 } } },
            { 91644, ON_CAMEL, ON_CAMEL, 1, { { 91644, 0, 67, 0 }, { 91644, 1, 278, 0 } } },
            { 50541, ON_CAMEL, ON_CAMEL, 1, { { 50541, 0, 67, 0 }, { 50541, 1, 278, 0 } } },
            { 50245, ON_CAMEL, ON_CAMEL, 1, { { 50245, 0, 26, 0 } } },
            { 4167, ON_CAMEL, ON_CAMEL, 1, { { 4167, 0, 26, 0 } } },
            { 54706, ON_CAMEL, ON_CAMEL, 1, { { 54706, 0, 26, 0 } } },
            { 96201, ON_CAMEL, ON_CAMEL, 1, { { 96201, 0, 12, 0 } } },
            { 56626, ON_CAMEL, ON_CAMEL, 1, { { 56626, 0, 12, 1 } } },
            { 50519, ON_CAMEL, ON_CAMEL, 1, { { 50519, 0, 12, 0 } } },
            { 50433, ON_CAMEL, ON_CAMEL, 1, { { 50433, 0, 33, -50 } } },
            { 35346, ON_CAMEL, ON_CAMEL, 1, { { 35346, 0, 33, -50 } } },
            { 90327, ON_CAMEL, ON_CAMEL, 1, { { 90327, 0, 26, 0 } } },
            { 90337, ON_CAMEL, ON_CAMEL, 1, { { 90337, 0, 12, 0 }, { 90337, 1, 5, 0 } } },
            { 90363, ON_PET, ON_HUNTER, 1, { { 90363, 0, 137, 5 }, { 90363, 1, 143, 97 } } },
            { 97229, ON_PET, ON_HUNTER, 1, { { 97229, 0, 290, 5 } } },
            { 54644, ON_CAMEL, ON_CAMEL, 1, { { 54644, 0, 33, -50 } } },
            { 57386, ON_CAMEL, ON_CAMEL, 1, { { 57386, 0, 255, 30 } } },
            { 90309, ON_PET, ON_HUNTER, 1, { { 90309, 0, 290, 5 } } },
            { 90328, ON_PET, ON_PET, 1, { { 90328, 0, 16, 375 }, { 90328, 1, 33, -50 }, { 90328, 2, 79, 20 } } },
            { 24450, ON_PET, ON_PET, 1, { { 24450, 0, 16, 425 }, { 24450, 1, 33, -50 }, { 24450, 2, 79, 20 } } },
            { 90355, ON_PET, ON_HUNTER, 1, { { 90355, 0, 192, 30 }, { 90355, 1, 61, 30 }, { 90355, 2, 65, 30 } } },
        };

        constexpr uint32 kAbilityCount = uint32(sizeof(kAbilities) / sizeof(kAbilities[0]));

        /**
         * S2695 `hunter-pet-families`: a level 85 orc hunter with no talents and a cat 4 yd from the Camel. One step
         * for each ability of kAbilities: the Camel's diminishing returns cleared, the pet casts it, triggered, its
         * special and magic hit rolls forced to land; 900 ms later each effect it leaves is read by aura type and
         * amount and taken off again. `bad=<the abilities with a wrong or missing effect, by spell id>`, or `bad=none`.
         */
        class HunterPetFamilies : public StagedHunterPetScenario
        {
        public:
            HunterPetFamilies() : StagedHunterPetScenario("hunter-pet-families", 2695, "hunterPetFamilies") {}

        protected:
            static constexpr uint32 kStepMs = 1200;
            static constexpr uint32 kReadMs = 900;
            static constexpr uint32 kRolls = 8;         ///< armed of each kind: a cast and what it triggers

            float TargetDistance() const override { return 8.0f; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kAbilityCount + 1, WaitRead(kStepMs, kReadMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints({
// 24604: 26 fields, fnv 38facd21
{ 24604, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 93435: 49 fields, fnv b2d9fdf6
{ 93435, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 29 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 90364: 26 fields, fnv f6757d9d
{ 90364, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50498: 26 fields, fnv 8e5ff066
{ 50498, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 95467 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 95467: 26 fields, fnv e7147b3e
{ 95467, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35387: 26 fields, fnv 9f62f489
{ 35387, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 95466 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 95466: 26 fields, fnv e7147b3e
{ 95466, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50285: 26 fields, fnv 374f1446
{ 50285, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectTriggerSpell", 54404 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54404: 26 fields, fnv 482b8ec8
{ 54404, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 342 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 8 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90314: 26 fields, fnv bb06d3a5
{ 90314, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectTriggerSpell", 90315 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90315: 26 fields, fnv 482b8ec8
{ 90315, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 342 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 8 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50256: 26 fields, fnv 6d1a5bc0
{ 50256, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 24423: 49 fields, fnv aebad609
{ 24423, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 8 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", -10 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 34889: 26 fields, fnv d49e7222
{ 34889, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 24844: 26 fields, fnv d49e7222
{ 24844, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35290: 26 fields, fnv ab5c850f
{ 35290, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 255 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50271: 26 fields, fnv ab5c850f
{ 50271, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 255 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50518: 26 fields, fnv 0e05014a
{ 50518, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55749: 26 fields, fnv 0e05014a
{ 55749, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50274: 26 fields, fnv e8348a0a
{ 50274, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 216 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 29 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58604: 49 fields, fnv 9b3c67d2
{ 58604, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 216 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 58605 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58605: 26 fields, fnv d2d3f971
{ 58605, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 2 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54680: 26 fields, fnv 6f23ff9c
{ 54680, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90339: 26 fields, fnv 7d1862da
{ 90339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 26064: 26 fields, fnv 7d1862da
{ 26064, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91644: 49 fields, fnv 3bf8eaa7
{ 91644, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 67 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 278 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 3 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50541: 49 fields, fnv 3bf8eaa7
{ 50541, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 67 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 278 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 3 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50245: 26 fields, fnv 73d36d68
{ 50245, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 4167: 26 fields, fnv 87b9776d
{ 4167, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 7 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54706: 26 fields, fnv 87b9776d
{ 54706, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 7 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 96201: 26 fields, fnv 8e0a4500
{ 96201, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56626: 26 fields, fnv 867eb8dc
{ 56626, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50519: 26 fields, fnv 8e0a4500
{ 50519, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50433: 26 fields, fnv 5ca4e43e
{ 50433, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35346: 26 fields, fnv 5ca4e43e
{ 35346, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90327: 26 fields, fnv 73d36d68
{ 90327, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90337: 49 fields, fnv 38c01473
{ 90337, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 2 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 90363: 49 fields, fnv 15b3300e
{ 90363, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 15 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 143 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 124 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 97229: 26 fields, fnv 38facd21
{ 97229, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54644: 49 fields, fnv 3bcd0295
{ 54644, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 54689 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54689: 26 fields, fnv d2d3f971
{ 54689, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 2 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57386: 26 fields, fnv ab5c850f
{ 57386, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 255 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90309: 26 fields, fnv 38facd21
{ 90309, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90328: 72 fields, fnv d2eaf903
{ 90328, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 16 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1084227584 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 33 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 65 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 24450: 72 fields, fnv 84a6c097
{ 24450, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 16 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1084227584 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 33 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 65 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 90355: 72 fields, fnv 9585b365
{ 90355, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 192 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 61 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 65 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 12 }, { "eff2.ImplicitTarget_0", 56 }, { "eff2.EffectIndex", 2 } } },
// 95809: 26 fields, fnv f73d524f
{ 95809, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
                AppendPetPrints(prints, FAMILY_CAT);
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k > kAbilityCount || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    if (!atRead)
                    {
                        BuildHunterPet(*p, PetPlan());
                    }
                    return;
                }
                Pet* pet = PetOf(*p);
                if (!pet)
                {
                    return;
                }
                Ability const& ability = kAbilities[k - 1];
                if (!atRead)
                {
                    Cast(*pet, *camel, ability);
                    return;
                }
                Judge(*p, *pet, *camel, ability);
                if (k == kAbilityCount)
                {
                    EndPet(*p);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_judged != kAbilityCount)
                {
                    return "BUG(only " + std::to_string(m_judged) + " abilities were read)";
                }
                std::string const value = "bad=" + (m_bad.empty() ? std::string("none") : m_bad);
                return value + (m_bad.empty() ? "(OK: " : "(BUG: ") +
                       "each family ability leaves the client's aura at its amount)";
            }

        private:
            static void Cast(Pet& pet, Creature& camel, Ability const& ability)
            {
                camel.Auras().ClearDiminishings();
                camel.SetHealth(camel.GetMaxHealth());
                SetPetFocus(pet, 100);
                DropForced();
                for (uint32 n = 0; n < kRolls; ++n)
                {
                    Force(pet, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(pet, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(pet, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    Force(pet, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                }
                Unit* target = ability.cast == ON_PET ? static_cast<Unit*>(&pet) : static_cast<Unit*>(&camel);
                for (uint32 n = 0; n < ability.casts; ++n)
                {
                    pet.CastSpell(target, ability.spell, true);
                }
            }

            void Judge(Player& p, Pet& pet, Creature& camel, Ability const& ability)
            {
                Unit& holds = ability.holds == ON_PET ? static_cast<Unit&>(pet)
                                                      : ability.holds == ON_CAMEL ? static_cast<Unit&>(camel)
                                                                                  : static_cast<Unit&>(p);
                bool right = true;
                for (Left const& left : ability.left)
                {
                    if (!left.aura)
                    {
                        break;
                    }
                    SpellAuraHolder const* holder = holds.Auras().GetSpellAuraHolder(left.aura);
                    Aura const* aura = holder ? holder->GetAuraByEffectIndex(SpellEffectIndex(left.effect)) : NULL;
                    if (!aura || uint32(aura->GetModifier()->m_auraname) != left.type ||
                        aura->GetModifier()->m_amount != left.amount)
                    {
                        right = false;
                        m_rec.Note(U(ability.spell) + " effect " + U(uint32(left.effect)) + ": " +
                                   (aura ? "amount " + std::to_string(aura->GetModifier()->m_amount)
                                         : std::string("no aura")));
                    }
                }
                if (!right)
                {
                    m_bad += (m_bad.empty() ? "" : "/") + std::to_string(ability.spell);
                }
                ++m_judged;
                DropForced();
                Unit* const units[] = { &p, &pet, &camel };
                for (Unit* unit : units)
                {
                    unit->Auras().RemoveAurasDueToSpell(ability.spell);
                    for (Left const& left : ability.left)
                    {
                        if (left.aura)
                        {
                            unit->Auras().RemoveAurasDueToSpell(left.aura);
                        }
                    }
                }
            }

            uint32 m_judged = 0;
            std::string m_bad;
        };
    }

    void RegisterHunterPetFamiliesScenarios(Runner& r)
    {
        r.Register(new HunterPetFamilies());
    }
}
