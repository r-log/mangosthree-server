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
 * @file ScenariosWarriorUnshackledFury.cpp
 * @brief The scenario of the mastery Unshackled Fury (1915): which values it raises and by how much, and that it adds
 * no damage by his rage.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the scenario puts on him, casts or reads besides the Fury path's (FuryPathPrints):
        /// Berserker Rage (18499), Glyph of Berserker Rage (58096) and its energize (23690), Enraged Regeneration
        /// (55694) and the Enrage buff (14202), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& UnshackledFuryPrints()
        {
            static std::vector<SpellPrint> const prints = FuryPathPrints(
            {
// 18499: 72 fields, fnv 567c54a1
{ 18499, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 30 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 58096: 26 fields, fnv 5d135361
{ 58096, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 256 }, { "eff0.EffectTriggerSpell", 23690 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 23690: 26 fields, fnv 55577244
{ 23690, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55694: 26 fields, fnv 7bcdccb5
{ 55694, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 20 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 14202: 26 fields, fnv 3ba14c2b
{ 14202, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1915 `warrior-unshackled-fury`: a level 85 human warrior in Battle Stance, staged as a Fury warrior
         * (FuryPath(): the primary tree is Fury and teaches the mastery Unshackled Fury 76856, and his kit holds the
         * Mastery passive 86479), a Camel three yards ahead. His mastery is 2.00 at no rating (the passive's 8 and
         * Precision's -6), and the mastery's two spell modifiers (76856's effects 0 and 1: operations 3 and 12 on the
         * class mask [0, 0x4000000, 0], 5.6 a point) raise the first and second effect of every spell the data names,
         * the percent applied to the effect's integer value as ApplySpellMod does (the value plus its percent of it,
         * the fraction dropped). Read in the first step, then in the second with a mastery rating worth ten points more
         * (the client's rating table at level 85, through Player::GetRatingMultiplier, noted: 179.28 rating a point)
         * put on him by call:
         *  - the Enrage buff (14202, effect 0 holds 10) and Death Wish (12292: effect 0 holds 20, effect 2, the damage
         *    he takes, holds 5) put on him by call, he their caster, each effect's amount read, then taken off;
         *  - Berserker Rage (18499) cast with Glyph of Berserker Rage (58096) on him: his rage right after the cast, in
         *    the engine's tenths, which is the glyph's energize (23690: 50);
         *  - Enraged Regeneration (55694, effect 0 holds 3, a percent of his health a tick), cast under the Enrage
         *    state that Berserker Rage gave him (the spell needs it): the amount its holder holds;
         *  - Raging Blow's hit (96103), effect 1 (the weapon percent: 72 and 0.683 a level between the spell's levels
         *    39 and 80, 100 at level 85): the value a cast reckons, the effect's own base points through
         *    UnitCombat::CalculateSpellDamage (the level step is added to them: ruling 18).
         *
         * Then, at the first mastery, the done step of a fixed 10000 damage (UnitCombat::MeleeDamageBonusDone) for a
         * white swing and for Bloodthirst (23881), at no rage and at the most: the mastery raises no damage by his
         * rage.
         *
         * `unshackledFury`: `mastery=<first>/<second>,rating=<the rating put on him>,at2=<14202>/<12292>/<12292 taken>/
         * <55694>/<23690 as rage>/<96103>,at12=<the same>,done=<white swing>/<Bloodthirst>`, each done pair the
         * thousandths of the read at the most rage over the read at none. OK at
         * `mastery=2.00/12.00,rating=1793,at2=11/22/5/3/55/111,at12=16/33/5/5/83/167,done=1000/1000` (the rating the
         * table gives is printed, not judged beyond being above 0). The values are the data's with ruling 18's integer
         * rule: 10 and 11.2 percent make 11, 20 make 22, 3 stay 3, 50 make 55 and 100 make 111; at 67.2 percent 16, 33,
         * 5, 83 and 167. Death Wish's 5 is index 2, which the mastery's operations (indexes 0 and 1) never reach.
         * Master reads the values the same (the modifiers are data) and the done step multiplied by his rage:
         * `done=1110/1110` (BUG; the aura's amount is the integer of 11.2, 11, so the multiplier at his full rage is
         * 1.11), head `1000/1000`.
         */
        class WarriorUnshackledFury : public WarriorFuryScenario
        {
        public:
            WarriorUnshackledFury() : WarriorFuryScenario("warrior-unshackled-fury", 1915, "unshackledFury") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kMasteryPassive, kBerserkerRage, kEnragedRegeneration }; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override { return { Wait(kShortMs), Wait(kStepMs), Wait(kShortMs) }; }

            std::vector<SpellPrint> Prints() const override { return UnshackledFuryPrints(); }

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
                if (k == kFirst)
                {
                    ReadMods(*p, *camel, k, reads);
                    ReadDone(*p, *camel, reads);
                }
                else if (k == kRated)
                {
                    m_rating = MasteryRatingFor(*p, kRatedPoints);
                    p->ApplyRatingMod(CR_MASTERY, m_rating, true);
                    m_rec.Note("a mastery rating of " + std::to_string(m_rating) + " put on him by call: " +
                               HundredthsText(double(m_rating) * double(p->GetRatingMultiplier(CR_MASTERY))) +
                               " mastery points at level 85 by the client's rating table; his mastery " + MasteryText(*p));
                    ReadMods(*p, *camel, k, reads);
                }
                else
                {
                    p->ApplyRatingMod(CR_MASTERY, m_rating, false);
                    reads["masteryEnd"] = MasteryHundredths(*p);
                    m_rec.Note("the rating taken off: his mastery " + MasteryText(*p));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                bool const cast = Kept(st, kFirst, "enraged") == 1 && Kept(st, kRated, "enraged") == 1 && CastFailedResult(kFirst, kBerserkerRage) < 0 &&
                                  CastFailedResult(kRated, kBerserkerRage) < 0 && CastFailedResult(kFirst, kEnragedRegeneration) < 0 &&
                                  CastFailedResult(kRated, kEnragedRegeneration) < 0 && m_rating > 0;
                std::string const two = Six(st, kFirst);
                std::string const twelve = Six(st, kRated);
                int64 const whiteLow = Kept(st, kFirst, "whiteLow");
                int64 const btLow = Kept(st, kFirst, "btLow");
                double const white = whiteLow > 0 ? double(Kept(st, kFirst, "whiteHigh")) / double(whiteLow) : 0.0;
                double const bt = btLow > 0 ? double(Kept(st, kFirst, "btHigh")) / double(btLow) : 0.0;
                std::string const value = "mastery=" + Hundreds(st, kFirst) + "/" + Hundreds(st, kRated) + ",rating=" + std::to_string(m_rating) +
                                          ",at2=" + two + ",at12=" + twelve + ",done=" + Thousandths(white) + "/" + Thousandths(bt);
                if (!cast)
                {
                    return "INVALID(Berserker Rage or Enraged Regeneration was refused, or the rating was not worked out: " + value + ")";
                }
                bool const ok = Kept(st, kFirst, "mastery") == kFirstMastery && Kept(st, kRated, "mastery") == kSecondMastery &&
                                two == kValuesAtTwo && twelve == kValuesAtTwelve && whiteLow > 0 && btLow > 0 &&
                                Thousandths(white) == "1000" && Thousandths(bt) == "1000";
                std::string const detail =
                    "the mastery raises the Enrage buff, Death Wish, Enraged Regeneration, the glyph's rage and Raging Blow's weapon percent by "
                    "5.6 percent a point (11.2 at 2.00, 67.2 at 12.00) as the data names them, Death Wish's damage taken not at all, and adds "
                    "no damage by his rage: a white swing's and Bloodthirst's done step on 10000 read " + std::to_string(whiteLow) + "/" +
                    std::to_string(Kept(st, kFirst, "whiteHigh")) + " and " + std::to_string(btLow) + "/" + std::to_string(Kept(st, kFirst, "btHigh")) +
                    " at no rage and at the most; master has the rage multiplier";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The steps, in order.
            enum : uint32
            {
                kFirst, kRated, kEnd,
                kSteps
            };

            static constexpr uint32 kMasteryPassive = 86479;        ///< the warrior's Mastery: aura 318 bp 8
            static constexpr uint32 kBerserkerRage = 18499;
            /// With it, Berserker Rage's after-cast script casts 23690, an energize of 50.
            static constexpr uint32 kGlyphOfBerserkerRage = 58096;
            static constexpr uint32 kEnrageBuff = 14202;            ///< the Enrage talent's third rank: aura 79, 10
            /// Effect 0 aura 79 holds 20, effect 2 aura 87 holds 5.
            static constexpr uint32 kDeathWish = 12292;
            /// Effect 0 aura 20 holds 3; it costs 15 rage and needs the Enrage state.
            static constexpr uint32 kEnragedRegeneration = 55694;
            /// Effect 1 WEAPON_PERCENT_DAMAGE: 72, 0.683 a level.
            static constexpr uint32 kRagingBlowHit = 96103;
            static constexpr uint32 kRegenRage = 500;               ///< his rage for Enraged Regeneration's 150
            static constexpr double kRatedPoints = 10.0;            ///< the mastery points the rating is worth
            static constexpr int64 kFirstMastery = 200;             ///< 8 - 6, in hundredths
            static constexpr int64 kSecondMastery = 1200;
            static constexpr char const* kValuesAtTwo = "11/22/5/3/55/111";
            static constexpr char const* kValuesAtTwelve = "16/33/5/5/83/167";
            static constexpr uint32 kShortMs = 500;
            static constexpr uint32 kStepMs = 2500;

            int32 m_rating = 0;                                     ///< the mastery rating put on him in step 2

            /// The mastery rating that adds `points` to his mastery at his level: the client's table through his rating
            /// multiplier (mastery points a rating point).
            static int32 MasteryRatingFor(Player const& p, double points)
            {
                float const perRating = p.GetRatingMultiplier(CR_MASTERY);
                return perRating > 0.0f ? int32(std::lround(points / double(perRating))) : 0;
            }

            /// The values the mastery raises, read at the mastery he holds now into step k's reads: the Enrage buff,
            /// Death Wish (effect 0 and effect 2), Enraged Regeneration, the glyph's rage and Raging Blow's weapon
            /// percent.
            void ReadMods(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                Unit* self = &p;
                reads["mastery"] = MasteryHundredths(p);
                PutAura(self, kEnrageBuff, self);
                reads["enrage"] = FirstAmountOf(self, kEnrageBuff);
                p.Auras().RemoveAurasDueToSpell(kEnrageBuff);
                PutAura(self, kDeathWish, self);
                reads["deathWish"] = FirstAmountOf(self, kDeathWish);
                Aura const* taken = self->Auras().GetAura(kDeathWish, EFFECT_INDEX_2);
                reads["taken"] = taken ? int64(taken->GetModifier()->m_amount) : -1;
                p.Auras().RemoveAurasDueToSpell(kDeathWish);

                // Berserker Rage with its glyph: no rage before, the rage right after the cast (nothing runs between)
                p.Auras().RemoveAurasDueToSpell(kBerserkerRage);
                if (!p.Auras().HasAura(kGlyphOfBerserkerRage))
                {
                    PutAura(self, kGlyphOfBerserkerRage, self);
                }
                ReadyAgain(p, kBerserkerRage);
                SetRage(p, 0);
                CastAsHandler(&p, kBerserkerRage, self, uint8(k + 1));
                reads["glyphRage"] = int64(p.GetPower(POWER_RAGE));
                reads["enraged"] = p.Auras().HasAuraState(AURA_STATE_ENRAGE) ? 1 : 0;

                // Enraged Regeneration under the Enrage state: held in combat, the rage for its cost
                HoldInCombat(p, camel);
                ReadyAgain(p, kEnragedRegeneration);
                SetRage(p, kRegenRage);
                CastAsHandler(&p, kEnragedRegeneration, self, uint8(k + 1));
                reads["regen"] = FirstAmountOf(self, kEnragedRegeneration);
                p.Auras().RemoveAurasDueToSpell(kEnragedRegeneration);
                p.Auras().RemoveAurasDueToSpell(kBerserkerRage);

                reads["blow"] = CastValueOf(p, &camel, kRagingBlowHit, EFFECT_INDEX_1);
                m_rec.Note("at mastery " + MasteryText(p) + ": the Enrage buff " + std::to_string(reads["enrage"]) + ", Death Wish " +
                           std::to_string(reads["deathWish"]) + " (damage taken " + std::to_string(reads["taken"]) + "), Enraged Regeneration " +
                           std::to_string(reads["regen"]) + ", the glyph's rage " + std::to_string(reads["glyphRage"]) + " tenths, Raging Blow's weapon percent " +
                           std::to_string(reads["blow"]));
            }

            /// The done step of kDoneDamage for a white swing and for Bloodthirst, at no rage and at the most, in one
            /// act (no regeneration or decay runs between the set and the read).
            void ReadDone(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                SetRage(p, 0);
                reads["whiteLow"] = DoneStepOf(p, &camel, 0);
                reads["btLow"] = DoneStepOf(p, &camel, kBloodthirst);
                SetRage(p, 1000);
                reads["whiteHigh"] = DoneStepOf(p, &camel, 0);
                reads["btHigh"] = DoneStepOf(p, &camel, kBloodthirst);
                SetRage(p, 0);
                m_rec.Note("the done step on " + U(kDoneDamage) + ": a white swing " + std::to_string(reads["whiteLow"]) + " at no rage, " +
                           std::to_string(reads["whiteHigh"]) + " at the most; Bloodthirst " + std::to_string(reads["btLow"]) + " and " +
                           std::to_string(reads["btHigh"]));
            }

            /// The six values step k read, as the line prints them.
            static std::string Six(St const& st, uint32 k)
            {
                static char const* const names[] = { "enrage", "deathWish", "taken", "regen", "glyphRage", "blow" };
                std::string text;
                for (char const* name : names)
                {
                    text += (text.empty() ? "" : "/") + std::to_string(Kept(st, k, name));
                }
                return text;
            }

            /// His mastery step k read, as a line prints it: the hundredths as a decimal with two places.
            static std::string Hundreds(St const& st, uint32 k)
            {
                return HundredthsText(double(Kept(st, k, "mastery")) / 100.0);
            }
        };
    }

    void RegisterWarriorUnshackledFuryScenarios(Runner& r)
    {
        r.Register(new WarriorUnshackledFury());
    }
}
