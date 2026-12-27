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

#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"

#include "data/dbc/DBCStores.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterSteadyFamily.cpp
 * @brief Master Marksman and Fire! (2715, 2716), Improved Steady Shot (2717) and Careful Aim (2718).
 */

namespace Harness
{
    namespace
    {
        /// What these four share: a Camel with much health, forced hits and no Wild Quiver arrow.
        class HunterSteadyFamily : public HunterProofScenario
        {
        public:
            HunterSteadyFamily(char const* name, int order, char const* ownCategory)
                : HunterProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kRapidKilling = 34948;
            static constexpr uint32 kEfficiency = 19418;
            static constexpr uint32 kGoForTheThroat = 34950;
            static constexpr uint32 kImprovedSteadyShot = 53224;
            static constexpr uint32 kCarefulAim = 34483;
            static constexpr uint32 kMasterMarksman = 34487;
            static constexpr uint32 kReadySetAim = 82925;
            static constexpr uint32 kFire = 82926;
            static constexpr uint32 kAimedShotFree = 82928;
            static constexpr uint32 kAimedShot = 19434;
            static constexpr uint32 kSteadyShot = 56641;
            static constexpr uint32 kArcaneShot = 3044;
            static constexpr uint32 kMultiShot = 2643;
            static constexpr uint32 kConcussiveShot = 5116;
            static constexpr uint32 kSteadyHaste = 53220;
            static constexpr uint32 kWildQuiver = 76659;
            static constexpr uint32 kCamelHealth = 10000000;

            /// The talent, passive and trigger prints every one of these scenarios holds, with `more`.
            static std::vector<SpellPrint> FamilyPrints(std::vector<SpellPrint> const& more)
            {
                std::vector<SpellPrint> all =
                {
// 34948: 26 fields, fnv 34fadcc8
{ 34948, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.EffectTriggerSpell", 35098 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35098: 26 fields, fnv 1c0e8ee6
{ 35098, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4295098368 }, { "eff0.EffectSpellClassMask.Flags2", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87326: 26 fields, fnv dd16271c
{ 87326, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.EffectSpellClassMask.Flags2", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76659: 49 fields, fnv 571b9cb8
{ 76659, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1074161254 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 210 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 76663: 72 fields, fnv e0230b8a
{ 76663, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 19506: 49 fields, fnv e160f255
{ 19506, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 167 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 166 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.EffectRadiusIndex_1", 12 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 19418: 49 fields, fnv 2d4e5863
{ 19418, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", -9223372036854775807 - 1 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 2048 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 34950: 26 fields, fnv 868329e4
{ 34950, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.EffectTriggerSpell", 34952 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 34952: 26 fields, fnv 093ef957
{ 34952, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 75: 26 fields, fnv 7bac6bf5
{ 75, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                all.insert(all.end(), more.begin(), more.end());
                return HunterPrints(all);
            }

            /// Before a shot at the Camel: its health full, Wild Quiver's chance 0, his cooldowns off, 100 focus and
            /// the hit roll armed.
            void Ready(Player& p, Creature& camel, uint32 spell)
            {
                StopAutoShot(p);
                HoldInCombat(p, camel);
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                SpellAuraHolder* quiver = p.Auras().GetSpellAuraHolder(kWildQuiver);
                if (Aura* share = quiver ? quiver->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL)
                {
                    share->GetModifier()->m_amount = 0;
                }
                ReadyCast(p, spell);
                ArmShot(p, Combat::ForcedOutcome::Hit);
                DropForcedProcs();
                m_from = m_rec.Packets().size();
            }

            /// The stacks of Ready, Set, Aim... on `p`.
            static int64 Stacks(Player const& p)
            {
                SpellAuraHolder const* holder = p.Auras().GetSpellAuraHolder(kReadySetAim);
                return holder ? int64(holder->GetStackAmount()) : 0;
            }

            /// The verdict of a line against its OK value.
            static std::string Judge(std::string const& value, char const* ok, char const* what)
            {
                return value + (value == ok ? "(OK: " : "(BUG: ") + what + ")";
            }

            size_t m_from = 0;                                  ///< packets before the current cast
        };

        /**
         * S2715 `hunter-master-marksman`: a Marksmanship hunter with Master Marksman (34487) and a Camel 25 yards
         * ahead. Each cast arms the talent's chance twice (the cast end and the hit). Four Steady Shots (`four`: the
         * stacks), a fifth (`fire`: Fire! held; `left`: the stacks after it), a sixth while Fire! is up (`more`: the
         * stacks), then with Fire! taken off a Multi-Shot armed the same way (`multi`: the stacks).
         *
         * OK at `four=4,fire=1,left=0,more=0,multi=0`; BUG, the Multi-Shot alone giving stacks:
         * `four=0,fire=0,left=0,more=0,multi=1`.
         */
        class HunterMasterMarksman : public HunterSteadyFamily
        {
        public:
            HunterMasterMarksman() : HunterSteadyFamily("hunter-master-marksman", 2715, "hunterMasterMarksman") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return HunterTalents({ kRapidKilling, kEfficiency, 34954, kImprovedSteadyShot, kCarefulAim, 53238,
                                       35102, 35110, 82894, kMasterMarksman });
            }

            std::vector<uint32> KitSpells() const override { return { kSteadyShot, kMultiShot }; }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, WaitRead(4000, 3600)); }

            std::vector<SpellPrint> Prints() const override
            {
                return FamilyPrints({
// 34954: 26 fields, fnv 9a477ba7
{ 34954, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.EffectTriggerSpell", 34953 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 34953: 26 fields, fnv ea276f23
{ 34953, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53224: 26 fields, fnv ecaa8209
{ 53224, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53220: 26 fields, fnv 11d11abc
{ 53220, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 320 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 34483: 49 fields, fnv a9bbf2fc
{ 34483, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 90 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53238: 26 fields, fnv 168cfeae
{ 53238, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 13 }, { "eff0.EffectSpellClassMask.Flags", 4295098368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35102: 26 fields, fnv 532e4dc2
{ 35102, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.EffectTriggerSpell", 35101 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35101: 26 fields, fnv 921fc7c0
{ 35101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35110: 26 fields, fnv 0a133dfa
{ 35110, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.EffectSpellClassMask.Flags", 8192 }, { "eff0.EffectTriggerSpell", 82921 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82921: 26 fields, fnv e660ce84
{ 82921, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82894: 26 fields, fnv 1eb95f58
{ 82894, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7602 }, { "eff0.EffectSpellClassMask.Flags", 1189513251579631617 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 34487: 26 fields, fnv 67fad1c9
{ 34487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.EffectTriggerSpell", 82925 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82925: 26 fields, fnv 795573c4
{ 82925, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82926: 49 fields, fnv 8f97386e
{ 82926, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.EffectSpellClassMask.Flags", 131072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 333 }, { "eff1.EffectBasePoints", 82928 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 10 }, { "eff1.EffectSpellClassMask.Flags", 131072 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 82928: 49 fields, fnv 04a54076
{ 82928, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 132 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1053609165 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 56641: 72 fields, fnv 88fc46be
{ 56641, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 62 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 77443: 26 fields, fnv af1a61d7
{ 77443, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2643: 49 fields, fnv 6962c213
{ 2643, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 85 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 14 }, { "eff1.EffectRealPointsPerLevel", 1059061760 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || k >= kSteps || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    st.seen[k].reads["stacks"] = Stacks(*p);
                    st.seen[k].reads["fire"] = Holds(p, kFire);
                    st.seen[k].reads["hits"] = HitsSince(m_rec, m_from, k + 1 == kSteps ? kMultiShot : kSteadyShot);
                    m_rec.Note("cast " + std::to_string(k) + ": stacks " + std::to_string(st.seen[k].reads["stacks"]) +
                               ", Fire! " + std::to_string(st.seen[k].reads["fire"]) + ", damage lines " +
                               std::to_string(st.seen[k].reads["hits"]));
                    return;
                }
                uint32 const spell = k + 1 == kSteps ? kMultiShot : kSteadyShot;
                if (k + 1 == kSteps)
                {
                    p->Auras().RemoveAurasDueToSpell(kFire);
                    p->Auras().RemoveAurasDueToSpell(kReadySetAim);
                }
                Ready(*p, *camel, spell);
                ForceProcs(*p, kMasterMarksman, true, 2);
                p->CastSpell(camel, spell, false);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "hits") < 1)
                    {
                        return "INVALID(a shot did not hit)";
                    }
                }
                std::string const value = "four=" + std::to_string(Kept(st, 3, "stacks")) +
                                          ",fire=" + std::to_string(Kept(st, 4, "fire")) +
                                          ",left=" + std::to_string(Kept(st, 4, "stacks")) +
                                          ",more=" + std::to_string(Kept(st, 5, "stacks")) +
                                          ",multi=" + std::to_string(Kept(st, 6, "stacks"));
                return Judge(value, "four=4,fire=1,left=0,more=0,multi=0",
                             "Steady Shot gives the stacks, five turn into Fire!, none while it is up");
            }

        private:
            static constexpr uint32 kSteps = 7;                 ///< four, the fifth, one more, Multi-Shot
        };

        /**
         * S2716 `hunter-aimed-shot-free`: a Marksmanship hunter under Fire! (put on him by a triggered self-cast). He
         * casts a hard-cast Aimed Shot (19434) to its end (`hard`: Fire! still held), then, under Fire! again, Aimed
         * Shot! (82928) from 0 focus: `cast` is the cast time its SPELL_START carried, `lands` whether it hit, `used`
         * whether Fire! is gone.
         *
         * OK at `hard=1,cast=0,lands=1,used=1`; BUG, the charge dropped by the hard cast and Aimed Shot! taking the
         * time of its scaling row: `hard=0,cast=2400,lands=1,used=1`.
         */
        class HunterAimedShotFree : public HunterSteadyFamily
        {
        public:
            HunterAimedShotFree() : HunterSteadyFamily("hunter-aimed-shot-free", 2716, "hunterAimedShotFree") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kMarksmanship); }

            std::vector<uint32> KitSpells() const override { return { kAimedShot }; }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, WaitRead(4500, 4000)); }

            std::vector<SpellPrint> Prints() const override
            {
                return FamilyPrints({
// 82926: 49 fields, fnv 8f97386e
{ 82926, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.EffectSpellClassMask.Flags", 131072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 333 }, { "eff1.EffectBasePoints", 82928 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 10 }, { "eff1.EffectSpellClassMask.Flags", 131072 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 82928: 49 fields, fnv 04a54076
{ 82928, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 132 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1053609165 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 19434: 49 fields, fnv 639e3d4d
{ 19434, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 132 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1053609165 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || k >= kSteps || !p || !camel)
                {
                    return;
                }
                uint32 const spell = k == 0 ? kAimedShot : kAimedShotFree;
                if (atRead)
                {
                    st.seen[k].reads["fire"] = Holds(p, kFire);
                    st.seen[k].reads["hits"] = HitsSince(m_rec, m_from, spell);
                    st.seen[k].reads["cast"] = StartedCastTime(m_rec, m_from, *p, spell);
                    m_rec.Note("shot " + std::to_string(spell) + ": Fire! " + std::to_string(st.seen[k].reads["fire"]) +
                               ", cast time " + std::to_string(st.seen[k].reads["cast"]) + ", damage lines " +
                               std::to_string(st.seen[k].reads["hits"]));
                    return;
                }
                Ready(*p, *camel, spell);
                p->Auras().RemoveAurasDueToSpell(kFire);
                p->CastSpell(p, kFire, true);
                st.seen[k].reads["held"] = Holds(p, kFire);
                if (k == 1)
                {
                    SetFocus(*p, 0);
                }
                m_from = m_rec.Packets().size();
                p->CastSpell(camel, spell, false);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (Kept(st, 0, "held") != 1 || Kept(st, 1, "held") != 1 || Kept(st, 0, "hits") < 1)
                {
                    return "INVALID(Fire! was not put on him, or the hard cast did not hit)";
                }
                std::string const value = "hard=" + std::to_string(Kept(st, 0, "fire")) +
                                          ",cast=" + std::to_string(Kept(st, 1, "cast")) +
                                          ",lands=" + std::to_string(Kept(st, 1, "hits") > 0 ? 1 : 0) +
                                          ",used=" + std::to_string(Kept(st, 1, "fire") == 0 ? 1 : 0);
                return Judge(value, "hard=1,cast=0,lands=1,used=1",
                             "a hard cast keeps Fire!, Aimed Shot! is instant, free and uses it");
            }

        private:
            static constexpr uint32 kSteps = 2;
        };

        /**
         * S2717 `hunter-improved-steady-shot`: a Marksmanship hunter with Improved Steady Shot (53224). Every read
         * keeps the amount of 53220 and takes it off. The casts: Steady, Steady (`pair`); Steady (`third`); Steady
         * (`fourth`); then three rows that each start after an Arcane Shot: Steady, Arcane, Steady (`arcane`); Steady,
         * Concussive, Steady (`slow`); Steady, an Auto Shot, Steady (`auto`).
         *
         * OK at `pair=15,third=0,fourth=15,arcane=0,slow=0,auto=15`; BUG, no haste at all:
         * `pair=0,third=0,fourth=0,arcane=0,slow=0,auto=0`.
         */
        class HunterImprovedSteadyShot : public HunterSteadyFamily
        {
        public:
            HunterImprovedSteadyShot()
                : HunterSteadyFamily("hunter-improved-steady-shot", 2717, "hunterImprovedSteadyShot") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return HunterTalents({ kRapidKilling, kEfficiency, kGoForTheThroat, kImprovedSteadyShot });
            }

            std::vector<uint32> KitSpells() const override { return { kSteadyShot, kArcaneShot, kConcussiveShot }; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(Casts().size(), WaitRead(4000, 3600));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return FamilyPrints({
// 53224: 26 fields, fnv ecaa8209
{ 53224, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53220: 26 fields, fnv 11d11abc
{ 53220, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 320 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56641: 72 fields, fnv 88fc46be
{ 56641, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 62 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 77443: 26 fields, fnv af1a61d7
{ 77443, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3044: 49 fields, fnv a152202d
{ 3044, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 61 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5116: 49 fields, fnv 739527f9
{ 5116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 191 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                std::vector<uint32> const casts = Casts();
                if (!Mark(st, k, atRead) || k >= casts.size() || !p || !camel)
                {
                    return;
                }
                uint32 const spell = casts[k];
                if (atRead)
                {
                    int32 const amount = AmountOf(*p, kSteadyHaste, EFFECT_INDEX_0);
                    st.seen[k].reads["haste"] = amount < 0 ? 0 : amount;
                    st.seen[k].reads["hits"] = HitsSince(m_rec, m_from, spell);
                    st.seen[k].reads["go"] = CastsSince(m_rec, m_from, *p, spell);
                    m_rec.Note("cast " + std::to_string(k) + ": spell " + std::to_string(spell) + ", 53220 " +
                               std::to_string(st.seen[k].reads["haste"]) + ", damage lines " +
                               std::to_string(st.seen[k].reads["hits"]));
                    p->Auras().RemoveAurasDueToSpell(kSteadyHaste);
                    StopAutoShot(*p);
                    return;
                }
                Ready(*p, *camel, spell);
                if (spell == kAutoShot)
                {
                    StartAutoShot(*p, *camel);
                    return;
                }
                p->CastSpell(camel, spell, false);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                std::vector<uint32> const casts = Casts();
                if (!AllStepsRan(st, casts.size()))
                {
                    return "BUG(a step did not run)";
                }
                for (uint32 k = 0; k < casts.size(); ++k)
                {
                    if (Kept(st, k, "go") < 1)
                    {
                        return "INVALID(a shot did not go off)";
                    }
                }
                std::string const value = "pair=" + std::to_string(Kept(st, 1, "haste")) +
                                          ",third=" + std::to_string(Kept(st, 2, "haste")) +
                                          ",fourth=" + std::to_string(Kept(st, 3, "haste")) +
                                          ",arcane=" + std::to_string(Kept(st, 7, "haste")) +
                                          ",slow=" + std::to_string(Kept(st, 11, "haste")) +
                                          ",auto=" + std::to_string(Kept(st, 15, "haste"));
                return Judge(value, "pair=15,third=0,fourth=15,arcane=0,slow=0,auto=15",
                             "two Steady Shots in a row, counted as cast, and Auto Shot between them does not count");
            }

        private:
            static std::vector<uint32> Casts()
            {
                return { kSteadyShot, kSteadyShot, kSteadyShot, kSteadyShot,
                         kArcaneShot, kSteadyShot, kArcaneShot, kSteadyShot,
                         kArcaneShot, kSteadyShot, kConcussiveShot, kSteadyShot,
                         kArcaneShot, kSteadyShot, kAutoShot, kSteadyShot };
            }
        };

        /**
         * S2718 `hunter-careful-aim`: a Marksmanship hunter with Careful Aim (34483) and no ranged critical chance on
         * his sheet. 500 rolls of IsSpellCrit for each case: Aimed Shot and Steady Shot on a full Camel, Aimed Shot on
         * one at exactly 90%, Arcane Shot on a full one. `some` is 250 to 350 crits of 500 (60%: 300, spread 11),
         * `none` is 0.
         *
         * OK at `aimed=some,steady=some,at90=none,arcane=none`; BUG, no shot gaining anything:
         * `aimed=none,steady=none,at90=none,arcane=none`.
         */
        class HunterCarefulAim : public HunterSteadyFamily
        {
        public:
            HunterCarefulAim() : HunterSteadyFamily("hunter-careful-aim", 2718, "hunterCarefulAim") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return HunterTalents({ kRapidKilling, kEfficiency, kGoForTheThroat, kCarefulAim });
            }

            std::vector<Step> Steps() const override { return std::vector<Step>(1, Wait(500)); }

            std::vector<SpellPrint> Prints() const override
            {
                return FamilyPrints({
// 34483: 49 fields, fnv a9bbf2fc
{ 34483, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 90 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 19434: 49 fields, fnv 639e3d4d
{ 19434, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 132 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1053609165 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 56641: 72 fields, fnv 88fc46be
{ 56641, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 62 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 77443: 26 fields, fnv af1a61d7
{ 77443, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3044: 49 fields, fnv a152202d
{ 3044, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 61 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || k != 0 || atRead || !p || !camel)
                {
                    return;
                }
                DropForced();
                st.seen[0].reads["aimed"] = Crits(*p, *camel, kAimedShot, 100);
                st.seen[0].reads["steady"] = Crits(*p, *camel, kSteadyShot, 100);
                st.seen[0].reads["at90"] = Crits(*p, *camel, kAimedShot, 90);
                st.seen[0].reads["arcane"] = Crits(*p, *camel, kArcaneShot, 100);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(a step did not run)";
                }
                std::string value;
                for (char const* name : { "aimed", "steady", "at90", "arcane" })
                {
                    int64 const crits = Kept(st, 0, name);
                    value += std::string(value.empty() ? "" : ",") + name + "=" +
                             (crits == 0 ? "none" : crits >= 250 && crits <= 350 ? "some" : std::to_string(crits));
                }
                return Judge(value, "aimed=some,steady=some,at90=none,arcane=none",
                             "the aimed shots alone, on a target above 90% health");
            }

        private:
            static constexpr uint32 kRolls = 500;

            /// The crits of `spell` in kRolls rolls against the Camel at `percent` of its health.
            int64 Crits(Player& p, Creature& camel, uint32 spell, uint32 percent)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth / 100 * percent);
                p.SetFloatValue(PLAYER_RANGED_CRIT_PERCENTAGE, 0.0f);
                int64 crits = 0;
                for (uint32 n = 0; info && n < kRolls; ++n)
                {
                    crits += p.Combat().IsSpellCrit(&camel, info, SPELL_SCHOOL_MASK_NORMAL, RANGED_ATTACK,
                                                    SPELL_DIRECT_DAMAGE)
                                 ? 1 : 0;
                }
                m_rec.Note("spell " + std::to_string(spell) + " at " + std::to_string(percent) + "%: " +
                           std::to_string(crits) + " crits of " + std::to_string(uint32(kRolls)));
                return crits;
            }
        };
    }

    void RegisterHunterSteadyFamilyScenarios(Runner& r)
    {
        r.Register(new HunterMasterMarksman());
        r.Register(new HunterAimedShotFree());
        r.Register(new HunterImprovedSteadyShot());
        r.Register(new HunterCarefulAim());
    }
}
