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

#include <algorithm>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinSealOfJustice.cpp
 * @brief The scenario of Seal of Justice (2018): the strike (20170) it casts at every qualifying hit, its damage at the
 * two staged weapons and two attack powers, and its snare.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2018 casts or reaches beyond the base prints (the seals, the auras and
        /// what they trigger): Crusader Strike (35395), Hammer of Wrath (24275) and Judgement (54158), as prints.py
        /// writes them from the client data.
        std::vector<SpellPrint> const& SealOfJusticePrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 35395: 72 fields, fnv 0a1bc219
{ 35395, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 135 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 30 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 9 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 24275: 26 fields, fnv 3bacb3fd
{ 24275, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 350 }, { "eff0.EffectBonusCoefficient", 1039113650 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 37 }, { "eff0.EffectRealPointsPerLevel", 1075419546 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54158: 26 fields, fnv 78e37b50
{ 54158, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048576000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2018 `paladin-seal-of-justice`: a level 85 human paladin with no talents, taught Crusader Strike and
         * Hammer of Wrath, a two-hander (3.6 s) in his hands and Seal of Justice on him (entered at step 0), and a
         * Camel three yards ahead whose maximum health is raised to 3,000,000 in every act (as Executioner's scenario
         * stages its target), so that no hit of the scenario, Hammer of Wrath's included, kills it. Nine steps 2.5 s
         * apart, each acting at its start, every roll of the attack and of the strike made a plain hit (ArmSealRolls),
         * his attack power written to the field before each swing and read back (the strike reads it as the seal's
         * text does: $MWS*(0.005*$AP+0.01*$SPH)):
         *  - 1: ten white swings at attack power A (the strikes counted, the first one's amount and the Camel's snare
         *    holder read); 2: Crusader Strike; 3: Hammer of Wrath (the Camel's health set to a tenth of its raised
         *    maximum, 300,000, and its under-20-percent state set by call, in the act of the cast); 4: Judgement
         *    (54158, cast at the Camel by call): each one strike (the Camel's health put back to its maximum first);
         *  - 5: one white swing at attack power B (the two-hander again);
         *  - 6: the one-hander (2.6 s) and a shield equipped, one white swing at A; 7: one white swing at B;
         *  - 8: nothing (the read of step 7).
         * Each swing's strike is read from its damage log (20170: the amount before the Camel's taken bonus, which a
         * Camel of no armor class and no Holy resistance leaves whole) against the number the text gives from the
         * staged weapon speed (the unhasted base, noted), his attack power and Holy spell power at the act.
         *
         * `sealOfJustice`: `procs=<strikes of the swings>/<swings>+<strikes of the attacks>/<attacks>,dmg3.6=<at A>/<at
         * B>,dmg2.6=<at A>/<at B>,snare=<ms>`: each strike count stands beside the number of hits that should have
         * struck, so that a missed proc cannot read like a full count. OK at
         * `procs=10/10+3/3,dmg3.6=<..>/<..>,dmg2.6=<..>/<..>,snare=5000` (one line): a strike at every swing and every
         * one of the three attacks (one each), each worth the text's number, and the snare 5 s. At the W1a master the
         * seal strikes at the same hits (its proc row has no per-minute rate) for about 1 damage (BUG: the amounts).
         */
        class PaladinSealOfJustice : public PaladinSealScenario
        {
        public:
            PaladinSealOfJustice() : PaladinSealScenario("paladin-seal-of-justice", 2018, "sealOfJustice") {}

        protected:
            /// Crusader Strike and Hammer of Wrath: his stage teaches them.
            std::vector<uint32> KitSpells() const override { return { kCrusaderStrike, kHammerOfWrath }; }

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

            std::vector<SpellPrint> Prints() const override { return SealOfJusticePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    // every roll of the act (the swing's, the cast's, the seal's own spells') was made by its read,
                    // 300 ms after it: what is left armed is dropped
                    DropForced();
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == kSetupStep)
                {
                    SealsOff(*p);
                    reads["seal"] = EnterSeal(*p, kSealOfJustice) ? 1 : 0;
                    HoldWeaponDamage(*p);
                    return;
                }
                if (k == kOneHandStep)
                {
                    m_oneHand = GiveOneHandAndShield(*p);
                }
                // a maximum no hit of the scenario empties (Hammer of Wrath's hit alone is larger than a tenth of the
                // Camel's own), then its health full and the under-20-percent state off
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(camel->GetMaxHealth());
                camel->Auras().ModifyAuraState(AURA_STATE_HEALTHLESS_20_PERCENT, false);
                HoldWeaponDamage(*p);
                reads["cast"] = 1;
                switch (k)
                {
                    case kSwingsStep:
                        SetAttackPower(*p, kAttackPowerA, reads);
                        for (uint32 swing = 0; swing < kSwings; ++swing)
                        {
                            WhiteHit(*p, *camel);
                        }
                        reads["snare"] = SnareOf(*p, *camel);
                        break;
                    case kStrikeStep:
                        SetAttackPower(*p, kAttackPowerA, reads);
                        CastKit(*p, *camel, k, kCrusaderStrike, reads);
                        break;
                    case kHammerStep:
                        SetAttackPower(*p, kAttackPowerA, reads);
                        // under 20 percent of the raised maximum, the state set by call in the act of the cast
                        camel->SetHealth(camel->GetMaxHealth() / 10);
                        camel->Auras().ModifyAuraState(AURA_STATE_HEALTHLESS_20_PERCENT, true);
                        CastKit(*p, *camel, k, kHammerOfWrath, reads);
                        break;
                    case kJudgementStep:
                        SetAttackPower(*p, kAttackPowerA, reads);
                        ArmSealRolls(*p);
                        p->CastSpell(camel, kJudgementHit, true);
                        break;
                    case kSecondPowerStep:
                    case kOneHandSecondStep:
                        SetAttackPower(*p, kAttackPowerB, reads);
                        WhiteHit(*p, *camel);
                        break;
                    case kOneHandStep:
                        SetAttackPower(*p, kAttackPowerA, reads);
                        WhiteHit(*p, *camel);
                        break;
                    default:
                        break;
                }
                m_rec.Note("step " + U(k) + ": weapon speed " + U(uint32(reads["speedMs"])) + " ms, attack power " +
                           U(uint32(reads["ap"])) + ", Holy spell power " + U(uint32(reads["sp"])));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || !m_oneHand || Kept(st, kSetupStep, "seal") != 1)
                {
                    return "INVALID(his gear or Seal of Justice did not hold; the notes name which)";
                }
                int64 const powerA = Kept(st, kSwingsStep, "ap");
                int64 const powerB = Kept(st, kSecondPowerStep, "ap");
                if (powerA == powerB || powerA <= 0 || powerB <= 0)
                {
                    return "INVALID(the two attack powers did not differ or did not hold: " + std::to_string(powerA) +
                           " and " + std::to_string(powerB) + ")";
                }
                bool cast = true;
                for (uint32 k = kStrikeStep; k <= kHammerStep; ++k)
                {
                    cast = cast && Kept(st, k, "cast") != 0;
                }
                if (!cast)
                {
                    return "INVALID(the spellbook refused an attack of his; the notes name it)";
                }

                size_t const swings = HitAmounts(kSwingsStep, kStrikeSpell).size();
                size_t const attacks = HitAmounts(kStrikeStep, kStrikeSpell).size() +
                                       HitAmounts(kHammerStep, kStrikeSpell).size() +
                                       HitAmounts(kJudgementStep, kStrikeSpell).size();
                // the strikes counted against the hits that should have struck: ten swings and the three attacks
                bool strikes = swings == kSwings && attacks == kAttackHits &&
                               HitAmounts(kStrikeStep, kStrikeSpell).size() == 1 &&
                               HitAmounts(kHammerStep, kStrikeSpell).size() == 1 &&
                               HitAmounts(kJudgementStep, kStrikeSpell).size() == 1;
                // each strike's amount: every one of the ten swings', and the one of each other step
                bool amounts = true;
                std::string seen[4];
                uint32 const dmgSteps[4] = { kSwingsStep, kSecondPowerStep, kOneHandStep, kOneHandSecondStep };
                for (uint32 i = 0; i < 4; ++i)
                {
                    std::vector<std::string> const logs = HitAmounts(dmgSteps[i], kStrikeSpell);
                    int64 const want = Wanted(st, dmgSteps[i]);
                    seen[i] = logs.empty() ? std::string("none") : logs[0];
                    for (std::string const& log : logs)
                    {
                        amounts = amounts && log == std::to_string(want);
                    }
                    amounts = amounts && !logs.empty();
                }
                int64 const snare = Kept(st, kSwingsStep, "snare");
                std::string const value = "procs=" + U(uint32(swings)) + "/" + U(kSwings) + "+" + U(uint32(attacks)) +
                                          "/" + U(kAttackHits) + ",dmg3.6=" + seen[0] + "/" + seen[1] +
                                          ",dmg2.6=" + seen[2] + "/" + seen[3] + ",snare=" + std::to_string(snare);
                bool const ok = strikes && amounts && snare == 5000;
                std::string const detail =
                    "the seal strikes at every swing and at each of Crusader Strike, Hammer of Wrath and Judgement, "
                    "once each; the strike is the weapon's speed times 0.005 of his attack power plus 0.01 of his Holy "
                    "spell power (the number each step's text gives: " + Wants(st) + "); its snare lasts 5000 ms";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// His attack power written to its field as `power` and read back whole: the field the seal reads, his
            /// multiplier and bonus taken off, so the total is the number; the reads of the step: the power, his Holy
            /// spell power and the weapon's unhasted speed in milliseconds.
            static void SetAttackPower(Player& p, int32 power, std::map<std::string, int64>& reads)
            {
                p.SetInt32Value(UNIT_FIELD_ATTACK_POWER, power);
                p.SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
                p.SetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER, 0.0f);
                reads["ap"] = int64(p.GetTotalAttackPowerValue(BASE_ATTACK));
                reads["sp"] = int64(std::max(p.Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_HOLY), 0));
                reads["speedMs"] = int64(p.GetAttackTime(BASE_ATTACK));
            }

            /// The Camel's holder of the strike's snare: its whole duration; -1 when it holds none.
            static int64 SnareOf(Player const& p, Creature const& camel)
            {
                SpellAuraHolder const* holder = camel.Auras().GetSpellAuraHolder(kStrikeSpell, p.GetObjectGuid());
                return holder ? int64(holder->GetAuraMaxDuration()) : -1;
            }

            /// The strike's damage the text gives at step `k`: the weapon's speed in seconds times 0.005 of the attack
            /// power plus 0.01 of the Holy spell power, whole (the shares of 20164's text, reckoned in float).
            static int64 TextDamage(int64 speedMs, int64 attackPower, int64 spellPower)
            {
                float const speed = float(speedMs) / 1000.0f;
                return int64(speed * (kAttackPowerShare * float(attackPower) + kSpellPowerShare * float(spellPower)));
            }

            static int64 Wanted(St const& st, uint32 k)
            {
                return TextDamage(Kept(st, k, "speedMs"), Kept(st, k, "ap"), Kept(st, k, "sp"));
            }

            /// The numbers the text gives at the four damage steps, for the detail.
            static std::string Wants(St const& st)
            {
                std::string text;
                for (uint32 k : { kSwingsStep, kSecondPowerStep, kOneHandStep, kOneHandSecondStep })
                {
                    text += (text.empty() ? "" : "/") + std::to_string(Wanted(st, k));
                }
                return text;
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
            static constexpr uint32 kHammerOfWrath = 24275;
            /// Judgement's hit: the spell the seals of Justice and Insight judge with.
            static constexpr uint32 kJudgementHit = 54158;
            /// 20164's text: $MWS*(0.005*$AP+0.01*$SPH).
            static constexpr float kAttackPowerShare = 0.005f;
            static constexpr float kSpellPowerShare = 0.01f;
            /// Seal of Justice's strike: the damage and the snare.
            static constexpr uint32 kStrikeSpell = 20170;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSwings = 10;
            /// The attacks after the swings that strike once each: Crusader Strike, Hammer of Wrath, Judgement's hit.
            static constexpr uint32 kAttackHits = 3;
            /// The Camel's maximum health (Executioner's scenario stages its target at the same number).
            static constexpr uint32 kCamelHealth = 3000000;
            static constexpr int32 kAttackPowerA = 10040;
            static constexpr int32 kAttackPowerB = 7777;
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kSwingsStep = 1;
            static constexpr uint32 kStrikeStep = 2;
            static constexpr uint32 kHammerStep = 3;
            static constexpr uint32 kJudgementStep = 4;
            static constexpr uint32 kSecondPowerStep = 5;
            static constexpr uint32 kOneHandStep = 6;
            static constexpr uint32 kOneHandSecondStep = 7;
            static constexpr size_t kSteps = 9;

            bool m_hands = false;
            bool m_oneHand = false;
        };
    }

    void RegisterPaladinSealOfJusticeScenarios(Runner& r)
    {
        r.Register(new PaladinSealOfJustice());
    }
}
