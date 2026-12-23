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
#include <vector>

/**
 * @file ScenariosWarriorDieByTheSword.cpp
 * @brief The scenario of Die by the Sword's gate (1940): the parry buff comes from a hit that leaves him at 20 percent
 * of his health or less, at most once in 2 minutes, at both ranks.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S1940 `warrior-die-by-the-sword`: a level 85 human warrior in Battle Stance staged as a Fury warrior
         * (FuryPath(): it holds Die by the Sword rank 2, 81914), his maximum health 150000, held in combat with a
         * Camel. In each act the Camel casts Thrust (64588) at him through the fixture's EnemyCastsAt: an instant hit
         * of 15000 physical damage of the creature kind (damage class none: it cannot crit and takes no done bonus),
         * which his armor takes a share of, and which the act reads as the health it took. Blood Craze (16492, a 10
         * percent chance on any damage taken) is answered "no" for each hit, the buffs of Die by the Sword are taken
         * off before it, so that a buff on him after a hit is that hit's:
         *  1. his health set to 105000, a hit that leaves him at about 60 percent: no buff;
         *  2. his health set to 17 percent of 150000 and the damage the first hit took, a hit that leaves him at 17
         *     percent: 86624 (the rank 2 buff: 8000 ms, aura 47, 100 percent parry);
         *  3. 10 s on, the same hit: no buff (the proc cooldown of 120 s, which runs on the stepped clock, started at
         *     the second hit);
         *  4. 120 s on, the same hit: 86624;
         *  5. rank 1 (81913) put on him by call, rank 2 and its buff taken off, the same hit: 85386 (4000 ms, the same
         *     parry); rank 1's cooldown is its own (the proc cooldown is stored under the buff's id).
         *
         * The client's text reads "Increases your parry chance by 100% for 4 / 8 sec whenever you are brought to 20%
         * health or less. This effect cannot occur more often than once every 2 minutes." The hit's proc is made before
         * its damage is dealt, so the health it leaves is his health less the damage the event carries. The master's
         * proc takes any hit taken (the world's row of 22.16.042 gives any school, the taken flags and the 120 s
         * cooldown, nothing about the health): the first hit gives the buff and starts the lock.
         *
         * `dieByTheSword`: `above=<the percent of 150000 left, to ten percent>/<buff>,below=<percent left>/<buff>/<its
         * duration ms>/<its parry amount>,lock=<percent>/<buff>,again=<percent>/<buff>/<ms>/<parry>,
         * rankOne=<percent>/<buff>/<ms>/<parry>`, a buff as `86624`, `85386` or `none`. OK at
         * `above=60/none,below=17/86624/8000/100,lock=17/none,again=17/86624/8000/100,rankOne=17/85386/4000/100`. The
         * master reads `above=60/86624,below=17/none` (BUG): the first hit takes the proc and the lock, and the hit
         * that brings him to 17 percent finds it spent.
         */
        class WarriorDieByTheSword : public WarriorSlamScenario
        {
        public:
            WarriorDieByTheSword() : WarriorSlamScenario("warrior-die-by-the-sword", 1940, "dieByTheSword") {}

        protected:
            bool TakesDamage() const override { return true; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps[k] = Wait(kGaps[k]);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return BloodthirstPrints({
// 81913: 26 fields, fnv 0ada5935
{ 81913, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 256 }, { "eff0.EffectTriggerSpell", 85386 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85386: 26 fields, fnv 949bf29e
{ 85386, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 47 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 64588: 26 fields, fnv ac29322e
{ 64588, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 15000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                switch (k)
                {
                    case kStage:
                        reads["talent"] = Holds(p, kRankTwo);
                        reads["maxHealth"] = int64(StageMaxHealth(*p, kHealth));
                        m_rec.Note("his Die by the Sword rank 2 held " + std::to_string(reads["talent"]) + ", his maximum health " +
                                   std::to_string(reads["maxHealth"]));
                        break;
                    case kAbove:
                        Hit(*p, *camel, kAboveHealth, reads);
                        break;
                    case kBelow:
                    case kLock:
                    case kAgain:
                        Hit(*p, *camel, LineHealth() + uint32(Kept(st, kAbove, "damage")), reads);
                        break;
                    default:
                        // rank 1 in place of rank 2, by call, he its caster
                        p->Auras().RemoveAurasDueToSpell(kRankTwo);
                        PutAura(p, kRankOne, p);
                        m_rec.Note("rank 2 taken off him and rank 1 put on him by call, he its caster: " + HolderOf(p, kRankTwo) + ", " +
                                   HolderOf(p, kRankOne));
                        reads["swapped"] = Holds(p, kRankOne) == 1 && Holds(p, kRankTwo) == 0 ? 1 : 0;
                        Hit(*p, *camel, LineHealth() + uint32(Kept(st, kAbove, "damage")), reads);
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
                auto read = [&st](uint32 k, char const* name) { return Kept(st, k, name); };
                auto buff = [&read](uint32 k) { return BuffWord(read(k, "held")); };
                // the percent of his maximum health a hit leaves him, to the nearest (to the ten below for the first
                // hit, whose health is the damage Thrust takes of his armor away from 60 percent)
                auto left = [&read](uint32 k, bool tens)
                {
                    int64 const permille = PermilleLeft(read(k, "health"), read(k, "damage"), read(k, "maxHealth"));
                    return std::to_string(tens ? permille / 100 * 10 : (permille + 5) / 10);
                };
                // a hit that dealt no damage, or a stage that did not hold, is no proof of anything
                bool staged = read(kStage, "talent") == 1 && read(kStage, "maxHealth") == int64(kHealth) && read(kRankOneStep, "swapped") == 1;
                for (uint32 k : { uint32(kAbove), uint32(kBelow), uint32(kLock), uint32(kAgain), uint32(kRankOneStep) })
                {
                    staged = staged && read(k, "damage") > 0 && read(k, "craze") == 0;
                }
                std::string const value =
                    "above=" + left(kAbove, true) + "/" + buff(kAbove) + ",below=" + left(kBelow, false) + "/" + buff(kBelow) + "/" +
                    std::to_string(read(kBelow, "ms")) + "/" + std::to_string(read(kBelow, "parry")) + ",lock=" + left(kLock, false) +
                    "/" + buff(kLock) + ",again=" + left(kAgain, false) + "/" + buff(kAgain) + "/" +
                    std::to_string(read(kAgain, "ms")) + "/" + std::to_string(read(kAgain, "parry")) + ",rankOne=" +
                    left(kRankOneStep, false) + "/" + buff(kRankOneStep) + "/" + std::to_string(read(kRankOneStep, "ms")) + "/" +
                    std::to_string(read(kRankOneStep, "parry"));
                if (!staged)
                {
                    return "INVALID(his rank 2 or his maximum health of 150000 did not hold, the swap to rank 1 failed, a hit dealt no "
                           "damage or Blood Craze's buff came; the notes name which: " + value + ")";
                }
                bool const ok = value == "above=60/none,below=17/86624/8000/100,lock=17/none,again=17/86624/8000/100,rankOne=17/85386/4000/100";
                std::string const detail =
                    "the parry of Die by the Sword (86624, 8000 ms, 100 percent; rank 1's 85386, 4000 ms) comes only from a hit that leaves "
                    "him at 20 percent of his health or less, and at most once in 2 minutes (the lock held 10 s on, over 120 s on); the "
                    "master gives it to the first hit he takes";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order: the stage, the hit above the line, the hit below it, 10 s on, 120 s on, rank 1.
            enum : uint32
            {
                kStage, kAbove, kBelow, kLock, kAgain, kRankOneStep,
                kSteps
            };

            /// The time from each step to the next: the settle, 2.5 s to the hit below the line, 10 s to the hit in the
            /// lock, 120 s to the hit after it, 2.5 s to rank 1's.
            static constexpr uint32 kGaps[kSteps] = { 600, 2500, 10000, 120000, 2500, 2500 };

            /// Die by the Sword rank 2 (on the path) and rank 1 (put on him by call), and their buffs: 100 percent
            /// parry for 8000 ms and for 4000 ms.
            static constexpr uint32 kRankTwo = 81914;
            static constexpr uint32 kRankOne = 81913;
            static constexpr uint32 kBuffTwo = 86624;
            static constexpr uint32 kBuffOne = 85386;
            /// Blood Craze rank 3 (on the path): 10 percent on any damage taken, its answers armed "no".
            static constexpr uint32 kBloodCraze = 16492;
            static constexpr uint32 kBloodCrazeBuff = 16491;
            static constexpr uint32 kAnswers = 3;
            /// Thrust (64588): the Camel's instant physical hit of 15000, no cooldown the Camel keeps.
            static constexpr uint32 kThrust = 64588;
            /// His maximum health and the health of the first hit, which leaves him at about 60 percent.
            static constexpr uint32 kHealth = 150000;
            static constexpr uint32 kAboveHealth = 105000;

            /// 17 percent of his maximum health: the health the hit of the other steps leaves him at.
            static uint32 LineHealth() { return kHealth * 17 / 100; }

            /// The buff a read of `held` names: 86624, 85386 or none (0 for none, else the buff's id).
            static std::string BuffWord(int64 held) { return held ? std::to_string(held) : std::string("none"); }

            /// The thousandths of `maxHealth` that `health` less `damage` leaves; -1 when `maxHealth` is 0.
            static int64 PermilleLeft(int64 health, int64 damage, int64 maxHealth)
            {
                return maxHealth > 0 ? (health - damage) * 1000 / maxHealth : -1;
            }

            /// The Camel's Thrust at him with his health at `health` (his maximum health put back first): the buffs of
            /// Die by the Sword taken off first, Blood Craze's chance armed "no" for each ask. Kept in `reads`:
            /// `health` (before), `damage` (the health the hit took), `maxHealth`, `craze` (Blood Craze's buff held
            /// after it), `held` (the buff he holds after it: its id, 0 for none), `ms` (its duration) and `parry` (its
            /// first effect's amount, -1 for none).
            void Hit(Player& p, Creature& camel, uint32 health, std::map<std::string, int64>& reads)
            {
                DropForced();
                DropForcedProcs();
                for (uint32 buff : { kBuffOne, kBuffTwo })
                {
                    p.Auras().RemoveAurasDueToSpell(buff);
                }
                reads["maxHealth"] = int64(StageMaxHealth(p, kHealth));
                p.SetHealth(health);
                HoldInCombat(p, camel);
                for (uint32 answer = 0; answer < kAnswers; ++answer)
                {
                    ForceProc(p, kBloodCraze, false);
                }
                reads["health"] = int64(p.GetHealth());
                EnemyCastsAt(camel, p, kThrust);
                p.Combat().AttackStop();
                reads["damage"] = reads["health"] - int64(p.GetHealth());
                reads["craze"] = Holds(&p, kBloodCrazeBuff);
                int64 const held = Holds(&p, kBuffTwo) ? kBuffTwo : Holds(&p, kBuffOne) ? kBuffOne : 0;
                reads["held"] = held;
                reads["ms"] = held ? HolderMsOf(&p, uint32(held)) : -1;
                reads["parry"] = held ? FirstAmountOf(&p, uint32(held)) : -1;
                DropForcedProcs();
                m_rec.Note("his health " + std::to_string(reads["health"]) + " of " + std::to_string(reads["maxHealth"]) + "; Thrust took " +
                           std::to_string(reads["damage"]) + "; he holds buff " + std::to_string(held) + " (0 for none), " +
                           std::to_string(reads["ms"]) + " ms, parry " + std::to_string(reads["parry"]));
            }
        };
    }

    void RegisterWarriorDieByTheSwordScenarios(Runner& r)
    {
        r.Register(new WarriorDieByTheSword());
    }
}
