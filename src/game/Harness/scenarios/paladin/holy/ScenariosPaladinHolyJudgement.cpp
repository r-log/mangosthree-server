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

#include "Harness/scenarios/paladin/holy/HolyScenarioHelpers.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinHolyJudgement.cpp
 * @brief The scenario of the two Holy talents that answer a Judgement, Enlightened Judgements and Judgements of the
 * Pure (2133): one heal and one haste for each Judgement that hits, none for a miss. It names no Paladin:: leaf, so it
 * builds and runs on a tree without the fix.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        constexpr uint32 kJudgementSpell = 20271;
        constexpr uint32 kEnlightenedRank1 = 53556;     ///< Enlightened Judgements, rank 1
        constexpr uint32 kEnlightenedHeal = 87188;      ///< its heal, rank 1
        constexpr uint32 kPureHaste = 53657;            ///< Judgements of the Pure's haste, rank 3
        constexpr uint32 kInsightJudgement = 54158;     ///< the judgement of Seal of Insight (it names none: 54158)
        constexpr uint32 kTruthJudgement = 31804;       ///< the judgement of Seal of Truth
        constexpr uint32 kSteps = 3;
        constexpr uint32 kStepMs = 3000;
        /// How many sets of rolls ArmRolls arms: a cast's own hit, block and crit rolls and those of each spell the
        /// seal casts for it, the magic rolls of the seals' strikes.
        constexpr uint32 kRollSets = 8;

        /// The fingerprints of what scenario 2133 holds or casts beside HolyPrints' own: Enlightened Judgements' first
        /// rank and its heal, Judgement (20271) and the judgements of the seals (54158, 31804), as prints.py writes
        /// them from the client data.
        std::vector<SpellPrint> const& JudgementPrints()
        {
            static std::vector<SpellPrint> const prints = HolyPrints(
            {
// 53556: 72 fields, fnv 8f7767e1
{ 53556, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.EffectTriggerSpell", 87188 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 8388608 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 220 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 224 }, { "eff2.EffectMiscValue_1", 4 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 87188: 26 fields, fnv 74bc3f37
{ 87188, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBonusCoefficient", 1036966167 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54158: 26 fields, fnv 78e37b50
{ 54158, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048576000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2133 `paladin-holy-judgement`: a level 85 human paladin with the Holy path and Enlightened Judgements at
         * rank 1 (his Judgements of the Pure at rank 3 are on the path), Judgement taught, and a Camel 3 yards ahead.
         * Three steps of 3 s, each with his mana full, Judgement made ready, the haste taken off him and his health at
         * half:
         *  - 0: Seal of Insight entered, Judgement at the Camel as the cast handler makes it, its rolls plain hits;
         *  - 1: Seal of Truth entered, the same;
         *  - 2: Seal of Truth, the same cast with its hit roll forced to a miss (a judgement is a melee-class spell).
         * The step's judgement is proved to have been cast, to have dealt its seal's damage (54158 for Insight, 31804
         * for Truth) in the two hits and none in the miss, else INVALID.
         *
         * `holyJudgement`: `87188: <n>/<n>/<n>, 53657: <n>/<n>/<n>`, in each step the heals of Enlightened Judgements
         * on him and the casts of Judgements of the Pure's haste. OK at `87188: 1/1/0, 53657: 1/1/0`: one of each for a
         * Judgement that hits, none for a miss. On the base of the wave the talents are answered by the Judgement's hit
         * and by the damage of its seal alike: BUG at `87188: 2/2/0, 53657: 2/2/0` (the base refuses a missed
         * Judgement already; what the row fixes is the double answer).
         */
        class PaladinHolyJudgement : public PaladinHolyScenario
        {
        public:
            PaladinHolyJudgement() : PaladinHolyScenario("paladin-holy-judgement", 2133, "holyJudgement") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return PaladinTalents(Appended(HolyPath(), { kEnlightenedRank1 }));
            }

            std::vector<uint32> KitSpells() const override
            {
                return Appended(HolyMasteryKit(), { kJudgementSpell, kSealOfInsight, kSealOfTruth });
            }

            std::vector<SpellPrint> Prints() const override { return JudgementPrints(); }

            void AfterStage(Player& p) override
            {
                m_rec.Note(std::string("he holds Enlightened Judgements rank 1: ") +
                           (p.HasSpell(kEnlightenedRank1) ? "yes" : "no") + ", Judgements of the Pure rank 3: " +
                           (p.HasSpell(54151) ? "yes" : "no"));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(WaitRead(kStepMs, kStepMs - 500));
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    DropForced();
                    reads["haste"] = Holds(p, kPureHaste);
                    return;
                }
                for (uint32 buff : { 53655u, 53656u, kPureHaste })
                {
                    p->Auras().RemoveAurasDueToSpell(buff);
                }
                HealthTo(*p, 50.0f);
                camel->SetHealth(camel->GetMaxHealth());
                HoldInCombat(*p, *camel);
                if (k < 2)
                {
                    reads["sealed"] = EnterSeal(*p, k == 0 ? kSealOfInsight : kSealOfTruth) ? 1 : 0;
                }
                else
                {
                    reads["sealed"] = Holds(p, kSealOfTruth);
                }
                ReadyAgain(*p, kJudgementSpell);
                SetMana(*p, p->GetMaxPower(POWER_MANA));
                ArmRolls(*p);
                if (k == 2)
                {
                    DropForced();
                    Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Miss);
                }
                reads["cast"] = int64(CastAsHandler(p, kJudgementSpell, camel, uint8(k + 1)));
                p->Combat().AttackStop();
                m_rec.Note("step " + U(k) + ": Judgement at the Camel under Seal of " +
                           (k == 0 ? "Insight" : "Truth") + (k == 2 ? ", its hit roll forced to a miss" : "") +
                           ": cast " + std::to_string(reads["cast"]));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(uint32(st.steps.size())) + " steps came of " +
                           U(kSteps) + ")";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "cast") != int64(kJudgementSpell) || Kept(st, k, "sealed") != 1)
                    {
                        return "INVALID(step " + U(k) + ": the Judgement was refused by the spellbook or his seal did "
                               "not hold)";
                    }
                }
                uint32 const strikes[3] = { kInsightJudgement, kTruthJudgement, kTruthJudgement };
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    size_t const dealt = HitLogs(k, strikes[k]).size();
                    if ((k < 2 && dealt == 0) || (k == 2 && dealt != 0))
                    {
                        return "INVALID(step " + U(k) + ": the Judgement " + (k < 2 ? "dealt no damage" : "was not a miss") +
                               ")";
                    }
                }
                std::vector<int64> heals;
                std::vector<int64> hastes;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    heals.push_back(int64(HealsBy(k, st.player, st.player, kEnlightenedHeal).count));
                    hastes.push_back(int64(CastsOf(k, kPureHaste)));
                }
                if (hastes[0] == 0 && hastes[1] == 0 && (Kept(st, 0, "haste") == 1 || Kept(st, 1, "haste") == 1))
                {
                    return "INVALID(the haste stands on him but no cast of it is in the packets)";
                }
                bool const ok = heals[0] == 1 && heals[1] == 1 && heals[2] == 0 && hastes[0] == 1 && hastes[1] == 1 &&
                                hastes[2] == 0;
                return "87188: " + Slashed(heals) + ", 53657: " + Slashed(hastes) + (ok ? "(OK: " : "(BUG: ") +
                       "each Judgement that hits heals him once for Enlightened Judgements and gives him the haste of "
                       "Judgements of the Pure once, whatever its seal; a Judgement that misses gives neither)";
            }

        private:
            /// A plain hit armed for each roll the next kRollSets casts of his make, whatever was armed before
            /// dropped, in both kinds: the melee-class rolls of a judgement and its seal's spells (hit, block, crit),
            /// the magic-class rolls of the seals' strikes (hit, resist, partial resist).
            static void ArmRolls(Player& p)
            {
                ForceCleanHit(p);
                for (uint32 set = 1; set < kRollSets; ++set)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                for (uint32 set = 0; set < kRollSets; ++set)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                }
            }

            /// His casts of `spell` in step k's packets: the SMSG_SPELL_GO of each, whatever it targets.
            uint32 CastsOf(uint32 k, uint32 spell) const
            {
                Trace::Roles const roles = m_rec.Roles();
                std::string const head = "spell=" + U(spell) + " ";
                uint32 found = 0;
                for (std::string const& window : StepWindows(k))
                {
                    for (Recorder::Seen const* seen : m_rec.SeenIn(window, SMSG_SPELL_GO))
                    {
                        std::string text;
                        if (seen && !seen->payload.empty() &&
                            Trace::DecodeSpellCast(true, &seen->payload[0], seen->payload.size(), roles, text) &&
                            text.compare(0, head.size(), head) == 0 && text.find(" caster=self ") != std::string::npos)
                        {
                            ++found;
                        }
                    }
                }
                return found;
            }
        };
    }

    void RegisterPaladinHolyJudgementScenarios(Runner& r)
    {
        r.Register(new PaladinHolyJudgement());
    }
}
