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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinSacredDuty.cpp
 * @brief The scenarios of the Protection talent Sacred Duty (2179 and 2180): what rolls it (a Judgement that landed
 * once, Avenger's Shield once for each enemy it hits) and what uses up the guaranteed critical strike it gives (a
 * Shield of the Righteous that lands, not one that misses or is dodged).
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenarios 2179 and 2180 cast, learn or put on him beyond the base prints:
        /// Judgement (20271) and the judgement of Seal of Truth (31804), Sacred Duty rank 2 (53710) and the buff it
        /// gives (85433), Avenger's Shield (31935), Shield of the Righteous (53600) and Crusader Strike (35395), and
        /// the ranks of ProtPath with the Protection mastery, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& SacredDutyPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53710: 26 fields, fnv 400f8f3c
{ 53710, { { "eff0.present", 0 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 42 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 85433 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 85433: 26 fields, fnv ff9f4aea
{ 85433, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 4503599627370496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31935: 72 fields, fnv ab649bd0
{ 31935, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 439 }, { "eff0.EffectBonusCoefficient", 1045891645 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 3 }, { "eff0.EffectDieSides", 97 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 68 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectChainTargets", 3 }, { "eff1.EffectMechanic", 26 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 27 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectChainTargets", 3 }, { "eff2.EffectMechanic", 9 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 53600: 72 fields, fnv bfe94a14
{ 53600, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 100 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 35395: 72 fields, fnv 0a1bc219
{ 35395, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 63648: 49 fields, fnv 7ada8d89
{ 63648, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 136 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 20225: 49 fields, fnv 3cdfc4a1
{ 20225, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2305851805306716160 }, { "eff0.EffectSpellClassMask.Flags2", 65536 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 8796093022208 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 87164: 26 fields, fnv 8f28e88d
{ 87164, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20145: 26 fields, fnv d35965c6
{ 20145, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 142 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20488: 26 fields, fnv 6868a292
{ 20488, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -20000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53595: 72 fields, fnv 075416f2
{ 53595, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 30 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 9 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 88263 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 84629: 72 fields, fnv 97dcd7e4
{ 84629, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 84627 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 187 }, { "eff2.EffectBasePoints", -6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 84636: 49 fields, fnv 5d6d6f11
{ 84636, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 140737496743936 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 9007749010554880 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84633: 49 fields, fnv afa0ef24
{ 84633, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 32 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 32 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 20925: 26 fields, fnv a8c1dd5d
{ 20925, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 150 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85646: 26 fields, fnv a107c03e
{ 85646, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 70940: 26 fields, fnv f35ef77c
{ 70940, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76671: 49 fields, fnv 0a478e2f
{ 76671, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 51 }, { "eff0.EffectBonusCoefficient", 1074790400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 225 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 86474: 26 fields, fnv d7de8265
{ 86474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 88263: 26 fields, fnv 68916fb6
{ 88263, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 53 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84627: 26 fields, fnv ef2c783d
{ 84627, { { "eff0.present", 1 }, { "eff0.Effect", 137 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2179 `paladin-sacred-duty-rolls`: a level 85 human paladin who has learned the Protection path (ProtPath:
         * five points a tier) and Sacred Duty rank 2 (53710: 50 percent; it needs Holy Shield, which the path holds),
         * taught Judgement (20271) and Crusader Strike (35395), a one-hander (2.6 s) and a shield in his hands
         * (Avenger's Shield needs the shield), Seal of Truth on him (entered at step 0), a Camel three yards ahead and
         * two more three yards to its sides, all within reach of him and of each other. Four steps 2.5 s apart, each
         * acting at its start; in each the buff 85433 is taken off him, his cooldown of the spell taken off and his
         * mana full, the chance rolls of Sacred Duty armed to land (ForceProcs: events a script refuses roll too, so
         * the same answer is armed ten times and the rest dropped after the cast), every roll of the cast made a plain
         * hit (ArmSealRolls) or, for the Judgement that misses, its hit roll forced a miss (ArmStrike), and the cast
         * made as the cast handler makes it; each act counts the casts of 85433 he made in it (one SMSG_SPELL_GO each):
         *  - 0: a Judgement that lands (its judgement 31804 dealt); 1: a Judgement that misses (none dealt);
         *  - 2: Avenger's Shield at the three Camels (three damage logs of it: one for each enemy it hits); 3: Crusader
         *    Strike.
         *
         * `sacredDutyRolls`: `judge=<casts of 85433 for the landed Judgement>,miss=<for the missed one>,
         * shield=<for Avenger's Shield>,strike=<for Crusader Strike>`. OK at `judge=1,miss=0,shield=3,strike=0`: a
         * landed Judgement rolls the talent once, Avenger's Shield once for each of the three enemies it hits, and
         * a miss or any other spell none. On world database 22.16.050 and the old code a database row of the talent let
         * no event of those through (BUG): `judge=0,miss=0,shield=0,strike=0`. The casts of Avenger's Shield are
         * counted at the step's read, after its three hits have flown in (speed 35, at least 5 yards each: 142 ms).
         * INVALID when the stage did not teach 53710 or a shield, a cast was refused, a Judgement did not land or miss
         * as the step wants, or Avenger's Shield did not hit three Camels.
         */
        class PaladinSacredDutyRolls : public PaladinSealScenario
        {
        public:
            PaladinSacredDutyRolls()
                : PaladinSealScenario("paladin-sacred-duty-rolls", 2179, "sacredDutyRolls") {}

        protected:
            /// Judgement and Crusader Strike: his stage teaches them. The tree teaches Avenger's Shield.
            std::vector<uint32> KitSpells() const override { return { kJudgement, kCrusaderStrike }; }

            /// The path's ranks and then the talent's second rank (tier 5: twenty-five points in the tree before it).
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(Appended(ProtPath(), { kSacredDuty }));
            }

            /// Two more Camels, at the first one's two sides.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kCamelSide }, { 0.0f, -kCamelSide } };
            }

            void AfterStage(Player& p) override
            {
                m_shield = GiveOneHandAndShield(p);
                m_rec.Note(std::string("his one-hander and shield: ") + (m_shield ? "equipped" : "not equipped"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kActs; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                steps.push_back(Wait(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return SacredDutyPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    // Avenger's Shield flies (speed 35, from at least 5 yards: 142 ms to each Camel, and 3 x 142 =
                    // 426 ms were the jumps one after the other), so its hits land after the cast call and before this
                    // read, 1.8 s into the step: the casts of the buff are counted now, then what is left armed is
                    // dropped
                    if (k == kShieldStep && p)
                    {
                        st.seen[k].reads["buffs"] = int64(CastsSince(m_rec, m_from, *p, kBuff));
                    }
                    DropForced();
                    DropForcedProcs();
                    return;
                }
                if (!p || !camel || k == kEndStep)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == kLandedStep)
                {
                    reads["taught"] = Holds(p, kSacredDuty);
                    SealsOff(*p);
                    reads["sealed"] = EnterSeal(*p, kSealOfTruth) ? 1 : 0;
                }
                std::vector<Creature*> camels;
                for (ObjectGuid const& guid : st.targets)
                {
                    camels.push_back(Get(guid));
                }
                for (Creature* each : camels)
                {
                    if (each)
                    {
                        each->SetMaxHealth(kCamelHealth);
                    }
                }
                reads["pack"] = int64(CamelPack(*p, camels, k == kShieldStep ? kCamels : 1, kReachYards));
                uint32 spell = kJudgement;
                if (k == kShieldStep)
                {
                    spell = kAvengersShield;
                }
                else if (k == kStrikeStep)
                {
                    spell = kCrusaderStrike;
                }
                p->Auras().RemoveAurasDueToSpell(kBuff);
                HoldInCombat(*p, *camel);
                ReadyCast(*p, spell);
                ForceProcs(*p, kSacredDuty, true, kArmed);
                if (k == kMissedStep)
                {
                    ArmStrike(*p, Combat::ForcedOutcome::Miss);
                }
                else
                {
                    ArmSealRolls(*p);
                }
                m_from = m_rec.Packets().size();
                reads["cast"] = CastAsHandler(p, spell, camel, uint8(k + 1)) ? 1 : 0;
                reads["buffs"] = int64(CastsSince(m_rec, m_from, *p, kBuff));
                if (k != kShieldStep)
                {
                    // an instant cast: every hit has landed
                    DropForcedProcs();
                    DropForced();
                }
                p->Combat().AttackStop();
                m_rec.Note("step " + U(k + 1) + ": " + U(uint32(reads["buffs"])) + " casts of " + U(kBuff) +
                           ", the pack " + U(uint32(reads["pack"])) + " Camels within " + U(uint32(kReachYards)) +
                           " yards");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kLandedStep, "taught") != 1 || Kept(st, kLandedStep, "sealed") != 1 || !m_shield ||
                    st.targets.size() < kCamels)
                {
                    return "INVALID(the stage did not teach Sacred Duty (" + U(kSacredDuty) + ") or Seal of Truth, a "
                           "shield or two Camels were not staged; the notes name which)";
                }
                for (uint32 k = 0; k < kActs; ++k)
                {
                    if (Kept(st, k, "cast") != 1)
                    {
                        return "INVALID(the spellbook refused the cast of step " + U(k + 1) + ")";
                    }
                }
                if (HitAmounts(kLandedStep, kTruthJudgement).empty())
                {
                    return "INVALID(the Judgement of step 1 dealt no Judgement of Truth)";
                }
                if (!HitAmounts(kMissedStep, kTruthJudgement).empty())
                {
                    return "INVALID(the Judgement of step 2 was meant to miss and dealt a Judgement of Truth)";
                }
                if (Kept(st, kShieldStep, "pack") != int64(kCamels) ||
                    HitLogs(kShieldStep, kAvengersShield).size() != kCamels)
                {
                    return "INVALID(Avenger's Shield hit " + U(uint32(HitLogs(kShieldStep, kAvengersShield).size())) +
                           " Camels of the " + U(kCamels) + " within reach)";
                }

                int64 const judge = Kept(st, kLandedStep, "buffs");
                int64 const miss = Kept(st, kMissedStep, "buffs");
                int64 const shield = Kept(st, kShieldStep, "buffs");
                int64 const strike = Kept(st, kStrikeStep, "buffs");
                std::string const value = "judge=" + std::to_string(judge) + ",miss=" + std::to_string(miss) +
                                          ",shield=" + std::to_string(shield) + ",strike=" + std::to_string(strike);
                bool const ok = judge == 1 && miss == 0 && shield == int64(kCamels) && strike == 0;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Sacred Duty rolls once for a Judgement that landed and once for each enemy Avenger's Shield "
                       "hits (" + U(kCamels) + " Camels), and for nothing else; every roll was armed to land)";
            }

        private:
            /// Judgement of Truth, the judgement of Seal of Truth.
            static constexpr uint32 kTruthJudgement = 31804;
            /// Sacred Duty rank 2, the buff it gives, Avenger's Shield and Crusader Strike.
            static constexpr uint32 kSacredDuty = 53710;
            static constexpr uint32 kBuff = 85433;
            static constexpr uint32 kAvengersShield = 31935;
            static constexpr uint32 kCrusaderStrike = 35395;
            /// How many times the talent's chance is armed for an act: every event of the act that rolls it, the ones a
            /// script refuses included.
            static constexpr uint32 kArmed = 10;
            /// The three Camels Avenger's Shield hits, the yards the first sits ahead and the Camels' sides, the yards
            /// within which the pack stands, and the Camels' health (no hit of the scenario kills one).
            static constexpr uint32 kCamels = 3;
            static constexpr float kCamelSide = 3.0f;
            static constexpr float kReachYards = 8.0f;
            static constexpr uint32 kCamelHealth = 3000000;
            /// The steps: the landed Judgement, the missed one, Avenger's Shield, Crusader Strike, the end.
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kLandedStep = 0;
            static constexpr uint32 kMissedStep = 1;
            static constexpr uint32 kShieldStep = 2;
            static constexpr uint32 kStrikeStep = 3;
            static constexpr uint32 kEndStep = 4;
            static constexpr uint32 kActs = 4;
            static constexpr size_t kSteps = 5;

            bool m_shield = false;
            /// The packet index before the act's cast: Avenger's Shield's casts of the buff are counted at the read.
            size_t m_from = 0;
        };

        /**
         * S2180 `paladin-sacred-duty-charge`: a level 85 human paladin who has learned the Protection path (ProtPath:
         * five points a tier; Shield of the Righteous is on it), taught Crusader Strike (35395), a one-hander (2.6 s)
         * and a shield in his hands, and a Camel three yards ahead. Four steps 2.5 s apart, each acting at its start,
         * every roll of the cast a plain hit but the one each step names, Holy Power set to 3 for a Shield of the
         * Righteous (53600), his cooldown of the spell off and his mana full; the buff 85433 is put on him in step 0 by
         * a triggered self-cast and never again, and each act reads whether he holds it after the cast:
         *  - 0: Crusader Strike; 1: Shield of the Righteous with its hit roll forced a miss; 2: Shield of the Righteous
         *    with its hit roll forced a dodge;
         *  - 3: Shield of the Righteous that lands, only its hit and block rolls armed: the critical roll is the
         *    engine's own, and the buff's +100 percent critical chance on the spell decides it; the crit flag of its
         *    damage log is read.
         *
         * `sacredDutyCharge`: `strike=<85433 held after Crusader Strike>,miss=<after the miss>,dodge=<after the
         * dodge>,land=<after the landed one>,crit=<1 when the landed one was a critical strike>`. OK at
         * `strike=1,miss=1,dodge=1,land=0,crit=1`: the buff stays through a spell that is not Shield of the Righteous,
         * a miss and a dodge, and a Shield of the Righteous that lands is a critical strike and uses it up. At the old
         * head the cast end of the missed one used the charge up (BUG): `strike=1,miss=0,dodge=0,land=0,crit=1`; the
         * buff is put on him again before the last cast when he does not hold it, and the old code keeps its +100 for
         * that cast's hit (the spell modifiers a cast end takes off stay with the cast), so the critical strike is
         * certain on both trees. INVALID when the stage did not teach Shield of the Righteous or a shield, the buff did
         * not stand at step 0, a cast was refused, a miss or a dodge dealt damage or the landed one dealt none.
         */
        class PaladinSacredDutyCharge : public PaladinSealScenario
        {
        public:
            PaladinSacredDutyCharge()
                : PaladinSealScenario("paladin-sacred-duty-charge", 2180, "sacredDutyCharge") {}

        protected:
            /// Crusader Strike: his stage teaches it.
            std::vector<uint32> KitSpells() const override { return { kCrusaderStrike }; }

            /// The path's ranks: Shield of the Righteous is the path's tier-3 talent.
            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(ProtPath()); }

            void AfterStage(Player& p) override
            {
                m_shield = GiveOneHandAndShield(p);
                m_rec.Note(std::string("his one-hander and shield: ") + (m_shield ? "equipped" : "not equipped"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kActs; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                steps.push_back(Wait(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return SacredDutyPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    // every roll of the act was made by its read: what is left armed is dropped
                    DropForced();
                    return;
                }
                if (!p || !camel || k == kEndStep)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(camel->GetMaxHealth());
                HoldInCombat(*p, *camel);
                uint32 const spell = k == kStrikeStep ? kCrusaderStrike : kShieldOfTheRighteous;
                if (k == kStrikeStep)
                {
                    reads["taught"] = p->HasSpell(kShieldOfTheRighteous) ? 1 : 0;
                    p->CastSpell(p, kBuff, true);
                    reads["placed"] = Holds(p, kBuff);
                }
                if (k == kLandStep && !Holds(p, kBuff))
                {
                    // the old code used the buff up at the miss: it is put on him again for the landing cast
                    p->CastSpell(p, kBuff, true);
                    reads["replaced"] = Holds(p, kBuff);
                }
                ReadyCast(*p, spell);
                SetHolyPower(*p, kMaxHolyPower);
                switch (k)
                {
                    case kStrikeStep:
                        ArmStrike(*p, Combat::ForcedOutcome::Hit);
                        break;
                    case kMissStep:
                        ArmStrike(*p, Combat::ForcedOutcome::Miss);
                        break;
                    case kDodgeStep:
                        ArmStrike(*p, Combat::ForcedOutcome::Dodge);
                        break;
                    default:
                        // the hit and block rolls only: the critical roll is the engine's own draw
                        DropForced();
                        Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                        Force(*p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                        break;
                }
                reads["cast"] = CastAsHandler(p, spell, camel, uint8(k + 1)) ? 1 : 0;
                DropForced();
                p->Combat().AttackStop();
                reads["held"] = Holds(p, kBuff);
                m_rec.Note("step " + U(k + 1) + ": the buff " + U(kBuff) +
                           (reads["held"] ? " is on him" : " is not on him"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (Kept(st, kStrikeStep, "taught") != 1 || Kept(st, kStrikeStep, "placed") != 1 || !m_shield)
                {
                    return "INVALID(the stage did not teach Shield of the Righteous (" + U(kShieldOfTheRighteous) +
                           ") or a shield, or the buff " + U(kBuff) + " was not put on him)";
                }
                for (uint32 k = 0; k < kActs; ++k)
                {
                    if (Kept(st, k, "cast") != 1)
                    {
                        return "INVALID(the spellbook refused the cast of step " + U(k + 1) + ")";
                    }
                }
                if (!HitLogs(kMissStep, kShieldOfTheRighteous).empty() ||
                    !HitLogs(kDodgeStep, kShieldOfTheRighteous).empty())
                {
                    return "INVALID(the Shield of the Righteous forced to miss or to be dodged dealt damage)";
                }
                std::vector<HitLog> const landed = HitLogs(kLandStep, kShieldOfTheRighteous);
                if (landed.empty())
                {
                    return "INVALID(the Shield of the Righteous of step 4 dealt no damage)";
                }

                int64 const strike = Kept(st, kStrikeStep, "held");
                int64 const miss = Kept(st, kMissStep, "held");
                int64 const dodge = Kept(st, kDodgeStep, "held");
                int64 const land = Kept(st, kLandStep, "held");
                int64 const crit = landed[0].crit ? 1 : 0;
                std::string const value = "strike=" + std::to_string(strike) + ",miss=" + std::to_string(miss) +
                                          ",dodge=" + std::to_string(dodge) + ",land=" + std::to_string(land) +
                                          ",crit=" + std::to_string(crit);
                bool const ok = strike == 1 && miss == 1 && dodge == 1 && land == 0 && crit == 1;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the buff stays through Crusader Strike, a Shield of the Righteous that misses and one that is "
                       "dodged, and the one that lands is a critical strike (the buff's 100 percent, its critical roll "
                       "not armed) and uses it up)";
            }

        private:
            /// Shield of the Righteous, the buff Sacred Duty gives and Crusader Strike.
            static constexpr uint32 kShieldOfTheRighteous = 53600;
            static constexpr uint32 kBuff = 85433;
            static constexpr uint32 kCrusaderStrike = 35395;
            /// The Camel's health (no hit of the scenario kills it).
            static constexpr uint32 kCamelHealth = 3000000;
            /// The steps: Crusader Strike, the miss, the dodge, the landed Shield of the Righteous, the end.
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kStrikeStep = 0;
            static constexpr uint32 kMissStep = 1;
            static constexpr uint32 kDodgeStep = 2;
            static constexpr uint32 kLandStep = 3;
            static constexpr uint32 kEndStep = 4;
            static constexpr uint32 kActs = 4;
            static constexpr size_t kSteps = 5;

            bool m_shield = false;
        };
    }

    void RegisterPaladinSacredDutyScenarios(Runner& r)
    {
        r.Register(new PaladinSacredDutyRolls());
        r.Register(new PaladinSacredDutyCharge());
    }
}
