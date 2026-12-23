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
#include "Opcodes.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/PlayerRegistry.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinSelflessHealer.cpp
 * @brief The scenario of Selfless Healer (2090): a Word of Glory on another heals more, added to the spell modifiers
 * of the spell and not multiplied by them, and gives the paladin a damage buff; one on himself gives neither.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2090 casts or puts on him beyond the base prints (the seals, the auras and
        /// what they trigger): Word of Glory (85673), both ranks of Selfless Healer (85803, 85804) and its buff
        /// (90811), Glyph of Word of Glory (54936), Glyph of the Long Word (93466) and the crit aura (23434), as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& SelflessHealerPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 85673: 49 fields, fnv f03171dd
{ 85673, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1045824537 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1024363122 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 85803: 72 fields, fnv 7bd2cba5
{ 85803, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 90811 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -5000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.EffectSpellClassMask.Flags2", 16384 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 85804: 72 fields, fnv f636f089
{ 85804, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 90811 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -10000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.EffectSpellClassMask.Flags2", 16384 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 90811: 26 fields, fnv 77705199
{ 90811, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54936: 26 fields, fnv a8d175f9
{ 54936, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 93466: 49 fields, fnv 5b82b610
{ 93466, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 23434: 26 fields, fnv 6bb46cc2
{ 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The scaled base of effect `eff` of `spellId` for a caster of `level`, as UnitCombat::CalculateSpellDamage
        /// reckons it: the class table's value with the cast-time and the nerf factors, times the effect's coefficient
        /// (a heal effect keeps the integer part), and the half range of its roll (the base runs from `mid - half` to
        /// `mid + half`).
        struct ScaledBase
        {
            bool ok = false;
            int32 mid = 0;
            int32 half = 0;
            float coefficient = 0.0f;       ///< the effect's spell power coefficient
        };

        ScaledBase ScaledBaseOf(uint32 spellId, SpellEffectIndex eff, uint32 level)
        {
            ScaledBase out;
            SpellEntry const* spell = sSpellStore.LookupEntry(spellId);
            SpellScalingEntry const* scaling = spell ? spell->GetSpellScaling() : NULL;
            SpellEffectEntry const* effect = spell ? spell->GetSpellEffect(eff) : NULL;
            if (!scaling || !effect || !scaling->IsScalableEffect(eff))
            {
                return out;
            }
            uint32 const classRow = int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : uint32(scaling->Class - 1);
            GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(classRow * GT_MAX_LEVEL + level - 1);
            if (!gt)
            {
                return out;
            }
            float scale = gt->value;
            if (uint32(scaling->CastTimeMax) > 0 && uint32(scaling->CastTimeMaxLevel) > level)
            {
                scale *= float(scaling->CastTimeMin + float(level - 1) * (scaling->CastTimeMax - scaling->CastTimeMin) /
                               (scaling->CastTimeMaxLevel - 1)) / float(scaling->CastTimeMax);
            }
            if (uint32(scaling->NerfMaxLevel) > level)
            {
                scale *= (1.0f - scaling->NerfFactor) * (level - 1) / (scaling->NerfMaxLevel - 1) + scaling->NerfFactor;
            }
            out.mid = int32(scaling->Coefficient[eff] * scale);
            out.half = int32(scaling->Coefficient[eff] * scale * scaling->Variance[eff]) / 2;
            out.coefficient = effect->EffectBonusCoefficient;
            out.ok = true;
            return out;
        }

        /// `hundredths` as a decimal with two places (`1.10`).
        std::string HundredthsText(int64 hundredths)
        {
            char text[32];
            std::snprintf(text, sizeof(text), "%lld.%02lld", static_cast<long long>(hundredths / 100),
                          static_cast<long long>(std::llabs(hundredths) % 100));
            return text;
        }

        /**
         * S2090 `paladin-selfless-healer`: a level 85 human paladin with no talents and no gear, taught Word of Glory
         * (85673), his spell crit taken to none (the crit aura 23434 at -100), Glyph of Word of Glory (54936, +10
         * percent of the heal: put on him by call) and Selfless Healer's second rank (85804, a tier 4 talent: its
         * holder put on him by call from the second step on, with him as its caster, and not taught), a friend (a
         * level 85 mage in his group) and the Camel three yards ahead. Four steps, each acting at its start with his
         * mana full, Word of Glory's cooldowns off, his Holy Power at 3, his attack power at 2000, the friend (the
         * paladin himself in step 2) at half his health and the cast made as the cast handler makes it
         * (CastAsHandler):
         *  - 0 (2.5 s): no talent, at the friend: the heal of Word of Glory with the glyph, 1.10 of its base;
         *  - 1 (2.5 s): the second rank, at the friend: 1.10 + 0.50 of the base, which the talent adds to the glyph's
         *    percent (1.65 would be the two multiplied); Selfless (90811) on him at 4 percent for each of the 3 charges
         *    spent, 12, and his damage done 12 percent more;
         *  - 2 (2.5 s): the second rank, at himself: 1.10 of the base, and no buff;
         *  - 3 (8 s): the second rank at the friend with Glyph of the Long Word (93466, -50 percent on the direct heal)
         *    besides, put on him by call: the sum of the glyphs' percents is 60 (100 + 10 - 50), so the heal is 0.60 +
         *    0.50 = 1.10 of the base, where multiplying the talent by the glyphs' 0.60 would give 0.90.
         * The base of a heal is `(mid + 0.198 x attack power + his spell power share) x 3 charges` times his
         * healing-done percents (85673's text, "per charge of Holy Power": the terms 2040 reads: the scaled value of
         * effect 0 at level 85 with the roll its variance gives, `mid - half` to `mid + half`, and the effect's
         * coefficient of his healing power); the direct heal is judged within the roll and a slack of 1.5 percent and 4
         * points of the base times the factor the spell modifiers and the talent give it.
         *
         * `selflessHealer`: `heal=<factor of each of the four heals>,buff=<amount>/<damage done>,self=<none or the
         * amount>` (one line). A factor is the expected one in hundredths (`1.10`) when its heal is within the band of
         * that factor; else the one the spell modifiers alone give (the same heal with no talent) when it is within
         * the band of that; else the factor the heal reads (its amount over the base). OK at
         * `heal=1.10/1.60/1.10/1.10,buff=12/1.12,self=none`. At the W3 master (world 22.16.048: a heal on another has
         * no talent part and no buff of its percent) the rank's holder and the glyphs' sum are on him and the heal
         * ignores the talent: step 1 heals as step 0 does, within the band of 1.10, and step 3 within the band of 0.60,
         * and the talent's own dummy proc, whose second effect names Selfless (90811) as its trigger in the client
         * data, casts the buff with the base points of its data, 0, at each positive spell he casts, a friend or
         * himself: a holder of amount 0 stands after step 1 and after step 2. The line reads
         * `heal=1.10/1.10/1.10/0.60,buff=0/1.00,self=0` (BUG), the same on every run: the roll of the heal moves the
         * amount inside its band and never the text. At the head that proc is refused (a check-proc row on both
         * ranks), so the only cast of the buff is the cast's own at 12 and himself holds none. INVALID when a cast was
         * refused, a heal is not one log of the cast's own, or the friend was not staged.
         */
        class PaladinSelflessHealer : public PaladinProofScenario
        {
        public:
            PaladinSelflessHealer() : PaladinProofScenario("paladin-selfless-healer", 2090, "selflessHealer") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kWordOfGlory }; }

            /// His heals and their ticks are declared.
            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                m_rec.Note(std::string("his spell crit taken to none by the crit aura: ") +
                           (p.Auras().HasAura(kCritAura) ? "held" : "not held"));
                m_friend = ObjectGuid();
                if (Player* mate = FriendCaster(CLASS_MAGE, kFriendLevel))
                {
                    m_friend = mate->GetObjectGuid();
                }
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(k == kLongWordStep ? kLongMs : kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return SelflessHealerPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    if (k == kSteps - 1 && p)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                Player* mate = m_friend ? sPlayerRegistry.Find(m_friend) : NULL;
                if (!p || !camel || !mate)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                bool const talent = k >= kFirstTalentStep;
                bool const atSelf = k == kSelfStep;
                Unit* healed = atSelf ? static_cast<Unit*>(p) : static_cast<Unit*>(mate);

                for (uint32 aura : { kRankTwo, kBuff, kGlyphOfWordOfGlory, kLongWord })
                {
                    p->Auras().RemoveAurasDueToSpell(aura);
                }
                mate->Auras().RemoveAurasDueToSpell(kWordOfGlory);
                p->Auras().RemoveAurasDueToSpell(kWordOfGlory);
                PutAura(p, kGlyphOfWordOfGlory, p);
                if (talent)
                {
                    PutAura(p, kRankTwo, p);
                }
                if (k == kLongWordStep)
                {
                    PutAura(p, kLongWord, p);
                }
                reads["talent"] = Holds(p, kRankTwo);
                reads["percent"] = talent && !atSelf ? int64(FirstAmount(*p, kRankTwo)) : 0;
                ReadyAgain(*p, kWordOfGlory);
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                healed->SetHealth(healed->GetMaxHealth() / 2);
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER, kAttackPower);
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
                reads["ap"] = int64(p->GetTotalAttackPowerValue(BASE_ATTACK));
                reads["before"] = int64(SetHolyPower(*p, kCharges));
                reads["damageBefore"] = HolyDoneHundredths(*p);
                KeepTerms(*p, reads);
                reads["cast"] = int64(CastAsHandler(p, kWordOfGlory, healed, uint8(k + 1)));
                reads["after"] = int64(HolyPower(*p));
                reads["buff"] = Holds(p, kBuff);
                reads["buffAmount"] = int64(FirstAmount(*p, kBuff));
                reads["damageAfter"] = HolyDoneHundredths(*p);
                m_rec.Note("step " + U(k) + ": Word of Glory at " + (atSelf ? "himself" : "his friend") +
                           " with Holy Power " + std::to_string(reads["before"]) + ", attack power " +
                           std::to_string(reads["ap"]) + ", " +
                           (talent ? "Selfless Healer's second rank" : "no talent") +
                           (k == kLongWordStep ? ", Glyph of the Long Word" : "") + ": cast " +
                           std::to_string(reads["cast"]) + ", the bar " + std::to_string(reads["after"]) +
                           " after it, the buff " + (reads["buff"] ? "on him" : "not on him"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_friend)
                {
                    return "INVALID(his friend was not staged)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "cast") != int64(kWordOfGlory) || Kept(st, k, "term") != 1 ||
                        Kept(st, k, "before") != int64(kCharges))
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook, the data did not "
                               "hold the scaled value of effect 0, or his Holy Power was not staged)";
                    }
                    if (CastFailedResult(k, kWordOfGlory) != -1)
                    {
                        return "INVALID(the cast of step " + U(k) + " was refused)";
                    }
                }
                std::vector<Heal> const logs = HealLogs(st.player.GetRawValue());
                std::string factors;
                std::string detail;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    std::vector<int64> const direct = DirectOf(logs, k);
                    if (direct.size() != 1)
                    {
                        return "INVALID(step " + U(k) + ": " + U(uint32(direct.size())) + " direct heals of the cast, "
                               "one wanted)";
                    }
                    // the factor the spell modifiers and the talent give the heal: the modifiers' percent plus the
                    // talent's, at a friend alone
                    int64 const wantedHundredths = Kept(st, k, "mod") + Kept(st, k, "percent");
                    int64 const one = BaseOfOne(st, k);
                    bool const inBand = InBand(st, k, direct[0], wantedHundredths);
                    // the heal of a tree with no talent part is the modifiers' factor alone: it reads as that, not as
                    // the digits of its roll
                    int64 const modifiersHundredths = Kept(st, k, "mod");
                    bool const asNoTalent = !inBand && InBand(st, k, direct[0], modifiersHundredths);
                    int64 const seen = one > 0 ? (direct[0] * 100 + one / 2) / one : 0;
                    factors += (k ? "/" : "") +
                               HundredthsText(inBand ? wantedHundredths : (asNoTalent ? modifiersHundredths : seen));
                    detail += "step " + U(k) + ": the heal " + std::to_string(direct[0]) + " of a base of " +
                              std::to_string(one) + " (" + HundredthsText(wantedHundredths) + " wanted); ";
                }
                bool const buffed = Kept(st, kTalentStep, "buff") == 1;
                std::string const buff = buffed ? std::to_string(Kept(st, kTalentStep, "buffAmount")) + "/" +
                                                  HundredthsText(Kept(st, kTalentStep, "damageAfter"))
                                                : std::string("none");
                std::string const self = Kept(st, kSelfStep, "buff") == 1
                                             ? std::to_string(Kept(st, kSelfStep, "buffAmount")) : std::string("none");
                std::string const value = "heal=" + factors + ",buff=" + buff + ",self=" + self;
                bool const ok = value == kWanted;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Word of Glory at another is worth the talent's 50 percent more of its base, added to the "
                       "glyphs' percents (1.10 and 0.60 under Glyph of the Long Word) and not multiplied by them, and "
                       "gives 4 percent damage done for each of the 3 charges spent; at himself it gives neither; " +
                       detail + "the buff's holder on him at step " + U(kTalentStep) + ": " + Word(buffed) + ")";
            }

        private:
            static constexpr uint32 kWordOfGlory = 85673;
            static constexpr uint32 kRankTwo = 85804;
            static constexpr uint32 kBuff = 90811;
            static constexpr uint32 kGlyphOfWordOfGlory = 54936;
            static constexpr uint32 kLongWord = 93466;
            static constexpr uint32 kFriendLevel = 85;
            /// The charges of Holy Power each cast spends, and the attack power staged for the heals.
            static constexpr uint32 kCharges = 3;
            static constexpr int32 kAttackPower = 2000;
            /// 85673's text: "0.198*AP" for each charge.
            static constexpr float kAttackPowerShare = 0.198f;
            static constexpr uint32 kStepMs = 2500;
            /// The last step waits for the three ticks of the heal over time the Long Word glyph brings.
            static constexpr uint32 kLongMs = 8000;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kFirstTalentStep = 1;
            static constexpr uint32 kTalentStep = 1;
            static constexpr uint32 kSelfStep = 2;
            static constexpr uint32 kLongWordStep = 3;

            /// The value the line reads at the head.
            static constexpr char const* kWanted = "heal=1.10/1.60/1.10/1.10,buff=12/1.12,self=none";

            ObjectGuid m_friend;

            /// One heal log of his: the 0-based step whose windows hold it, whether it was a tick, the heal and
            /// whether it crit.
            struct Heal
            {
                uint32 step = 0;
                bool tick = false;
                int64 amount = 0;
                bool crit = false;
            };

            /// His damage done multiplier of the Holy school in hundredths, from his damage-done percent auras whose
            /// school mask holds it (the buff's all schools).
            static int64 HolyDoneHundredths(Player& p)
            {
                float done = 1.0f;
                UnitAuras::AuraList const& percents = p.Auras().GetAurasByType(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE);
                for (UnitAuras::AuraList::const_iterator i = percents.begin(); i != percents.end(); ++i)
                {
                    if ((*i)->GetModifier()->m_miscvalue & SPELL_SCHOOL_MASK_HOLY)
                    {
                        done *= (100.0f + float((*i)->GetModifier()->m_amount)) / 100.0f;
                    }
                }
                return int64(std::lround(done * 100.0f));
            }

            /// What the act reads of the terms of the heal, kept in `reads`: the scaled base of effect 0 (mid and
            /// half), his healing power and its share, his healing-done percents (thousandths) and the percent the
            /// spell modifiers of 85673 make of 100 (the glyphs', before the talent). `term` is 1 when the data held
            /// the scaled value.
            void KeepTerms(Player& p, std::map<std::string, int64>& reads)
            {
                ScaledBase const direct = ScaledBaseOf(kWordOfGlory, EFFECT_INDEX_0, p.getLevel());
                reads["term"] = direct.ok ? 1 : 0;
                int32 const power = std::max(p.Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_HOLY), 0);
                float done = 1.0f;
                UnitAuras::AuraList const& percents = p.Auras().GetAurasByType(SPELL_AURA_MOD_HEALING_DONE_PERCENT);
                for (UnitAuras::AuraList::const_iterator i = percents.begin(); i != percents.end(); ++i)
                {
                    done *= (100.0f + float((*i)->GetModifier()->m_amount)) / 100.0f;
                }
                float modified = 100.0f;
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(kWordOfGlory, SPELLMOD_DAMAGE, modified);
                }
                reads["mid"] = direct.mid;
                reads["half"] = direct.half;
                reads["power"] = power;
                reads["share"] = int64(int32(float(power) * direct.coefficient));
                reads["done"] = int64(std::lround(done * 1000.0f));
                reads["mod"] = int64(std::lround(modified));
                m_rec.Note("his healing power " + std::to_string(power) + ", the scaled base " +
                           std::to_string(direct.mid) + " with a roll of " + std::to_string(direct.half) +
                           " either way, his done percents " + std::to_string(reads["done"]) + " thousandths, the "
                           "modifiers' " + std::to_string(reads["mod"]) + " percent");
            }

            /// The base of the heal of step k: `(mid + 0.198 x attack power + the spell power share) x the charges`
            /// times the done percents, which the spell modifiers' percent and the talent's multiply.
            static int64 BaseOfOne(St const& st, uint32 k)
            {
                int64 const apShare = int64(int32(float(Kept(st, k, "ap")) * kAttackPowerShare));
                double const one = double((Kept(st, k, "mid") + apShare + Kept(st, k, "share")) * int64(kCharges));
                return int64(std::llround(one * double(Kept(st, k, "done")) / 1000.0));
            }

            /// Whether `amount`, the heal of step k, lies in the band of `hundredths` percent of the base: the roll of
            /// the effect either way, a slack of 1.5 percent and 4 points.
            static bool InBand(St const& st, uint32 k, int64 amount, int64 hundredths)
            {
                double const factor = double(Kept(st, k, "done")) / 1000.0 * double(hundredths) / 100.0;
                int64 const apShare = int64(int32(float(Kept(st, k, "ap")) * kAttackPowerShare));
                double const centre = double((Kept(st, k, "mid") + apShare + Kept(st, k, "share")) * int64(kCharges)) *
                                      factor;
                double const reach = double(Kept(st, k, "half") * int64(kCharges)) * factor + 0.015 * centre + 4.0;
                return std::fabs(double(amount) - centre) <= reach;
            }

            /// The amounts of the direct heals (not ticks, not crits) of step k, in order.
            static std::vector<int64> DirectOf(std::vector<Heal> const& logs, uint32 k)
            {
                std::vector<int64> out;
                for (Heal const& heal : logs)
                {
                    if (heal.step == k && !heal.tick && !heal.crit)
                    {
                        out.push_back(heal.amount);
                    }
                }
                return out;
            }

            /// Every heal log and heal tick of 85673 whose caster is `self`, in the steps' windows, in order: the heal
            /// with what a shield took, before the overheal.
            std::vector<Heal> HealLogs(uint64 self) const
            {
                std::vector<Heal> out;
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    unsigned int number = 0;
                    if (packets[i].payload.empty() || sscanf(packets[i].window.c_str(), "step%u", &number) != 1 ||
                        number == 0)
                    {
                        continue;
                    }
                    Trace::SpellHealLog log;
                    Trace::PeriodicAuraLog periodic;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) &&
                        log.spell == kWordOfGlory && log.caster == self)
                    {
                        Heal heal;
                        heal.step = number - 1;
                        heal.amount = int64(log.heal) + int64(log.absorb);
                        heal.crit = log.critical != 0;
                        out.push_back(heal);
                    }
                    else if (packets[i].opcode == SMSG_PERIODICAURALOG &&
                             Trace::ReadPeriodicAuraLog(&packets[i].payload[0], packets[i].payload.size(), periodic) &&
                             periodic.spell == kWordOfGlory && periodic.caster == self)
                    {
                        for (Trace::PeriodicAuraLogEntry const& entry : periodic.entries)
                        {
                            if (entry.aura == SPELL_AURA_PERIODIC_HEAL)
                            {
                                Heal heal;
                                heal.step = number - 1;
                                heal.tick = true;
                                heal.amount = int64(entry.amount) + int64(entry.absorb);
                                heal.crit = entry.critical != 0;
                                out.push_back(heal);
                            }
                        }
                    }
                }
                return out;
            }
        };
    }

    void RegisterPaladinSelflessHealerScenarios(Runner& r)
    {
        r.Register(new PaladinSelflessHealer());
    }
}
