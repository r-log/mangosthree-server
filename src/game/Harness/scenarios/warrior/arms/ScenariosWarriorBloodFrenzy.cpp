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

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarriorBloodFrenzy.cpp
 * @brief The scenario of Blood Frenzy: its debuffs stay with the warrior's bleeds, and its rage (1898).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the Arms staging puts on him (Mortal Strike 12294, Anger Management 12296,
        /// Two-Handed Weapon Specialization 12712, Strikes of Opportunity 76838, War Academy rank 3 84572), of Blitz
        /// rank 2 (80977), Deep Wounds rank 3 (12867) and what it casts (12868, 12721), of Blood Frenzy rank 2 (29859)
        /// and what it casts (30070, 46857, 92576) and of Rend (772) and its bleed (94009), as prints.py writes them
        /// from the client data; the base prints come from WarriorPrints.
        std::vector<SpellPrint> const& BloodFrenzyPrints()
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
// 80977: 49 fields, fnv 9d454427
{ 80977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 16777216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 12 }, { "eff1.EffectSpellClassMask.Flags", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 12867: 26 fields, fnv c3b1a970
{ 12867, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12868 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12868: 26 fields, fnv 486cb2c3
{ 12868, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12721: 26 fields, fnv bff18737
{ 12721, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 29859: 72 fields, fnv be0efbdb
{ 29859, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 109 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1152921573326323744 }, { "eff0.EffectTriggerSpell", 30070 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 109 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 68719476768 }, { "eff1.EffectTriggerSpell", 46857 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 42 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 92576 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 30070: 26 fields, fnv 0e05014a
{ 30070, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46857: 26 fields, fnv 356a9ab8
{ 46857, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 255 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 34359746576 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 92576: 26 fields, fnv f86369fd
{ 92576, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 200 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 772: 26 fields, fnv c2ae2765
{ 772, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 94009 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94009: 26 fields, fnv f803906b
{ 94009, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1898 `warrior-blood-frenzy`: a level 85 human warrior in Battle Stance with a two-hander, staged by War
         * Academy rank 3, Blitz rank 2 and Deep Wounds rank 3 (tier 0's five points and tier 1's three: the first two
         * name the Arms tree), Blood Frenzy rank 2 (29859: aura 109 twice, to the debuffs 30070 and 46857, and a proc
         * trigger of 92576, a 10% chance of 20 rage on a white hit) put on him by call with him its caster, and a
         * Camel. The steps:
         *  1. Rend (772): its bleed 94009 and both debuffs 30070 (+4% physical damage taken) and 46857 (Trauma, +30%
         *     bleed damage taken, 60 s) are on the Camel;
         *  2. a Mortal Strike (12294) that crits: Deep Wounds' bleed 12721 is on the Camel; then, in the read, Rend's
         *     bleed taken off by call: 30070 stays (Deep Wounds is left); then Deep Wounds' bleed taken off: 30070 goes
         *     and 46857 stays;
         *  3. a white swing with Blood Frenzy's rage chance answered as failed, and another answered as landed (his
         *     rage is 0 before each): the second leaves the swing's own rage and the proc's 20 (200 in the code's
         *     tenths) on top, so the two differ by 200. The two removals are of the warrior's holders by his guid
         *     (RemoveAurasByCasterSpell), so another warrior's would stay.
         *
         * `bloodFrenzy`: `rend=<30070 y/n>/<46857 y/n>,deepWounds=<y/n>,rendGone=<30070 y/n>,bleedsGone=<30070
         * y/n>/<46857 y/n>,rage=<after the failed swing>/<after the landed swing>`. OK at
         * `rend=y/y,deepWounds=y,rendGone=y,bleedsGone=n/y,rage=292/492`: the failed swing pays its own 292 tenths
         * and the landed one 200 more. The arm that ended the debuffs moved from the family switch of the holder's
         * boosts to the removal rows of the two bleeds: the line reads the same on both trees.
         */
        class WarriorBloodFrenzy : public WarriorStrikeScenario
        {
        public:
            WarriorBloodFrenzy() : WarriorStrikeScenario("warrior-blood-frenzy", 1898, "bloodFrenzy") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return ArmsTalents({ kWarAcademyRank3, kBlitzRank2, kDeepWoundsRank3 });
            }

            std::vector<uint32> KitSpells() const override { return { kRend, kMortalStrike }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));                     // k0: Blood Frenzy put on him; its read arms Rend
                Step rend = Cast(kRend, false);                 // k1
                rend.aura = true;
                rend.clearCooldown = true;
                steps.push_back(rend);
                // k2: a crit, forced by the step (the crit aura 23434 on him, which has no proc options), so the steps
                // category does not judge it a crit nobody wanted
                Step strike = Cast(kMortalStrike, true);
                strike.clearCooldown = true;
                steps.push_back(strike);
                steps.push_back(Wait(1500));    // k3: the white swing, the rage chance answered as failed
                steps.push_back(Wait(1500));    // k4: the white swing, the rage chance answered as landed
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return BloodFrenzyPrints(); }

            void AfterStage(Player& p) override
            {
                m_weapon = GiveTwoHander(p) != NULL;
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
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
                ObjectGuid const warrior = p->GetObjectGuid();
                if (!atRead)
                {
                    if (k == 0)
                    {
                        PutAura(p, kBloodFrenzy, p);
                        m_rec.Note("Blood Frenzy rank 2's " + U(kBloodFrenzy) + " put on him by call, he the caster: " + HolderOf(p, kBloodFrenzy));
                    }
                    else if (k == 3 || k == 4)
                    {
                        // a white swing, a hit, the rage chance answered; the rage before it is 0, he held in combat
                        HoldInCombat(*p, *camel);
                        SetRage(*p, 0);
                        DropForced();
                        DropForcedProcs();
                        Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                        ForceProc(*p, kBloodFrenzy, k == 4);
                        StrikeAt(*p, camel);
                        reads["rage"] = int64(p->GetPower(POWER_RAGE));
                        m_rec.Note(std::string("a white swing, the rage chance answered as ") + (k == 4 ? "landed" : "failed") + ": his rage " +
                                   std::to_string(reads["rage"]));
                    }
                    return;
                }
                if (k == 0)
                {
                    HoldInCombat(*p, *camel);
                    SetRage(*p, 1000);
                    DropForced();
                    Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                }
                else if (k == 1)
                {
                    reads["frenzy"] = Holds(camel, kDebuff);
                    reads["trauma"] = Holds(camel, kTrauma);
                    reads["rend"] = BleedView(*camel, warrior, kRendBleed).found ? 1 : 0;
                    m_rec.Note("after Rend: 94009 " + std::to_string(reads["rend"]) + ", 30070 " + std::to_string(reads["frenzy"]) +
                               ", 46857 " + std::to_string(reads["trauma"]));
                    SetRage(*p, 1000);
                    DropForced();
                    Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
                }
                else if (k == 2)
                {
                    reads["deepWounds"] = BleedView(*camel, warrior, kDeepWoundsBleed).found ? 1 : 0;
                    camel->Auras().RemoveAurasByCasterSpell(kRendBleed, warrior);
                    reads["rendGone"] = Holds(camel, kDebuff);
                    camel->Auras().RemoveAurasByCasterSpell(kDeepWoundsBleed, warrior);
                    reads["frenzyGone"] = Holds(camel, kDebuff);
                    reads["traumaGone"] = Holds(camel, kTrauma);
                    m_rec.Note("Deep Wounds' bleed 12721 " + std::to_string(reads["deepWounds"]) + "; Rend's bleed taken off: 30070 " +
                               std::to_string(reads["rendGone"]) + "; then Deep Wounds' bleed taken off: 30070 " +
                               std::to_string(reads["frenzyGone"]) + ", 46857 " + std::to_string(reads["traumaGone"]));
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
                bool const frenzy = Kept(st, 1, "frenzy") == 1;
                bool const trauma = Kept(st, 1, "trauma") == 1;
                bool const rend = Kept(st, 1, "rend") == 1;
                bool const deepWounds = Kept(st, 2, "deepWounds") == 1;
                bool const rendGone = Kept(st, 2, "rendGone") == 1;
                bool const frenzyGone = Kept(st, 2, "frenzyGone") == 1;
                bool const traumaGone = Kept(st, 2, "traumaGone") == 1;
                int64 const failed = Kept(st, 3, "rage");
                int64 const landed = Kept(st, 4, "rage");
                std::string const value = std::string("rend=") + (frenzy ? "y" : "n") + "/" + (trauma ? "y" : "n") + ",deepWounds=" +
                                          (deepWounds ? "y" : "n") + ",rendGone=" + (rendGone ? "y" : "n") + ",bleedsGone=" +
                                          (frenzyGone ? "y" : "n") + "/" + (traumaGone ? "y" : "n") + ",rage=" + std::to_string(failed) + "/" +
                                          std::to_string(landed);
                // the failed swing pays its own rage, 292 tenths: floor(65 x 3600 x 125 / 100000) for the 3.6 s
                // two-hander (70224) with Anger Management's 25 percent (12296, aura 213), and the landed swing pays
                // that and 92576's 200 on top
                bool const ok = rend && frenzy && trauma && deepWounds && rendGone && !frenzyGone && traumaGone && failed > 0 &&
                                landed - failed == kProcRage;
                std::string const detail =
                    "Rend puts both Blood Frenzy debuffs on its target, which stay while the warrior's Deep Wounds bleed stands "
                    "when his Rend is taken off, and 30070 goes with the last bleed while 46857 (Trauma, 60 s) stays, as the 4.3.4 "
                    "client data has it; a white hit whose 10% chance lands gives 92576's 20 rage on top of the swing's";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kRend = 772;
            static constexpr uint32 kRendBleed = 94009;
            static constexpr uint32 kDeepWoundsBleed = 12721;
            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kBloodFrenzy = 29859;       ///< Blood Frenzy rank 2: aura 109 x2, aura 42 -> 92576
            static constexpr uint32 kDebuff = 30070;                    ///< +4% physical damage taken
            static constexpr uint32 kTrauma = 46857;                    ///< +30% bleed damage taken, 60000 ms
            static constexpr uint32 kWarAcademyRank3 = 84572;           ///< War Academy (10134), rank 3: tier 0
            static constexpr uint32 kBlitzRank2 = 80977;                ///< Blitz (9664), rank 2: tier 0
            static constexpr uint32 kDeepWoundsRank3 = 12867;           ///< Deep Wounds (8176), rank 3: tier 1
            static constexpr int64 kProcRage = 200;                     ///< 92576's 20 rage in the code's tenths
            static constexpr size_t kSteps = 5;

            /// He and the Camel held in combat with each other, so that his rage does not decay before a read.
            static void HoldInCombat(Player& p, Creature& camel)
            {
                camel.Combat().AddThreat(&p, 100.0f);
                p.Combat().SetInCombatWith(&camel);
                camel.Combat().SetInCombatWith(&p);
            }

            bool m_weapon = false;
        };
    }

    void RegisterWarriorBloodFrenzyScenarios(Runner& r)
    {
        r.Register(new WarriorBloodFrenzy());
    }
}
