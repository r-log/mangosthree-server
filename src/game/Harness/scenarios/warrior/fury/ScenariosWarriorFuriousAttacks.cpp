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
#include "data/dbc/DBCStores.h"
#include "spells/data/SpellMgr.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorFuriousAttacks.cpp
 * @brief The scenario of Furious Attacks (1942): its chance, the healing cut a landed proc puts on the Camel and how it
 * refreshes, what a miss asks, and the cut of Mortal Strike beside it.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S1942 `warrior-furious-attacks`: a level 85 human warrior in Battle Stance staged as a Fury warrior
         * (FuryPath(): it holds Furious Attacks, 46910, which triggers 56112 on a white melee hit) with a one-hander of
         * 2.6 s in each hand (70229, 63799), a Camel three yards ahead and the proc seam's answer armed for each swing.
         * Every swing is made by call (StrikeRead) with its outcome armed for its roll and its answer armed for the
         * chance of 46910, the Camel's 56112 taken off first unless the step says otherwise:
         *  1. the chance of 46910 for each hand: the engine's own UnitAuras::GetPPMProcChance of the hand's swing time and
         *     the procs a minute of the world's row (spell_proc_event: 5.5), which the data's 100 percent does not
         *     give;
         *  2. a main-hand hit with the land armed: 56112 on the Camel (10000 ms), and the healing he takes from a heal
         *     of 10000 (a Flash Heal through UnitCombat::SpellHealingBonusTaken) is 7500: the aura's -25 percent;
         *  3. a main-hand hit with the fail armed: no 56112, and the chance was asked once;
         *  4. an off-hand hit with the land armed, the Camel's 56112 held with 3000 ms left by call: 10000 ms left
         *     again;
         *  5. a critical main-hand hit with the land armed, the same: 10000 ms left again, the chance as before with
         *     Flurry's buff (12968) on him, which hastes his swings and not the time the chance reads
         *     (Unit::GetAttackTime);
         *  6. a missed main-hand swing with the land armed: the chance was not asked, no 56112;
         *  7. the 56112 and Mortal Strike's debuff (12294, by call: its -25 percent healing) on the Camel: the same
         *     7500, as with either alone (the strongest cut takes).
         *
         * The client's text reads "Your autoattacks have a chance to reduce all healing done to the target by 25% for
         * 10 sec" and names none: the data's 100 is a placeholder and the world's row (Rel22_16_042) gives 5.5 procs a
         * minute, the chance of a swing of 2.6 s 23.83 percent. On a world that lacks the row the chance is 100, which
         * asks nothing: every white hit lands it, and the fail step reads 56112.
         *
         * `furiousAttacks`: `chance=<main>/<off>/<main with Flurry up>`, in percent to the hundredth,
         * `land=<held 56112>/<its duration ms>/<the heal of 10000 as he takes it>/<asks of the chance>`,
         * `fail=<held>/<asks>`, `off=<ms left before>><after>`, `crit=<ms before>><after>/<Flurry's buff held>`,
         * `miss=<held>/<asks>`, `strongest=<both>/<56112 alone>/<12294 alone>`. OK at
         * `chance=23.83/23.83/23.83,land=1/10000/7500/1,fail=0/1,off=3000>10000,crit=3000>10000/1,miss=0/0,
         * strongest=7500/7500/7500` on both trees on the world 22.16.042.
         */
        class WarriorFuriousAttacks : public WarriorEnrageScenario
        {
        public:
            WarriorFuriousAttacks() : WarriorEnrageScenario("warrior-furious-attacks", 1942, "furiousAttacks") {}

        protected:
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
                for (uint32 k = kLand; k < kSteps; ++k)
                {
                    steps[k] = Wait(kStepMs);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return BloodthirstPrints({
// 12294: 72 fields, fnv eec36ce5
{ 12294, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 121 }, { "eff1.EffectBasePoints", 94 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 80 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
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
                        reads["talent"] = Holds(p, kFuriousAttacks);
                        ReadChances(*p, reads);
                        break;
                    case kLand:
                        Swing(*p, *camel, BASE_ATTACK, Combat::ForcedOutcome::Hit, true, false, reads);
                        break;
                    case kFail:
                        Swing(*p, *camel, BASE_ATTACK, Combat::ForcedOutcome::Hit, false, false, reads);
                        break;
                    case kOff:
                        Swing(*p, *camel, OFF_ATTACK, Combat::ForcedOutcome::Hit, true, true, reads);
                        break;
                    case kCrit:
                        Swing(*p, *camel, BASE_ATTACK, Combat::ForcedOutcome::Crit, true, true, reads);
                        reads["flurry"] = Holds(p, kFlurryBuff);
                        ReadChances(*p, reads);
                        break;
                    case kMiss:
                        Swing(*p, *camel, BASE_ATTACK, Combat::ForcedOutcome::Miss, true, false, reads);
                        break;
                    default:
                        ReadCuts(*p, *camel, reads);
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
                auto read = [&st](uint32 k, char const* name) { return std::to_string(Kept(st, k, name)); };
                auto hundredths = [&st](uint32 k, char const* name) { return HundredthsText(double(Kept(st, k, name)) / 100.0); };
                std::string const value =
                    "chance=" + hundredths(kStage, "main") + "/" + hundredths(kStage, "off") + "/" + hundredths(kCrit, "main") +
                    ",land=" + read(kLand, "held") + "/" + read(kLand, "ms") + "/" + read(kLand, "heal") + "/" + read(kLand, "asked") +
                    ",fail=" + read(kFail, "held") + "/" + read(kFail, "asked") + ",off=" + read(kOff, "before") + ">" +
                    read(kOff, "ms") + ",crit=" + read(kCrit, "before") + ">" + read(kCrit, "ms") + "/" + read(kCrit, "flurry") +
                    ",miss=" + read(kMiss, "held") + "/" + read(kMiss, "asked") + ",strongest=" + read(kStrongest, "both") + "/" +
                    read(kStrongest, "mine") + "/" + read(kStrongest, "strike");
                // every swing took the outcome armed for it, and the stage was the one the scenario judges
                bool staged = m_dual && Kept(st, kStage, "talent") == 1;
                for (uint32 k : { uint32(kLand), uint32(kFail), uint32(kOff), uint32(kCrit), uint32(kMiss) })
                {
                    staged = staged && Kept(st, k, "forced") == 1;
                }
                if (!staged)
                {
                    return "INVALID(the one-hander in each hand or Furious Attacks was not as the scenario needs, or a swing did not take "
                           "its armed outcome; the notes name which: " + value + ")";
                }
                bool const ok = value == "chance=23.83/23.83/23.83,land=1/10000/7500/1,fail=0/1,off=3000>10000,crit=3000>10000/1,"
                                         "miss=0/0,strongest=7500/7500/7500";
                std::string const detail =
                    "Furious Attacks lands its 56112 (10000 ms, 25 percent less healing) on a white hit of either hand, a critical hit "
                    "included, at the chance of 5.5 procs a minute over the swing time (23.83 percent for 2.6 s, whatever Flurry's haste "
                    "does to the swing), a landed proc refreshes it, a miss asks nothing, and it stacks with Mortal Strike's cut by the "
                    "strongest only; on the world before 22.16.042 the chance is the data's 100 and the fail step reads 56112";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kLand, kFail, kOff, kCrit, kMiss, kStrongest,
                kSteps
            };

            /// Furious Attacks (46910, on the path), its debuff on the target (56112: -25 percent healing, 10000 ms),
            /// Flurry's buff (12968, a critical hit puts it on him), Mortal Strike (12294) whose cast puts on the same
            /// cut, and Flash Heal (2061), whose heal the healing read takes.
            static constexpr uint32 kFuriousAttacks = 46910;
            static constexpr uint32 kDebuff = 56112;
            static constexpr uint32 kFlurryBuff = 12968;
            static constexpr uint32 kMortalStrike = 12294;
            static constexpr uint32 kFlashHeal = 2061;
            /// The heal read through the healing-taken step, in points, and the time the refresh steps leave on the
            /// debuff by call.
            static constexpr int32 kHeal = 10000;
            static constexpr int32 kLeftMs = 3000;

            bool m_dual = false;                ///< the one-hander in each hand held

            /// `value` (a chance, in percent) in hundredths as a whole number.
            static int64 Hundredths(double value) { return int64(std::lround(value * 100.0)); }

            /// The heal of kHeal that `camel` takes of his Flash Heal, through UnitCombat::SpellHealingBonusTaken (-1
            /// when the spell is not in the store).
            static int64 HealTaken(Creature& camel, Player& p)
            {
                SpellEntry const* heal = sSpellStore.LookupEntry(kFlashHeal);
                return heal ? int64(camel.Combat().SpellHealingBonusTaken(&p, heal, kHeal, HEAL, 1)) : -1;
            }

            /// The chance of 46910 for each hand, in hundredths of a percent: the engine's own
            /// UnitAuras::GetPPMProcChance of the hand's swing time (Unit::GetAttackTime) and the procs a minute of the
            /// world's row (spell_proc_event, the 5.5 of DB-WR5), the call UnitAuras::IsTriggeredAtSpellProcEvent makes; 0
            /// when the world has no row. Kept in `reads` as `ppm` (the row's rate in tenths, 0 for none), `main` and
            /// `off`; the main hand's alone at a later read.
            void ReadChances(Player& p, std::map<std::string, int64>& reads)
            {
                SpellProcEventEntry const* row = sSpellMgr.GetSpellProcEvent(kFuriousAttacks);
                double const ppm = row ? double(row->ppmRate) : 0.0;
                reads["ppm"] = int64(std::lround(ppm * 10.0));
                reads["main"] = row ? Hundredths(double(p.Auras().GetPPMProcChance(p.GetAttackTime(BASE_ATTACK), row->ppmRate))) : 0;
                reads["off"] = row ? Hundredths(double(p.Auras().GetPPMProcChance(p.GetAttackTime(OFF_ATTACK), row->ppmRate))) : 0;
                m_rec.Note("the procs a minute of the world's row " + std::to_string(reads["ppm"]) + " tenths; his swing times " +
                           U(p.GetAttackTime(BASE_ATTACK)) + " and " + U(p.GetAttackTime(OFF_ATTACK)) + " ms: the chances " +
                           std::to_string(reads["main"]) + " and " + std::to_string(reads["off"]) + " hundredths of a percent");
            }

            /// One white swing of his `hand` at the Camel with `outcome` armed for its roll and `lands` for the chance
            /// of 46910, the Camel holding the debuff with kLeftMs left first when `held`, else not at all. Kept in
            /// `reads`: `forced` (1 when the swing took the outcome), `before` (the debuff's time left before the
            /// swing, -1 for none), `asked` (the number of times the chance was asked), `held`, `ms` (the time left
            /// after it, -1 for none) and `heal` (the heal of kHeal he takes).
            void Swing(Player& p, Creature& camel, WeaponAttackType hand, Combat::ForcedOutcome outcome, bool lands, bool held,
                       std::map<std::string, int64>& reads)
            {
                DropForced();
                DropForcedProcs();
                camel.Auras().RemoveAurasDueToSpell(kDebuff);
                if (held)
                {
                    PutAura(&camel, kDebuff, &p);
                    if (SpellAuraHolder* holder = camel.Auras().GetSpellAuraHolder(kDebuff))
                    {
                        holder->SetAuraDuration(kLeftMs);
                    }
                }
                reads["before"] = LeftMsOf(&camel, kDebuff);
                HoldInCombat(p, camel);
                Force(p, Combat::ForcedRoll::WhiteSwing, outcome);
                ForceProc(p, kFuriousAttacks, lands);
                size_t const logged = ForcedProcs::LogSize();
                SwingRead const swing = StrikeRead(p, &camel, hand);
                uint64 const mine = p.GetObjectGuid().GetRawValue();
                int64 asks = 0;
                for (ForcedProcs::Asked const& ask : ForcedProcs::LogFrom(logged))
                {
                    asks += ask.owner == mine && ask.aura == kFuriousAttacks ? 1 : 0;
                }
                reads["asked"] = asks;
                reads["forced"] = swing.answered && swing.forced == outcome ? 1 : 0;
                reads["held"] = Holds(&camel, kDebuff);
                reads["ms"] = LeftMsOf(&camel, kDebuff);
                reads["heal"] = HealTaken(camel, p);
                DropForced();
                DropForcedProcs();
                m_rec.Note(std::string("his ") + (hand == BASE_ATTACK ? "main" : "off") + "-hand swing, " + ForcedName(outcome) +
                           " armed, the chance's answer " + (lands ? "land" : "fail") + ": asked " + std::to_string(asks) + ", taken " +
                           std::to_string(reads["forced"]) + "; the Camel's debuff " + std::to_string(reads["held"]) + ", " +
                           std::to_string(reads["ms"]) + " ms left (" + std::to_string(reads["before"]) + " before), its heal " +
                           std::to_string(reads["heal"]));
            }

            /// The healing cut as the Camel takes it with the debuff alone, Mortal Strike's alone and both, each read
            /// as the heal of kHeal. Kept in `reads`: `mine`, `strike` and `both`.
            void ReadCuts(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                camel.Auras().RemoveAurasDueToSpell(kDebuff);
                camel.Auras().RemoveAurasDueToSpell(kMortalStrike);
                PutAura(&camel, kDebuff, &p);
                reads["mine"] = HealTaken(camel, p);
                camel.Auras().RemoveAurasDueToSpell(kDebuff);
                PutAura(&camel, kMortalStrike, &p);
                reads["strike"] = HealTaken(camel, p);
                PutAura(&camel, kDebuff, &p);
                reads["both"] = HealTaken(camel, p);
                m_rec.Note("the Camel's heal of " + std::to_string(kHeal) + ": " + std::to_string(reads["mine"]) + " with 56112, " +
                           std::to_string(reads["strike"]) + " with Mortal Strike's debuff, " + std::to_string(reads["both"]) + " with both");
                camel.Auras().RemoveAurasDueToSpell(kDebuff);
                camel.Auras().RemoveAurasDueToSpell(kMortalStrike);
            }
        };
    }

    void RegisterWarriorFuriousAttacksScenarios(Runner& r)
    {
        r.Register(new WarriorFuriousAttacks());
    }
}
