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
 * @file ScenariosPaladinWordOfGlory.cpp
 * @brief The scenario of Word of Glory (2040): the heal for each Holy Power spent, the attack power share each charge
 * adds, and the heal over time that only Glyph of the Long Word brings.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2040 casts or puts on him beyond the base prints (the seals, the auras and
        /// what they trigger): Word of Glory (85673), Glyph of the Long Word (93466), Divine Purpose (90174) and the
        /// crit aura (23434), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& WordOfGloryPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 85673: 49 fields, fnv f03171dd
{ 85673, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 49 }, { "eff0.EffectBonusCoefficient", 1045824537 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1024363122 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 93466: 49 fields, fnv 5b82b610
{ 93466, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 16384 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 90174: 26 fields, fnv f71915b3
{ 90174, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 562949953421312 }, { "eff0.EffectSpellClassMask.Flags2", 2154496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 23434: 26 fields, fnv 6bb46cc2
{ 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// The scaled base of effect `eff` of `spellId` for a caster of `level`, as UnitCombat::CalculateSpellDamage
        /// reckons it: the class table's value with the cast-time and the nerf factors, times the effect's coefficient
        /// (a heal effect keeps the integer part), and the half range of its roll (the base runs from `mid - half` to
        /// `mid + half`); `exact` is the scaled value before the integer part is taken.
        struct ScaledBase
        {
            bool ok = false;
            int32 mid = 0;
            int32 half = 0;
            float exact = 0.0f;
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
            out.exact = scaling->Coefficient[eff] * scale;
            out.mid = int32(out.exact);
            out.half = int32(scaling->Coefficient[eff] * scale * scaling->Variance[eff]) / 2;
            out.coefficient = effect->EffectBonusCoefficient;
            out.ok = true;
            return out;
        }

        /**
         * S2040 `paladin-word-of-glory`: a level 85 human paladin with no talents and no gear, taught Word of Glory
         * (85673), his spell crit taken to none (the crit aura 23434 at -100), a friend (a level 85 mage in his group)
         * and the Camel three yards ahead. Eleven steps, each acting at its start with his mana full, Word of Glory's
         * cooldown, its category's and the global cooldown off, the friend at half his health (heals are judged before
         * the overheal) and the cast made as the cast handler makes it (CastAsHandler):
         *  - steps 0 to 3: his attack power set to 2000, his Holy Power to 1, 2 and 3, and then to 1 under Divine
         *    Purpose (90174 put on him by call: the cast counts the bar's 3 and spends none);
         *  - steps 4 to 7: the same four casts at an attack power of 8000;
         *  - steps 8 and 9: spell power of 6000 put on him by call for the cast (and taken off after it), his attack
         *    power 2000, his Holy Power 1 and then 3: the heal of three charges against three times the heal of one;
         *  - step 10: Glyph of the Long Word (93466) put on him by call, his attack power 2000, his Holy Power 3, no
         *    spell power: the direct heal and, over the next 6 s, the heal over time (the step lasts 8 s).
         * The heal of one cast is `(base + 0.198 x attack power + his spell power share) x the Holy Power spent`
         * (85673's text, "per charge of Holy Power", the cast's own spend; the share is the effect's coefficient 0.209
         * of his healing power, 0 but in steps 8 and 9), times his healing-done percents once and the percent the spell
         * modifiers of 85673 make of 100 (the glyph's -50 on the direct heal); `base` is the scaled value of effect 0
         * at level 85 (the class table's value times the coefficient 2.072) with the roll the effect's variance 0.108
         * gives it (`mid - half` to `mid + half`), read in the act from the client data. A heal is judged within that
         * band and a slack of 1.5 percent and 4 points for the float rounding. The heal over time (effect 1) is its
         * scaled value (0.346 of the table's value, no roll) plus its coefficient 0.0348 of his healing power (the
         * glyph step stages no spell power, but his base healing power stands: 96 on the box), times his
         * healing-done percents, times the Holy Power spent each 2 s for 6 s, and stands only with the glyph.
         *
         * `wordOfGlory`: `wog=<charges at 2000>/.../...,apShare=<yes|no>,spShare=<yes|no>,hot=<held after the eight
         * casts without the glyph>,glyph=<direct heal as wanted yes|no>/<ticks>`, where each charge count is the number
         * of charges the cast's heal is (its heal over one charge's mid value with the attack power and the spell power
         * share, rounded) and `spShare` is whether the heal of three charges at 6000 spell power is three times the
         * heal of one (to the rolls' band). OK at `wog=1/2/3/3,apShare=yes,spShare=yes,hot=0,glyph=yes/3`: one charge's
         * heal for each Holy Power spent and 3 under Divine Purpose (which keeps the bar), each charge adding 0.198 of
         * the attack power (the heals at 8000 and 2000 differ by 0.198 times the 6000 difference) and the spell power
         * share, no heal over time on a cast without the glyph, and with it the direct heal at half and 3 ticks of
         * three charges' value (the holder's amount is the data's tick times three: the apply step makes one tick, and
         * the after-hit row of the hit multiplies it by the charges; step 10 stages no spell power and the done
         * percents are 1, so the apply's share and percents are 0 and 1 in it). At the W1 master the heal is one
         * charge's for every spend, takes no attack power and
         * its spell power share once, and the heal over time stands on every cast:
         * `wog=1/1/1/1,apShare=no,spShare=no,hot=8,glyph=no/3` (BUG: the master's heal over time is one charge's, so
         * the holder and the ticks of three charges read no, and its three ticks stand).
         */
        class PaladinWordOfGlory : public PaladinProofScenario
        {
        public:
            PaladinWordOfGlory() : PaladinProofScenario("paladin-word-of-glory", 2040, "wordOfGlory") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kWordOfGlory }; }

            /// His heal and its ticks are declared.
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
                    steps.push_back(Wait(k == kGlyphStep ? kLongMs : kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return WordOfGloryPrints(); }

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
                bool const glyph = k == kGlyphStep;
                bool const spellPower = k == kSpellPowerOneStep || k == kSpellPowerThreeStep;
                bool const divine = k < kPlainSteps && k % 4 == 3;
                int32 const charges = glyph || k == kSpellPowerThreeStep ? 3
                                      : (k == kSpellPowerOneStep ? 1 : (divine ? 3 : int32(k % 4) + 1));
                int32 const attackPower = k >= kPlainSteps || k < 4 ? kLowAttackPower : kHighAttackPower;

                p->Auras().RemoveAurasDueToSpell(kDivinePurpose);
                p->Auras().RemoveAurasDueToSpell(kLongWord);
                mate->Auras().RemoveAurasDueToSpell(kWordOfGlory);
                if (divine)
                {
                    PutAura(p, kDivinePurpose, p);
                }
                if (glyph)
                {
                    PutAura(p, kLongWord, p);
                }
                ReadyAgain(*p, kWordOfGlory);
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                mate->SetHealth(mate->GetMaxHealth() / 2);
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER, attackPower);
                p->SetInt32Value(UNIT_FIELD_ATTACK_POWER_MOD_POS, 0);
                reads["ap"] = int64(p->GetTotalAttackPowerValue(BASE_ATTACK));
                reads["before"] = int64(SetHolyPower(*p, divine ? 1 : uint32(charges)));
                if (spellPower)
                {
                    p->ApplySpellPowerBonus(kSpellPower, true);
                }
                KeepTerms(*p, reads);
                reads["cast"] = int64(CastAsHandler(p, kWordOfGlory, mate, uint8(k + 1)));
                if (spellPower)
                {
                    p->ApplySpellPowerBonus(kSpellPower, false);
                }
                reads["after"] = int64(HolyPower(*p));
                reads["hot"] = mate->Auras().HasAura(kWordOfGlory) ? 1 : 0;
                reads["amount"] = glyph ? FirstAmount(*mate, kWordOfGlory) : 0;
                m_rec.Note("step " + U(k) + ": Word of Glory at his friend with his Holy Power at " +
                           std::to_string(reads["before"]) + (divine ? " under Divine Purpose" : "") +
                           (glyph ? " with Glyph of the Long Word" : "") + ", attack power " +
                           std::to_string(reads["ap"]) + ": cast " + std::to_string(reads["cast"]) + ", the bar " +
                           std::to_string(reads["after"]) + " after it");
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
                    if (Kept(st, k, "cast") != int64(kWordOfGlory) || Kept(st, k, "term") != 1)
                    {
                        return "INVALID(step " + U(k) + ": the cast was refused by the spellbook, or the data did "
                               "not hold the scaled value of effect 0)";
                    }
                }
                std::vector<Heal> const logs = HealLogs(st.player.GetRawValue());

                // the eight casts without the glyph: each one direct heal, in its band, its charge count, no holder
                std::vector<int64> counts;
                bool bands = true;
                bool single = true;
                int64 held = 0;
                int64 amounts[kPlainSteps] = {};
                std::string amountText;
                for (uint32 k = 0; k < kPlainSteps; ++k)
                {
                    std::vector<int64> direct = DirectOf(logs, k);
                    single = single && direct.size() == 1;
                    amounts[k] = direct.empty() ? 0 : direct[0];
                    int64 const charges = k % 4 == 3 ? 3 : int64(k % 4) + 1;
                    bands = bands && direct.size() == 1 && InBand(st, k, direct[0], charges);
                    counts.push_back(direct.empty() ? 0 : ChargesOf(st, k, direct[0]));
                    held += Kept(st, k, "hot") == 1 ? 1 : 0;
                    amountText += (amountText.empty() ? "" : ",") + std::to_string(amounts[k]);
                }
                bool const dpKept = Kept(st, 3, "after") == 1 && Kept(st, 7, "after") == 1;
                bool const spent = Kept(st, 0, "after") == 0 && Kept(st, 1, "after") == 0 && Kept(st, 2, "after") == 0;

                // the attack power share: the same one-charge heal at 8000 and at 2000 differs by 0.198 x 6000
                int64 const done = Kept(st, 0, "done");
                double const factor = double(done) / 1000.0 * double(Kept(st, 0, "mod")) / 100.0;
                int64 const wantedGain = int64(double(int32(float(Kept(st, 4, "ap") - Kept(st, 0, "ap")) *
                                                            kAttackPowerShare)) * factor);
                int64 const gain = amounts[4] - amounts[0];
                int64 const gainSlack = 2 * int64(double(Kept(st, 0, "half")) * factor) + 10;
                bool const apShare = single && std::llabs(gain - wantedGain) <= gainSlack && wantedGain > gainSlack;

                // the spell power share: with 6000 spell power the heal of three charges is three times the heal of one
                // (each charge takes the share), within the rolls of the two heals
                std::vector<int64> one = DirectOf(logs, kSpellPowerOneStep);
                std::vector<int64> three = DirectOf(logs, kSpellPowerThreeStep);
                bool spShare = one.size() == 1 && three.size() == 1 && Kept(st, kSpellPowerOneStep, "share") > 0 &&
                               InBand(st, kSpellPowerOneStep, one[0], 1) &&
                               InBand(st, kSpellPowerThreeStep, three[0], 3);
                if (spShare)
                {
                    double const spFactor = double(Kept(st, kSpellPowerOneStep, "done")) / 1000.0 *
                                            double(Kept(st, kSpellPowerOneStep, "mod")) / 100.0;
                    double const reach = 6.0 * double(Kept(st, kSpellPowerOneStep, "half")) * spFactor +
                                         0.02 * double(three[0]) + 12.0;
                    spShare = std::fabs(double(three[0]) - 3.0 * double(one[0])) <= reach;
                }

                // the glyph step: the direct heal at half, the holder of three charges' ticks and three tick logs
                std::vector<int64> glyphDirect = DirectOf(logs, kGlyphStep);
                bool const glyphDirectOk = glyphDirect.size() == 1 && InBand(st, kGlyphStep, glyphDirect[0], 3);
                std::vector<int64> ticks = TicksOf(logs, kGlyphStep);
                double const wantedTick = Kept(st, kGlyphStep, "tickBase") / 1000.0;
                bool const holder = Kept(st, kGlyphStep, "hot") == 1 &&
                                    std::fabs(double(Kept(st, kGlyphStep, "amount")) - wantedTick) <= 3.5;
                // each tick is the holder's amount (the taken side of a friend with no healing-taken aura changes
                // nothing): the amount already holds the apply step's share and done percents, none staged here
                bool ticksOk = ticks.size() == 3;
                for (int64 tick : ticks)
                {
                    ticksOk = ticksOk && std::llabs(tick - Kept(st, kGlyphStep, "amount")) <= 4;
                }

                std::string const value = "wog=" + Slashed(std::vector<int64>(counts.begin(), counts.begin() + 4)) +
                                          ",apShare=" + Word(apShare) + ",spShare=" + Word(spShare) + ",hot=" +
                                          std::to_string(held) + ",glyph=" + Word(glyphDirectOk && holder) + "/" +
                                          U(uint32(ticks.size()));
                bool const ok = single && bands && spent && dpKept && apShare && spShare && held == 0 &&
                                glyphDirectOk && holder && ticksOk &&
                                counts == std::vector<int64>({ 1, 2, 3, 3, 1, 2, 3, 3 });
                std::string const detail =
                    "each cast without the glyph healed once, its amount in the band of (base + 0.198 x attack power) "
                    "for the Holy Power spent (" + std::string(bands ? "all did" : "not all did") +
                    "; the heals " + amountText + "; each cast spent the bar: " + Word(spent) + "; Divine Purpose "
                    "counted 3 and kept the bar: " + Word(dpKept) + "); the heal at 8000 attack power was " +
                    std::to_string(gain) + " above the heal at 2000 for one charge (" + std::to_string(wantedGain) +
                    " wanted, 0.198 x 6000 times the done percents); at 6000 spell power the heal of three charges "
                    "was " + (three.empty() ? std::string("none") : std::to_string(three[0])) + " and of one " +
                    (one.empty() ? std::string("none") : std::to_string(one[0])) + ": three times one within the "
                    "rolls, each charge with its spell power share: " + Word(spShare) + "; " + std::to_string(held) +
                    " of the eight left "
                    "a heal over time on the friend; with Glyph of the Long Word the direct heal is its band at half "
                    "(" + Word(glyphDirectOk) + "), the holder's amount " +
                    std::to_string(Kept(st, kGlyphStep, "amount")) +
                    " (" + std::to_string(int64(std::lround(wantedTick))) + " wanted, three charges of one tick) and "
                    + U(uint32(ticks.size())) + " tick logs (" + Word(ticksOk) + ")";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kWordOfGlory = 85673;
            static constexpr uint32 kLongWord = 93466;
            static constexpr uint32 kDivinePurpose = 90174;
            static constexpr uint32 kFriendLevel = 85;
            /// 85673's text: "0.198*AP" for each charge.
            static constexpr float kAttackPowerShare = 0.198f;
            static constexpr int32 kLowAttackPower = 2000;
            static constexpr int32 kHighAttackPower = 8000;
            static constexpr uint32 kStepMs = 2500;
            /// The glyph step waits for the three ticks, 2 s apart, of the 6 s heal over time.
            static constexpr uint32 kLongMs = 8000;
            /// The spell power put on him for steps 8 and 9, by call (Player::ApplySpellPowerBonus, as a stat of an
            /// item adds it) and taken off after the cast.
            static constexpr int32 kSpellPower = 6000;
            /// The eight casts without the glyph or spell power, then the one-charge and the three-charge cast at
            /// spell power, then the glyph step.
            static constexpr uint32 kPlainSteps = 8;
            static constexpr uint32 kSpellPowerOneStep = 8;
            static constexpr uint32 kSpellPowerThreeStep = 9;
            static constexpr uint32 kGlyphStep = 10;
            static constexpr size_t kSteps = 11;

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

            /// What the act reads of the terms of the heal, kept in `reads`: the scaled base of effect 0 (mid and
            /// half), his healing power and its share, the done percents (thousandths), the percent the spell modifiers
            /// of 85673 make of 100, and the heal over time's one tick (thousandths) with its spell power share. `term`
            /// is 1 when the data held the scaled values.
            void KeepTerms(Player& p, std::map<std::string, int64>& reads)
            {
                ScaledBase const direct = ScaledBaseOf(kWordOfGlory, EFFECT_INDEX_0, p.getLevel());
                ScaledBase const tick = ScaledBaseOf(kWordOfGlory, EFFECT_INDEX_1, kFriendLevel);
                reads["term"] = direct.ok && tick.ok ? 1 : 0;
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
                reads["tickBase"] = int64(std::lround((tick.exact + float(power) * tick.coefficient) * done * 3.0f *
                                                       1000.0f));
                m_rec.Note("his healing power " + std::to_string(power) + ", the scaled base " +
                           std::to_string(direct.mid) + " with a roll of " + std::to_string(direct.half) +
                           " either way, his done percents " + std::to_string(reads["done"]) + " thousandths, the "
                           "modifiers' " + std::to_string(reads["mod"]) + " percent");
            }

            /// Whether `amount`, the heal of step k that spent `charges`, lies in the band the terms read at that step
            /// give: `((mid +- half) + 0.198 x attack power + the spell power share) x charges`, the done percents and
            /// the modifiers' percent, with a slack of 1.5 percent and 4 points.
            static bool InBand(St const& st, uint32 k, int64 amount, int64 charges)
            {
                double const factor = double(Kept(st, k, "done")) / 1000.0 * double(Kept(st, k, "mod")) / 100.0;
                int64 const apShare = int64(int32(float(Kept(st, k, "ap")) * kAttackPowerShare));
                double const centre = double((Kept(st, k, "mid") + apShare + Kept(st, k, "share")) * charges) * factor;
                double const reach = double(Kept(st, k, "half") * charges) * factor + 0.015 * centre + 4.0;
                return std::fabs(double(amount) - centre) <= reach;
            }

            /// The charges a heal of step k reads as: its amount over one charge's mid value with the attack power and
            /// the spell power share, rounded.
            static int64 ChargesOf(St const& st, uint32 k, int64 amount)
            {
                double const factor = double(Kept(st, k, "done")) / 1000.0 * double(Kept(st, k, "mod")) / 100.0;
                int64 const apShare = int64(int32(float(Kept(st, k, "ap")) * kAttackPowerShare));
                double const one = double(Kept(st, k, "mid") + apShare + Kept(st, k, "share"));
                return int64(std::llround(double(amount) / factor / one));
            }

            /// The amounts of the direct heals (not ticks) of step k, in order; a crit is kept apart (never staged).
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

            /// The amounts of the heal ticks of step k.
            static std::vector<int64> TicksOf(std::vector<Heal> const& logs, uint32 k)
            {
                std::vector<int64> out;
                for (Heal const& heal : logs)
                {
                    if (heal.step == k && heal.tick)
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

    void RegisterPaladinWordOfGloryScenarios(Runner& r)
    {
        r.Register(new PaladinWordOfGlory());
    }
}
