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

#ifndef MANGOS_HARNESS_SCENARIOS_HUNTER_BEAST_MASTERY_HUNTERBEASTHELPERS_H
#define MANGOS_HARNESS_SCENARIOS_HUNTER_BEAST_MASTERY_HUNTERBEASTHELPERS_H

#include "Harness/scenarios/hunter/pets/HunterPetProcHelpers.h"

#include <cmath>
#include <memory>
#include <utility>
#include <vector>

/**
 * @file HunterBeastHelpers.h
 * @brief BeastScenario, the base of the Beast Mastery scenarios: the hunter and the wolf of HunterPetProcScenario with
 * the tree's talents and prints, and the reads and acts the tree's scenarios share.
 *
 * It names no spells/classes/hunter/ header and calls no Hunter:: leaf. Later changes add.
 */

namespace Harness
{
    /// A Beast Mastery hunter with a wolf 4 yd in front of him and 4 yd from the Camel (HunterPetProcScenario), and
    /// what the tree's scenarios share.
    class BeastScenario : public HunterPetProcScenario
    {
    public:
        BeastScenario(char const* name, int order, char const* ownCategory)
            : HunterPetProcScenario(name, order, ownCategory) {}

    protected:
        enum class Blow { Hit, Crit, Dodge };

        static constexpr uint32 kKillCommand = 34026;
        static constexpr uint32 kKillCommandHit = 83381;
        static constexpr uint32 kHammerOfJustice = 853;

        /// The rank spells of the tree he has, over the tree's own passives (76657, 87325).
        virtual std::vector<uint32> BeastTalents() const = 0;

        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return TreeTalents(kBeastMastery, BeastTalents());
        }

        /// ProcPrints(family), the tree's spells below and `extras`.
        static std::vector<SpellPrint> BeastPrints(uint32 family, std::vector<SpellPrint> const& extras)
        {
            static std::vector<SpellPrint> const tree =
            {
// 34026: 49 fields, fnv 3aad66c4
{ 34026, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 77 }, { "eff1.EffectBasePoints", 83381 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 5 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 83381: 26 fields, fnv 3284c579
{ 83381, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19574: 72 fields, fnv 10e66984
{ 19574, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 61 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 5 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 12 }, { "eff2.ImplicitTarget_0", 5 }, { "eff2.EffectIndex", 2 } } },
// 34692: 26 fields, fnv 44113a28
{ 34692, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 34471: 72 fields, fnv d85bb236
{ 34471, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 72 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 14 }, { "eff2.EffectSpellClassMask.Flags", 2048 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 70029: 26 fields, fnv 1ebd40a2
{ 70029, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82692: 72 fields, fnv b9747702
{ 82692, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 140 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags", 1048576 }, { "eff0.EffectSpellClassMask.Flags2", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 83468: 26 fields, fnv 47987d73
{ 83468, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 88843: 26 fields, fnv 0d0f7f9c
{ 88843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19615: 26 fields, fnv c93d31fc
{ 19615, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 319 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82726: 26 fields, fnv 154af3f3
{ 82726, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82728: 26 fields, fnv b6e88a5f
{ 82728, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53256: 26 fields, fnv 21084af0
{ 53256, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags", 137438953472 }, { "eff0.EffectTriggerSpell", 53257 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53260: 26 fields, fnv c90f56a4
{ 53260, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags", 137438953472 }, { "eff0.EffectTriggerSpell", 53257 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53257: 26 fields, fnv f3ab4dc2
{ 53257, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 524288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53252: 26 fields, fnv 51918281
{ 53252, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53253: 26 fields, fnv 23cc67db
{ 53253, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53397: 26 fields, fnv 501ace64
{ 53397, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.EffectTriggerSpell", 53412 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53398: 26 fields, fnv 55a604f0
{ 53398, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53412: 26 fields, fnv 35a11501
{ 53412, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 27 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82748: 49 fields, fnv 2d57fcbe
{ 82748, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 549755846656 }, { "eff0.EffectSpellClassMask.Flags2", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 82749: 49 fields, fnv 300b63bf
{ 82749, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 549755846656 }, { "eff0.EffectSpellClassMask.Flags2", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 94006: 49 fields, fnv dce70460
{ 94006, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8796093022208 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 94007: 49 fields, fnv d0c3ae2b
{ 94007, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8796093022208 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 35030: 26 fields, fnv 7becc6e4
{ 35030, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19573: 26 fields, fnv d20a402c
{ 19573, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4087 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 24406: 26 fields, fnv d2aaeec2
{ 24406, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 136: 26 fields, fnv f324a2aa
{ 136, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 20 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82682: 49 fields, fnv 18836d9c
{ 82682, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 1048576 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags2", 4096 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 82684: 49 fields, fnv faae0f94
{ 82684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 1048576 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags2", 4096 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 82661: 72 fields, fnv ee78f93c
{ 82661, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 330 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 4294967296 }, { "eff1.EffectSpellClassMask.Flags2", 4194304 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 9 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 82899: 49 fields, fnv c878976c
{ 82899, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 4000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 8000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 8 }, { "eff1.EffectSpellClassMask.Flags", 34359738368 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 781: 26 fields, fnv f20d3f75
{ 781, { { "eff0.present", 1 }, { "eff0.Effect", 138 }, { "eff0.EffectBasePoints", 75 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 200 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19263: 72 fields, fnv 376ed5b6
{ 19263, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 184 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 287 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 264 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 57870: 26 fields, fnv 019c9c4b
{ 57870, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.EffectSpellClassMask.Flags", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57894: 26 fields, fnv ab64c6e0
{ 57894, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 61 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 37483: 26 fields, fnv 3c969e4c
{ 37483, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 37482: 26 fields, fnv f99259a1
{ 37482, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 189 }, { "eff0.EffectBasePoints", 85 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1792 }, { "eff0.EffectSpellClassMask.Flags", 38658768896 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 853: 26 fields, fnv 67da24d9
{ 853, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            std::vector<SpellPrint> prints = ProcPrints(family);
            AppendOnce(prints, tree);
            AppendOnce(prints, extras);
            return prints;
        }

        /// The pet set on the Camel (its victim, no walking), or on nobody.
        static void SetVictim(Pet& pet, Unit* victim)
        {
            if (victim)
            {
                pet.Combat().Attack(victim, false);
            }
            else
            {
                pet.Combat().AttackStop();
            }
        }

        /// The Camel's Hammer of Justice (853) on the pet, its hit forced; whether it holds. The pet's victim is set
        /// anew.
        static bool StunPet(Pet& pet, Creature& camel)
        {
            pet.Auras().ClearDiminishings();
            DropForced();
            Force(camel, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
            Force(camel, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
            camel.CastSpell(&pet, kHammerOfJustice, true);
            DropForced();
            SetVictim(pet, &camel);
            return pet.Auras().HasAura(kHammerOfJustice);
        }

        /// The product of the pet's damage percents (aura 79) of `schools`, but for the auras of `except`.
        static float PetPercent(Pet const& pet, uint32 except = 0, uint32 schools = SPELL_SCHOOL_MASK_NORMAL)
        {
            float product = 1.0f;
            for (Aura const* aura : pet.Auras().GetAurasByType(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE))
            {
                SpellEquippedItemsEntry const* worn = aura->GetSpellProto()->GetSpellEquippedItems();
                if (aura->GetId() != except && (uint32(aura->GetModifier()->m_miscvalue) & schools) &&
                    (!worn || (worn->EquippedItemClass == -1 && worn->EquippedItemInvTypes == 0)))
                {
                    product *= (aura->ExactAmount() + 100.0f) / 100.0f;
                }
            }
            return product;
        }

        /// The pet's total critical chance against `victim` held at `percent` through its scaling aura of
        /// SPELL_AURA_MOD_ALL_CRIT_CHANCE; returns what GetUnitCriticalChance then answers.
        static float HoldPetCrit(Pet& pet, Unit& victim, float percent)
        {
            SpellAuraHolder* holder = pet.Auras().GetSpellAuraHolder(kPetScaling[4]);
            Aura* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
            if (aura && aura->GetModifier()->m_auraname == SPELL_AURA_MOD_ALL_CRIT_CHANCE)
            {
                float const now = pet.Combat().GetUnitCriticalChance(BASE_ATTACK, &victim);
                aura->GetModifier()->m_amount += int32(std::floor(percent - now + 0.5f));
            }
            return pet.Combat().GetUnitCriticalChance(BASE_ATTACK, &victim);
        }

        /// 34026 cast by the hunter, ready and at `focus`, the pet's next special attack forced to `blow`; the cast's
        /// result, and the focus it took in `spent`.
        static SpellCastResult CommandPet(Player& p, Pet& pet, Blow blow, uint32 focus, uint32& spent)
        {
            spent = 0;
            SpellEntry const* info = sSpellStore.LookupEntry(kKillCommand);
            if (!info)
            {
                return SPELL_FAILED_UNKNOWN;
            }
            ReadyAgain(p, kKillCommand);
            uint32 const before = SetFocus(p, focus);
            pet.m_CreatureSpellCooldowns.clear();
            pet.m_CreatureCategoryCooldowns.clear();

            SpellCastTargets targets;
            targets.setUnitTarget(&p);
            std::unique_ptr<Spell> probe(new Spell(&p, info, false));
            probe->m_targets = targets;
            SpellCastResult const result = probe->CheckCast(true);
            if (result != SPELL_CAST_OK)
            {
                return result;
            }

            DropForced();
            Force(pet, Combat::ForcedRoll::SpecialHit,
                  blow == Blow::Dodge ? Combat::ForcedOutcome::Dodge : Combat::ForcedOutcome::Hit);
            Force(pet, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
            Force(pet, Combat::ForcedRoll::SpecialCrit,
                  blow == Blow::Crit ? Combat::ForcedOutcome::Crit : Combat::ForcedOutcome::Hit);
            p.CastSpell(&p, kKillCommand, false);
            DropForced();
            uint32 const after = FocusOf(p);
            spent = before > after ? before - after : 0;
            return result;
        }

        /// The damage of 83381 since `from` that lies in [low, high]: "in", "out", or "none" without a log line.
        static char const* CommandDamage(Recorder const& log, size_t from, Pet const& pet, float low, float high)
        {
            std::vector<Recorder::Seen> const& packets = log.Packets();
            char const* found = "none";
            for (size_t i = from; i < packets.size(); ++i)
            {
                Trace::SpellDamageLog hit;
                if (packets[i].opcode != SMSG_SPELLNONMELEEDAMAGELOG || packets[i].payload.empty() ||
                    !Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), hit) ||
                    hit.attacker != pet.GetObjectGuid().GetRawValue() || hit.spell != kKillCommandHit)
                {
                    continue;
                }
                if (float(hit.damage) >= low && float(hit.damage) <= high)
                {
                    return "in";
                }
                found = "out";
            }
            return found;
        }

    private:
        /// `more` appended to `prints`; a spell the list already holds is not added again.
        static void AppendOnce(std::vector<SpellPrint>& prints, std::vector<SpellPrint> const& more)
        {
            for (SpellPrint const& extra : more)
            {
                bool held = false;
                for (SpellPrint const& print : prints)
                {
                    held = held || print.spell == extra.spell;
                }
                if (!held)
                {
                    prints.push_back(extra);
                }
            }
        }
    };
}

#endif
