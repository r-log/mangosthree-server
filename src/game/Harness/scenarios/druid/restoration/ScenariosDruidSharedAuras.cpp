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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"
#include "data/dbc/DBCStructure.h"
#include "spells/SpellModMgr.h"
#include "spells/data/SpellMgr.h"

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidSharedAuras.cpp
 * @brief Auras that pass from one holder to the next, or stay: Faerie Fire between two druids, Malorne's mana, the
 * jumped Rejuvenation, Nature's Bounty's buff, Nature's Swiftness and Lifebloom in Tree of Life (3035).
 */

namespace Harness
{
    namespace
    {
        /**
         * S3035 `druid-shared-auras`: a level 85 night elf druid of the Restoration tree with Nature's Bounty rank 3
         * (17076), a second druid and a priest. He puts two Faerie Fires (770) on the Camel and the second druid one
         * more; he holds Malorne's two bonuses (37288, 37295), their chances forced, and casts Healing Touch and
         * Moonfire; he counts his Rejuvenations with one of them a jumped one (70691) and then loses the talent; with
         * Nature's Swiftness (17116) and Predator's Swiftness (69369) both on him he casts Healing Touch, and with both
         * on him again Entangling Roots at the Camel, as his client does; his
         * Lifebloom on the second druid becomes Tree of Life's (94447) 1.4 s later, cast once he has taken that form.
         *
         * `faerie=<stacks>/<whose: first or second>,mana=<mana gained by a Healing Touch>/<by a
         * Moonfire>,jump=<units the cast 70691 reached>/<96206 held with it as the third unit>,talent=<96206 held once
         * 17076 is gone>,swift=<17116 held or spent after the Healing
         * Touch>/<after the Entangling Roots>,tick=<carried or new>(<ms to the old
         * Lifebloom's next tick>/<ms to the new one's>)`. OK at
         * `faerie=3/second,mana=yes/yes,jump=1/yes,talent=no,swift=spent/held,tick=carried(...)`.
         */
        class DruidSharedAuras : public DruidProofScenario
        {
        public:
            DruidSharedAuras() : DruidProofScenario("druid-shared-auras", 3035, "druidSharedAuras") {}

        protected:
            bool Heals() const override { return true; }
            bool TakesDamage() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kRestoration, { kBounty3 });
            }

            std::vector<uint32> KitSpells() const override
            {
                return { kRejuvenation, kHealingTouch, kLifebloom, kFaerieFire, kMoonfire, kRoots };
            }

            std::vector<Step> Steps() const override { return { Wait(kPartMs), Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 33891: 49 fields, fnv 571e79d4
{ 33891, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 81098: 49 fields, fnv 4a78d7be
{ 81098, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 94447 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 68719476736 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5420: 49 fields, fnv 96c2f7bc
{ 5420, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 136 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 101 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.EffectSpellClassMask.Flags", 288230444871188560 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 16833: 49 fields, fnv 59b4dba3
{ 16833, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 527769339428864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 281474976710656 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 17076: 49 fields, fnv 1a668190
{ 17076, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 17075: 49 fields, fnv aa60ea43
{ 17075, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 17074: 49 fields, fnv 1b9621c2
{ 17074, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 774: 49 fields, fnv 4fb4315b
{ 774, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 189 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 70691: 26 fields, fnv 244af99c
{ 70691, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 18 }, { "eff0.ImplicitTarget_1", 31 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33763: 49 fields, fnv 5004a2a1
{ 33763, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1049716851 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 94447: 49 fields, fnv de1e3c17
{ 94447, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1052099215 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5185: 26 fields, fnv 75b6df2a
{ 5185, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectBonusCoefficient", 1062098436 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 69369: 49 fields, fnv bd2022e1
{ 69369, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 144115325783245409 }, { "eff0.EffectSpellClassMask.Flags2", 16809984 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 144115325783245409 }, { "eff1.EffectSpellClassMask.Flags2", 16809984 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 17116: 72 fields, fnv 0a932387
{ 17116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 144115325783245409 }, { "eff0.EffectSpellClassMask.Flags2", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 144115188075855968 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 64 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 770: 26 fields, fnv c80073e3
{ 770, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 91565 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91565: 49 fields, fnv f0db3011
{ 91565, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 25 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 8921: 49 fields, fnv 1aa220b6
{ 8921, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1043878380 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 37288: 26 fields, fnv 1967d4a8
{ 37288, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 527769339428864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 37295: 26 fields, fnv 1967d4a8
{ 37295, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 527769339428864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 37238: 26 fields, fnv 2aa3b097
{ 37238, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 120 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 96206: 26 fields, fnv 638d9671
{ 96206, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 144115188075855872 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85101: 26 fields, fnv 09f03e36
{ 85101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 134 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87305: 49 fields, fnv c86cfbce
{ 87305, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 432345572817502432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96429: 26 fields, fnv 05e31643
{ 96429, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790688 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77495: 49 fields, fnv a90c78e6
{ 77495, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1067450368 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 125 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 100977: 49 fields, fnv 57682f0e
{ 100977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff0.EffectSpellClassMask.Flags2", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 128 }, { "eff1.EffectSpellClassMask.Flags2", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33778: 26 fields, fnv 9f4b84ba
{ 33778, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81097: 72 fields, fnv c1ec17d3
{ 81097, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 576 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 512 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 339: 26 fields, fnv 73d36d68
{ 339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    m_second = FriendCaster(CLASS_DRUID);
                    m_priest = FriendCaster(CLASS_PRIEST);
                }
                Need(m_second && m_priest, "the second druid and the priest");
                if (!m_second || !m_priest)
                {
                    return;
                }
                if (k == 0)
                {
                    Faerie(*p, *camel);
                    Malorne(*p, *camel);
                    Bounty(*p);
                    Swiftness(*p, *camel);
                    p->CastSpell(m_second, kLifebloom, true);
                }
                else
                {
                    Lifebloom(*p);
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_missed.empty() || m_tick.empty())
                {
                    return "INVALID(did not hold:" + m_missed + ")";
                }
                std::string const value = "faerie=" + m_faerie + ",mana=" + m_mana + ",jump=" + m_jump + ",talent=" +
                                          m_talent + ",swift=" + m_swift + ",tick=" + m_tick;
                bool const ok = value.compare(0, std::string(kWanted).size(), kWanted) == 0;
                return value + (ok ? "(OK: " : "(BUG: ") + "a second druid takes Faerie Fire's stacks over, the "
                       "Malorne mana comes from any spell, the jumped Rejuvenation counts, the talent takes its buff "
                       "with it, Predator's Swiftness keeps Nature's for what gets no bonus and the Lifebloom keeps "
                       "its tick)";
            }

        private:
            static constexpr char const* kWanted =
                "faerie=3/second,mana=yes/yes,jump=1/yes,talent=no,swift=spent/held,tick=carried";
            static constexpr uint32 kRejuvenation = 774;
            static constexpr uint32 kJumped = 70691;
            static constexpr uint32 kHealingTouch = 5185;
            static constexpr uint32 kLifebloom = 33763;
            static constexpr uint32 kTreeLifebloom = 94447;
            static constexpr uint32 kFaerieFire = 770;
            static constexpr uint32 kFaerieDebuff = 91565;
            static constexpr uint32 kMoonfire = 8921;
            static constexpr uint32 kBounty3 = 17076;
            static constexpr uint32 kBountyBuff = 96206;
            static constexpr uint32 kMalorneHelpful = 37288;
            static constexpr uint32 kMalorneHarmful = 37295;
            static constexpr uint32 kSwiftness = 17116;
            static constexpr uint32 kPredator = 69369;
            static constexpr uint32 kRoots = 339;
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kPartMs = 1400;         ///< past Lifebloom's first tick, short of its second
            static constexpr uint32 kActMs = 1500;

            Player* m_second = NULL;
            Player* m_priest = NULL;
            std::string m_faerie;
            std::string m_mana;
            std::string m_jump;
            std::string m_talent;
            std::string m_swift;
            std::string m_tick;
            std::string m_missed;       ///< the parts of the stage that did not hold, each in brackets

            void Need(bool held, char const* part)
            {
                if (!held)
                {
                    m_missed += std::string(" [") + part + "]";
                }
            }

            /// His `spell` on `target`, every magic hit roll of it landing.
            void Landing(Player& p, Unit& target, uint32 spell)
            {
                DropForced();
                for (uint32 n = 0; n < 3; ++n)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                }
                p.CastSpell(&target, spell, true);
                DropForced();
            }

            void Faerie(Player& p, Creature& camel)
            {
                Landing(p, camel, kFaerieFire);
                Landing(p, camel, kFaerieFire);
                Landing(*m_second, camel, kFaerieFire);
                SpellAuraHolder* debuff = camel.Auras().GetSpellAuraHolder(kFaerieDebuff);
                Need(debuff != NULL, "Faerie Fire's debuff on the Camel");
                if (!debuff)
                {
                    return;
                }
                m_faerie = std::to_string(debuff->GetStackAmount()) + "/" +
                           (debuff->GetCasterGuid() == m_second->GetObjectGuid() ? "second" : "first");
                m_rec.Note("faerie=" + m_faerie);
            }

            void Malorne(Player& p, Creature& camel)
            {
                for (uint32 bonus : { kMalorneHelpful, kMalorneHarmful })
                {
                    p.CastSpell(&p, bonus, true);
                    Need(p.Auras().HasAura(bonus), "a Malorne bonus on him");
                }
                SetMana(p, 1);                      // a percentage: room for the mana to show
                ForceProcs(p, kMalorneHelpful, true);
                uint32 mana = p.GetPower(POWER_MANA);
                p.CastSpell(&p, kHealingTouch, true);
                DropForcedProcs();
                bool const helpful = p.GetPower(POWER_MANA) > mana;
                ForceProcs(p, kMalorneHarmful, true);
                mana = p.GetPower(POWER_MANA);
                Landing(p, camel, kMoonfire);
                DropForcedProcs();
                m_mana = std::string(Word(helpful)) + "/" + Word(p.GetPower(POWER_MANA) > mana);
                p.Auras().RemoveAurasDueToSpell(kMalorneHelpful);
                p.Auras().RemoveAurasDueToSpell(kMalorneHarmful);
                m_rec.Note("mana=" + m_mana);
            }

            void Bounty(Player& p)
            {
                ObjectGuid const his = p.GetObjectGuid();
                p.CastSpell(&p, kRejuvenation, true);
                p.CastSpell(m_second, kRejuvenation, true);
                p.CastSpell(m_priest, kJumped, true);
                uint32 reached = 0;
                Unit* const around[] = { &p, m_second, m_priest };
                for (Unit* unit : around)
                {
                    reached += unit->Auras().GetSpellAuraHolder(kJumped, his) ? 1 : 0;
                }
                m_jump = std::to_string(reached) + "/" + Word(p.Auras().HasAura(kBountyBuff));
                // the talent part starts from three plain Rejuvenations, whatever the jump left
                Unrejuvenate(around);
                for (Unit* unit : around)
                {
                    p.CastSpell(unit, kRejuvenation, true);
                }
                bool const before = p.Auras().HasAura(kBountyBuff);
                p.removeSpell(kBounty3, false, false);
                m_talent = Word(p.Auras().HasAura(kBountyBuff));
                Need(before, "96206 with Rejuvenation on three");
                Need(!p.HasSpell(kBounty3), "Nature's Bounty unlearned");
                Unrejuvenate(around);
                m_rec.Note("jump=" + m_jump + " talent=" + m_talent);
            }

            /// Rejuvenation and the jumped one off each of `units`.
            static void Unrejuvenate(Unit* const (&units)[3])
            {
                for (Unit* unit : units)
                {
                    unit->Auras().RemoveAurasDueToSpell(kRejuvenation);
                    unit->Auras().RemoveAurasDueToSpell(kJumped);
                }
            }

            void Swiftness(Player& p, Creature& camel)
            {
                std::string const heal = Instant(p, p, kHealingTouch);
                m_swift = heal + "/" + Instant(p, camel, kRoots);
                camel.Auras().RemoveAurasDueToSpell(kRoots);
                m_rec.Note("swift=" + m_swift);
            }

            /// Whether 17116 is held or spent once he has cast `spell` at `target` as his client does with 17116 and
            /// 69369 both on him.
            std::string Instant(Player& p, Unit& target, uint32 spell)
            {
                // the spell spent before this one left 17116 on cooldown
                ReadyAgain(p, kSwiftness);
                p.CastSpell(&p, kSwiftness, true);
                p.CastSpell(&p, kPredator, true);
                Need(p.Auras().HasAura(kSwiftness) && p.Auras().HasAura(kPredator), "17116 and 69369 on him");
                p.SetHealth(p.GetMaxHealth() / 10);
                p.SetPower(POWER_MANA, p.GetMaxPower(POWER_MANA));
                ReadyAgain(p, spell);
                DropForced();
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                p.CastSpell(&target, spell, false);
                DropForced();
                std::string const left = p.Auras().HasAura(kSwiftness) ? "held" : "spent";
                Need(!p.Auras().HasAura(kPredator),
                     spell == kRoots ? "the Entangling Roots cast" : "the Healing Touch cast");
                p.Casting().InterruptNonMeleeSpells(false);
                p.Auras().RemoveAurasDueToSpell(kSwiftness);
                p.Auras().RemoveAurasDueToSpell(kPredator);
                return left;
            }

            /// The milliseconds to the next tick of the periodic effect of `spell` he holds on the second druid; -1
            /// when he holds none there.
            int32 NextTick(Player& p, uint32 spell) const
            {
                SpellAuraHolder* holder = m_second->Auras().GetSpellAuraHolder(spell, p.GetObjectGuid());
                Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                return aura ? aura->GetPeriodicTimer() : -1;
            }

            void Lifebloom(Player& p)
            {
                // 94447 is cast in Tree of Life only (its caster aura, 33891)
                Need(EnterForm(p, kTree), "Tree of Life");
                int32 const before = NextTick(p, kLifebloom);
                p.CastSpell(m_second, kTreeLifebloom, true);
                int32 const after = NextTick(p, kTreeLifebloom);
                Need(before > 0, "the old Lifebloom's tick");
                Need(after > 0, "the Tree of Life's Lifebloom");
                m_tick = std::string(before == after ? "carried" : "new") + "(" + std::to_string(before) + "/" +
                         std::to_string(after) + ")";
                m_rec.Note("tick=" + m_tick);
            }
        };
    }

    void RegisterDruidSharedAurasScenarios(Runner& r)
    {
        r.Register(new DruidSharedAuras());
    }
}
