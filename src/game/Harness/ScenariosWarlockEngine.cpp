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

#include "StagedWarlockScenario.h"
#include "ai/CreatureAI.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockEngine.cpp
 * @brief The warlock round's engine scenarios, orders 1304 and 1305: the lock an interrupt puts on a creature's spell
 * school, which a Felhunter's Spell Lock shows, and the damage spells aimed at target type 25, which are harmful.
 */

namespace Harness
{
    namespace
    {
        /**
         * S1304 `warlock-spell-lock-school`: a level 85 human warlock with no talents and a Felhunter that learns its
         * spells as a summoned one does (PetLearnsSpells), so Spell Lock (19647) is on its bar. The Camel stands ten yards
         * ahead and casts only through its own AI (CreatureAI::DoCastSpellIfCan, the path a creature's AI casts by: the
         * state, silence, school lock, power, line of sight and range checks, then the cast); a cast in progress is
         * interrupted for each (CAST_INTERRUPT_PREVIOUS), so a cast in progress never refuses the next. Spark (32110, 2 s,
         * Nature, no cost, interrupted by an interrupt effect, prevented by a silence) and Searing Bolt (3606, 1.5 s, Fire,
         * no cost) are its two spells. Steps, each a wait whose act is named (the times are the scenario's, the stepped
         * clock):
         *  1. at 0.3 s the Camel starts Spark;
         *  2. at 1.0 s the Felhunter's Spell Lock at the Camel through the CMSG_PET_CAST_SPELL handler's calls (the pet's
         *     mana full, Precision (13843) put on the pet by call so that the interrupt cannot miss): it stops Spark, locks
         *     the school of the spell it stopped (Nature) for 6 s (19647's duration) and silences the Camel for 3 s
         *     (24259, the spell it triggers);
         *  3. at 4.3 s, 0.3 s after the silence ran out, the Camel tries Spark: the school is locked until 7.0 s;
         *  4. at 4.8 s the Camel tries Searing Bolt: its school (Fire) is free;
         *  5. at 7.3 s, 0.3 s after the lock ran out, the Camel tries Spark.
         *
         * `schoolLock`: `schoolLock=interrupted=<0/1>,silence=<ms>,sameSchool=<cast/refused>,otherSchool=<cast/refused>,
         * after=<cast/refused>`. `interrupted` is 1 when the Camel was casting Spark right before Spell Lock, casts
         * nothing right after it, and no SMSG_SPELL_GO of Spark came in the two steps' windows; `silence` is the full
         * duration of 24259 on the Camel right after Spell Lock (-1 for none); each of the three tries is `cast` when the
         * AI's check answered CAST_OK and the Camel is casting the spell right after, `refused` when it answered
         * CAST_FAIL_STATE with the Camel not silenced and casting nothing, and `error<code>` otherwise. OK at
         * `1,3000,refused,cast,cast`; on the master no creature holds a school lock, so the Camel casts Spark at the
         * second try and the line reads `1,3000,cast,cast,cast` (BUG).
         */
        class WarlockSpellLockSchool : public StagedWarlockScenario
        {
        public:
            WarlockSpellLockSchool() : StagedWarlockScenario("warlock-spell-lock-school", 1304, "schoolLock") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            uint32 PetEntry() const override { return kFelhunterEntry; }
            bool PetLearnsSpells() const override { return true; }
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kLockAtMs - kBeginAtMs), Wait(kSameAtMs - kLockAtMs), Wait(kOtherAtMs - kSameAtMs),
                         Wait(kAfterAtMs - kOtherAtMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = {
                    // 19647: 49 fields, fnv 25af76b6
                    { 19647, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 9 }, { "eff1.EffectTriggerSpell", 24259 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 24259: 26 fields, fnv 96f1e367
                    { 24259, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 32110: 26 fields, fnv 56b50723
                    { 32110, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 3606: 26 fields, fnv 12de2463
                    { 3606, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1043005964 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
                AppendDemonPrints(prints, DEMON_FELHUNTER);
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (atRead || k >= kSteps)
                {
                    return;
                }
                if (k == kBegin)
                {
                    CamelCasts(st, k, p, target, kSpark);
                }
                else if (k == kLock)
                {
                    SpellLock(st, k, p, target);
                }
                else
                {
                    CamelCasts(st, k, p, target, k == kOther ? kSearingBolt : kSpark);
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool const began = Kept(st, kBegin, "code") == int64(CAST_OK) && Kept(st, kBegin, "casting") == 1;
                bool const interrupted = began && Kept(st, kLock, "known") == 1 && Kept(st, kLock, "before") == 1 &&
                                         Kept(st, kLock, "after") == 0 && !Triggered(st.seen[kBegin], kSpark) &&
                                         !Triggered(st.seen[kLock], kSpark);
                int64 const silence = Kept(st, kLock, "silence");
                std::string const same = Answer(st, kSame);
                std::string const other = Answer(st, kOther);
                std::string const after = Answer(st, kAfter);
                bool const ok = interrupted && silence == 3000 && same == "refused" && other == "cast" && after == "cast";
                std::string const value = std::string("schoolLock=interrupted=") + (interrupted ? "1" : "0") + ",silence=" +
                                          std::to_string(silence) + ",sameSchool=" + same + ",otherSchool=" + other +
                                          ",after=" + after;
                std::string const detail =
                    "the Camel casts Spark (" + U(kSpark) + ") through its AI, the Felhunter's Spell Lock (" + U(kSpellLock) +
                    ") through the pet cast handler stops it, locks its school (Nature) for 6 s and silences the Camel for 3 s (" +
                    U(kLockSilence) + "); 0.3 s after the silence the Camel's Spark is refused by the AI's check, a Fire spell (" +
                    U(kSearingBolt) + ") is cast, and 0.3 s after the lock Spark is cast again";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSpellLock = 19647;         ///< Spell Lock: an interrupt, 6 s; it triggers 24259
            static constexpr uint32 kLockSilence = 24259;       ///< "Spell Lock": silence aura (27), 3 s
            static constexpr uint32 kSpark = 32110;             ///< Spark: 2 s, Nature, no cost, silence-prevented
            static constexpr uint32 kSearingBolt = 3606;        ///< Searing Bolt: 1.5 s, Fire, no cost, silence-prevented
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, put on the pet so that Spell Lock cannot miss

            static constexpr uint32 kBeginAtMs = 300;           ///< the first step's act, as the base schedules it
            static constexpr uint32 kLockAtMs = 1000;
            static constexpr uint32 kSameAtMs = 4300;           ///< the silence (3 s) is over at 4.0 s
            static constexpr uint32 kOtherAtMs = 4800;
            static constexpr uint32 kAfterAtMs = 7300;          ///< the lock (6 s) is over at 7.0 s
            static constexpr uint32 kEndMs = 1000;

            static constexpr size_t kSteps = 5;
            static constexpr uint32 kBegin = 0;
            static constexpr uint32 kLock = 1;
            static constexpr uint32 kSame = 2;
            static constexpr uint32 kOther = 3;
            static constexpr uint32 kAfter = 4;

            /// A read ReadOwn kept for step k; -1 when it kept none of that name.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -1 : i->second;
            }

            /// `cast`, `refused` or `error<code>` for the try of step k, as the line defines them.
            static std::string Answer(St const& st, uint32 k)
            {
                int64 const code = Kept(st, k, "code");
                int64 const casting = Kept(st, k, "casting");
                int64 const silenced = Kept(st, k, "silenced");
                if (code == int64(CAST_OK) && casting == 1)
                {
                    return "cast";
                }
                if (code == int64(CAST_FAIL_STATE) && casting == 0 && silenced == 0)
                {
                    return "refused";
                }
                return "error" + std::to_string(code) + (silenced == 1 ? "silenced" : "");
            }

            /// Whether the Camel is casting `spell` now.
            static bool Casting(Creature* camel, uint32 spell)
            {
                Spell const* cast = camel->GetCurrentSpell(CURRENT_GENERIC_SPELL);
                return cast && cast->m_spellInfo->ID == spell;
            }

            /// The Camel's try of `spell` at him through its AI, kept for step k: the check's answer, whether the Camel was
            /// silenced before it, and whether the Camel is casting the spell right after.
            void CamelCasts(St& st, uint32 k, Player* p, Creature* camel, uint32 spell)
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                CreatureAI* ai = camel->AI();
                if (!ai)
                {
                    reads["code"] = -1;
                    reads["casting"] = 0;
                    reads["silenced"] = 0;
                    m_rec.Note("the Camel has no AI; nothing is cast");
                    return;
                }
                reads["silenced"] = camel->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SILENCED) ? 1 : 0;
                CanCastResult const result = ai->DoCastSpellIfCan(p, spell, CAST_INTERRUPT_PREVIOUS);
                reads["code"] = int64(result);
                reads["casting"] = Casting(camel, spell) ? 1 : 0;
                m_rec.Note("the Camel tries " + U(spell) + " through its AI: answer " + std::to_string(int(result)) + ", " +
                           (reads["silenced"] ? "silenced" : "not silenced") + " before it, " +
                           (reads["casting"] ? "casting it" : "casting nothing of it") + " right after");
            }

            /// The Felhunter's Spell Lock at the Camel, kept for step k: whether the Felhunter has the spell, whether the
            /// Camel casts Spark right before and right after, and the full duration of 24259 on the Camel (-1 for none).
            void SpellLock(St& st, uint32 k, Player* p, Creature* camel)
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Pet* pet = p->GetPet();
                reads["known"] = pet && pet->HasSpell(kSpellLock) ? 1 : 0;
                reads["before"] = Casting(camel, kSpark) ? 1 : 0;
                reads["after"] = reads["before"];
                reads["silence"] = -1;
                if (!pet)
                {
                    m_rec.Note("he has no Felhunter; nothing is cast");
                    return;
                }
                pet->SetPower(POWER_MANA, pet->GetMaxPower(POWER_MANA));
                PutAura(pet, kPrecision);
                int const result = PetCastAsHandler(p, pet, kSpellLock, camel, 1);
                SpellAuraHolder const* silence = camel->GetSpellAuraHolder(kLockSilence);
                reads["after"] = Casting(camel, kSpark) ? 1 : 0;
                reads["silence"] = silence ? int64(silence->GetAuraMaxDuration()) : -1;
                m_rec.Note("the Felhunter " + std::string(reads["known"] ? "has" : "does not have") + " Spell Lock; the pet cast handler answers " +
                           std::to_string(result) + "; the Camel was casting Spark " + (reads["before"] ? "before" : "not before") +
                           " and " + (reads["after"] ? "still is" : "is not") + " right after; its " + U(kLockSilence) + ": " +
                           (silence ? "held" : "none"));
            }
        };

        /**
         * S1305 `warlock-backlash-harmful`: the damage spells aimed at target type 25 are harmful spells. A level 85 human
         * warlock with no talents, two level 85 human helpers, A (a warrior) five yards to one side of him and B (a priest)
         * five yards to the other, and the Camel ten yards ahead. He holds Precision (13843, put on him by call), so that
         * the dot cannot miss. A and B are friends of each other (and of him: the
         * triggered cast of a spell aimed at type 25 or at chain damage takes a friendly unit as its target); B holds
         * Absolution (33167, put on him by call), which Dispel Magic asks for to dispel a friendly unit. Steps, each a
         * wait whose act is named:
         *  1. the warlock casts Unstable Affliction (30108) at A, triggered (the spell's own checks are the cast handler's;
         *     what the scenario judges is what the dispel does);
         *  2. B casts Dispel Magic (527) at A, triggered, by call: his own cast, whose script casts the dispel it holds
         *     for a friendly unit (97690, two harmful magic effects off); the dispel path it makes
         *     (Unit::RemoveAuraHolderDueToSpellByDispel with B as the dispeller) takes the dot off A and casts the
         *     backlash (31117) at B: a hit of school damage (target type 25) and a silence of 4 s;
         *  3. B cancels the backlash through the CMSG_CANCEL_AURA handler, as the client's right-click does;
         *  4. the Camel's hit table for Shadow Bolt (69607: school damage aimed at type 25 alone) at him, read 100 times
         *     with the Camel's spell hit chance lowered by 100 points by call: a spell that cannot miss answers "hit"
         *     every time, a harmful one misses nearly every time.
         * The damage of the backlash is noted, not judged (its amount is the 3.3.5 dispel case the Affliction wave
         * rewrites).
         *
         * `backlash`: `backlash=ua=<A holds the dot after step 1>/<after the dispel>,silence=<B's holder positive>/<its
         * full duration in ms>/<B silenced>,cancel=<taken/refused>,bolt=<missed/never/some>`. `bolt` is `missed` when at
         * least half of the 100 reads missed, `never` when none did. OK at `ua=1/0,silence=0/4000/1,cancel=refused,
         * bolt=missed`. On the master the backlash's silence is already a negative holder whose cancel the handler
         * refuses (the silence aura, 27, is negative whatever its target), so those parts read the same; its Shadow Bolt
         * is a positive spell, which cannot miss, so the line reads `bolt=never` (BUG).
         */
        class WarlockBacklashHarmful : public StagedWarlockScenario
        {
        public:
            WarlockBacklashHarmful() : StagedWarlockScenario("warlock-backlash-harmful", 1305, "backlash") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            /// He holds Precision (put by call), so that his Unstable Affliction cannot miss; A and B stand on his two
            /// sides, each a level 85 human with his stats initialised, as the priest scenarios' helpers are.
            void AfterStage(Player& p) override
            {
                PutAura(&p, kPrecision);
                m_a = ObjectGuid();
                m_b = ObjectGuid();
                Helper(m_a, P0.y + kSideYards, CLASS_WARRIOR);
                Helper(m_b, P0.y - kSideYards, CLASS_PRIEST);
                if (Player* b = sPlayerRegistry.Find(m_b))
                {
                    PutAura(b, kAbsolution);
                    m_rec.Note("B holds Absolution (" + U(kAbsolution) + "), put on him by call: " + (b->HasAura(kAbsolution) ? "yes" : "no"));
                }
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 30108: 49 fields, fnv b5d76f6a
                    { 30108, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 110 }, { "eff1.EffectBonusCoefficient", 1045220557 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 31117: 49 fields, fnv 7e1ce818
                    { 31117, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 27 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 9 }, { "eff1.ImplicitTarget_0", 25 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 527: 49 fields, fnv c8f9770e
                    { 527, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 33167: 26 fields, fnv 9b28f6f6
                    { 33167, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 554050781184 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 97690: 26 fields, fnv 9dbcd9cd
                    { 97690, { { "eff0.present", 1 }, { "eff0.Effect", 38 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 69607: 26 fields, fnv 0d18987b
                    { 69607, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 11 }, { "eff0.EffectBonusCoefficient", 1041194025 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (atRead || k >= kSteps)
                {
                    return;
                }
                Player* a = sPlayerRegistry.Find(m_a);
                Player* b = sPlayerRegistry.Find(m_b);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == kDot)
                {
                    if (!a)
                    {
                        m_rec.Note("helper A did not spawn");
                        return;
                    }
                    p->CastSpell(a, kUnstableAffliction, true);
                    reads["held"] = a->GetSpellAuraHolder(kUnstableAffliction) ? 1 : 0;
                    m_rec.Note("he casts " + U(kUnstableAffliction) + " at A, triggered: A " + (reads["held"] ? "holds it" : "does not hold it"));
                }
                else if (k == kDispel)
                {
                    if (!a || !b)
                    {
                        m_rec.Note("a helper did not spawn");
                        return;
                    }
                    uint32 const healthBefore = b->GetHealth();
                    b->CastSpell(a, kDispelMagic, true);
                    SpellAuraHolder const* silence = b->GetSpellAuraHolder(kBacklash);
                    reads["gone"] = a->GetSpellAuraHolder(kUnstableAffliction) ? 0 : 1;
                    reads["silenceHeld"] = silence ? 1 : 0;
                    reads["positive"] = silence && silence->IsPositive() ? 1 : 0;
                    reads["ms"] = silence ? int64(silence->GetAuraMaxDuration()) : -1;
                    reads["silenced"] = b->HasFlag(UNIT_FIELD_FLAGS, UNIT_FLAG_SILENCED) ? 1 : 0;
                    m_rec.Note(std::string("B casts ") + U(kDispelMagic) + " at A, triggered: the dot is " + (reads["gone"] ? "off A" : "still on A") +
                               "; B's " + U(kBacklash) + " " + (silence ? "held" : "none") + ", " + (reads["positive"] ? "positive" : "negative") +
                               ", " + (reads["silenced"] ? "he is silenced" : "he is not silenced") + "; B's health " + U(healthBefore) +
                               " before and " + U(b->GetHealth()) + " after (recorded, not judged)");
                }
                else if (k == kCancel)
                {
                    if (!b)
                    {
                        m_rec.Note("helper B did not spawn");
                        return;
                    }
                    WorldPacket packet(CMSG_CANCEL_AURA, 4);
                    packet << uint32(kBacklash);
                    SpellHandlers::HandleCancelAura(*SessionOf(*b), packet);
                    reads["kept"] = b->GetSpellAuraHolder(kBacklash) ? 1 : 0;
                    m_rec.Note("B cancels " + U(kBacklash) + " through the cancel handler: the holder is " + (reads["kept"] ? "kept" : "taken"));
                }
                else if (k == kBolt)
                {
                    SpellEntry const* bolt = sSpellStore.LookupEntry(kShadowBolt);
                    if (!bolt)
                    {
                        m_rec.Note("no spell " + U(kShadowBolt));
                        return;
                    }
                    float const saved = target->m_modSpellHitChance;
                    target->m_modSpellHitChance = saved - 100.0f;
                    int64 misses = 0;
                    for (uint32 call = 0; call < kBoltReads; ++call)
                    {
                        misses += target->SpellHitResult(p, bolt, false, SpellHitFor::Cast) != SPELL_MISS_NONE ? 1 : 0;
                    }
                    target->m_modSpellHitChance = saved;
                    reads["misses"] = misses;
                    m_rec.Note("the Camel's hit table for " + U(kShadowBolt) + " at him, read " + U(kBoltReads) + " times with its spell hit " +
                               "lowered by 100 points: " + (misses * 2 >= int64(kBoltReads) ? "at least half missed" : (misses ? "some missed" : "none missed")));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                int64 const held = Kept(st, kDot, "held");
                int64 const gone = Kept(st, kDispel, "gone");
                int64 const silenceHeld = Kept(st, kDispel, "silenceHeld");
                int64 const positive = Kept(st, kDispel, "positive");
                int64 const ms = Kept(st, kDispel, "ms");
                int64 const silenced = Kept(st, kDispel, "silenced");
                int64 const kept = Kept(st, kCancel, "kept");
                int64 const misses = Kept(st, kBolt, "misses");
                std::string const bolt = misses < 0 ? "none" : misses * 2 >= int64(kBoltReads) ? "missed" : misses == 0 ? "never" : "some";
                bool const ok = held == 1 && gone == 1 && silenceHeld == 1 && positive == 0 && ms == 4000 && silenced == 1 &&
                                kept == 1 && bolt == "missed";
                std::string const value = std::string("backlash=ua=") + std::to_string(held) + "/" + std::to_string(gone ? 0 : 1) +
                                          ",silence=" + std::to_string(positive) + "/" + std::to_string(ms) + "/" +
                                          std::to_string(silenced) + ",cancel=" + (kept == 1 ? "refused" : "taken") + ",bolt=" + bolt;
                std::string const detail =
                    "Unstable Affliction (" + U(kUnstableAffliction) + ") on A, B's Dispel Magic (" + U(kDispelMagic) + ") takes it off and "
                    "casts the backlash (" + U(kBacklash) + ") at B, whose silence is a negative holder of 4 s that the cancel handler "
                    "refuses; a spell aimed at type 25 that deals school damage (Shadow Bolt " + U(kShadowBolt) + ") is harmful, so "
                    "its hit table misses";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kUnstableAffliction = 30108;
            static constexpr uint32 kBacklash = 31117;          ///< school damage (type 25) and a 4 s silence (27, type 25)
            static constexpr uint32 kDispelMagic = 527;
            static constexpr uint32 kPrecision = 13843;         ///< +6% spell hit, so that the dot cannot miss
            static constexpr uint32 kAbsolution = 33167;        ///< what Dispel Magic asks for to dispel a friendly unit
            static constexpr uint32 kShadowBolt = 69607;        ///< school damage at type 25 alone
            static constexpr uint32 kHelperLevel = 85;
            static constexpr float kSideYards = 5.0f;
            static constexpr uint32 kStepMs = 1000;
            static constexpr uint32 kBoltReads = 100;
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kDot = 0;
            static constexpr uint32 kDispel = 1;
            static constexpr uint32 kCancel = 2;
            static constexpr uint32 kBolt = 3;

            /// A read ReadOwn kept for step k; -1 when it kept none of that name.
            static int64 Kept(St const& st, uint32 k, char const* name)
            {
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? -1 : i->second;
            }

            /// A level 85 human of `classId` at `y`, his guid kept in `guid`; the guid stays empty when he did not spawn.
            void Helper(ObjectGuid& guid, float y, uint8 classId)
            {
                if (Player* helper = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), classId))
                {
                    guid = helper->GetObjectGuid();
                    helper->SetLevel(kHelperLevel);
                    helper->InitStatsForLevel(true);
                }
            }

            ObjectGuid m_a;
            ObjectGuid m_b;
        };
    }

    void RegisterWarlockEngineScenarios(Runner& r)
    {
        r.Register(new WarlockSpellLockSchool());
        r.Register(new WarlockBacklashHarmful());
    }
}
