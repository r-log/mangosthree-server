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
#include <vector>

/**
 * @file ScenariosWarriorFlurry.cpp
 * @brief The scenario of the talent Flurry (1918): its proc on a critical hit, the charges its buff spends on each
 * swing and the refresh a new critical hit gives it.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S1918 `warrior-flurry`: a level 85 human warrior in Battle Stance with a one-hander in each hand, staged as a
         * Fury warrior (FuryPath(): it holds Flurry rank 3, 12972) and taught Heroic Strike (78), a Camel three yards
         * ahead. Every swing is made by call (StrikeRead) with the outcome of its roll armed through the fixture's seam
         * (ForceHands with the white swing's roll, or the special attack's three), the buff's charges read after it
         * (the proc loop runs inside the swing), him held in combat. In four steps, each a wait whose act makes the
         * swings:
         *  1. rank 3, the swings that spend a charge: a forced crit of the main hand puts Flurry's buff on him (12968:
         *     3 charges, 15000 ms, his main-hand swing time 2600 ms shortened to 2080 by the 25 percent haste, read
         *     from the attack time field), a forced hit spends one (2 left), a forced miss one (1 left) and a forced
         *     dodge the last (the buff gone, the swing time 2600 again);
         *  2. rank 3 again: a forced crit (3 charges), a forced-hit Heroic Strike spends none (3), a forced hit of the
         *     off hand spends one (2), a forced crit of the main hand refreshes it (3), a forced hit (2) and a
         *     forced-crit Bloodthirst refreshes it again (3); Bloodthirst's own buff is taken off after it;
         *  3. rank 2 (Flurry 12971, its buff 12967), put on him by call with the rank 3 holder and the buffs taken off
         *     first (the stage teaches one rank): a forced crit (3 charges), a forced hit (2) and a forced crit while
         *     the buff stands (3);
         *  4. rank 1 (12319, its buff 12966), as rank 2.
         *
         * The ranks' order in the proc loop differs: rank 1's talent comes before its buff (the lower spell id) and
         * ranks 2 and 3 after theirs, so the new buff replaces the old holder after the old one dropped a charge (ranks
         * 2 and 3), or the old holder is skipped as deleted (rank 1): either way the crit leaves a fresh 3 charges. The
         * 4.3.4 client data: 12972 -> 12968 (+25 percent haste, 3 charges, 15000 ms, proc type 4: melee auto attacks),
         * 12971 -> 12967 (+16), 12319 -> 12966 (+8), the talent's proc on a critical hit with the chance 100 (the rows
         * of 12319 and its ranks, procEx critical); the database rows of 22.16.041 (DB-WR4) give each buff a row that
         * makes every white swing spend a charge, one that misses, is dodged or is parried too (procEx 0x10000, trigger
         * always; the text counts "swings").
         *
         * `flurry`: `rank3=<the charges after the crit>/<its duration in ms>/<the main-hand swing time
         * before>><after>`, `swings=<the charges after the hit>/<after the miss>/<after the dodge, -1 for no buff>/<the
         * swing time then>`, `again=<crit>/<Heroic Strike>/<off-hand hit>/<crit>/<hit>/<Bloodthirst crit>`,
         * `rank2=<crit>/<hit>/<crit>`, `rank1=<crit>/<hit>/<crit>`, joined by commas on the line. OK at
         *   `rank3=3/15000/2600>2080,swings=2/1/-1/2600,again=3/3/2/3/2/3,rank2=3/2/3,rank1=3/2/3`
         * on both trees on the world 22.16.041: the proc and the charges are data and the engine's. On 22.16.040 the
         * miss and the dodge spend none (`swings=2/2/2/2080`: BUG).
         */
        class WarriorFlurry : public WarriorFuryScenario
        {
        public:
            WarriorFlurry() : WarriorFuryScenario("warrior-flurry", 1918, "flurry") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kHeroicStrike }; }

            void AfterStage(Player& p) override
            {
                m_dual = GiveDualWield(p);
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kShortMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs) };
            }

            /// The fingerprints of Flurry's first two ranks (12319, 12971) and their buffs (12966, 12967), and of
            /// Heroic Strike (78), as prints.py writes them from the client data, besides Bloodthirst's buff and heal
            /// and the Fury path's (BloodthirstPrints): Flurry rank 3 (12972) and its buff (12968) are on the path.
            std::vector<SpellPrint> Prints() const override
            {
                return BloodthirstPrints({
// 12319: 26 fields, fnv 102ad670
{ 12319, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12966 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12966: 26 fields, fnv d07f6d8d
{ 12966, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 138 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12971: 26 fields, fnv 01b036b3
{ 12971, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 12967 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12967: 26 fields, fnv 36079904
{ 12967, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 138 }, { "eff0.EffectBasePoints", 16 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                reads["unforced"] = 0;
                switch (k)
                {
                    case kStage:
                        reads["held"] = Holds(p, kTalentThree);
                        reads["buffBefore"] = ChargesOf(p, kBuffThree);
                        reads["timeStart"] = SwingMs(*p);
                        m_rec.Note("his Flurry " + U(kTalentThree) + ": " + HolderOf(p, kTalentThree) + "; his main-hand swing time " +
                                   std::to_string(reads["timeStart"]) + " ms");
                        break;
                    case kThree:
                        ReadRankThree(*p, *camel, reads);
                        break;
                    case kAgain:
                        ReadAgain(*p, *camel, k, reads);
                        break;
                    case kTwo:
                        ReadRank(*p, *camel, kTalentTwo, kBuffTwo, reads);
                        break;
                    default:
                        ReadRank(*p, *camel, kTalentOne, kBuffOne, reads);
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
                std::vector<std::string> const strikes = HitAmounts(kAgain, kHeroicStrike);
                std::vector<std::string> const thirsts = HitAmounts(kAgain, kBloodthirst);
                bool const strikeHit = !strikes.empty() && strikes[0].back() != 'c';
                bool const thirstCrit = !thirsts.empty() && thirsts[0].back() == 'c';
                std::string const value =
                    "rank3=" + read(kThree, "crit") + "/" + read(kThree, "ms") + "/" + read(kStage, "timeStart") + ">" + read(kThree, "timeAfter") +
                    ",swings=" + read(kThree, "hit") + "/" + read(kThree, "miss") + "/" + read(kThree, "dodge") + "/" + read(kThree, "timeGone") +
                    ",again=" + read(kAgain, "crit") + "/" + read(kAgain, "strike") + "/" + read(kAgain, "off") + "/" + read(kAgain, "crit2") +
                    "/" + read(kAgain, "hit") + "/" + read(kAgain, "thirst") +
                    ",rank2=" + read(kTwo, "first") + "/" + read(kTwo, "second") + "/" + read(kTwo, "third") +
                    ",rank1=" + read(kOne, "first") + "/" + read(kOne, "second") + "/" + read(kOne, "third");
                int64 unforced = 0;
                for (uint32 k : { uint32(kThree), uint32(kAgain), uint32(kTwo), uint32(kOne) })
                {
                    unforced += Kept(st, k, "unforced") > 0 ? 1 : 0;
                }
                bool const staged = m_dual && Kept(st, kStage, "held") == 1 && Kept(st, kStage, "buffBefore") == -1 && unforced == 0 &&
                                    strikeHit && thirstCrit && CastFailedResult(kAgain, kHeroicStrike) < 0 && CastFailedResult(kAgain, kBloodthirst) < 0;
                if (!staged)
                {
                    return "INVALID(the one-hander in each hand, Flurry rank 3 or an armed outcome was not as the scenario needs, Heroic Strike did not "
                           "hit, Bloodthirst did not crit or a cast was refused: " + value + ")";
                }
                bool const ok = value == "rank3=3/15000/2600>2080,swings=2/1/-1/2600,again=3/3/2/3/2/3,rank2=3/2/3,rank1=3/2/3";
                std::string const detail =
                    "a critical hit puts Flurry's buff on him with 3 charges for 15 s and 25 percent haste, every white swing of either hand spends "
                    "a charge, a miss and a dodge too, Heroic Strike none, and a critical hit of a swing or of Bloodthirst while the buff stands "
                    "leaves 3 charges again, at each of the three ranks; the miss and the dodge spend none on the world before 22.16.041";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kStage, kThree, kAgain, kTwo, kOne,
                kSteps
            };

            static constexpr uint32 kTalentOne = 12319;     ///< Flurry rank 1: aura 42, 12966 (+8 percent)
            static constexpr uint32 kTalentTwo = 12971;     ///< rank 2: 12967 (+16)
            static constexpr uint32 kTalentThree = 12972;   ///< rank 3: 12968 (+25), on the path
            static constexpr uint32 kBuffOne = 12966;
            static constexpr uint32 kBuffTwo = 12967;
            static constexpr uint32 kBuffThree = 12968;     ///< 3 charges, 15000 ms
            /// Bloodsurge, on the path: its chance is answered "no" for each special cast (its cast end and its hit ask
            /// it; the other answers are spares, dropped after the cast).
            static constexpr uint32 kBloodsurge = 46915;
            static constexpr uint32 kBloodsurgeAnswers = 4;
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kStepMs = 2500;

            bool m_dual = false;                            ///< the one-hander in each hand held

            /// His main-hand swing time, the attack time field (it holds the base time over the haste: 2600 ms at no
            /// haste), in ms.
            static int64 SwingMs(Player& p)
            {
                return int64(std::lround(double(p.GetFloatValue(UNIT_FIELD_BASEATTACKTIME + BASE_ATTACK))));
            }

            /// One white swing of `hand` at the Camel with `outcome` armed for its roll, read: the charges of `buff`
            /// after it (-1 for no holder). A swing the fixture did not give the armed outcome counts in `unforced`.
            void Strike(Player& p, Creature& camel, Combat::ForcedOutcome outcome, WeaponAttackType hand, uint32 buff,
                        std::map<std::string, int64>& reads, char const* key)
            {
                DropForced();
                Force(p, Combat::ForcedRoll::WhiteSwing, outcome);
                SwingRead const swing = StrikeRead(p, &camel, hand);
                reads[key] = ChargesOf(&p, buff);
                if (!swing.answered || swing.forced != outcome)
                {
                    reads["unforced"] = reads["unforced"] + 1;
                }
                m_rec.Note(std::string("his ") + (hand == BASE_ATTACK ? "main" : "off") + "-hand swing, " + ForcedName(outcome) + " armed: " + key +
                           ", the buff " + U(buff) + " holds " + std::to_string(reads[key]) + " charges");
            }

            /// A cast of `spell` at the Camel with a plain hit armed, or a crit when `crit`, his rage at the most, the
            /// spell's cooldown off and him held in combat; the charges of `buff` after it.
            int64 Special(Player& p, Creature& camel, uint32 k, uint32 spell, bool crit, uint32 buff)
            {
                HoldInCombat(p, camel);
                ReadyAgain(p, spell);
                SetRage(p, 1000);
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialCrit, crit ? Combat::ForcedOutcome::Crit : Combat::ForcedOutcome::Hit);
                for (uint32 i = 0; i < kBloodsurgeAnswers; ++i)
                {
                    ForceProc(p, kBloodsurge, false);
                }
                CastAsHandler(&p, spell, &camel, uint8(k + 1));
                p.Combat().AttackStop();
                DropForced();
                DropForcedProcs();
                int64 const charges = ChargesOf(&p, buff);
                m_rec.Note("his " + U(spell) + " at the Camel, " + (crit ? "a crit" : "a plain hit") + " armed: the buff " + U(buff) + " holds " +
                           std::to_string(charges) + " charges");
                return charges;
            }

            /// Rank 3's swings that spend a charge: a crit, a hit, a miss and a dodge of the main hand.
            void ReadRankThree(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                HoldInCombat(p, camel);
                SetRage(p, 0);
                Strike(p, camel, Combat::ForcedOutcome::Crit, BASE_ATTACK, kBuffThree, reads, "crit");
                reads["ms"] = HolderMsOf(&p, kBuffThree);
                reads["timeAfter"] = SwingMs(p);
                Strike(p, camel, Combat::ForcedOutcome::Hit, BASE_ATTACK, kBuffThree, reads, "hit");
                Strike(p, camel, Combat::ForcedOutcome::Miss, BASE_ATTACK, kBuffThree, reads, "miss");
                Strike(p, camel, Combat::ForcedOutcome::Dodge, BASE_ATTACK, kBuffThree, reads, "dodge");
                reads["timeGone"] = SwingMs(p);
            }

            /// Rank 3 again: a crit, Heroic Strike, an off-hand hit, a crit while the buff stands, a hit and a
            /// Bloodthirst crit.
            void ReadAgain(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                HoldInCombat(p, camel);
                SetRage(p, 0);
                Strike(p, camel, Combat::ForcedOutcome::Crit, BASE_ATTACK, kBuffThree, reads, "crit");
                reads["strike"] = Special(p, camel, k, kHeroicStrike, false, kBuffThree);
                Strike(p, camel, Combat::ForcedOutcome::Hit, OFF_ATTACK, kBuffThree, reads, "off");
                Strike(p, camel, Combat::ForcedOutcome::Crit, BASE_ATTACK, kBuffThree, reads, "crit2");
                Strike(p, camel, Combat::ForcedOutcome::Hit, BASE_ATTACK, kBuffThree, reads, "hit");
                reads["thirst"] = Special(p, camel, k, kBloodthirst, true, kBuffThree);
                // Bloodthirst's own buff would spend its heals on the swings that follow
                p.Auras().RemoveAurasDueToSpell(kBloodthirstBuff);
                p.Auras().RemoveAurasDueToSpell(kBuffThree);
            }

            /// The talent holder `talent` as the only Flurry holder on him, no buff: put on him by call when he has not
            /// got it, the other ranks' holders and every buff taken off.
            void PrepareRank(Player& p, uint32 talent)
            {
                for (uint32 other : { kTalentOne, kTalentTwo, kTalentThree })
                {
                    if (other != talent)
                    {
                        p.Auras().RemoveAurasDueToSpell(other);
                    }
                }
                for (uint32 buff : { kBuffOne, kBuffTwo, kBuffThree })
                {
                    p.Auras().RemoveAurasDueToSpell(buff);
                }
                if (!p.Auras().HasAura(talent))
                {
                    PutAura(&p, talent, &p);
                }
                m_rec.Note("his Flurry " + U(talent) + ": " + HolderOf(&p, talent) + "; the other ranks' holders and buffs off");
            }

            /// Rank 2 or 1: a crit, a hit and a crit while the buff stands.
            void ReadRank(Player& p, Creature& camel, uint32 talent, uint32 buff, std::map<std::string, int64>& reads)
            {
                PrepareRank(p, talent);
                HoldInCombat(p, camel);
                SetRage(p, 0);
                Strike(p, camel, Combat::ForcedOutcome::Crit, BASE_ATTACK, buff, reads, "first");
                Strike(p, camel, Combat::ForcedOutcome::Hit, BASE_ATTACK, buff, reads, "second");
                Strike(p, camel, Combat::ForcedOutcome::Crit, BASE_ATTACK, buff, reads, "third");
                p.Auras().RemoveAurasDueToSpell(buff);
            }
        };
    }

    void RegisterWarriorFlurryScenarios(Runner& r)
    {
        r.Register(new WarriorFlurry());
    }
}
