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

#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorStrikesOfOpportunity.cpp @brief The scenario of Strikes of Opportunity, the Arms mastery: the
 * chance it holds, the strike a white swing starts, the casts that never start one and the one roll of a cast that hits
 * several targets (1893).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of 1893: Strikes of Opportunity (76838) and Opportunity Strike (76858), the Arms staging's
        /// Mortal Strike (12294), Anger Management (12296), Two-Handed Weapon Specialization (12712) and War Academy
        /// rank 3 (84572), the warrior's Mastery (86479), Heroic Throw (57755), Execute (5308), Slam (1464) and the hit
        /// it casts (50782) and Cleave (845), as prints.py writes them from the client data; the base prints (the
        /// stances, Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& StrikesPrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 12294: 72 fields, fnv eec36ce5
{ 12294, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectBasePoints", 94 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 80 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 12296: 49 fields, fnv 619c298e
{ 12296, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 85 }, { "eff0.EffectBasePoints", 17 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 213 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12712: 26 fields, fnv c15687bd
{ 12712, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76838: 49 fields, fnv d9a90c41
{ 76838, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1074580685 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68988035072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 220 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84572: 26 fields, fnv a0631a91
{ 84572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 35459285647360 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86479: 26 fields, fnv d7de8265
{ 86479, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76858: 49 fields, fnv 470e84f8
{ 76858, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 57755: 26 fields, fnv 0f6d1699
{ 57755, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5308: 49 fields, fnv 83719c47
{ 5308, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 57 }, { "eff0.EffectChainAmplitude", 1050253722 }, { "eff0.EffectRealPointsPerLevel", 1059850289 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1464: 26 fields, fnv 2c6ccd5e
{ 1464, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 32 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50782: 49 fields, fnv 0b46d066
{ 50782, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 250 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1064900231 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 845: 49 fields, fnv ed261d3c
{ 845, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 2 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1893 `warrior-strikes-of-opportunity`: the Arms staging with a mastery rating of 8000 and the warrior's
         * Mastery passive, which put his chance past 100% (2.2 a point of mastery: the roll of every swing or cast that
         * may start the mastery lands on both trees, so what a cast starts depends on the rules alone), a two-hander in
         * Battle Stance and two Camels, 3 yards ahead and 3 yards to its side, each hit made a plain one. Read: his
         * mastery, the chance the text gives (2.2 a point, to the hundredth) and the aura's whole amount beside it. A
         * land is armed too for each step, as the seam answers a chance below 100% (a sure chance never asks it). Then,
         * counting the strikes (76858) each step's windows hold:
         *  1. a white swing: one strike, for the normalized weapon damage of the main hand (a band around the average of the
         *     damage fields with the swing's speed taken out and the normalized 3.3 s of a two-hander put in, after the Camel's
         *     armor), and none from the strike's own hit (one log in all);
         *  2. Heroic Throw (57755), 3. Slam (1464, its hit 50782), 4. Execute (5308, the Camel at 15%): none;
         *  5. Cleave (845), the Camel at full health again, two Camels hit: one strike.
         * The mastery's text reads "your melee attacks"; no capture shows a strike after Heroic Throw (0 of 17),
         * Execute (1 of 19) or Slam's hit (1 of 12), and a cast that hits several units rolls once (section 7, ruling 1
         * and the mastery's own roll).
         *
         * `strikesOfOpportunity`: `mastery=<m>,chance=<c>/<whole amount>,sure=<y/n>,swing=<n>,strike=<ok/off>,
         * throw=<n>,slam=<n>,slamHit=<n>,execute=<n>,cleave=<n>`. OK at `sure=y`, a whole amount that is the chance's
         * whole part, `swing=1`, `strike=ok`, `throw=0,slam=0,slamHit=1,execute=0,cleave=1` on the head (`slamHit` is
         * the count of Slam's own damage logs, 50782, in its step: without it a Slam that never hit would read
         * `slam=0`). The master's mastery strikes after each cast, and after each Camel Cleave hits:
         * `throw=1,slam=2,slamHit=1,execute=1,cleave=2` (BUG; Slam's cast 1464 and its hit 50782 each start a roll
         * there).
         */
        class WarriorStrikesOfOpportunity : public WarriorStrikeScenario
        {
        public:
            WarriorStrikesOfOpportunity() : WarriorStrikeScenario("warrior-strikes-of-opportunity", 1893, "strikesOfOpportunity") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return ArmsTalents({ kWarAcademyRank3 }); }

            int32 MasteryRating() const override { return kMasteryRating; }

            std::vector<uint32> KitSpells() const override { return { kMasteryPassive, kHeroicThrow, kSlam, kExecute, kCleave }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override { return NearCamels(1); }

            // Slam's cast, its hit and the read after it (the others are instant)
            uint32 CastEveryMs() const override { return 3200; }
            uint32 CastReadMs() const override { return 2400; }

            void AfterStage(Player& p) override
            {
                m_weapon = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his two-hander: ") + (m_weapon ? "equipped" : "not equipped"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                 // k0: the mastery read
                steps.push_back(Wait(1500));                // k1: the white swing, in its act
                Step heroicThrow = Cast(kHeroicThrow, false);   // k2
                heroicThrow.clearCooldown = true;
                steps.push_back(heroicThrow);
                Step slam = Cast(kSlam, false);             // k3: the damage log is of 50782
                slam.clearCooldown = true;
                slam.refusal = true;
                steps.push_back(slam);
                steps.push_back(TargetHealth(15, 1000));    // k4
                Step execute = Cast(kExecute, false);       // k5
                execute.clearCooldown = true;
                steps.push_back(execute);
                steps.push_back(TargetHealth(100, 1000));   // k6
                Step cleave = Cast(kCleave, false);         // k7
                cleave.clearCooldown = true;
                steps.push_back(cleave);
                steps.push_back(Wait(600));                 // k8
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return StrikesPrints(); }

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
                    if (k + 1 < kSteps && IsCast(st.steps[k + 1]))
                    {
                        ArmCast(st, *p);
                    }
                    return;
                }
                if (k == 0)
                {
                    HoldAllInCombat(st, *p);
                    reads["mastery"] = MasteryHundredths(*p);
                    reads["chance"] = int64(std::llround(kCoefficient * double(p->GetFloatValue(PLAYER_MASTERY)) * 100.0));
                    Aura const* const aura = p->Auras().GetAura(kMastery, EFFECT_INDEX_0);
                    reads["amount"] = aura ? int64(aura->GetModifier()->m_amount) : -1;
                    m_rec.Note("his mastery " + MasteryText(*p) + ", Strikes of Opportunity's chance 2.2 a point: " +
                               std::to_string(reads["chance"]) + " hundredths, the aura's whole amount " + std::to_string(reads["amount"]));
                }
                else if (k == kSwing)
                {
                    // the swing: a plain hit for it, the strike it starts and every strike the master would start after
                    // it
                    ArmCast(st, *p);
                    Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    reads["band"] = ArmorKeptMillionths(*p, *camel);
                    reads["want"] = NormalizedAverageHundredths(*p);
                    StrikeAt(*p, camel);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_weapon)
                {
                    return "INVALID(his two-hander did not hold in his main hand; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const mastery = Kept(st, 0, "mastery");
                int64 const chance = Kept(st, 0, "chance");
                int64 const amount = Kept(st, 0, "amount");
                std::vector<int64> const swingStrike = AmountsIn(kSwing, kOpportunityStrike);
                uint32 const swing = uint32(swingStrike.size());
                uint32 const heroicThrow = uint32(HitAmounts(kThrow, kOpportunityStrike).size());
                uint32 const slam = uint32(HitAmounts(kSlamStep, kOpportunityStrike).size());
                uint32 const slamHit = uint32(HitAmounts(kSlamStep, kSlamHit).size());
                uint32 const execute = uint32(HitAmounts(kExecuteStep, kOpportunityStrike).size());
                uint32 const cleave = uint32(HitAmounts(kCleaveStep, kOpportunityStrike).size());

                // the strike's amount: the normalized average (the damage fields' average with the swing's speed taken
                // out and the normalized 3.3 s put in) after the Camel's armor, within the band the weapon's own spread
                // and the stance's and the talents' percents leave
                double const kept = double(Kept(st, kSwing, "band")) / 1000000.0;
                double const want = double(Kept(st, kSwing, "want")) / 100.0 * kept;
                bool const inBand = !swingStrike.empty() && kept > 0.0 && double(swingStrike[0]) >= want * 0.5 && double(swingStrike[0]) <= want * 1.6;
                bool const sure = chance >= 10000;
                std::string const value = "mastery=" + Hundredths(mastery) + ",chance=" + Hundredths(chance) + "/" + std::to_string(amount) +
                                          ",sure=" + (sure ? "y" : "n") + ",swing=" + U(swing) + ",strike=" + (inBand ? "ok" : "off") +
                                          ",throw=" + U(heroicThrow) + ",slam=" + U(slam) + ",slamHit=" + U(slamHit) + ",execute=" + U(execute) + ",cleave=" + U(cleave);
                bool const ok = mastery > 0 && sure && amount == chance / 100 && swing == 1 && inBand && heroicThrow == 0 && slam == 0 &&
                                slamHit == 1 && execute == 0 && cleave == 1;
                std::string const detail =
                    "Strikes of Opportunity (76838), a chance of 2.2 a point of mastery to the hundredth, starts one Opportunity Strike "
                    "(76858, the normalized weapon damage) after a white swing and none after its own hit, none after Heroic Throw, Slam or "
                    "Execute, and one for a Cleave that hits two Camels; the master's mastery rolls a whole-percent chance for each Camel "
                    "and after every cast";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// He and every Camel held in combat with each other (out of combat a decay tick could take rage before a
            /// cast).
            void HoldAllInCombat(St const& st, Player& p)
            {
                for (size_t i = 0; i < st.targets.size(); ++i)
                {
                    if (Creature* camel = Get(st.targets[i]))
                    {
                        camel->Combat().AddThreat(&p, 100.0f);
                        p.Combat().SetInCombatWith(camel);
                        camel->Combat().SetInCombatWith(&p);
                    }
                }
            }

            /// The next cast: both held in combat, all the rage, plain hits armed for it and the strikes it starts, and
            /// two lands armed for the mastery (a chance below 100% asks the seam; his, past 100%, never does).
            void ArmCast(St const& st, Player& p)
            {
                HoldAllInCombat(st, p);
                SetRage(p, 1000);
                ForceCleanHits(p, kSets);
                DropForcedProcs();
                ForceProc(p, kMastery, true);
                ForceProc(p, kMastery, true);
            }

            /// The fraction of a hit the Camel's armor lets through, in millionths, from the engine's own reckoning.
            static int64 ArmorKeptMillionths(Player& p, Creature& camel)
            {
                return int64(p.Combat().CalcArmorReducedDamage(&camel, 1000000));
            }

            /// The average of a swing of his normalized as the text of Opportunity Strike reads
            /// (NORMALIZED_WEAPON_DMG): the damage fields' average (the weapon's own plus attack power times the
            /// weapon's speed over 14) less that term plus the same with the normalized 3.3 s of a two-hander, in
            /// hundredths.
            static int64 NormalizedAverageHundredths(Player const& p)
            {
                double const average = (double(p.GetFloatValue(UNIT_FIELD_MINDAMAGE)) + double(p.GetFloatValue(UNIT_FIELD_MAXDAMAGE))) / 2.0;
                double const power = double(p.GetTotalAttackPowerValue(BASE_ATTACK));
                double const speed = double(p.GetAttackTime(BASE_ATTACK)) / 1000.0;
                return int64(std::llround((average - power * speed / 14.0 + power * 3.3 / 14.0) * 100.0));
            }

            /// `hundredths` as a decimal with two places.
            static std::string Hundredths(int64 hundredths)
            {
                char text[32];
                snprintf(text, sizeof(text), "%lld.%02lld", (long long)(hundredths / 100), (long long)(std::llabs(hundredths) % 100));
                return text;
            }

            static constexpr uint32 kWarAcademyRank3 = 84572;           ///< the Arms tab's first talent (10134), rank 3
            static constexpr uint32 kMasteryPassive = 86479;            ///< the warrior's Mastery: aura 318 bp 8 (no talent: no points)
            static constexpr uint32 kMastery = 76838;                   ///< effect 0: aura 4, bonus coefficient 2.2
            static constexpr uint32 kOpportunityStrike = 76858;         ///< NORMALIZED_WEAPON_DMG, WEAPON_PERCENT 100
            static constexpr uint32 kHeroicThrow = 57755;
            static constexpr uint32 kSlam = 1464;                       ///< casts 50782
            static constexpr uint32 kSlamHit = 50782;                   ///< Slam's own damage, which its step must log once
            static constexpr uint32 kExecute = 5308;
            static constexpr uint32 kCleave = 845;
            static constexpr double kCoefficient = 2.2;                 ///< 76838's first effect's bonus coefficient, in the client data
            static constexpr int32 kMasteryRating = 8000;
            static constexpr uint32 kSets = 8;                          ///< sets of plain hits armed for a cast, its strikes and spare ones
            static constexpr uint32 kSwing = 1;
            static constexpr uint32 kThrow = 2;
            static constexpr uint32 kSlamStep = 3;
            static constexpr uint32 kExecuteStep = 5;
            static constexpr uint32 kCleaveStep = 7;
            static constexpr size_t kSteps = 9;

            bool m_weapon = false;
        };
    }

    void RegisterWarriorStrikesOfOpportunityScenarios(Runner& r)
    {
        r.Register(new WarriorStrikesOfOpportunity());
    }
}
