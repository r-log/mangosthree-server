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
 * @file ScenariosWarriorEnrage.cpp
 * @brief The scenario of the Enrage talent (1921): which melee hits start it, and that it and Death Wish exclude each
 * other.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of the Enrage talent's three ranks (12317, 13045, 13046) and their buffs (12880, 14201,
        /// 14202), as prints.py writes them from the client data, besides Bloodthirst's buff and heal and the Fury
        /// path's (BloodthirstPrints): Death Wish (12292) is on the path.
        std::vector<SpellPrint> EnrageExtras()
        {
            return std::vector<SpellPrint>
            {
// 12317: 26 fields, fnv 4154ca46
{ 12317, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12880 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12880: 26 fields, fnv a7d8d29b
{ 12880, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13045: 26 fields, fnv 09901d89
{ 13045, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 14201 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 14201: 26 fields, fnv c5b1c467
{ 14201, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13046: 26 fields, fnv 69d31500
{ 13046, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 14202 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 14202: 26 fields, fnv 3ba14c2b
{ 14202, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        /**
         * S1921 `warrior-enrage`: a level 85 human warrior in Battle Stance with a one-hander in each hand, staged as a
         * Fury warrior with the Enrage talent's third rank (13046: 9 percent, triggers 14202, physical damage +10 for
         * 9000 ms; the path with it in tier 2), a Camel three yards ahead, held in combat. Every roll is the fixture's:
         * the swing's outcome armed for its roll (a white swing's, or a special attack's three), and the answer of the
         * talent's chance armed through the proc seam (ForceProc), so the chance of 9 is unit-tested and printed, never
         * judged. In six steps, each a wait whose act makes the blows:
         *  1. the stage (no swing);
         *  2. a main-hand white swing that hits, the chance answered as landed: 14202 on him for 9000 ms, the Enrage
         *     state set, and the seam asked once for the chance;
         *  3. 3 s on (14202 has under 7000 ms left), an off-hand swing that hits, landed: 14202 renewed (8500 ms or
         *     more);
         *  4. 3 s on, a forced-hit Bloodthirst (23881), the chance answered as landed for its cast-end event and its
         *     hit (the cast-end event of a spell rolls the chance of a talent with no proc row and then drops it, so
         *     the hit's roll is the second): renewed again, the cast not refused and its hit logged;
         *  5. 14202 taken off, a main-hand swing that misses with the chance armed as landed: the seam is not asked
         *     (the talent has no proc row, so only an event that deals damage rolls its chance), no 14202;
         *  6. a landed hit puts 14202 on him, then he casts Death Wish (12292) with 14202 up, and 14202 is taken off by
         *     call, then a hit with the chance answered as landed.
         * The client data: 12317 -> 12880 (+3), 13045 -> 14201 (+7), 13046 -> 14202 (+10), each 9000 ms, dispel type 9;
         * proc type 20 (melee hits of both kinds). The database rows of 22.16.041 (DB-WR4) delete the talent's proc row
         * (procEx critical hit), so any melee hit that deals damage rolls the chance; the text says "your melee hits".
         *
         * `enrage`: `main=<14202 held>/<its duration in ms>/<the state>/<seam asked, 1 or 0>,off=<renewed y/n>/<asked>,
         * thirst=<renewed y/n>,miss=<asked>/<14202 held>,wish=<Death Wish>/<14202 after the cast>/<the state>/
         * <the landed hit's result>/<asked>/<the state>`. OK at
         * `main=1/9000/1/1,off=y/1,thirst=y,miss=0/0,wish=lands/0/1/none/1/1` (head): Death Wish's cast takes 14202 off
         * him, the state stays (Death Wish is an Enrage), and the talent's chance, rolled and answered as landed,
         * starts nothing while he holds Death Wish. Master leaves 14202 beside Death Wish and the landed hit gives a
         * new one: `wish=lands/1/1/lands/1/1` (BUG). The first five parts read the same on both trees on the world
         * 22.16.041; on 22.16.040 the talent procs only from a critical hit: `main=0/-1/0/0` (BUG).
         */
        class WarriorEnrage : public WarriorEnrageScenario
        {
        public:
            WarriorEnrage() : WarriorEnrageScenario("warrior-enrage", 1921, "enrage") {}

        protected:
            bool StagesEnrage() const override { return true; }

            void AfterStage(Player& p) override
            {
                m_dual = GiveDualWield(p);
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps);
                steps[kStage] = Wait(kShortMs);
                steps[kMain] = Wait(kLapseMs);
                steps[kOff] = Wait(kLapseMs);
                steps[kThirst] = Wait(kStepMs);
                steps[kMiss] = Wait(kStepMs);
                steps[kWish] = Wait(kStepMs);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return BloodthirstPrints(EnrageExtras()); }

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
                reads["unforced"] = 0;
                HoldInCombat(*p, *camel);
                switch (k)
                {
                    case kStage:
                        reads["held"] = Holds(p, kEnrageTalent);
                        m_rec.Note("his Enrage talent " + U(kEnrageTalent) + ": " + HolderOf(p, kEnrageTalent) + "; the Enrage state " +
                                   (Enraged(*p) ? "set" : "clear"));
                        break;
                    case kMain:
                        ReadMain(*p, *camel, reads);
                        break;
                    case kOff:
                        ReadOffHand(*p, *camel, reads);
                        break;
                    case kThirst:
                        ReadBloodthirst(*p, *camel, k, reads);
                        break;
                    case kMiss:
                        ReadMiss(*p, *camel, reads);
                        break;
                    default:
                        ReadWish(*p, *camel, k, reads);
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                auto read = [&st](uint32 k, char const* name) { return std::to_string(Kept(st, k, name)); };
                auto renewed = [&st](uint32 k) { return Kept(st, k, "before") > 0 && Kept(st, k, "before") < kLeftBelowMs && Kept(st, k, "after") >= kRenewedMs ? "y" : "n"; };
                std::string const main = read(kMain, "held") + "/" + read(kMain, "ms") + "/" + read(kMain, "state") + "/" + read(kMain, "asked");
                std::string const off = std::string(renewed(kOff)) + "/" + read(kOff, "asked");
                std::string const miss = read(kMiss, "asked") + "/" + read(kMiss, "held");
                int32 const wishRefused = CastFailedResult(kWish, kDeathWish);
                std::string const wish = EndWord(wishRefused, Kept(st, kWish, "dw") == 1) + "/" + read(kWish, "beside") + "/" + read(kWish, "state1") + "/" +
                                         (Kept(st, kWish, "land") == 1 ? "lands" : "none") + "/" + read(kWish, "askedAfter") + "/" + read(kWish, "state3");
                std::string const value = "main=" + main + ",off=" + off + ",thirst=" + renewed(kThirst) + ",miss=" + miss + ",wish=" + wish;
                int64 unforced = 0;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    unforced += Kept(st, k, "unforced") > 0 ? 1 : 0;
                }
                std::vector<std::string> const thirsts = HitAmounts(kThirst, kBloodthirst);
                bool const staged = m_dual && Kept(st, kStage, "held") == 1 && unforced == 0 && CastFailedResult(kThirst, kBloodthirst) < 0 &&
                                    !thirsts.empty() && wishRefused < 0 && Kept(st, kWish, "dw") == 1 && Kept(st, kWish, "up") == 1;
                if (!staged)
                {
                    return "INVALID(the one-hander in each hand or the Enrage talent was not as the scenario needs, a swing was not given its armed "
                           "outcome, Bloodthirst was refused or did not hit, Death Wish was refused or 14202 was not up before it: " + value + ")";
                }
                bool const ok = value == "main=1/9000/1/1,off=y/1,thirst=y,miss=0/0,wish=lands/0/1/none/1/1";
                std::string const detail =
                    "the Enrage talent's buff (14202, 9000 ms) starts from a main-hand swing, is renewed by an off-hand swing and by Bloodthirst, and a "
                    "swing that misses rolls no chance; Death Wish's cast takes the buff off him and the state stays; while he holds Death Wish the "
                    "talent's landed chance starts no new buff; master leaves the buff beside Death Wish and gives a new one";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kMain, kOff, kThirst, kMiss, kWish,
                kSteps
            };

            static constexpr uint32 kLapseMs = 3000;            ///< the time the buff runs between two blows
            static constexpr int64 kLeftBelowMs = 7000;         ///< what is left of 9000 ms a lapse (3000 ms) on
            static constexpr int64 kRenewedMs = 8500;           ///< what a renewed buff has left

            bool m_dual = false;                                ///< the one-hander in each hand held

            /// One swing of `hand` at the Camel with `outcome` armed for its roll and the chance of the talent answered
            /// as landed, into the step's reads: `unforced` counts a swing the fixture did not give the armed outcome,
            /// and `key` holds 1 when the proc seam was asked for the talent's chance during the swing, else 0.
            static void StrikeWith(Player& p, Creature& camel, WeaponAttackType hand, Combat::ForcedOutcome outcome,
                              std::map<std::string, int64>& reads, char const* key)
            {
                uint32 asked = 0;
                SwingRead const swing = EnrageSwing(p, camel, hand, outcome, true, asked);
                if (!swing.answered || swing.forced != outcome)
                {
                    reads["unforced"] = reads["unforced"] + 1;
                }
                reads[key] = asked > 0 ? 1 : 0;
            }

            /// The first blow: a main-hand swing that hits, the chance landed.
            void ReadMain(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                p.Auras().RemoveAurasDueToSpell(kEnrageBuff);
                SetRage(p, 0);
                StrikeWith(p, camel, BASE_ATTACK, Combat::ForcedOutcome::Hit, reads, "asked");
                reads["held"] = Holds(&p, kEnrageBuff);
                reads["ms"] = HolderMsOf(&p, kEnrageBuff);
                reads["state"] = Enraged(p) ? 1 : 0;
                m_rec.Note("a main-hand swing, a hit and the chance landed armed: " + HolderOf(&p, kEnrageBuff) + ", " + std::to_string(reads["ms"]) +
                           " ms, the state " + (reads["state"] ? "set" : "clear") + ", the seam " + (reads["asked"] ? "asked" : "not asked"));
            }

            /// An off-hand swing that hits, the chance landed, a lapse after the blow before: the buff's time left read
            /// before it and after.
            void ReadOffHand(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                reads["before"] = LeftMsOf(&p, kEnrageBuff);
                StrikeWith(p, camel, OFF_ATTACK, Combat::ForcedOutcome::Hit, reads, "asked");
                reads["after"] = LeftMsOf(&p, kEnrageBuff);
                m_rec.Note("an off-hand swing, a hit and the chance landed armed: the buff had " + std::to_string(reads["before"]) + " ms left, has " +
                           std::to_string(reads["after"]) + ", the seam " + (reads["asked"] ? "asked" : "not asked"));
            }

            /// A forced-hit Bloodthirst, the chance landed, a lapse after the blow before. The cast's own cast-end
            /// event rolls the chance first (a talent with no proc row rolls on it and then drops it as a cast end),
            /// the hit event second, so two answers are armed as landed; a cast whose cast end rolls none leaves the
            /// second armed, and it is dropped after the cast. The buff's time left is read before it and after, the
            /// seam's asks not judged.
            void ReadBloodthirst(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                reads["before"] = LeftMsOf(&p, kEnrageBuff);
                ReadyAgain(p, kBloodthirst);
                SetRage(p, 1000);
                DropForced();
                DropForcedProcs();
                ForceCleanHit(p);
                ForceProc(p, kEnrageTalent, true);
                ForceProc(p, kEnrageTalent, true);
                size_t const asksBefore = ForcedProcs::LogSize();
                CastAsHandler(&p, kBloodthirst, &camel, uint8(k + 1));
                size_t const asks = ForcedProcs::LogSize() - asksBefore;
                p.Combat().AttackStop();
                DropForced();
                DropForcedProcs();
                reads["after"] = LeftMsOf(&p, kEnrageBuff);
                // Bloodthirst's own buff would spend its heals on the blows that follow
                p.Auras().RemoveAurasDueToSpell(kBloodthirstBuff);
                m_rec.Note("Bloodthirst, a hit armed and the chance landed twice armed: the buff had " + std::to_string(reads["before"]) + " ms left, has " +
                           std::to_string(reads["after"]) + ", the seam asked " + U(uint32(asks)) + " time(s)");
            }

            /// A main-hand swing that misses with the chance armed as landed, the buff taken off first.
            void ReadMiss(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                p.Auras().RemoveAurasDueToSpell(kEnrageBuff);
                StrikeWith(p, camel, BASE_ATTACK, Combat::ForcedOutcome::Miss, reads, "asked");
                reads["held"] = Holds(&p, kEnrageBuff);
                m_rec.Note("a main-hand swing that misses, the chance landed armed: " + HolderOf(&p, kEnrageBuff) + ", the seam " +
                           (reads["asked"] ? "asked" : "not asked"));
            }

            /// A landed hit that puts 14202 on him, Death Wish cast with it up, 14202 taken off by call, and a landed
            /// hit again.
            void ReadWish(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                p.Auras().RemoveAurasDueToSpell(kEnrageBuff);
                StrikeWith(p, camel, BASE_ATTACK, Combat::ForcedOutcome::Hit, reads, "askedFirst");
                reads["up"] = Holds(&p, kEnrageBuff);
                ReadyAgain(p, kDeathWish);
                SetRage(p, 1000);
                CastAsHandler(&p, kDeathWish, &p, uint8(k + 1));
                reads["dw"] = Holds(&p, kDeathWish);
                reads["beside"] = Holds(&p, kEnrageBuff);
                reads["state1"] = Enraged(p) ? 1 : 0;
                p.Auras().RemoveAurasDueToSpell(kEnrageBuff);
                reads["state2"] = Enraged(p) ? 1 : 0;
                StrikeWith(p, camel, BASE_ATTACK, Combat::ForcedOutcome::Hit, reads, "askedAfter");
                reads["land"] = Holds(&p, kEnrageBuff);
                reads["state3"] = Enraged(p) ? 1 : 0;
                m_rec.Note("a landed hit: 14202 " + std::string(reads["up"] ? "up" : "not up") + "; Death Wish cast: " + HolderOf(&p, kDeathWish) + ", 14202 then " +
                           (reads["beside"] ? "still up" : "gone") + ", the state " + (reads["state1"] ? "set" : "clear") + "; 14202 taken off by call: the state " +
                           (reads["state2"] ? "set" : "clear") + "; a landed hit again: 14202 " + (reads["land"] ? "up" : "not up") + ", the seam " +
                           (reads["askedAfter"] ? "asked" : "not asked") + ", the state " + (reads["state3"] ? "set" : "clear"));
            }
        };
    }

    void RegisterWarriorEnrageScenarios(Runner& r)
    {
        r.Register(new WarriorEnrage());
    }
}
