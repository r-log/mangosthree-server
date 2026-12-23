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

#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinTemplarsVerdict.cpp
 * @brief The scenario of Templar's Verdict's weapon damage (2066): the percent of the weapon hit it deals at 1, 2 and
 * 3 Holy Power spent and under Divine Purpose, and the Holy Power an avoided cast leaves.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2066 casts or puts on him beyond the base prints: Templar's Verdict
        /// (85256) and Divine Purpose (90174), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& TemplarsVerdictPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 85256: 26 fields, fnv a7931d17
{ 85256, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90174: 26 fields, fnv f71915b3
{ 90174, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 562949953421312 }, { "eff0.EffectSpellClassMask.Flags2", 2154496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /// `part` over `whole` in hundredths as a decimal with two places (`0.30`); `-` for a whole of 0.
        std::string RatioText(int64 part, int64 whole)
        {
            if (whole <= 0)
            {
                return "-";
            }
            int64 const hundredths = (part * 100 + whole / 2) / whole;
            char text[32];
            std::snprintf(text, sizeof(text), "%lld.%02lld", static_cast<long long>(hundredths / 100),
                          static_cast<long long>(hundredths % 100));
            return text;
        }

        /**
         * S2066 `paladin-templars-verdict`: a level 85 human paladin with no talents, taught Templar's Verdict (85256),
         * a two-hander (3.6 s) in his hands, his main hand's damage held to one value (HoldWeaponDamage), and a Camel
         * three yards ahead, its armor taken off in each act. Six steps 2.5 s apart, each acting at its start, his
         * attacks made certain by the fixture (ForceCleanHit: a hit, no block, no crit) and each cast made as the cast
         * handler makes it:
         *  - steps 0 to 2: Templar's Verdict at the Camel with his Holy Power at 1, 2 and 3: the damage of its log
         *    against the held weapon hit at the weapon percent of that spend (30, 90 and 235 percent: the 4.3.4
         *    tooltip's three values, the spell spending all his Holy Power as it hits), his Holy Power after;
         *  - step 3: the same at 3 Holy Power with Divine Purpose (90174) put on him by call and taken off after the
         *    cast: the spend counts 3, so 235 percent, and takes no power (the engine's own read of the aura, which
         *    this PR keeps);
         *  - step 4: at 3 Holy Power a dodge forced for the cast's roll: no damage, and the Holy Power the engine
         *    leaves an avoided spender (a dodge takes the cost of 1: 2 left);
         *  - step 5: nothing (the last read).
         *
         * `templarsVerdict`: `pct=1:<ratio>/2:<ratio>/3:<ratio>/dp:<ratio>,left=<after 1>/<after 2>/<after 3>/<after
         * purpose>,dodge=<left>/<before>`, each ratio the damage over the held weapon hit in hundredths (the expected
         * one when the damage is within a point of the held hit at the percent of that spend, else the ratio dealt).
         * OK at `pct=1:0.30/2:0.90/3:2.35/dp:2.35,left=0/0/0/3,dodge=2/3`; at the W3 master (nothing yet reads the Holy
         * Power spent) each ratio reads `0.30` (BUG). INVALID when the spellbook refuses a cast, a log is not one
         * plain hit, or the forced dodge was not taken by the cast's roll.
         */
        class PaladinTemplarsVerdict : public PaladinSealScenario
        {
        public:
            PaladinTemplarsVerdict() : PaladinSealScenario("paladin-templars-verdict", 2066, "templarsVerdict") {}

        protected:
            /// Templar's Verdict: his stage teaches it.
            std::vector<uint32> KitSpells() const override { return { kTemplarsVerdict }; }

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

            std::vector<SpellPrint> Prints() const override { return TemplarsVerdictPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel || k == kLastStep)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                bool const purpose = k == kPurposeStep;
                bool const dodge = k == kDodgeStep;
                uint32 const holyPower = k == kOneStep ? 1 : k == kTwoStep ? 2 : kMaxHolyPower;
                int32 const percent = k == kOneStep ? kPercentOne : k == kTwoStep ? kPercentTwo : kPercentThree;

                camel->SetHealth(camel->GetMaxHealth());
                NoArmor(*camel);
                HoldInCombat(*p, *camel);
                ReadyCast(*p, kTemplarsVerdict);
                reads["held"] = int64(HoldWeaponDamage(*p));
                // the weapon effect's own reckoning (Spell::EffectWeaponDmg): the held hit at the percent, cut
                reads["want"] = int64(int32(float(p->Combat().CalculateDamage(BASE_ATTACK, false)) * (float(percent) / 100.0f)));
                if (purpose)
                {
                    PutAura(p, kDivinePurpose, p);
                }
                reads["before"] = int64(SetHolyPower(*p, holyPower));
                size_t const asked = ForcedOutcomes::LogSize();
                if (dodge)
                {
                    DropForced();
                    Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Dodge);
                }
                else
                {
                    ForceCleanHit(*p);
                }
                reads["cast"] = int64(CastAsHandler(p, kTemplarsVerdict, camel, uint8(k + 1)));
                reads["dodged"] = TookDodge(*p, asked) ? 1 : 0;
                DropForced();
                p->Combat().AttackStop();
                reads["after"] = int64(HolyPower(*p));
                if (purpose)
                {
                    p->Auras().RemoveAurasDueToSpell(kDivinePurpose);
                }
                m_rec.Note("step " + U(k + 1) + ": held weapon hit " + U(uint32(reads["held"])) + ", Holy Power " +
                           U(uint32(reads["before"])) + " before and " + U(uint32(reads["after"])) +
                           " after, the cast " + (reads["cast"] ? "was taken" : "was refused by the spellbook"));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands)
                {
                    return "INVALID(his two-hander did not hold in his hands; the gear notes name what he holds)";
                }
                for (uint32 k : { kOneStep, kTwoStep, kThreeStep, kPurposeStep, kDodgeStep })
                {
                    if (Kept(st, k, "cast") == 0)
                    {
                        return "INVALID(the spellbook refused a cast at step " + U(k + 1) + ")";
                    }
                }
                if (Kept(st, kDodgeStep, "dodged") != 1)
                {
                    return "INVALID(the forced dodge was not taken by the cast's roll at step " +
                           U(kDodgeStep + 1) + ")";
                }

                std::string ratios[4];
                bool exact = true;
                for (uint32 k : { kOneStep, kTwoStep, kThreeStep, kPurposeStep })
                {
                    std::vector<HitLog> const logs = HitLogs(k, kTemplarsVerdict);
                    if (logs.size() != 1 || logs[0].crit || logs[0].absorb || logs[0].resist)
                    {
                        return "INVALID(the cast of step " + U(k + 1) + " is not one plain hit: " +
                               U(uint32(logs.size())) + " damage logs)";
                    }
                    int64 const held = Kept(st, k, "held");
                    int64 const seen = int64(logs[0].damage);
                    bool const fits = std::llabs(seen - Kept(st, k, "want")) <= kSlack;
                    // the expected ratio of the step's spend when the hit fits it, else what the hit was
                    int32 const percent = k == kOneStep ? kPercentOne : k == kTwoStep ? kPercentTwo : kPercentThree;
                    ratios[k] = fits ? RatioText(percent, 100) : RatioText(seen, held);
                    exact = exact && fits;
                }
                int64 const afterDodge = Kept(st, kDodgeStep, "after");
                bool const none = HitLogs(kDodgeStep, kTemplarsVerdict).empty();

                std::string const value = "pct=1:" + ratios[kOneStep] + "/2:" + ratios[kTwoStep] + "/3:" +
                                          ratios[kThreeStep] + "/dp:" + ratios[kPurposeStep] + ",left=" +
                                          std::to_string(Kept(st, kOneStep, "after")) + "/" +
                                          std::to_string(Kept(st, kTwoStep, "after")) + "/" +
                                          std::to_string(Kept(st, kThreeStep, "after")) + "/" +
                                          std::to_string(Kept(st, kPurposeStep, "after")) + ",dodge=" +
                                          std::to_string(afterDodge) + "/" +
                                          std::to_string(Kept(st, kDodgeStep, "before"));
                bool const ok = exact && Kept(st, kOneStep, "after") == 0 && Kept(st, kTwoStep, "after") == 0 &&
                                Kept(st, kThreeStep, "after") == 0 &&
                                Kept(st, kPurposeStep, "after") == int64(kMaxHolyPower) &&
                                afterDodge == int64(kMaxHolyPower) - 1 && none;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Templar's Verdict deals 30, 90 and 235 percent of the weapon hit at 1, 2 and 3 Holy Power "
                       "spent, and 235 percent under Divine Purpose, which takes no Holy Power; it spends all of his "
                       "Holy Power as it hits, and a dodged cast takes the cost of 1 (the held hit " +
                       std::to_string(Kept(st, kThreeStep, "held")) + ", the damage " +
                       std::to_string(HitLogs(kThreeStep, kTemplarsVerdict).empty() ? 0
                                      : int64(HitLogs(kThreeStep, kTemplarsVerdict)[0].damage)) + " at 3)";
            }

        private:
            /// Whether the cast's roll took the dodge armed for it: an ask of his special-hit roll since the log held
            /// `from` asks that the seam answered with a dodge.
            static bool TookDodge(Player const& p, size_t from)
            {
                uint64 const mine = p.GetObjectGuid().GetRawValue();
                for (ForcedOutcomes::Asked const& ask : ForcedOutcomes::LogFrom(from))
                {
                    if (ask.attacker == mine && ask.roll == Combat::ForcedRoll::SpecialHit && ask.answered &&
                        ask.outcome == Combat::ForcedOutcome::Dodge)
                    {
                        return true;
                    }
                }
                return false;
            }

            static constexpr uint32 kTemplarsVerdict = 85256;
            static constexpr uint32 kDivinePurpose = 90174;
            /// The weapon percent of a spend of 1, 2 and 3 Holy Power (the spell's 4.3.4 tooltip).
            static constexpr int32 kPercentOne = 30;
            static constexpr int32 kPercentTwo = 90;
            static constexpr int32 kPercentThree = 235;
            /// The points a hit may be off the engine's own reckoning of it.
            static constexpr int64 kSlack = 1;
            static constexpr size_t kSteps = 6;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kOneStep = 0;
            static constexpr uint32 kTwoStep = 1;
            static constexpr uint32 kThreeStep = 2;
            static constexpr uint32 kPurposeStep = 3;
            static constexpr uint32 kDodgeStep = 4;
            static constexpr uint32 kLastStep = 5;

            bool m_hands = false;
        };
    }

    void RegisterPaladinTemplarsVerdictScenarios(Runner& r)
    {
        r.Register(new PaladinTemplarsVerdict());
    }
}
