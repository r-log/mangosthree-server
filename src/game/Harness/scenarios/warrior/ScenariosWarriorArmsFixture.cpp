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
#include "entities/player/talents/TalentMgr.h"

#include <string>
#include <vector>

/**
 * @file ScenariosWarriorArmsFixture.cpp
 * @brief The scenario of the Arms services of the fixture (1870): the self-test of the Arms staging, the enemy's own
 * casts, the staged health, the bleed reader and the forced proc roll.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Arms staging puts on him and of what the scenario casts or reads: Mortal Strike
        /// (12294), Anger Management (12296), Two-Handed Weapon Specialization (12712), Strikes of Opportunity (76838),
        /// War Academy rank 3 (84572), Deep Wounds' three ranks (12834, 12849, 12867) and what they trigger, the Camel's
        /// Charge Stun (7922), Frost Nova (122), Hamstring (1715) and Disarm (676), Rend (772) and its bleed (94009),
        /// Taste for Blood rank 2 (56637) and its buff (60503), the warrior's Mastery passive (86479) and Opportunity Strike
        /// (76858, which Strikes of Opportunity can cast once his mastery is above 0), as prints.py writes them from the
        /// client data; the base
        /// prints (the stances, Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& FixturePrints()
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
// 12834: 26 fields, fnv 512292a5
{ 12834, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12162 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12162: 26 fields, fnv 486cb2c3
{ 12162, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12849: 26 fields, fnv c0d12ec3
{ 12849, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12850 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12850: 26 fields, fnv 486cb2c3
{ 12850, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12867: 26 fields, fnv c3b1a970
{ 12867, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12868 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12868: 26 fields, fnv 486cb2c3
{ 12868, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 7922: 26 fields, fnv 4fd159da
{ 7922, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 122: 49 fields, fnv 2ec0d9e1
{ 122, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRadiusIndex_1", 32 }, { "eff0.EffectRealPointsPerLevel", 1056964608 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.EffectRadiusIndex_1", 32 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1715: 26 fields, fnv 5ca4e43e
{ 1715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 676: 72 fields, fnv 73594f3d
{ 676, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 67 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 278 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 772: 26 fields, fnv c2ae2765
{ 772, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 94009 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94009: 26 fields, fnv f803906b
{ 94009, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56637: 49 fields, fnv 2cb65338
{ 56637, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.EffectTriggerSpell", 60503 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 60503: 26 fields, fnv c745316f
{ 60503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86479: 26 fields, fnv d7de8265
{ 86479, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76858: 49 fields, fnv 470e84f8
{ 76858, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1870 `warrior-arms-fixture`: the fixture's self-test. A level 85 human warrior in Battle Stance with a two-hander
         * in his main hand, staged as an Arms warrior (War Academy rank 3, the Arms tab's first talent: ArmsTalents; Taste
         * for Blood rank 2, 56637, taught with his kit), and a Camel three yards ahead. One step acts (the first, at 0 s)
         * and the rest read:
         *  - the staging: the primary tree's four spells (Mortal Strike 12294, Anger Management 12296, Two-Handed Weapon
         *    Specialization 12712, Strikes of Opportunity 76838) known and the primary tree the Arms tab 746; his mastery
         *    (PLAYER_MASTERY) printed, a rating of 1000 staged and the warrior's Mastery passive 86479 (aura 318) taught with
         *    his kit, since with no Mastery passive held the field is 0 whatever the rating (Player::UpdateMasteryAuras);
         *    with his mastery above 0, Strikes of Opportunity may cast Opportunity Strike 76858 on Rend's hit (its own
         *    roll, not the forced one): no judge reads it;
         *  - his health: StageMaxHealth(150000) read back as his maximum and his current health, after the gear and the
         *    stance (a later stat update resets the maximum);
         *  - the enemy's own cast (EnemyCastsAt): the Camel casts Charge Stun 7922, Frost Nova 122, Hamstring 1715 and
         *    Disarm 676 at him, each with its hit made certain, and each holder is read on him and taken off again;
         *  - the bleed reader (BleedView) on Rend's bleed (94009) on the Camel, his own: read at the act of the cast, six
         *    ticks of 3000 ms (the apply tick is the first tick, which the next update runs), then at its read, after that
         *    tick, five;
         *  - the forced proc roll (ForceProc): Taste for Blood rank 2 (56637; its first rank's row is 56636's, which
         *    names Rend's periodic tick) has a chance of 66 on each tick. Armed before the cast: a fail, then a land. The
         *    first tick (the apply tick) rolls and procs nothing (60503 is not on him), the second (at 3 s) lands and puts
         *    60503 on him, the third (at 6 s) is asked and not answered, so it drew (the log shows the three asks).
         *
         * `fixture`: `tree=<the four spells>,mastery=<m>,hp=<h>,enemy=<stun/root/snare/disarm>,bleed=<ticks>x<period>->
         * <ticks after one>,proc=<fail/land/free>`. OK at `tree=12294/12296/12712/76838,mastery=<m>,hp=150000,
         * enemy=stun/root/snare/disarm,bleed=6x3000->5,proc=fail/land/free`, the mastery any value above 0 (its value is the
         * engine's, the box records it). On the master the fixture's services do not exist and the scenario cannot build;
         * on the head the line reads OK.
         */
        class WarriorArmsFixture : public WarriorProofScenario
        {
        public:
            WarriorArmsFixture() : WarriorProofScenario("warrior-arms-fixture", 1870, "fixture") {}

        protected:
            bool TakesDamage() const override { return true; }

            /// A rating that gives some mastery; the stage read checks the rating it staged.
            int32 MasteryRating() const override { return kMasteryRating; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ArmsTalents({ kWarAcademyRank3 });
            }

            std::vector<uint32> KitSpells() const override { return { kRend, kTasteForBlood, kMasteryPassive }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                 // k0: the act reads the staging and the Camel's casts; its read arms
                Step rend = Cast(kRend, false);             // k1: Rend, read at its act and its read
                rend.aura = true;
                rend.clearCooldown = true;
                steps.push_back(rend);
                steps.push_back(Wait(1000));                // k2
                steps.push_back(Wait(3000));                // k3: after the second tick
                steps.push_back(Wait(1000));                // k4: after the third tick
                steps.push_back(Wait(500));                 // k5
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return FixturePrints(); }

            void AfterStage(Player& p) override
            {
                m_weapon = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                StageMaxHealth(p, kHealth);
                m_rec.Note(std::string("his two-hander: ") + (m_weapon ? "equipped" : "not equipped"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    if (k == kStageStep)
                    {
                        ReadStaging(*p);
                        ReadEnemy(*p, *camel);
                    }
                    else if (k == kRendStep)
                    {
                        BleedRead const bleed = BleedView(*camel, p->GetObjectGuid(), kBleed);
                        m_bleedFound = bleed.found;
                        m_bleedTicks = bleed.remainingTicks;
                        m_bleedPeriod = bleed.periodMs;
                        m_rec.Note(std::string("Rend's bleed on the Camel at the cast: ") + (bleed.found ? "held" : "not held") + ", " +
                                   U(bleed.remainingTicks) + " ticks of " + U(bleed.periodMs) + " ms");
                    }
                    return;
                }
                if (k == kStageStep)
                {
                    // the cast of Rend: rage to the most, a plain hit armed for it, and the two answers for the first two
                    // rolls of Taste for Blood's chance, a fail and then a land (the third is not armed: it draws)
                    SetRage(*p, 1000);
                    DropForced();
                    DropForcedProcs();
                    Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    ForceProc(*p, kTasteForBlood, false);
                    ForceProc(*p, kTasteForBlood, true);
                    m_rec.Note("Taste for Blood rolls armed for him: fail, land; pending " + U(ForcedProcs::Pending()));
                }
                else if (k == kRendStep)
                {
                    BleedRead const bleed = BleedView(*camel, p->GetObjectGuid(), kBleed);
                    m_bleedAfterOne = bleed.found ? int64(bleed.remainingTicks) : -1;
                    reads["buff"] = Holds(p, kBuff);
                    reads["asks"] = int64(ForcedProcs::LogSize());
                    m_rec.Note("after the first tick: " + U(bleed.remainingTicks) + " ticks left, Taste for Blood's buff " +
                               std::string(Holds(p, kBuff) ? "on him" : "not on him") + ", " + U(ForcedProcs::LogSize()) + " ask(s)");
                }
                else if (k == kSecondTickStep)
                {
                    reads["buff"] = Holds(p, kBuff);
                    reads["asks"] = int64(ForcedProcs::LogSize());
                    m_rec.Note(std::string("after the second tick: Taste for Blood's buff ") + (Holds(p, kBuff) ? "on him" : "not on him") +
                               ", " + U(ForcedProcs::LogSize()) + " ask(s)");
                }
                else if (k == kThirdTickStep)
                {
                    reads["asks"] = int64(ForcedProcs::LogSize());
                    m_asks = ForcedProcs::LogFrom(0);
                    m_rec.Note("after the third tick: " + U(ForcedProcs::LogSize()) + " ask(s)");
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

                bool const treeOk = m_treeKnown == 4 && m_tree == kArmsTab;
                std::string const tree = m_treeText;
                bool const hpOk = m_hpMax == kHealth && m_hpNow == kHealth;
                bool const enemyOk = m_enemy == "stun/root/snare/disarm";
                std::string const bleed = "bleed=" + std::string(m_bleedFound ? U(m_bleedTicks) : "-") + "x" + U(m_bleedPeriod) + "->" +
                                          std::to_string(m_bleedAfterOne);
                bool const bleedOk = m_bleedFound && m_bleedTicks == 6 && m_bleedPeriod == 3000 && m_bleedAfterOne == 5;

                // the proc rolls: the first ask answered as a fail with no buff after it, the second answered as a land with the
                // buff on him after it, the third asked and not answered (it drew)
                bool const failed = m_asks.size() >= 1 && m_asks[0].answered && !m_asks[0].lands && Kept(st, kRendStep, "buff") == 0;
                bool const landed = m_asks.size() >= 2 && m_asks[1].answered && m_asks[1].lands && Kept(st, kSecondTickStep, "buff") == 1;
                bool const drew = m_asks.size() == 3 && !m_asks[2].answered;
                std::string const proc = std::string("proc=") + (failed ? "fail" : "?") + "/" + (landed ? "land" : "?") + "/" +
                                         (drew ? "free" : "?");

                std::string const value = "tree=" + tree + ",mastery=" + m_mastery + ",hp=" + std::to_string(m_hpMax) + ",enemy=" + m_enemy + "," +
                                          bleed + "," + proc;
                bool const ok = treeOk && m_masteryHundredths > 0 && hpOk && enemyOk && bleedOk && failed && landed && drew;
                std::string const detail =
                    "the Arms staging teaches the primary tree's four spells, the stage's maximum health reads back, the Camel's own "
                    "casts land on him, the bleed reader gives Rend's six ticks of 3000 ms and five after one, and the forced proc "
                    "roll answers Taste for Blood rank 2's chance a fail and a land, once each, then draws";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The primary tree's four spells and the mastery, read.
            void ReadStaging(Player& p)
            {
                static uint32 const tree[] = { 12294, 12296, 12712, 76838 };
                m_treeKnown = 0;
                m_treeText.clear();
                for (uint32 spell : tree)
                {
                    if (p.HasSpell(spell))
                    {
                        ++m_treeKnown;
                        m_treeText += (m_treeText.empty() ? "" : "/") + U(spell);
                    }
                }
                if (m_treeText.empty())
                {
                    m_treeText = "-";
                }
                m_tree = p.GetTalentMgr().PrimaryTree(p.GetTalentMgr().ActiveSpec());
                m_masteryHundredths = MasteryHundredths(p);
                m_mastery = MasteryText(p);
                m_hpMax = p.GetMaxHealth();
                m_hpNow = p.GetHealth();
                m_rec.Note("his primary tree " + U(m_tree) + ", spells known " + m_treeText + "; mastery " + m_mastery + "; health " +
                           U(m_hpNow) + "/" + U(m_hpMax));
            }

            /// The Camel's four casts at him, each read as a holder on him and taken off again.
            void ReadEnemy(Player& p, Creature& camel)
            {
                struct Enemy { uint32 spell; char const* word; };
                static Enemy const casts[] = { { kStun, "stun" }, { kRoot, "root" }, { kSnare, "snare" }, { kDisarm, "disarm" } };
                m_enemy.clear();
                for (Enemy const& cast : casts)
                {
                    EnemyCastsAt(camel, p, cast.spell);
                    bool const held = p.Auras().HasAura(cast.spell);
                    m_enemy += (m_enemy.empty() ? "" : "/") + std::string(held ? cast.word : "no");
                    p.Auras().RemoveAurasDueToSpell(cast.spell);
                }
                m_rec.Note("the Camel's casts on him: " + m_enemy + "; each taken off again");
            }

            static constexpr uint32 kWarAcademyRank3 = 84572;   ///< the Arms tab's first talent (10134), rank 3: 84570 / 84571 / 84572
            static constexpr uint32 kTasteForBlood = 56637;     ///< Taste for Blood rank 2, chance 66 (aura 42 bp 5, trigger 60503)
            static constexpr uint32 kBuff = 60503;
            static constexpr uint32 kRend = 772;
            static constexpr uint32 kBleed = 94009;             ///< aura 3, period 3000
            static constexpr uint32 kStun = 7922;               ///< Charge Stun: aura 12
            static constexpr uint32 kRoot = 122;                ///< Frost Nova: aura 26 on its second effect
            static constexpr uint32 kSnare = 1715;              ///< Hamstring: aura 33
            static constexpr uint32 kDisarm = 676;              ///< Disarm: aura 67
            static constexpr uint32 kArmsTab = 746;
            static constexpr uint32 kHealth = 150000;
            static constexpr int32 kMasteryRating = 1000;
            static constexpr uint32 kMasteryPassive = 86479;    ///< the warrior's Mastery: aura 318 bp 8 (no talent: no points)
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kRendStep = 1;
            static constexpr uint32 kSecondTickStep = 3;
            static constexpr uint32 kThirdTickStep = 4;
            static constexpr size_t kSteps = 6;

            bool m_weapon = false;
            uint32 m_treeKnown = 0;
            uint32 m_tree = 0;
            std::string m_treeText = "-";
            std::string m_mastery = "-";
            int64 m_masteryHundredths = 0;
            uint32 m_hpMax = 0;
            uint32 m_hpNow = 0;
            std::string m_enemy = "-";
            bool m_bleedFound = false;
            uint32 m_bleedTicks = 0;
            uint32 m_bleedPeriod = 0;
            int64 m_bleedAfterOne = -1;
            std::vector<ForcedProcs::Asked> m_asks;
        };
    }

    void RegisterWarriorArmsFixtureScenarios(Runner& r)
    {
        r.Register(new WarriorArmsFixture());
    }
}
