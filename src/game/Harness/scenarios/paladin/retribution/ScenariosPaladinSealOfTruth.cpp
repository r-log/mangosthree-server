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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"

#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinSealOfTruth.cpp
 * @brief The scenario of Seal of Truth and its Censure (2016): which attacks Censure lands from and what the extra hit
 * of the seal (42463) does with the stacks before the attack.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2016 casts or reaches beyond the base prints (the seals, the auras and
        /// what they trigger): Crusader Strike (35395), Templar's Verdict (85256), Hammer of Wrath (24275), Exorcism
        /// (879), Judgement of Truth (31804), Holy Wrath (2812) and Consecration's tick (81297), as prints.py writes
        /// them from the client data.
        std::vector<SpellPrint> const& SealOfTruthPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 35395: 72 fields, fnv 0a1bc219
{ 35395, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 85256: 26 fields, fnv a7931d17
{ 85256, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 24275: 26 fields, fnv 3bacb3fd
{ 24275, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 350 }, { "eff0.EffectBonusCoefficient", 1039113650 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 37 }, { "eff0.EffectRealPointsPerLevel", 1075419546 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 879: 49 fields, fnv 828b158c
{ 879, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 95 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.EffectRealPointsPerLevel", 1067030938 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2812: 49 fields, fnv 68978e38
{ 2812, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 398 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 73 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRealPointsPerLevel", 1070386381 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 12 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 81297: 26 fields, fnv 7c561fe3
{ 81297, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1021128475 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2016 `paladin-seal-of-truth`: a level 85 human paladin with no talents, a two-hander (3.6 s) held to one
         * damage, taught Crusader Strike, Templar's Verdict, Hammer of Wrath, Exorcism and Holy Wrath, and a Camel
         * three yards ahead. Ten steps 2.5 s apart, each acting at its start; the acts of steps 1 to 8 are one attack
         * each, under Seal of Truth (entered at step 0), every roll of the attack and of the spells the seal casts for
         * it made a plain hit (ArmSealRolls); the stacks of his Censure on the Camel are read at the start of the next
         * step, before it acts, so that an attack with a cast time or a flight (Exorcism, Hammer of Wrath) has landed:
         *  - 1: a white swing; 2: Crusader Strike; 3: Templar's Verdict (his Holy Power set to 3); 4: Hammer of Wrath
         *    (the Camel's health set to a tenth of its maximum and its under-20-percent state set by call: the state
         *    is set by the next update, which the act does not wait for); 5: Exorcism; 6: Judgement of Truth (31804,
         *    cast at the Camel by call); 7: Holy Wrath (an area attack, the Camel's stun taken off at the next act);
         *    8: Consecration's tick (81297 cast at the Camel's place by call: a point cast around it).
         * The Camel holds no Censure before step 1, so the stacks before the attacks are 0, 1, 2, 3, 4, 5, 5 and 5.
         *
         * `sealOfTruth`: `censure=<the stacks after each attack>,sot=<the stacks before the attack the extra hit
         * (42463) was cast at, or none, for each attack>,ratio=<n>:<the hit at n stacks over the hit at 5>`. OK at
         * `censure=1/2/3/4/5/5/5/5,sot=none/1/2/3/4/5/none/none,ratio=1:0.2/2:0.4/3:0.6/4:0.8`: Censure lands from the
         * swing and from each single-target attack and from neither area attack; the extra hit comes with every
         * application after the first, and its damage is the stacks before the attack over 5 of the damage at 5
         * stacks (the hit of the Judgement). The count of stacks before an attack is read from the size of the hit
         * (the hit at 5 stacks is the whole 15 percent of the weapon's damage), so it is proven by the amounts, not
         * by the order of the attacks. BUG at the W1a master: Censure from the swing alone, the extra hit only at 5
         * stacks. The swing's Censure (applied in step 1) lasts 15 s and is gone before the last reads (the attacks of
         * steps 2 to 6 do not renew it at the master), so the line reads `censure=1/1/1/1/1/1/0/0,
         * sot=none/none/none/none/none/none/none/none,ratio=none` (one line).
         * Holy Wrath's and the tick's hits are proven by their damage logs: a scenario whose area attack hit nothing
         * reads INVALID.
         */
        class PaladinSealOfTruth : public PaladinSealScenario
        {
        public:
            PaladinSealOfTruth() : PaladinSealScenario("paladin-seal-of-truth", 2016, "sealOfTruth") {}

        protected:
            /// The attacks he casts: his stage teaches them.
            std::vector<uint32> KitSpells() const override
            {
                return { kCrusaderStrike, kTemplarsVerdict, kHammerOfWrath, kExorcism, kHolyWrath };
            }

            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
                m_rec.Note(std::string("his two-hander: ") + (m_hands ? "equipped" : "not equipped"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return SealOfTruthPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["prev"] = int64(StacksOf(*p, *camel, kCensure));
                if (k == kSetupStep)
                {
                    SealsOff(*p);
                    reads["seal"] = EnterSeal(*p, kSealOfTruth) ? 1 : 0;
                    camel->Auras().RemoveAurasDueToSpell(kCensure);
                    m_rec.Note("he enters Seal of Truth: " + std::string(Word(reads["seal"] != 0)) +
                               "; the main hand held to " + U(HoldWeaponDamage(*p)));
                    return;
                }
                if (k > kLastAttack)
                {
                    return;
                }
                Attack(k, *p, *camel, reads);
                m_rec.Note("attack " + U(k) + ": the Camel held " + U(uint32(reads["prev"])) +
                           " stacks of Censure before it, the cast " + (reads["cast"] ? "was taken" : "was refused"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || Kept(st, kSetupStep, "seal") != 1)
                {
                    return "INVALID(his two-hander or Seal of Truth did not hold; the notes name which)";
                }
                bool cast = true;
                for (uint32 k = kFirstAttack; k <= kLastAttack; ++k)
                {
                    cast = cast && Kept(st, k, "cast") != 0;
                }
                if (!cast)
                {
                    return "INVALID(the spellbook refused an attack of his; the notes name it)";
                }
                // each area attack must have hit the Camel, or its "none" proves nothing
                if (HitAmounts(kWrathStep, kHolyWrath).empty() || HitAmounts(kTickStep, kConsecrationTick).empty())
                {
                    return "INVALID(an area attack hit nothing: Holy Wrath " +
                           U(uint32(HitAmounts(kWrathStep, kHolyWrath).size())) + " logs, the tick " +
                           U(uint32(HitAmounts(kTickStep, kConsecrationTick).size())) + ")";
                }

                std::string stacks;
                std::string hits;
                std::vector<int64> amount(kLastAttack + 1, -1);
                for (uint32 k = kFirstAttack; k <= kLastAttack; ++k)
                {
                    stacks += (k > kFirstAttack ? "/" : "") + std::to_string(Kept(st, k + 1, "prev"));
                    std::vector<std::string> const logs = HitAmounts(k, kSealOfTruthHit);
                    amount[k] = logs.empty() ? -1 : int64(strtoul(logs[0].c_str(), NULL, 10));
                }
                int64 const full = amount[kFullStep];
                bool pattern = Kept(st, kFirstAttack, "prev") == 0;
                for (uint32 k = kFirstAttack; k <= kLastAttack; ++k)
                {
                    // the stacks Censure held before the attack: 0 for the swing and the area attacks, 1 to 5 for the
                    // four single-target attacks and the Judgement
                    int64 const before = k >= kFirstHitStep && k <= kFullStep ? int64(k - kFirstHitStep + 1) : 0;
                    std::string word = "none";
                    if (amount[k] > 0 && full > 0)
                    {
                        int64 const measured = (5 * amount[k] + full / 2) / full;
                        word = std::to_string(measured);
                        // the hit is the stacks before the attack over 5 of the full hit, to within 5 points of the
                        // fifth-scaled whole numbers (a point of rounding in each hit)
                        int64 const off = 5 * amount[k] - before * full;
                        pattern = pattern && before > 0 && measured == before && off <= 5 && off >= -5;
                    }
                    else
                    {
                        pattern = pattern && before == 0 && amount[k] < 0;
                    }
                    hits += (k > kFirstAttack ? "/" : "") + word;
                }
                std::string ratios = "none";
                if (full > 0 && amount[kFirstHitStep] > 0)
                {
                    ratios.clear();
                    for (uint32 n = 1; n <= 4; ++n)
                    {
                        char text[24];
                        std::snprintf(text, sizeof(text), "%u:%.1f", n,
                                      double(amount[kFirstHitStep + n - 1]) / double(full));
                        ratios += (n > 1 ? "/" : "") + std::string(text);
                    }
                }
                bool const censure = stacks == "1/2/3/4/5/5/5/5";
                std::string const value = "censure=" + stacks + ",sot=" + hits + ",ratio=" + ratios;
                bool const ok = censure && pattern;
                std::string const detail =
                    "Censure lands from the swing and each single-target attack and from neither area attack; the "
                    "extra hit (42463) comes with every application after the first, at the stacks before the attack "
                    "over 5 of the hit at 5 stacks (" + std::to_string(full) + " here); Holy Wrath's " +
                    U(uint32(HitAmounts(kWrathStep, kHolyWrath).size())) + " and the tick's " +
                    U(uint32(HitAmounts(kTickStep, kConsecrationTick).size())) + " damage logs prove those attacks hit";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The attack of step `k`, the rolls armed and the cast read: `cast` is 1 when it was taken.
            void Attack(uint32 k, Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                camel.SetHealth(camel.GetMaxHealth());
                camel.Auras().ModifyAuraState(AURA_STATE_HEALTHLESS_20_PERCENT, false);
                camel.Auras().RemoveAurasDueToSpell(kHolyWrath);
                HoldWeaponDamage(p);
                reads["cast"] = 1;
                switch (k)
                {
                    case kSwingStep:
                        WhiteHit(p, camel);
                        break;
                    case kStrikeStep:
                        SetHolyPower(p, 0);
                        CastKit(p, camel, k, kCrusaderStrike, reads);
                        break;
                    case kVerdictStep:
                        SetHolyPower(p, kMaxHolyPower);
                        CastKit(p, camel, k, kTemplarsVerdict, reads);
                        break;
                    case kHammerStep:
                        camel.SetHealth(camel.GetMaxHealth() / 10);
                        camel.Auras().ModifyAuraState(AURA_STATE_HEALTHLESS_20_PERCENT, true);
                        CastKit(p, camel, k, kHammerOfWrath, reads);
                        break;
                    case kExorcismStep:
                        CastKit(p, camel, k, kExorcism, reads);
                        break;
                    case kJudgementStep:
                        ReadyCast(p, kJudgementOfTruth);
                        ArmSealRolls(p);
                        p.CastSpell(&camel, kJudgementOfTruth, true);
                        break;
                    case kWrathStep:
                        CastKit(p, camel, k, kHolyWrath, reads);
                        break;
                    case kTickStep:
                        ReadyCast(p, kConsecrationTick);
                        ArmSealRolls(p);
                        p.CastSpell(camel.Where().X(), camel.Where().Y(), camel.Where().Z(), kConsecrationTick, true);
                        break;
                    default:
                        break;
                }
            }

            /// `spell` cast at the Camel as the cast handler makes it, his cooldowns off, his mana full and every roll
            /// armed.
            void CastKit(Player& p, Creature& camel, uint32 k, uint32 spell, std::map<std::string, int64>& reads)
            {
                ReadyCast(p, spell);
                ArmSealRolls(p);
                reads["cast"] = CastAsHandler(&p, spell, &camel, uint8(k + 1)) ? 1 : 0;
            }

            static constexpr uint32 kCrusaderStrike = 35395;
            static constexpr uint32 kTemplarsVerdict = 85256;
            static constexpr uint32 kHammerOfWrath = 24275;
            static constexpr uint32 kExorcism = 879;
            static constexpr uint32 kJudgementOfTruth = 31804;
            static constexpr uint32 kHolyWrath = 2812;
            static constexpr uint32 kConsecrationTick = 81297;
            static constexpr uint32 kSealOfTruthHit = 42463;
            static constexpr uint32 kStepMs = 2500;
            /// Step 0 sets him up, steps 1 to 8 attack, step 9 reads the last attack's stacks.
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kSwingStep = 1;
            static constexpr uint32 kStrikeStep = 2;
            static constexpr uint32 kVerdictStep = 3;
            static constexpr uint32 kHammerStep = 4;
            static constexpr uint32 kExorcismStep = 5;
            static constexpr uint32 kJudgementStep = 6;
            static constexpr uint32 kWrathStep = 7;
            static constexpr uint32 kTickStep = 8;
            static constexpr uint32 kFirstAttack = kSwingStep;
            static constexpr uint32 kLastAttack = kTickStep;
            /// The first attack that casts the extra hit (the second application) and the one at 5 stacks.
            static constexpr uint32 kFirstHitStep = kStrikeStep;
            static constexpr uint32 kFullStep = kJudgementStep;
            static constexpr size_t kSteps = 10;

            bool m_hands = false;
        };
    }

    void RegisterPaladinSealOfTruthScenarios(Runner& r)
    {
        r.Register(new PaladinSealOfTruth());
    }
}
