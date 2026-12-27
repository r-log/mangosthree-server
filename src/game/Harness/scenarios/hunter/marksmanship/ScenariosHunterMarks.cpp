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
#include "Harness/StagedHunterPet.h"
#include "Harness/Trace.h"
#include "data/dbc/DBCStores.h"
#include "entities/motion/MotionMaster.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterMarks.cpp
 * @brief The scenarios of Marked for Death (2735) and Resistance is Futile (2736).
 */

namespace Harness
{
    namespace
    {
        std::vector<SpellPrint> const& MarkedForDeathPrints()
        {
            static std::vector<SpellPrint> const prints = HunterPrints(
            {
// 3044: 49 fields, fnv a152202d
{ 3044, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 61 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53209: 49 fields, fnv 318fb421
{ 53209, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53353: 26 fields, fnv acb9e264
{ 53353, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56641: 72 fields, fnv 88fc46be
{ 56641, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 62 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 77443: 26 fields, fnv af1a61d7
{ 77443, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53243: 26 fields, fnv d54677e6
{ 53243, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7601 }, { "eff0.EffectSpellClassMask.Flags", 1189513251579631617 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 88691: 49 fields, fnv f3e5fc05
{ 88691, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 127 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 25 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1130: 49 fields, fnv 356adf57
{ 1130, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 127 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
            });
            return prints;
        }

        std::vector<SpellPrint> const& FutilityPrints()
        {
            static std::vector<SpellPrint> const prints = HunterPrints(
            {
// 82894: 26 fields, fnv 1eb95f58
{ 82894, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7602 }, { "eff0.EffectSpellClassMask.Flags", 1189513251579631617 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 83676: 26 fields, fnv 234870da
{ 83676, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7602 }, { "eff0.EffectSpellClassMask.Flags", 1189513251579631617 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 82897: 26 fields, fnv 569e74c1
{ 82897, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1130: 49 fields, fnv 356adf57
{ 1130, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 127 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 34026: 49 fields, fnv 3aad66c4
{ 34026, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 77 }, { "eff1.EffectBasePoints", 83381 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 5 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 83381: 26 fields, fnv 3284c579
{ 83381, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
            });
            return prints;
        }

        /**
         * S2735 `hunter-marked-for-death`: a Marksmanship hunter with Marked for Death's second rank (53243, 100%),
         * his weapon's damage held at 1000, and a Camel without armour 25 yards ahead. Shots, every mark taken off the
         * Camel before each: Arcane, Chimera, Steady, Arcane forced to miss, Arcane with his own Hunter's Mark up,
         * Arcane with a second hunter's up; then Steady with his Hunter's Mark, with Marked for Death, and with both.
         *
         * `arcane`, `chimera`, `steady`, `miss`, `own`, `other`: whether Marked for Death of his is on the Camel after
         * that shot; `both`: whether the second hunter's mark is still there; `ap`: the Steady hit with both marks as a
         * percent of the larger of the hits with one; `stand`: both of his marks are up at that hit. OK at
         * `arcane=1,chimera=1,steady=0,miss=0,own=0,other=1,both=1,ap=100,stand=1`; without the talent's script and
         * with marks that replace each other `arcane=0,chimera=0,steady=0,miss=0,own=0,other=0,both=1,ap=100,stand=0`.
         */
        class HunterMarkedForDeathScenario : public HunterProofScenario
        {
        public:
            HunterMarkedForDeathScenario()
                : HunterProofScenario("hunter-marked-for-death", 2735, "hunterMarkedForDeath") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kMarksmanship, { kMarkedForDeath, kChimeraShot });
            }

            std::vector<uint32> KitSpells() const override { return { kArcaneShot, kSteadyShot, kHuntersMark }; }

            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                HunterProofScenario::AfterStage(p);
                HoldRangedWeapon(p, kWeaponDamage);
            }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kCastMs, kCastReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override { return MarkedForDeathPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || k >= kSteps || !p || !camel)
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    m_friend = FriendCaster(CLASS_HUNTER);
                }
                if (!m_friend)
                {
                    return;
                }
                if (atRead)
                {
                    Read(st, k, *p, *camel);
                    return;
                }
                StopAutoShot(*p);
                PlaceTarget(*p, *camel, TargetDistance());
                HoldInCombat(*p, *camel);
                NoArmor(*camel);
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                camel->Auras().RemoveAurasDueToSpell(kHuntersMark);
                camel->Auras().RemoveAurasDueToSpell(kMarkOfDeath);
                HoldWildQuiver(*p);
                if (k == kOwnStep || k == kBaseStep || k == kBothStep)
                {
                    p->CastSpell(camel, kHuntersMark, true);
                }
                if (k == kMarkStep || k == kBothStep)
                {
                    p->CastSpell(camel, kMarkOfDeath, true);
                }
                if (k == kOtherStep)
                {
                    m_friend->CastSpell(camel, kHuntersMark, true);
                }
                uint32 const spell = k == kChimeraStep ? kChimeraShot
                                     : k == kSteadyStep || k >= kBaseStep ? kSteadyShot : kArcaneShot;
                ArmShot(*p, k == kMissStep ? Combat::ForcedOutcome::Miss : Combat::ForcedOutcome::Hit);
                ReadyCast(*p, spell);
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
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "hits") != (k == kMissStep ? 0 : 1))
                    {
                        return "INVALID(a shot did not hit or miss as armed)";
                    }
                }
                int64 const base = Kept(st, kBaseStep, "damage");
                int64 const mark = Kept(st, kMarkStep, "damage");
                int64 const larger = base > mark ? base : mark;
                if (larger <= 0)
                {
                    return "INVALID(a Steady Shot with one mark dealt nothing)";
                }
                int64 const ap = (Kept(st, kBothStep, "damage") * 100 + larger / 2) / larger;
                std::string const value = "arcane=" + Text(st, 0, "marked") +
                                          ",chimera=" + Text(st, kChimeraStep, "marked") +
                                          ",steady=" + Text(st, kSteadyStep, "marked") +
                                          ",miss=" + Text(st, kMissStep, "marked") +
                                          ",own=" + Text(st, kOwnStep, "marked") +
                                          ",other=" + Text(st, kOtherStep, "marked") +
                                          ",both=" + Text(st, kOtherStep, "theirs") + ",ap=" + std::to_string(ap) +
                                          ",stand=" + Text(st, kBothStep, "stand");
                bool const ok = value == "arcane=1,chimera=1,steady=0,miss=0,own=0,other=1,both=1,ap=100,stand=1";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Arcane and Chimera Shot mark what they hit but under his own Hunter's Mark, and of two marks "
                       "one bonus counts)";
            }

        private:
            static constexpr uint32 kArcaneShot = 3044;
            static constexpr uint32 kSteadyShot = 56641;
            static constexpr uint32 kChimeraShot = 53209;
            static constexpr uint32 kHuntersMark = 1130;
            static constexpr uint32 kMarkOfDeath = 88691;
            static constexpr uint32 kMarkedForDeath = 53243;
            static constexpr uint32 kWildQuiver = 76659;
            static constexpr uint32 kWeaponDamage = 1000;
            static constexpr uint32 kCamelHealth = 10000000;
            static constexpr uint32 kChimeraStep = 1;
            static constexpr uint32 kSteadyStep = 2;
            static constexpr uint32 kMissStep = 3;
            static constexpr uint32 kOwnStep = 4;
            static constexpr uint32 kOtherStep = 5;
            static constexpr uint32 kBaseStep = 6;              ///< Steady Shot under Hunter's Mark
            static constexpr uint32 kMarkStep = 7;              ///< under Marked for Death
            static constexpr uint32 kBothStep = 8;              ///< under both
            static constexpr size_t kSteps = 9;
            static constexpr uint32 kCastMs = 4500;
            static constexpr uint32 kCastReadAtMs = 4000;

            /// Wild Quiver's chance held at nothing, so that no extra arrow flies.
            static void HoldWildQuiver(Player& p)
            {
                if (SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(kWildQuiver))
                {
                    if (Aura* aura = holder->GetAuraByEffectIndex(EFFECT_INDEX_0))
                    {
                        aura->GetModifier()->m_amount = 0;
                    }
                }
            }

            static std::string Text(St const& st, uint32 k, char const* name)
            {
                return std::to_string(Kept(st, k, name));
            }

            void Read(St& st, uint32 k, Player& p, Creature& camel)
            {
                uint32 const spell = k == kChimeraStep ? kChimeraShot
                                     : k == kSteadyStep || k >= kBaseStep ? kSteadyShot : kArcaneShot;
                std::vector<int64> const hits = DamagesSince(m_rec, m_from, p, spell);
                st.seen[k].reads["hits"] = int64(hits.size());
                st.seen[k].reads["damage"] = hits.empty() ? 0 : hits.front();
                st.seen[k].reads["marked"] =
                    camel.Auras().GetSpellAuraHolder(kMarkOfDeath, p.GetObjectGuid()) ? 1 : 0;
                st.seen[k].reads["theirs"] =
                    camel.Auras().GetSpellAuraHolder(kHuntersMark, m_friend->GetObjectGuid()) ? 1 : 0;
                st.seen[k].reads["stand"] = st.seen[k].reads["marked"] == 1 &&
                                            camel.Auras().GetSpellAuraHolder(kHuntersMark, p.GetObjectGuid()) ? 1 : 0;
                m_rec.Note("shot " + std::to_string(k) + ": damage " + std::to_string(st.seen[k].reads["damage"]) +
                           ", Marked for Death " + Word(st.seen[k].reads["marked"] == 1));
                if (k + 1 == kSteps)
                {
                    GroupBreak(p);
                }
            }

            Player* m_friend = NULL;
            size_t m_from = 0;                                  ///< packets before the current shot
        };

        /**
         * S2736 `hunter-resistance-is-futile`: a Marksmanship hunter with Resistance is Futile's second rank (82894),
         * a staged cat and a Camel 25 yards ahead under his Hunter's Mark. Steps: the mark alone; a second with the
         * Camel standing, the talent's roll armed to land; the Camel walking, armed again; Kill Command with 82897 on
         * him from 100 focus; again from 39 focus; the Camel walking back, armed, his mark renewed three times 700 ms
         * apart.
         *
         * `pull`: the Camel is in combat after the mark alone; `still`, `moving`: he holds Resistance is Futile! after
         * that wait; `net`: the focus Kill Command left him short; `spent`: it took Resistance is Futile! off him;
         * `poor`: what the cast from 39 focus did;
         * `renew`: he holds Resistance is Futile! after the renewals, which leave the running second alone. OK at
         * `pull=0,still=0,moving=1,net=0,spent=1,poor=refused,renew=1`; without the talent's script
         * `pull=0,still=0,moving=0,net=40`, with no more to come.
         */
        class HunterResistanceIsFutileScenario : public StagedHunterPetScenario
        {
        public:
            HunterResistanceIsFutileScenario()
                : StagedHunterPetScenario("hunter-resistance-is-futile", 2736, "hunterResistanceIsFutile") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kMarksmanship, { kResistanceIsFutile });
            }

            std::vector<uint32> KitSpells() const override { return { kHuntersMark, kKillCommand }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kRenewStep, WaitRead(kStepMs, kReadAtMs));
                steps.insert(steps.end(), kSteps - kRenewStep, WaitRead(kRenewMs, kRenewReadAtMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = FutilityPrints();
                AppendPetPrints(prints, FAMILY_CAT);
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    Read(k, *p, *camel);
                    return;
                }
                switch (k)
                {
                    case 0:
                    {
                        PetPlan plan;
                        BuildHunterPet(*p, plan);
                        p->CastSpell(camel, kHuntersMark, true);
                        break;
                    }
                    case kStillStep:
                        ArmRoll(*p);
                        break;
                    case kMovingStep:
                    {
                        p->Auras().RemoveAurasDueToSpell(kBuff);
                        ArmRoll(*p);
                        m_startX = camel->Where().X();
                        WalkTo(*camel, m_startX + kWalkYards);
                        break;
                    }
                    case kNetStep:
                        SendPet(*p, *camel);
                        m_net = KillCommandFrom(*p, 100);
                        m_spent = p->Auras().HasAura(kBuff) ? 0 : 1;
                        break;
                    case kPoorStep:
                        KillCommandFrom(*p, kPoorFocus);
                        m_poor = WentOff(*p) ? "cast" : "refused";
                        CallPetBack(*p, *camel);
                        break;
                    default:
                        if (k == kRenewStep)
                        {
                            p->Auras().RemoveAurasDueToSpell(kBuff);
                            ArmRoll(*p);
                            WalkTo(*camel, m_startX);
                        }
                        p->CastSpell(camel, kHuntersMark, true);
                        break;
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_read != kSteps)
                {
                    return "BUG(not every step was read)";
                }
                if (!m_petStaged || !m_walked || !m_cast)
                {
                    return "INVALID(no pet, the Camel did not walk or Kill Command did not go off)";
                }
                std::string const value = "pull=" + std::to_string(m_pull) + ",still=" + std::to_string(m_still) +
                                          ",moving=" + std::to_string(m_moving) + ",net=" + std::to_string(m_net) +
                                          ",spent=" + std::to_string(m_spent) +
                                          ",poor=" + m_poor + ",renew=" + std::to_string(m_renew);
                bool const ok = value == "pull=0,still=0,moving=1,net=0,spent=1,poor=refused,renew=1";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a moving marked target gives Resistance is Futile!, and the next Kill Command its focus back)";
            }

        private:
            static constexpr uint32 kHuntersMark = 1130;
            static constexpr uint32 kKillCommand = 34026;
            static constexpr uint32 kResistanceIsFutile = 82894;
            static constexpr uint32 kBuff = 82897;
            static constexpr uint32 kStillStep = 1;
            static constexpr uint32 kMovingStep = 2;
            static constexpr uint32 kNetStep = 3;
            static constexpr uint32 kPoorStep = 4;
            static constexpr uint32 kRenewStep = 5;             ///< the first of three
            static constexpr size_t kSteps = 8;
            static constexpr uint32 kPoorFocus = 39;
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kReadAtMs = 1500;           ///< one tick of the watch at the least
            static constexpr uint32 kRenewMs = 700;             ///< below the watch's second
            static constexpr uint32 kRenewReadAtMs = 500;
            static constexpr float kWalkYards = 8.0f;

            void WalkTo(Creature& camel, float x) const
            {
                float const y = camel.Where().Y();
                camel.SetWalk(true);
                camel.GetMotionMaster()->MovePoint(1, x, y, Ground(x, y, camel.Where().Z()));
            }

            /// The cat put 3 yards from the Camel with it as its victim, where Kill Command can be given.
            void SendPet(Player& p, Creature& camel)
            {
                if (Pet* pet = PetOf(p))
                {
                    float const x = camel.Where().X() - 3.0f;
                    float const y = camel.Where().Y();
                    pet->NearTeleportTo(x, y, Ground(x, y, camel.Where().Z()), p.Where().Facing());
                    pet->Combat().Attack(&camel, false);
                }
            }

            /// The cat off the Camel and both out of combat, so that the walk after it is as before.
            static void CallPetBack(Player& p, Creature& camel)
            {
                if (Pet* pet = PetOf(p))
                {
                    pet->Combat().AttackStop();
                }
                camel.Combat().DeleteThreatList();
                camel.Combat().CombatStop(true);
            }

            static void ArmRoll(Player& p)
            {
                DropForcedProcs();
                ForceProc(p, kResistanceIsFutile, true);
            }

            /// Kill Command with Resistance is Futile! on him, from `focus`; the focus it left him short.
            int64 KillCommandFrom(Player& p, uint32 focus)
            {
                p.CastSpell(&p, kBuff, true);
                ReadyAgain(p, kKillCommand);
                SetFocus(p, focus);
                RestartRegen(p);
                p.CastSpell(&p, kKillCommand, false);
                return int64(focus) - int64(FocusOf(p));
            }

            void Read(uint32 k, Player& p, Creature& camel)
            {
                ++m_read;
                if (k == 0)
                {
                    m_petStaged = PetOf(p) != NULL;
                    m_pull = camel.IsInCombat() ? 1 : 0;
                }
                else if (k == kStillStep)
                {
                    m_still = p.Auras().HasAura(kBuff) ? 1 : 0;
                }
                else if (k == kMovingStep)
                {
                    m_moving = p.Auras().HasAura(kBuff) ? 1 : 0;
                    m_walked = camel.Where().X() > m_startX + 1.0f;
                    camel.StopMoving();
                }
                else if (k == kNetStep)
                {
                    m_cast = WentOff(p);
                }
                if (k + 1 == kSteps)
                {
                    m_renew = p.Auras().HasAura(kBuff) ? 1 : 0;
                    camel.StopMoving();
                    EndPet(p);
                }
            }

            /// Whether the last Kill Command went off: it starts the spell's cooldown, a refused one does not.
            static bool WentOff(Player& p)
            {
                return p.HasSpellCooldown(kKillCommand);
            }

            size_t m_read = 0;
            bool m_petStaged = false;
            bool m_walked = false;
            bool m_cast = false;
            float m_startX = 0.0f;
            int64 m_pull = -1;
            int64 m_still = -1;
            int64 m_moving = -1;
            int64 m_net = -1;
            int64 m_spent = -1;
            int64 m_renew = -1;
            std::string m_poor = "unread";
        };
    }

    void RegisterHunterMarksScenarios(Runner& r)
    {
        r.Register(new HunterMarkedForDeathScenario());
        r.Register(new HunterResistanceIsFutileScenario());
    }
}
