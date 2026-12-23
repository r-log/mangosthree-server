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
 * @file ScenariosWarriorBloodthirstHeal.cpp @brief The scenario of Bloodthirst's buff and heal: three charges, the
 * amount of each heal and what changes it (1912).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S1912 `warrior-bloodthirst-heal`: a level 85 human warrior in Battle Stance, staged as a Fury warrior
         * (FuryPath()) with a one-hander in each hand (Dual Wield Specialization comes with the tree) and a Camel three
         * yards ahead. His maximum health is set to 150000 and his health to 100000 by call (the first step), and he
         * and the Camel are held in combat in each act. One event a step, every outcome forced by the fixture's seam,
         * the heal logs of 23880 on him read in the step's windows and the charges of 23885 after the event:
         *  1. Bloodthirst, a plain hit forced: the buff 23885 stands on him for 8000 ms with its three charges, and the
         *     hit that put it on him has spent none of them;
         *  2. a white swing of his main hand, a hit forced: a heal, a charge less;
         *  3. a white swing of his main hand, a miss forced: no heal, no charge less;
         *  4. a white swing of his off hand, a hit forced: a heal, a charge less;
         *  5. Heroic Strike, a plain hit forced: a heal, the last charge, the buff gone;
         *  6. Bloodthirst again (the cooldowns taken off): the buff is back with its three charges;
         *  7. Glyph of Bloody Healing (58369) and Field Dressing rank 2 (84580) taught by call (TeachRank, at step 6's
         *     read), Bloodthirst once more and a white swing of his main hand, a hit forced: the heal of that swing.
         *
         * The client's text reads "the next $23885n successful melee attacks will restore ${$m2/1000}.1% of the
         * maximum health" (and, with Field Dressing, $m2/1000*1.2 and *1.1 for its two ranks): the second effect
         * holds 500 (700 with the glyph's 40 percent), the percent in thousandths of the maximum health, so a heal
         * is 0.5 percent of 150000, 750. The heal 23880 has no SpellCategories row, so its damage class is none:
         * the done bonus never reaches it, and Field Dressing's +20% on it (84580's second effect) is applied by
         * the Bloodthirst script once; the +6% healing received (its first effect) comes at the heal. With the
         * glyph and Field Dressing the heal is 1050 x 1.2 x 1.06.
         *
         * `bloodthirstHeal`: `after=<charges after the first Bloodthirst>,heals=<the four events', the heal of each or
         * none>,gone=<1 when the buff is gone after the last charge>,reset=<charges after the second Bloodthirst>,
         * glyph_fd=<the heal with the glyph and Field Dressing>`. Each heal is the amount its log tells, the whole heal
         * the engine reckoned. Master: `after=2` (the hit that put the buff on him spent one of its three charges), the
         * heals `750000/none/750000/none` (the legacy trigger heals the aura's amount over a hundred of his maximum
         * health, five times it, and the fourth event finds the charges spent), gone, `reset=2` and `glyph_fd=none`
         * (the third Bloodthirst's dummy puts a fresh buff on before its hit's procs, so its own hit and the swing
         * after it each heal 1113000, 700 over a hundred of the maximum health with the 1.06: two heals, so no single
         * one is read) (BUG). Head: `after=3,heals=750/none/750/750,gone=1,reset=3,glyph_fd=1335` (OK; the
         * judge accepts the engine's rounding of 1050 x 1.2 x 1.06 by one point).
         */
        class WarriorBloodthirstHeal : public WarriorBloodthirstScenario
        {
        public:
            WarriorBloodthirstHeal() : WarriorBloodthirstScenario("warrior-bloodthirst-heal", 1912, "bloodthirstHeal") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kHeroicStrike }; }

            std::vector<uint32> SpellsLearnedLater() const override { return { kGlyphOfBloodyHealing, kFieldDressingRank2 }; }

            void AfterStage(Player& p) override
            {
                m_weapons = GiveDualWield(p);
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                // the first step sets his health; each other step is one event, a second apart (the buff lasts 8 s)
                std::vector<Step> steps;
                steps.push_back(Wait(600));
                for (uint32 step = 1; step < kSteps; ++step)
                {
                    steps.push_back(Wait(kEventGapMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return BloodthirstPrints({
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58369: 26 fields, fnv 66f51b49
{ 58369, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 4398046511104 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84580: 72 fields, fnv 7ce72c5f
{ 84580, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 118 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                });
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
                    if (k == kSecondBloodthirstStep)
                    {
                        // the next step's two spells, taught by call after the stage read (TeachRank)
                        reads["glyph"] = TeachRank(*p, kGlyphOfBloodyHealing) ? 1 : 0;
                        reads["dressing"] = TeachRank(*p, kFieldDressingRank2) ? 1 : 0;
                        m_rec.Note("Glyph of Bloody Healing " + U(kGlyphOfBloodyHealing) + " taught: " + U(uint32(reads["glyph"])) +
                                   ", Field Dressing rank 2 " + U(kFieldDressingRank2) + " taught: " + U(uint32(reads["dressing"])));
                    }
                    return;
                }
                if (k == 0)
                {
                    // his maximum health answered back after the gear, then his health
                    reads["maxHealth"] = int64(StageMaxHealth(*p, kMaxHealth));
                    p->SetHealth(kHealth);
                    reads["health"] = int64(p->GetHealth());
                    m_rec.Note("his maximum health " + std::to_string(reads["maxHealth"]) + ", his health " + std::to_string(reads["health"]));
                    return;
                }
                HoldInCombat(*p, *camel);
                SetRage(*p, 1000);
                p->SetHealth(kHealth < p->GetMaxHealth() ? kHealth : p->GetMaxHealth());
                reads["maxHealth"] = int64(p->GetMaxHealth());
                switch (k)
                {
                    case kFirstBloodthirstStep:
                    case kSecondBloodthirstStep:
                    case kThirdBloodthirstStep:
                        CastBloodthirst(k, *p, *camel, reads);
                        break;
                    case kMainHitStep:
                        Swing(*p, *camel, BASE_ATTACK, Combat::ForcedOutcome::Hit, reads);
                        break;
                    case kMissStep:
                        Swing(*p, *camel, BASE_ATTACK, Combat::ForcedOutcome::Miss, reads);
                        break;
                    case kOffHitStep:
                        Swing(*p, *camel, OFF_ATTACK, Combat::ForcedOutcome::Hit, reads);
                        break;
                    case kStrikeStep:
                        ForceCleanHit(*p);
                        p->Casting().RemoveSpellCooldown(kHeroicStrike, true);
                        reads["cast"] = int64(CastAsHandler(p, kHeroicStrike, camel, uint8(k + 1)));
                        p->Combat().AttackStop();
                        break;
                    default:
                        break;
                }
                if (k == kThirdBloodthirstStep)
                {
                    // the swing that takes the first charge of the buff with the glyph's amount
                    Swing(*p, *camel, BASE_ATTACK, Combat::ForcedOutcome::Hit, reads);
                }
                reads["charges"] = ChargesOf(p, kBloodthirstBuff);
                reads["amount"] = FirstAmountOf(p, kBloodthirstBuff);
                reads["duration"] = int64(HolderDuration(p, kBloodthirstBuff));
                m_rec.Note("step " + U(k) + ": the buff's charges " + std::to_string(reads["charges"]) + ", its amount " +
                           std::to_string(reads["amount"]) + ", its length " + std::to_string(reads["duration"]) + " ms; his health " +
                           U(p->GetHealth()) + " of " + U(p->GetMaxHealth()));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_weapons)
                {
                    return "INVALID(his one-hander did not hold in each hand; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const after = Kept(st, kFirstBloodthirstStep, "charges");
                std::vector<int64> const main = HealLogsOf(kMainHitStep, st, kBloodthirstHeal);
                std::vector<int64> const miss = HealLogsOf(kMissStep, st, kBloodthirstHeal);
                std::vector<int64> const off = HealLogsOf(kOffHitStep, st, kBloodthirstHeal);
                std::vector<int64> const strike = HealLogsOf(kStrikeStep, st, kBloodthirstHeal);
                std::vector<int64> const own = HealLogsOf(kFirstBloodthirstStep, st, kBloodthirstHeal);
                int64 const gone = Kept(st, kStrikeStep, "charges") == -1 ? 1 : 0;
                int64 const reset = Kept(st, kSecondBloodthirstStep, "charges");
                std::vector<int64> const glyph = HealLogsOf(kThirdBloodthirstStep, st, kBloodthirstHeal);
                int64 const glyphHeal = glyph.size() == 1 ? glyph[0] : -1;
                std::string const value = "after=" + std::to_string(after) + ",heals=" + HealLogsText(main) + "/" + HealLogsText(miss) + "/" +
                                          HealLogsText(off) + "/" + HealLogsText(strike) + ",gone=" + std::to_string(gone) + ",reset=" +
                                          std::to_string(reset) + ",glyph_fd=" + (glyphHeal >= 0 ? std::to_string(glyphHeal) : std::string("none"));

                // what the text gives at the maximum health the act read: 0.5 percent a charge (the amount 500 over
                // 100000), and with the glyph (700) and Field Dressing's +20% and +6% the same heal x 1.4 x 1.2 x 1.06
                int64 const maxHealth = Kept(st, kMainHitStep, "maxHealth");
                int64 const wantHeal = maxHealth * kAmount / kDivisor;
                int64 const wantGlyph = int64(std::floor(double(Kept(st, kThirdBloodthirstStep, "maxHealth") * kGlyphAmount / kDivisor) * kDressingDone *
                                                         kDressingTaken));
                bool const charges = after == 3 && Kept(st, kMainHitStep, "charges") == 2 && Kept(st, kMissStep, "charges") == 2 &&
                                     Kept(st, kMissStep, "swing") == 1 && Kept(st, kOffHitStep, "charges") == 1 && gone == 1 &&
                                     reset == 3;
                bool const buff = Kept(st, kFirstBloodthirstStep, "duration") == kBuffMs && Kept(st, kFirstBloodthirstStep, "amount") == kAmount &&
                                  Kept(st, kFirstBloodthirstStep, "cast") == int64(kBloodthirst);
                bool const heals = main.size() == 1 && miss.empty() && off.size() == 1 && strike.size() == 1 && own.empty() &&
                                   NearTo(double(main[0]), double(wantHeal), 0.0, 1.0) && NearTo(double(off[0]), double(wantHeal), 0.0, 1.0) &&
                                   NearTo(double(strike[0]), double(wantHeal), 0.0, 1.0);
                bool const taught = Kept(st, kSecondBloodthirstStep, "glyph") == 1 && Kept(st, kSecondBloodthirstStep, "dressing") == 1 &&
                                    Kept(st, kThirdBloodthirstStep, "amount") == kGlyphAmount;
                bool const modified = glyphHeal >= 0 && NearTo(double(glyphHeal), double(wantGlyph), 0.0, 1.0);
                bool const ok = maxHealth == kMaxHealth && wantHeal > 0 && charges && buff && heals && taught && modified;
                std::string const detail =
                    "Bloodthirst puts a buff on him that lasts 8 s with three charges and the hit that casts it spends none; each of the "
                    "next three successful melee attacks (a white swing of either hand, Heroic Strike) heals 0.5% of his maximum health, "
                    "750 of 150000 (the amount 500 over 100000), a miss heals nothing and spends no charge, the third attack takes the last "
                    "charge and the buff is gone; a second Bloodthirst brings the three charges back; with Glyph of Bloody Healing "
                    "(+40%: 700) and Field Dressing rank 2 (+20% on the heal, +6% healing received) one heal is 1050 x 1.2 x 1.06 = " +
                    std::to_string(wantGlyph);
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kGlyphOfBloodyHealing = 58369;
            static constexpr uint32 kFieldDressingRank2 = 84580;
            /// The maximum health and the health he is staged with; the amounts of the buff, as the second effect holds
            /// them (500) and with the glyph (700), and the divisor that makes the amount a share of the maximum
            /// health.
            static constexpr uint32 kMaxHealth = 150000;
            static constexpr uint32 kHealth = 100000;
            static constexpr int64 kAmount = 500;
            static constexpr int64 kGlyphAmount = 700;
            static constexpr int64 kDivisor = 100000;
            /// Field Dressing rank 2: its second effect's +20% on the heal and its first effect's +6% healing received.
            static constexpr double kDressingDone = 1.2;
            static constexpr double kDressingTaken = 1.06;
            /// The buff's length, in milliseconds (23885's duration).
            static constexpr int64 kBuffMs = 8000;
            static constexpr uint32 kEventGapMs = 1000;
            static constexpr uint32 kFirstBloodthirstStep = 1;
            static constexpr uint32 kMainHitStep = 2;
            static constexpr uint32 kMissStep = 3;
            static constexpr uint32 kOffHitStep = 4;
            static constexpr uint32 kStrikeStep = 5;
            static constexpr uint32 kSecondBloodthirstStep = 6;
            static constexpr uint32 kThirdBloodthirstStep = 7;
            static constexpr uint32 kSteps = 8;

            /// His Bloodthirst at the Camel as the cast handler takes it: the cooldowns off, a plain hit forced.
            void CastBloodthirst(uint32 k, Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                ReadyAgain(p, kBloodthirst);
                ForceCleanHit(p);
                reads["cast"] = int64(CastAsHandler(&p, kBloodthirst, &camel, uint8(k + 1)));
                p.Combat().AttackStop();
            }

            /// A white swing of his `hand` at the Camel with `outcome` forced for it, nothing else armed.
            void Swing(Player& p, Creature& camel, WeaponAttackType hand, Combat::ForcedOutcome outcome, std::map<std::string, int64>& reads)
            {
                DropForced();
                Force(p, Combat::ForcedRoll::WhiteSwing, outcome);
                SwingRead const swing = StrikeRead(p, &camel, hand);
                reads["swing"] = swing.answered && swing.forced == outcome ? 1 : 0;
                m_rec.Note(std::string("his ") + (hand == BASE_ATTACK ? "main" : "off") + "-hand swing, " + ForcedName(outcome) + " forced: " +
                           (swing.answered ? "answered" : "not answered") + ", damage dealt " + (swing.damage > 0 ? "yes" : "no"));
            }

            bool m_weapons = false;
        };
    }

    void RegisterWarriorBloodthirstHealScenarios(Runner& r)
    {
        r.Register(new WarriorBloodthirstHeal());
    }
}
