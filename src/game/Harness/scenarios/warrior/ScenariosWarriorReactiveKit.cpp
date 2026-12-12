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

#include "scenarios/warrior/WarriorScenarioHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosWarriorReactiveKit.cpp
 * @brief The scenario of the warrior's reactive spells (1802): when Overpower, Revenge and Execute are usable.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of the three stances (2457, 71, 2458) and their passives (21156, 7376, 7381), Defensive State
        /// (5301, 5302 is absent), Victorious State (32215) and Victorious (32216), which a level 85 warrior holds or
        /// casts, and of Overpower (7384), Taste for Blood (60503), Revenge (6572) and Execute (5308), as prints.py writes
        /// them from the client data.
        std::vector<SpellPrint> const& ReactivePrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 2457: 26 fields, fnv 3a66c6fa
{ 2457, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 71: 26 fields, fnv 2f549369
{ 71, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2458: 26 fields, fnv aeb2da00
{ 2458, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 19 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 21156: 49 fields, fnv 545afa07
{ 21156, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", -5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 7376: 49 fields, fnv c382d6bf
{ 7376, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 10 }, { "eff2.EffectBasePoints", 400 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 7381: 26 fields, fnv 806468e6
{ 7381, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5301: 49 fields, fnv de636d32
{ 5301, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 5302 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 32215: 26 fields, fnv 661fa801
{ 32215, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 32216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32216: 26 fields, fnv ba87eed9
{ 32216, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 7384: 49 fields, fnv 3d0de64e
{ 7384, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1062467535 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 60503: 26 fields, fnv c745316f
{ 60503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 6572: 26 fields, fnv 34f81a20
{ 6572, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 88 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 19 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5308: 49 fields, fnv 83719c47
{ 5308, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 57 }, { "eff0.EffectChainAmplitude", 1050253722 }, { "eff0.EffectRealPointsPerLevel", 1059850289 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5302: absent from the spell store
{ 5302, { { "absent", 1 } } },
            };
            return prints;
        }

        /**
         * S1802 `warrior-reactive-kit`: a level 85 human warrior with a one-hander and a shield, taught Overpower, Revenge
         * and Execute, and a Camel three yards ahead. Every cast of his lands as a plain hit (a forced hit, no block and no
         * crit armed before it); every dodge, parry and block is forced through the seam (his white swing for his own, the
         * Camel's for the one he avoids). His rage is set by call before each cast. The steps, a cast every 2.5 s unless a
         * step names its own time:
         *  - V1, in Battle Stance: Overpower refused (no dodge yet); his white swing forced to be dodged, the Camel his
         *    combo target; Overpower cast, a hit; Overpower cast again, refused (its mark spent);
         *  - V2: Taste for Blood (60503) put on him by call, no dodge: Overpower cast, a hit; the aura taken off by call;
         *  - V3, in Defensive Stance: the Camel's swing at him forced to be dodged, then Revenge cast, a hit; the state taken
         *    off by call (Unit::ClearAllReactives) and the same for a parry and for a block;
         *  - V6, in Battle Stance: the Camel at 25 percent of its health, Execute refused; at 15 percent, Execute cast, a
         *    hit;
         *  - V7: the two reactive windows (REACTIVE_TIMER_START, one for Overpower, one for the defence state), printed.
         *
         * `reactive`: `v1=<the three Overpower casts>,v2=<the cast>,v3=<the three Revenge casts>,v6=<the two Execute casts>,
         * windows=<Overpower's>/<Revenge's>` with each cast a `refused` or a `hit`. OK at
         * `v1=refused/hit/refused,v2=hit,v3=hit/hit/hit,v6=refused/hit,windows=4000/4000` on both trees, with the dodge's combo
         * mark, the defence state after each avoided swing, and Taste for Blood's aura on him read as expected: the reactive
         * states are the game's own today (the ledger's V1, V2, V3 and V6 work); the windows are parked (V7).
         */
        class WarriorReactiveKit : public WarriorProofScenario
        {
        public:
            WarriorReactiveKit() : WarriorProofScenario("warrior-reactive-kit", 1802, "reactive") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<uint32> KitSpells() const override { return { kOverpower, kRevenge, kExecute }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kPrep] = Wait(kShortMs);
                steps[kOverpowerRefused] = CastOf(kOverpower, true);
                steps[kDodge] = Wait(kActMs);
                steps[kOverpowerHit] = CastOf(kOverpower, false);
                steps[kOverpowerHit].everyMs = kQuickMs;
                steps[kOverpowerSpent] = CastOf(kOverpower, true);
                steps[kTaste] = Wait(kShortMs);
                steps[kOverpowerTaste] = CastOf(kOverpower, false);
                steps[kTasteEnd] = Wait(kShortMs);
                steps[kAvoidDodge] = Wait(kActMs);
                steps[kRevengeDodge] = CastOf(kRevenge, false);
                steps[kAvoidParry] = Wait(kActMs);
                steps[kRevengeParry] = CastOf(kRevenge, false);
                steps[kAvoidBlock] = Wait(kActMs);
                steps[kRevengeBlock] = CastOf(kRevenge, false);
                steps[kBattle] = Wait(kShortMs);
                steps[kHealth25] = TargetHealth(25, kHealthMs);
                steps[kExecuteRefused] = CastOf(kExecute, true);
                steps[kHealth15] = TargetHealth(15, kHealthMs);
                steps[kExecuteHit] = CastOf(kExecute, false);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ReactivePrints(); }

            void AfterStage(Player& p) override
            {
                m_shield = GiveOneHandAndShield(p);
                m_rec.Note(std::string("his one-hander and shield: ") + (m_shield ? "equipped" : "not equipped"));
            }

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
                    // what the next cast needs: a plain hit armed and his rage, set after this step
                    if (k + 1 < kSteps && IsCast(st.steps[k + 1]))
                    {
                        ForceCleanHit(*p);
                        SetRage(*p, kRage);
                    }
                    return;
                }
                switch (k)
                {
                    case kPrep:
                        reads["stance"] = EnterStance(*p, kBattleStance) ? 1 : 0;
                        SetRage(*p, kRage);
                        break;
                    case kDodge:
                        // his white swing dodged: the Camel becomes his combo target, the mark Overpower asks for
                        Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Dodge);
                        p->AttackerStateUpdate(camel);
                        reads["mark"] = p->GetComboPoints() > 0 && p->GetComboTargetGuid() == camel->GetObjectGuid() ? 1 : 0;
                        reads["spent"] = ForcedOutcomes::Pending() == 0 ? 1 : 0;
                        break;
                    case kTaste:
                        PutAura(p, kTasteForBlood, p);
                        reads["aura"] = Holds(p, kTasteForBlood);
                        reads["mark"] = p->GetComboPoints() > 0 ? 1 : 0;
                        break;
                    case kTasteEnd:
                        p->RemoveAurasDueToSpell(kTasteForBlood);
                        reads["aura"] = Holds(p, kTasteForBlood);
                        break;
                    case kAvoidDodge:
                        reads["stance"] = EnterStance(*p, kDefensiveStance) ? 1 : 0;
                        SetRage(*p, kRage);
                        Avoid(st, k, *p, camel, Combat::ForcedOutcome::Dodge);
                        break;
                    case kAvoidParry:
                        Avoid(st, k, *p, camel, Combat::ForcedOutcome::Parry);
                        break;
                    case kAvoidBlock:
                        Avoid(st, k, *p, camel, Combat::ForcedOutcome::Block);
                        break;
                    case kBattle:
                        reads["stance"] = EnterStance(*p, kBattleStance) ? 1 : 0;
                        SetRage(*p, kRage);
                        DropForced();
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::string const v1 = Word(st, kOverpowerRefused, kOverpower) + "/" + Word(st, kOverpowerHit, kOverpower) + "/" +
                                       Word(st, kOverpowerSpent, kOverpower);
                std::string const v2 = Word(st, kOverpowerTaste, kOverpower);
                std::string const v3 = Word(st, kRevengeDodge, kRevenge) + "/" + Word(st, kRevengeParry, kRevenge) + "/" +
                                       Word(st, kRevengeBlock, kRevenge);
                std::string const v6 = Word(st, kExecuteRefused, kExecute) + "/" + Word(st, kExecuteHit, kExecute);
                std::string const windows = U(uint32(REACTIVE_TIMER_START)) + "/" + U(uint32(REACTIVE_TIMER_START));
                std::string const value = "v1=" + v1 + ",v2=" + v2 + ",v3=" + v3 + ",v6=" + v6 + ",windows=" + windows;
                // the stages each cast stands on: the stances, the dodge's mark, the states after each avoided swing, Taste for Blood
                bool const set = Kept(st, kPrep, "stance") == 1 && Kept(st, kDodge, "mark") == 1 && Kept(st, kDodge, "spent") == 1 &&
                                 Kept(st, kTaste, "aura") == 1 && Kept(st, kTaste, "mark") == 0 && Kept(st, kTasteEnd, "aura") == 0 &&
                                 Kept(st, kAvoidDodge, "stance") == 1 && Kept(st, kAvoidDodge, "state") == 1 && Kept(st, kAvoidDodge, "spent") == 1 &&
                                 Kept(st, kAvoidParry, "state") == 1 && Kept(st, kAvoidParry, "spent") == 1 &&
                                 Kept(st, kAvoidBlock, "state") == 1 && Kept(st, kAvoidBlock, "spent") == 1 && Kept(st, kBattle, "stance") == 1;
                bool const ok = set && v1 == "refused/hit/refused" && v2 == "hit" && v3 == "hit/hit/hit" && v6 == "refused/hit" &&
                                windows == "4000/4000";
                std::string const detail =
                    "Overpower is refused until his swing is dodged and again once it is cast, or while Taste for Blood is on him; Revenge "
                    "is cast after a dodge, a parry and a block of the Camel's swing, in Defensive Stance; Execute is refused at 25 percent "
                    "and cast at 15; the reactive windows are 4000 ms (parked); the casts: Overpower " + Detail(st, kOverpowerRefused) + ", " +
                    Detail(st, kOverpowerHit) + ", " + Detail(st, kOverpowerSpent) + ", " + Detail(st, kOverpowerTaste) + "; Revenge " +
                    Detail(st, kRevengeDodge) + ", " + Detail(st, kRevengeParry) + ", " + Detail(st, kRevengeBlock) + "; Execute " +
                    Detail(st, kExecuteRefused) + ", " + Detail(st, kExecuteHit);
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kPrep, kOverpowerRefused, kDodge, kOverpowerHit, kOverpowerSpent,
                kTaste, kOverpowerTaste, kTasteEnd,
                kAvoidDodge, kRevengeDodge, kAvoidParry, kRevengeParry, kAvoidBlock, kRevengeBlock,
                kBattle, kHealth25, kExecuteRefused, kHealth15, kExecuteHit,
                kSteps
            };

            /// A cast of `spell` with its own cooldown taken off him first, which the step wants refused when `refused`.
            static Step CastOf(uint32 spell, bool refused)
            {
                Step step = Cast(spell, false);
                step.clearCooldown = true;
                step.refusal = refused;
                return step;
            }

            /// The Camel's white swing at him forced to `avoided` (a dodge, a parry or a block), the defence state he had
            /// taken off first (Unit::ClearAllReactives); reads of the state it leaves and of the outcome used up.
            void Avoid(St& st, uint32 k, Player& p, Creature* camel, Combat::ForcedOutcome avoided)
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                p.ClearAllReactives();
                Force(*camel, Combat::ForcedRoll::WhiteSwing, avoided);
                camel->AttackerStateUpdate(&p);
                reads["state"] = p.HasAuraState(AURA_STATE_DEFENSE) ? 1 : 0;
                reads["spent"] = ForcedOutcomes::Pending() == 0 ? 1 : 0;
            }

            /// How step k's cast read: `refused` for a refusal, else the word CastWord answers.
            std::string Word(St const& st, uint32 k, uint32 spell) const
            {
                std::string const word = CastWord(st, k, spell);
                return word.compare(0, 7, "refused") == 0 ? std::string("refused") : word;
            }

            /// Step k's cast as the detail prints it.
            std::string Detail(St const& st, uint32 k) const
            {
                return CastWord(st, k, st.steps[k].spell);
            }

            static constexpr uint32 kOverpower = 7384;
            static constexpr uint32 kRevenge = 6572;
            static constexpr uint32 kExecute = 5308;
            static constexpr uint32 kTasteForBlood = 60503;
            static constexpr uint32 kRage = 900;        ///< 90 rage, in the engine's tenths
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kActMs = 1200;      ///< an avoided or dodged swing to the cast that follows it: inside the 4000 ms window
            static constexpr uint32 kQuickMs = 1500;    ///< the cast after the dodge to the cast after it: still inside the window
            static constexpr uint32 kHealthMs = 400;    ///< the Camel's health to the cast that reads it: less than a regeneration tick

            bool m_shield = false;
        };
    }

    void RegisterWarriorReactiveKitScenarios(Runner& r)
    {
        r.Register(new WarriorReactiveKit());
    }
}
