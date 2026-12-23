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
 * @file ScenariosPaladinSealOfInsight.cpp
 * @brief The scenario of Seal of Insight (2019): the mana and the heal its proc (20167) gives from a white swing, and
 * that a Judgement and a spell give none.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2019 casts or reaches beyond the base prints (the seals, the auras and
        /// what they trigger): Judgement (54158) and Exorcism (879), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& SealOfInsightPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 54158: 26 fields, fnv 78e37b50
{ 54158, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048576000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 879: 49 fields, fnv 828b158c
{ 879, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 95 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.EffectRealPointsPerLevel", 1067030938 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2019 `paladin-seal-of-insight`: a level 85 human paladin with no talents, a two-hander (3.6 s) in his hands
         * (Seal of Insight's 20 procs a minute at that speed are 120 percent: certain) and Seal of Insight on him
         * (entered at step 0), and a Camel three yards ahead. Five steps 2.5 s apart, each acting at its start, his
         * mana and health set to half their maximum before the act and read, with the proc's two logs, after it:
         *  - 1: one white swing forced to a plain hit: the mana the proc's energize gave (its log, and the mana after
         *    less the mana before) and the heal (his health after less before);
         *  - 2: Judgement's hit (54158) cast at the Camel by call: no proc (the seal's check-proc row refuses a
         *    judgement's hit, though the hit is a melee-class spell), so no energize log and no change;
         *  - 3: Exorcism (879) cast at the Camel by call (a spell, not a melee hit): the same;
         *  - 4: nothing (the read of step 3).
         * The mana wanted is 4 percent of his base mana to the nearest point (20165's text: "restore $20167s1% of the
         * Paladin's base mana"), and the heal is `int32(0.15 x AP) + int32(0.15 x SP)`, the text's 0.15 AP + 0.15 SP
         * with Holy spell power at 0 or more; both are read with the staged attack power, spell power and base mana
         * noted. The proc's heal has no damage class, so it takes no done bonus and never crits.
         *
         * `sealOfInsight`: `mana=<gained>,heal=<amount>,fromJudgement=<energize logs>,fromSpell=<energize logs>`. OK at
         * `mana=<4 percent of his base mana>,heal=<the text's amount>,fromJudgement=0,fromSpell=0`: the proc gives the
         * part of his base mana and the heal, and only a melee hit gives them. At the W1a master the energize gives
         * its bare 4 and Judgement's hit procs the seal like a swing, so the line reads `mana=4,heal=<the text's
         * amount>,fromJudgement=1,fromSpell=0` (BUG).
         */
        class PaladinSealOfInsight : public PaladinSealScenario
        {
        public:
            PaladinSealOfInsight() : PaladinSealScenario("paladin-seal-of-insight", 2019, "sealOfInsight") {}

        protected:
            /// He is healed by the seal's proc.
            bool Heals() const override { return true; }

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

            std::vector<SpellPrint> Prints() const override { return SealOfInsightPrints(); }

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
                    reads["seal"] = EnterSeal(*p, kSealOfInsight) ? 1 : 0;
                    HoldWeaponDamage(*p);
                    return;
                }
                if (k > kSpellStep)
                {
                    return;
                }
                // half his mana and half his health: room for the heal, and no regeneration inside the act
                p->SetHealth(p->GetMaxHealth() / 2);
                SetMana(*p, p->GetMaxPower(POWER_MANA) / 2);
                reads["ap"] = int64(p->GetTotalAttackPowerValue(BASE_ATTACK));
                reads["sp"] = int64(std::max(p->Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_HOLY), 0));
                reads["base"] = int64(p->GetCreateMana());
                int64 const manaBefore = int64(p->GetPower(POWER_MANA));
                int64 const healthBefore = int64(p->GetHealth());
                ArmSealRolls(*p);
                if (k == kSwingStep)
                {
                    WhiteHit(*p, *camel);
                }
                else if (k == kJudgementStep)
                {
                    p->CastSpell(camel, kJudgementHit, true);
                }
                else
                {
                    p->CastSpell(camel, kExorcism, true);
                }
                reads["mana"] = int64(p->GetPower(POWER_MANA)) - manaBefore;
                reads["health"] = int64(p->GetHealth()) - healthBefore;
                m_rec.Note("step " + U(k) + ": his mana changed by " + std::to_string(reads["mana"]) +
                           " and his health by " + std::to_string(reads["health"]) + "; attack power " +
                           U(uint32(reads["ap"])) + ", Holy healing power " + U(uint32(reads["sp"])) +
                           ", base mana " + U(uint32(reads["base"])));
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
                    return "INVALID(his two-hander or Seal of Insight did not hold; the notes name which)";
                }
                // each attack of steps 2 and 3 must have hit the Camel, or its "none" proves nothing
                if (HitAmounts(kJudgementStep, kJudgementHit).empty() || HitAmounts(kSpellStep, kExorcism).empty())
                {
                    return "INVALID(an attack hit nothing: Judgement " +
                           U(uint32(HitAmounts(kJudgementStep, kJudgementHit).size())) + " logs, Exorcism " +
                           U(uint32(HitAmounts(kSpellStep, kExorcism).size())) + ")";
                }
                std::string const energizes = EnergizeAmounts(kSwingStep, kProc);
                int64 const logged = energizes.empty() ? -1 : int64(strtoul(energizes.c_str(), NULL, 10));
                int64 const mana = Kept(st, kSwingStep, "mana");
                int64 const heal = Kept(st, kSwingStep, "health");
                int64 const wantedMana = (Kept(st, kSwingStep, "base") * kManaPercent + 50) / 100;
                int64 const wantedHeal = int64(int32(float(Kept(st, kSwingStep, "ap")) * 0.15)) +
                                         int64(int32(Kept(st, kSwingStep, "sp") * 15 / 100));
                size_t const fromJudgement = CountOf(EnergizeAmounts(kJudgementStep, kProc));
                size_t const fromSpell = CountOf(EnergizeAmounts(kSpellStep, kProc));
                bool const quiet = Kept(st, kJudgementStep, "mana") == 0 && Kept(st, kJudgementStep, "health") == 0 &&
                                   Kept(st, kSpellStep, "mana") == 0 && Kept(st, kSpellStep, "health") == 0;
                std::string const value = "mana=" + std::to_string(mana) + ",heal=" + std::to_string(heal) +
                                          ",fromJudgement=" + U(uint32(fromJudgement)) + ",fromSpell=" +
                                          U(uint32(fromSpell));
                // the bare base of the energize (4) is never the answer: a base mana of 100 or more gives more
                bool const ok = mana == wantedMana && logged == wantedMana && wantedMana > kManaPercent &&
                                std::llabs(heal - wantedHeal) <= 1 && fromJudgement == 0 && fromSpell == 0 && quiet;
                std::string const detail =
                    "the proc's energize restores " + std::to_string(kManaPercent) + " percent of his base mana (" +
                    std::to_string(Kept(st, kSwingStep, "base")) + ": " + std::to_string(wantedMana) +
                    " wanted, the log reads " + std::to_string(logged) + "), its heal 0.15 of his attack power and "
                    "Holy power (" + std::to_string(wantedHeal) + " wanted); a Judgement hit and a spell give neither";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// How many amounts `joined` (`+` between them) holds.
            static size_t CountOf(std::string const& joined)
            {
                if (joined.empty())
                {
                    return 0;
                }
                size_t count = 1;
                for (char c : joined)
                {
                    count += c == '+' ? 1 : 0;
                }
                return count;
            }

            /// Judgement's hit and Exorcism: the cast by call; Seal of Insight's proc, the spell whose logs are read.
            static constexpr uint32 kJudgementHit = 54158;
            static constexpr uint32 kExorcism = 879;
            static constexpr uint32 kProc = 20167;
            /// The percent of his base mana the energize restores: 20167's second effect holds it.
            static constexpr int64 kManaPercent = 4;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kSwingStep = 1;
            static constexpr uint32 kJudgementStep = 2;
            static constexpr uint32 kSpellStep = 3;
            static constexpr size_t kSteps = 5;

            bool m_hands = false;
        };
    }

    void RegisterPaladinSealOfInsightScenarios(Runner& r)
    {
        r.Register(new PaladinSealOfInsight());
    }
}
