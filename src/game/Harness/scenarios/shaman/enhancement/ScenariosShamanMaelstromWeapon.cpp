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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "data/world/ObjectMgr.h"

#include <algorithm>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanMaelstromWeapon.cpp
 * @brief Maelstrom Weapon (1709): its proc on white swings and on Stormstrike's two hits, never on Stormstrike's own cast;
 * a cast under its stacks keeping his swing timers; a swing the target's absorb took whole still rolling it.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Maelstrom Weapon's third rank (51530) and the buff it triggers (53817), Stormstrike (17364) with
        /// its two weapon hits (32175, 32176), Lava Lash (60103), Lightning Bolt (403), Healing Surge (8004), Shamanistic
        /// Rage (30823) with its glyph (63280), the absorb the Camel is given (42137) and Precision (13843), as prints.py
        /// writes them from the client data; the stage's holders come with the stage.
        std::vector<SpellPrint> const& MaelstromPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 51530: 26 fields, fnv 35b1ccea
                { 51530, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 53817 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 53817: 72 fields, fnv 31e2b547
                { 53817, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 140737488355779 }, { "eff0.EffectSpellClassMask.Flags2", 1114112 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 272 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 140737488355779 }, { "eff1.EffectSpellClassMask.Flags2", 1114112 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", -20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 14 }, { "eff2.EffectSpellClassMask.Flags", 140737488355779 }, { "eff2.EffectSpellClassMask.Flags2", 1114112 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 17364: 72 fields, fnv 1dd9e448
                { 17364, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 308 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1049603 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 32175 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 32176 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                // 32175: 26 fields, fnv b4df0a15
                { 32175, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 225 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 32176: 26 fields, fnv b4df0a15
                { 32176, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 225 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 60103: 49 fields, fnv 3b044c7a
                { 60103, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 260 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 403: 26 fields, fnv f4bb39fb
                { 403, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1060554932 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8004: 26 fields, fnv a93c29ef
                { 8004, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 161 }, { "eff0.EffectBonusCoefficient", 1056394183 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 25 }, { "eff0.EffectRealPointsPerLevel", 1071225242 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 30823: 72 fields, fnv f7ea45cb
                { 30823, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", -8581731062739250145 }, { "eff0.EffectSpellClassMask.Flags2", 16909732 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", -30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 38 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 63280: 26 fields, fnv 45410520
                { 63280, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 562949953421312 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 42137: 26 fields, fnv f4eb13cf
                { 42137, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1709 `shaman-maelstrom-weapon`: the Enhancement stage (a level 85 dwarf shaman; the crit aura at -100), the
         * outfit's Worn Mace (36, speed 1.9) in the main hand and a Mace (852) in the off hand, Precision (13843),
         * Maelstrom Weapon rank 3 (51530) put on him by call, and a Camel 3 yards ahead. Every act is one swing or one cast
         * at the Camel, with the Camel's health set to its maximum first; the buff (53817) is counted at the step's read and
         * taken off him, so that a step's stacks are the procs it made.
         * Steps:
         *  1. the staging;
         *  2-41. forty steps (1.5 s, a minute): thirty white swings (UnitCombat::AttackerStateUpdate) and, in every fourth step,
         *        one Stormstrike (17364, triggered, its cooldown taken off by call): ten Stormstrikes;
         *  42-54. the buff put on him by call at five stacks (read back), his auto-attack stopped, his swing timers set to
         *         0, then a Lightning Bolt cast in full through the cast handler; thirteen steps of 0.5 s read his
         *         main-hand swing timer;
         *  55-67. the buff taken off him, his auto-attack stopped, his swing timers set to 0, a Lightning Bolt in full;
         *         thirteen steps of 0.5 s;
         *  68. the Camel given an absorb of the physical school (42137, Greater Rune of Warding, an absorb of 400 in the
         *      data) at 50000 by call;
         *  69-88. twenty white swings.
         *
         * `maelstrom`: `procs=<n>,bolt5=<kept|reset>,bolt0=<kept|reset>,absorbed=<m>`. `procs` is the stacks of 53817 the
         * minute made: the rate (3, 6 and 10 a minute by rank, 10 here, of a weapon of 1.9 seconds) is the seeded RNG's: the
         * count is printed, and judged as at least one (about fifty rolls at 31.7 percent: none in 4 in a billion). A
         * Stormstrike's steps count at most one proc for each of its two hits that landed (the cast itself never rolls).
         * `bolt5` is `kept` when none of the swing timer's reads after the five-stack bolt was above 0 (it was 0 before it,
         * so a reset by the cast, which sets the timer to the weapon's full speed, is above 0 at the next read) and the bolt
         * landed; `bolt0` is `reset` when a read after the bolt with no stacks was above 0. A Lightning Bolt under five
         * stacks has no cast time (53817's casting-time modifier, -20 each stack, -100), so the five-stack bolt's cast
         * ends in its own step; the other bolt's ends within its steps' 6.5 seconds of reads, and the timer, once reset,
         * counts down from 1.9 seconds, so a read every 0.5 s sees it. The bolt's end, which resets the timer, comes when
         * it lands; with his auto-attack on, a swing of his own at the timer of 0 would set it first, so the auto-attack
         * is stopped and only the cast can move the timer. `absorbed` counts the swings of the twenty whose
         * hit the absorb took (the absorb's amount fell and the Camel lost no health) and whose step ended with the buff
         * on him: a white swing procs from its hit kind alone, so the count shows that an absorbed swing procs (at world
         * 033 too), not the rows' hit-without-damage flag, which only a strike's hit reads. OK on the head when the staging
         * held (the third rank, the five stacks, the absorb at 50000), `procs` is at least 1, no Stormstrike step made more
         * procs than its landed hits, `bolt5=kept`, `bolt0=reset`, and `absorbed` is at least 1 (twenty absorbed swings at
         * 31.7 percent: none in 0.05 percent). Master (world 034) reads `bolt5=reset`: the cast's end resets the swing timer
         * under stacks too (the buff's mask names Lightning Bolt).
         */
        class ShamanMaelstromWeapon : public EnhancementProofScenario
        {
        public:
            ShamanMaelstromWeapon() : EnhancementProofScenario("shaman-maelstrom-weapon", 1709, "maelstrom") {}

        protected:
            float TargetDistance() const override { return 3.0f; }

            std::vector<uint32> Spells() const override { return { kStormstrike, kPrimalStrike, kLightningBolt }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(InBoltPhase(k) ? kBoltStepMs : kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EnhancementPrintsFor({});
                prints.insert(prints.end(), MaelstromPrints().begin(), MaelstromPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    if (InProcPhase(k) || InAbsorbPhase(k))
                    {
                        SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kBuff);
                        reads["stk"] = holder ? int64(holder->GetStackAmount()) : 0;
                        p->Auras().RemoveAurasDueToSpell(kBuff);
                    }
                    if (InAbsorbPhase(k))
                    {
                        reads["absorbAfter"] = AmountOf(camel, kAbsorb, EFFECT_INDEX_0);
                        reads["healthAfter"] = int64(camel->GetHealth());
                    }
                    return;
                }
                reads["ran"] = 1;
                camel->SetHealth(camel->GetMaxHealth());
                if (k == kStageStep)
                {
                    reads["healthMax"] = int64(camel->GetMaxHealth());
                    uint32 shield = 0;
                    Item* off = OffHandWeapon(*p, shield);
                    reads["off"] = off ? 1 : 0;
                    PutPrecision(*p);
                    PutAura(p, kMaelstromRankThree, p);
                    reads["talent"] = Holds(p, kMaelstromRankThree);
                    m_rec.Note(std::string("his off hand: ") + (off ? "a weapon" : "none") + "; he " + (reads["talent"] ? "holds " : "does not hold ") +
                               U(kMaelstromRankThree) + " (put by call)");
                    return;
                }
                PutPrecision(*p);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (InProcPhase(k))
                {
                    ClearStrikeCooldowns(*p);
                    if ((k - kProcFirst + 1) % kStormEvery == 0)
                    {
                        reads["storm"] = 1;
                        p->CastSpell(camel, kStormstrike, true);
                        m_rec.Note("he uses " + U(kStormstrike) + " at the Camel, triggered");
                    }
                    else
                    {
                        reads["storm"] = 0;
                        p->Combat().AttackerStateUpdate(camel);
                        m_rec.Note("he swings at the Camel");
                    }
                    return;
                }
                if (InBoltPhase(k))
                {
                    bool const first = k == kBoltFiveFirst || k == kBoltZeroFirst;
                    if (!first)
                    {
                        reads["t"] = int64(p->Combat().getAttackTimer(BASE_ATTACK));
                        reads["held"] = Holds(p, kBuff);
                        return;
                    }
                    if (k == kBoltFiveFirst)
                    {
                        PutAura(p, kBuff, p);
                        if (SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kBuff))
                        {
                            holder->ModStackAmount(4);
                        }
                    }
                    else
                    {
                        p->Auras().RemoveAurasDueToSpell(kBuff);
                    }
                    SpellAuraHolder* put = p->Auras().GetSpellAuraHolder(kBuff);
                    reads["stacks"] = put ? int64(put->GetStackAmount()) : 0;
                    // his auto-attack stopped: a swing of his own at a timer of 0 would set it before the bolt lands
                    p->Combat().AttackStop();
                    reads["victim"] = p->getVictim() ? 1 : 0;
                    p->Combat().setAttackTimer(BASE_ATTACK, 0);
                    p->Combat().setAttackTimer(OFF_ATTACK, 0);
                    p->Casting().RemoveSpellCooldown(kLightningBolt, true);
                    reads["before"] = int64(p->Combat().getAttackTimer(BASE_ATTACK));
                    reads["cast"] = int64(CastAsHandler(p, kLightningBolt, camel, uint8(k + 1)));
                    m_rec.Note("he casts " + U(kLightningBolt) + " at the Camel in full, holding " + std::to_string(reads["stacks"]) + " stacks of " +
                               U(kBuff) + ", his main-hand swing timer " + std::to_string(reads["before"]));
                    return;
                }
                if (k == kAbsorbStage)
                {
                    PutAura(camel, kAbsorb, camel);
                    if (Aura* absorb = camel->Auras().GetAura(kAbsorb, EFFECT_INDEX_0))
                    {
                        absorb->GetModifier()->m_amount = kAbsorbAmount;
                    }
                    reads["absorb"] = AmountOf(camel, kAbsorb, EFFECT_INDEX_0);
                    m_rec.Note("the Camel holds " + U(kAbsorb) + " at " + std::to_string(reads["absorb"]) + " (put by call)");
                    return;
                }
                reads["absorbBefore"] = AmountOf(camel, kAbsorb, EFFECT_INDEX_0);
                p->Combat().AttackerStateUpdate(camel);
                m_rec.Note("he swings at the Camel, the absorb holding");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                // The procs of the minute, and of each Stormstrike step against its landed hits.
                int64 procs = 0;
                bool stormBounded = true;
                uint32 stormSteps = 0;
                for (uint32 k = kProcFirst; k <= kProcLast; ++k)
                {
                    int64 const stacks = std::max<int64>(0, Kept(st, k, "stk"));
                    procs += stacks;
                    if (Kept(st, k, "storm") == 1)
                    {
                        ++stormSteps;
                        int64 const landed = int64(HitLogsOf(k, kStormstrikeMainHit).size() + HitLogsOf(k, kStormstrikeOffHit).size());
                        stormBounded = stormBounded && stacks <= landed;
                    }
                }
                // The two bolts: the stacks he held, whether the bolt landed, and the highest timer read after it.
                bool const staged = Kept(st, kStageStep, "off") == 1 && Kept(st, kStageStep, "talent") == 1;
                BoltRead const five = BoltOf(st, kBoltFiveFirst);
                BoltRead const zero = BoltOf(st, kBoltZeroFirst);
                bool const boltsRan = five.cast == int64(kLightningBolt) && zero.cast == int64(kLightningBolt) && five.landed >= 1 && zero.landed >= 1;
                bool const stacksOk = five.stacks == 5 && zero.stacks == 0 && five.before == 0 && zero.before == 0 && five.consumed &&
                                      five.victim == 0 && zero.victim == 0;
                std::string const bolt5 = five.highest > 0 ? "reset" : "kept";
                std::string const bolt0 = zero.highest > 0 ? "reset" : "kept";
                // The absorbed swings.
                int64 absorbedSwings = 0;
                int64 absorbProcs = 0;
                bool healthKept = true;
                for (uint32 k = kAbsorbFirst; k <= kAbsorbLast; ++k)
                {
                    int64 const before = Kept(st, k, "absorbBefore");
                    int64 const after = Kept(st, k, "absorbAfter");
                    if (before > after && after != -9999)
                    {
                        ++absorbedSwings;
                        absorbProcs += std::max<int64>(0, Kept(st, k, "stk"));
                        healthKept = healthKept && Kept(st, k, "healthAfter") == int64(HealthMaxOf(st));
                    }
                }
                bool const absorbStaged = Kept(st, kAbsorbStage, "absorb") == kAbsorbAmount;
                bool const ok = staged && boltsRan && stacksOk && stormBounded && procs >= 1 && bolt5 == "kept" && bolt0 == "reset" &&
                                absorbStaged && absorbedSwings >= 1 && absorbProcs >= 1;
                std::string const value = "procs=" + std::to_string(procs) + ",bolt5=" + bolt5 + ",bolt0=" + bolt0 + ",absorbed=" + std::to_string(absorbProcs);
                std::string const detail =
                    "the minute's stacks over " + U(stormSteps) + " Stormstrike steps, none above its landed hits: " + (stormBounded ? "yes" : "no") +
                    "; the five-stack bolt (cast " + std::to_string(five.cast) + ", landed " + std::to_string(five.landed) + ", stacks " + std::to_string(five.stacks) +
                    ", timer before " + std::to_string(five.before) + ", highest after " + std::to_string(five.highest) + ", buff gone after: " +
                    (five.consumed ? "yes" : "no") + "), the bolt with none (cast " + std::to_string(zero.cast) + ", landed " + std::to_string(zero.landed) +
                    ", stacks " + std::to_string(zero.stacks) + ", timer before " + std::to_string(zero.before) + ", highest after " + std::to_string(zero.highest) +
                    "), his auto-attack stopped before both: " + (five.victim == 0 && zero.victim == 0 ? "yes" : "no") +
                    "; the absorb at " + std::to_string(Kept(st, kAbsorbStage, "absorb")) + ", " + std::to_string(absorbedSwings) +
                    " of twenty swings absorbed, the Camel's health kept in each: " + (healthKept ? "yes" : "no") + "; the staging held: " + (staged ? "yes" : "no");
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// What a bolt phase read: the cast handler's answer, the stacks of the buff and the swing timer before the
            /// cast, the bolt's damage logs in the phase's steps, the highest timer read after it and whether the buff was
            /// gone at the phase's last step.
            struct BoltRead
            {
                int64 cast = -2;
                int64 stacks = -2;
                int64 before = -2;
                int64 victim = -2;
                int64 landed = 0;
                int64 highest = 0;
                bool consumed = false;
            };

            BoltRead BoltOf(St const& st, uint32 first) const
            {
                BoltRead read;
                read.cast = Kept(st, first, "cast");
                read.stacks = Kept(st, first, "stacks");
                read.before = Kept(st, first, "before");
                read.victim = Kept(st, first, "victim");
                for (uint32 k = first; k < first + kBoltSteps; ++k)
                {
                    read.landed += int64(HitLogsOf(k, kLightningBolt).size());
                    if (k > first)
                    {
                        read.highest = std::max(read.highest, Kept(st, k, "t"));
                    }
                }
                read.consumed = Kept(st, first + kBoltSteps - 1, "held") == 0;
                return read;
            }

            /// The Camel's maximum health, as the first step's act set it: not kept, so read from a hit step's note; the
            /// absorbed swings' health read is compared with the value the act wrote (the Camel's maximum), kept here.
            static int64 HealthMaxOf(St const& st)
            {
                return Kept(st, kStageStep, "healthMax");
            }

            static bool InProcPhase(uint32 k) { return k >= kProcFirst && k <= kProcLast; }
            static bool InBoltPhase(uint32 k) { return k >= kBoltFiveFirst && k <= kBoltZeroFirst + kBoltSteps - 1; }
            static bool InAbsorbPhase(uint32 k) { return k >= kAbsorbFirst && k <= kAbsorbLast; }

            static constexpr uint32 kMaelstromRankThree = 51530;       ///< 10 procs a minute
            static constexpr uint32 kBuff = 53817;                     ///< the buff: five stacks, 30 s, one charge
            static constexpr uint32 kLightningBolt = 403;
            static constexpr uint32 kAbsorb = 42137;                   ///< Greater Rune of Warding: a physical absorb, no duration, no proc
            static constexpr int32 kAbsorbAmount = 50000;
            static constexpr uint32 kStormEvery = 4;
            static constexpr uint32 kStepMs = 1500;
            static constexpr uint32 kBoltStepMs = 500;
            static constexpr uint32 kBoltSteps = 13;
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kProcFirst = 1;                    ///< forty steps
            static constexpr uint32 kProcLast = 40;
            static constexpr uint32 kBoltFiveFirst = 41;
            static constexpr uint32 kBoltZeroFirst = 54;
            static constexpr uint32 kAbsorbStage = 67;
            static constexpr uint32 kAbsorbFirst = 68;                 ///< twenty swings
            static constexpr uint32 kAbsorbLast = 87;
            static constexpr uint32 kSteps = 88;
        };
    }

    void RegisterShamanMaelstromWeaponScenarios(Runner& r)
    {
        r.Register(new ShamanMaelstromWeapon());
    }
}
