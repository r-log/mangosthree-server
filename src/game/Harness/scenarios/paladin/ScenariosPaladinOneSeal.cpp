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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinOneSeal.cpp
 * @brief The scenario of the one seal a paladin holds (2015): each seal entered in turn replaces the one before it, his
 * Judgement state stands under every seal and is off with none, and Judgement's cast check follows it.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2015 casts or reaches beyond the base prints (the seals, the auras and
        /// what they trigger): Judgement (20271) and the three it casts (Judgement of Truth 31804, of Justice and
        /// Insight 54158, of Righteousness 20187), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& OneSealPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54158: 26 fields, fnv 78e37b50
{ 54158, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048576000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20187: 49 fields, fnv 9cdb474d
{ 20187, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050924810 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 108 }, { "eff2.EffectBonusCoefficient", 1030590824 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1099956224 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /**
         * S2015 `paladin-one-seal`: a level 85 human paladin with no talents, taught Judgement (20271), and a Camel
         * three yards ahead. Seven steps 2.5 s apart, each acting at its start:
         *  - steps 0 to 4: Truth, Justice, Insight, Righteousness and Truth again entered in turn by a triggered
         *    self-cast (EnterSeal), the old seal left to the engine's own rule;
         *  - step 5: every seal taken off him, none entered;
         *  - step 6: every seal taken off him, Justice entered alone.
         * Each step reads, in its act, the seals he holds (the four spells, by HasAura), his Judgement aura state
         * (AURA_STATE_JUDGEMENT, a seal's holder sets it) and makes the cast of Judgement as the cast handler makes it
         * (CastAsHandler: his cooldown, the category's and the global cooldown off, his mana full, the Camel's hit
         * made certain); its refusal, if any, is read from the cast's own SMSG_CAST_FAILED (Judgement asks for caster
         * aura state 5: a seal).
         *
         * `oneSeal`: `holders=<the seals held at each step>,state=<0 or 1>,judgement=<ok or the refusal>`. OK at
         * `holders=31801/20164/20165/20154/31801/none/20164,state=1/1/1/1/1/0/1,
         * judgement=ok/ok/ok/ok/ok/caster-aurastate/ok` (one line): one seal at each step, the state under every one
         * (Justice's included, and with Justice alone) and off with none, and Judgement refused only with none. At the
         * W1a master Justice stands beside the seal before it (step 1 reads 31801+20164) and Justice alone sets no
         * state (step 6), so Judgement is refused there (BUG).
         */
        class PaladinOneSeal : public PaladinSealScenario
        {
        public:
            PaladinOneSeal() : PaladinSealScenario("paladin-one-seal", 2015, "oneSeal") {}

        protected:
            /// Judgement: the spell whose check the scenario reads.
            std::vector<uint32> KitSpells() const override { return { kJudgement }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return OneSealPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    // every roll of the act (the swing's, the cast's, the seal's own spells') was made by its read, 300
                    // ms
                    // after it: what is left armed is dropped
                    DropForced();
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (kSealAt[k] == 0 || k >= kAloneStep)
                {
                    SealsOff(*p);
                }
                reads["entered"] = kSealAt[k] ? (EnterSeal(*p, kSealAt[k]) ? 1 : 0) : 1;
                int64 held = 0;
                for (uint32 i = 0; i < kSealCount; ++i)
                {
                    held |= p->Auras().HasAura(kSeals[i]) ? (int64(1) << i) : 0;
                }
                reads["held"] = held;
                reads["state"] = p->Auras().HasAuraState(AURA_STATE_JUDGEMENT) ? 1 : 0;
                ReadyCast(*p, kJudgement);
                ArmSealRolls(*p);
                reads["cast"] = int64(CastAsHandler(p, kJudgement, camel, uint8(k + 1)));
                m_rec.Note("step " + U(k + 1) + ": he holds [" + HeldText(held) + "], the Judgement state " +
                           Word(reads["state"] != 0) + ", the cast of Judgement " +
                           (reads["cast"] ? "was taken" : "was refused by the spellbook"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                std::string holders;
                std::string states;
                std::string judgements;
                bool entered = true;
                bool cast = true;
                bool ok = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    entered = entered && Kept(st, k, "entered") == 1;
                    cast = cast && Kept(st, k, "cast") != 0;
                    int64 const held = Kept(st, k, "held");
                    int64 const state = Kept(st, k, "state");
                    int32 const refusal = CastFailedResult(k, kJudgement);
                    std::string const judgement = refusal == -1 ? "ok" : RefusalName(refusal);
                    holders += (k ? "/" : "") + HeldText(held);
                    states += (k ? "/" : "") + std::to_string(state);
                    judgements += (k ? "/" : "") + judgement;
                    bool const none = kSealAt[k] == 0;
                    int64 const wanted = none ? 0 : (int64(1) << SealIndex(kSealAt[k]));
                    ok = ok && held == wanted && state == (none ? 0 : 1) &&
                         judgement == (none ? "caster-aurastate" : "ok");
                }
                if (!entered)
                {
                    return "INVALID(a seal was not held after its own cast; the notes name the step)";
                }
                if (!cast)
                {
                    return "INVALID(the spellbook refused Judgement)";
                }
                std::string const value = "holders=" + holders + ",state=" + states + ",judgement=" + judgements;
                std::string const detail =
                    "each seal is entered by its own spell; a paladin holds one seal whichever it is, his Judgement "
                    "state stands under each and is off with none, and the cast check of Judgement (caster aura state "
                    "5) refuses only with none";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The index of `seal` among kSeals.
            static uint32 SealIndex(uint32 seal)
            {
                for (uint32 i = 0; i < kSealCount; ++i)
                {
                    if (kSeals[i] == seal)
                    {
                        return i;
                    }
                }
                return 0;
            }

            /// The seals of the bit mask `held`, joined by `+`; `none` for no bit.
            static std::string HeldText(int64 held)
            {
                std::string text;
                for (uint32 i = 0; i < kSealCount; ++i)
                {
                    if (held & (int64(1) << i))
                    {
                        text += (text.empty() ? "" : "+") + U(kSeals[i]);
                    }
                }
                return text.empty() ? std::string("none") : text;
            }

            static constexpr uint32 kStepMs = 2500;
            static constexpr size_t kSteps = 7;
            static constexpr uint32 kAloneStep = 6;
            static constexpr uint32 kSealCount = 4;
            static constexpr uint32 kSeals[kSealCount] =
            {
                kSealOfTruth, kSealOfRighteousness, kSealOfJustice, kSealOfInsight
            };
            /// The seal each step enters, 0 for none.
            static constexpr uint32 kSealAt[kSteps] =
            {
                kSealOfTruth, kSealOfJustice, kSealOfInsight, kSealOfRighteousness, kSealOfTruth, 0, kSealOfJustice
            };
        };
    }

    void RegisterPaladinOneSealScenarios(Runner& r)
    {
        r.Register(new PaladinOneSeal());
    }
}
