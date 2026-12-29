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
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <cstdlib>
#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosPaladinRetributionGlyphKit.cpp
 * @brief The scenario of the Retribution glyphs and Sanctified Wrath (2088): the glyphs of Templar's Verdict and of
 * Judgement (the damage they add), of Seal of Truth (the expertise), the four glyphs that halve a seal's cost, and
 * the cooldown Sanctified Wrath's third rank takes off Avenging Wrath. Each is a generic modifier the engine
 * already applies: the line reads the same on every tree.
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        /// The fingerprints of what scenario 2088 casts, teaches or puts on him beyond the base prints (the seals, the
        /// auras and what they trigger): Templar's Verdict (85256), Judgement (20271) and the three it casts
        /// (Judgement of Truth 31804, of Righteousness 20187, of Justice and Insight 54158), the glyphs of Templar's
        /// Verdict (63220), of Judgement (54922) and of Seal of Truth (56416), the four seal cost glyphs (Truth 57947,
        /// Righteousness 89401, Justice 57954, Insight 57979), Avenging Wrath (31884), Sanctified Wrath's aura (57318)
        /// and its three ranks (53375, 90286, 53376), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& RetributionGlyphKitPrints()
        {
            static std::vector<SpellPrint> const prints = PaladinPrints(
            {
// 85256: 26 fields, fnv a7931d17
{ 85256, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20271: 26 fields, fnv cea984e9
{ 20271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31804: 26 fields, fnv f546586c
{ 31804, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1046764061 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20187: 49 fields, fnv 9cdb474d
{ 20187, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050924810 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 108 }, { "eff2.EffectBonusCoefficient", 1030590824 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1099956224 }, { "eff2.EffectIndex", 2 } } },
// 54158: 26 fields, fnv 78e37b50
{ 54158, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1048576000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63220: 26 fields, fnv 924135c2
{ 63220, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags2", 8192 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54922: 26 fields, fnv 9553cb0e
{ 54922, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56416: 26 fields, fnv e7510424
{ 56416, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 2305851805306716160 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57947: 26 fields, fnv bc0d85dd
{ 57947, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89401: 26 fields, fnv 6d3db699
{ 89401, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 2305843009213693952 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57954: 26 fields, fnv 720e2b71
{ 57954, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", -9223372036854775807 - 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57979: 26 fields, fnv 69567777
{ 57979, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 144115188075855872 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31884: 72 fields, fnv 24166043
{ 31884, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 136 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.EffectSpellClassMask.Flags", 549755813888 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 57318: 26 fields, fnv ae6fe1ae
{ 57318, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 262 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 549755813888 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53375: 49 fields, fnv 94932fc6
{ 53375, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -20000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 35184372088832 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 549755813888 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 90286: 49 fields, fnv c31e4dce
{ 90286, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -40000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 35184372088832 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 549755813888 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53376: 49 fields, fnv 779f77be
{ 53376, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -60000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 35184372088832 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 549755813888 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2088 `paladin-retribution-glyph-kit`: a level 85 human paladin with no talents, taught Templar's Verdict,
         * Judgement, Avenging Wrath and Sanctified Wrath's third rank (53376), a two-hander (3.6 s) in his hands held
         * to one damage, and a Camel three yards ahead. Nine steps 2.5 s apart, each acting at its start; the glyphs
         * are put on him by call (PutAura, he their caster) and taken off again after the read they belong to:
         *  - 1 and 2: Templar's Verdict with 3 Holy Power spent, without and with Glyph of Templar's Verdict (63220:
         *    +15 percent on the spell's mask), every roll a plain hit, the Camel's armor off: the two hits;
         *  - 3 and 4: Judgement under Seal of Justice (its hit 54158), without and with Glyph of Judgement (54922: +10
         *    percent on the judgements' mask): the two hits;
         *  - 5: his expertise with no seal, then with Glyph of Seal of Truth (56416: +10 on the seal's second effect,
         *    which the mask holds for Truth and Righteousness) put on him first and Seal of Truth, of Righteousness and
         *    of Justice entered in turn: what each adds to the expertise he had;
         *  - 6: each seal's cost percent as his spell modifiers make it (SPELLMOD_COST, 100 at none) with the cost
         *    glyph of the seal on him (Truth 57947, Righteousness 89401, Justice 57954, Insight 57979: -50 percent on
         *    the seal's own mask) and with the glyph of the next seal in the list;
         *  - 7: Avenging Wrath cast as the cast handler makes it with the third rank known: the whole seconds its store
         *    holds (180 s less the rank's 60), read against the clock;
         *  - 8: the rank taken off him by call (Player::removeSpell) and the same cast again: its 180 s.
         *
         * `retributionGlyphKit`: `tv=<hundredths of the hit with the glyph over the hit without>,jd=<the same for
         * Judgement>,expertise=<Truth>/<Righteousness>/<Justice>,cost=<Truth>/<Righteousness>/<Justice>/<Insight>
         * (percent, own glyph) and the other seals' (percent, the next seal's glyph),wrath=<seconds with the
         * rank>/<seconds without>`; a ratio or a count of seconds is the number wanted when the read fits it (the
         * ratio within 2 points of the hit, the seconds within 1) and what was read otherwise. OK at `tv=115,jd=110,
         * expertise=10/10/0,cost=50/50/50/50:100/100/100/100,wrath=120/180` (one line): the four glyphs and the rank
         * are generic modifiers of 15595's data, so the line reads the same on master and on the head (OK on both
         * trees). INVALID when a cast was refused, a hit was not one plain log or a store held no cooldown.
         */
        class PaladinRetributionGlyphKit : public PaladinSealScenario
        {
        public:
            PaladinRetributionGlyphKit()
                : PaladinSealScenario("paladin-retribution-glyph-kit", 2088, "retributionGlyphKit") {}

        protected:
            /// Templar's Verdict, Judgement, Avenging Wrath and the third rank of Sanctified Wrath: his stage teaches
            /// them.
            std::vector<uint32> KitSpells() const override
            {
                return { kTemplarsVerdict, kJudgement, kAvengingWrath, kRankThree };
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

            std::vector<SpellPrint> Prints() const override { return RetributionGlyphKitPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    // every roll of the act was made by its read, 300 ms after it: what is left armed is dropped
                    DropForced();
                    return;
                }
                if (!p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                switch (k)
                {
                    case kSetupStep:
                        SealsOff(*p);
                        reads["ranked"] = p->HasSpell(kRankThree) ? 1 : 0;
                        reads["held"] = int64(HoldWeaponDamage(*p));
                        m_rec.Note(std::string("his rank of Sanctified Wrath: ") +
                                   (reads["ranked"] ? "known" : "not known"));
                        break;
                    case kVerdictStep:
                    case kVerdictGlyphStep:
                        VerdictAct(*p, *camel, k, reads);
                        break;
                    case kJudgementStep:
                    case kJudgementGlyphStep:
                        JudgementAct(*p, *camel, k, reads);
                        break;
                    case kExpertiseStep:
                        ExpertiseAct(*p, reads);
                        break;
                    case kCostStep:
                        CostAct(*p, reads);
                        break;
                    case kWrathStep:
                    case kWithoutRankStep:
                        WrathAct(*p, k, reads);
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " +
                           U(uint32(kSteps)) + ")";
                }
                if (!m_hands || Kept(st, kSetupStep, "ranked") != 1)
                {
                    return "INVALID(his two-hander or his rank of Sanctified Wrath did not hold; the notes name which)";
                }
                for (uint32 k : { kVerdictStep, kVerdictGlyphStep, kJudgementStep, kJudgementGlyphStep, kWrathStep,
                                  kWithoutRankStep })
                {
                    if (Kept(st, k, "cast") == 0)
                    {
                        return "INVALID(the spellbook refused the cast of step " + U(k) + ")";
                    }
                }

                if (Kept(st, kWrathStep, "aura") != 1 || Kept(st, kWithoutRankStep, "aura") != 0)
                {
                    return "INVALID(the rank's aura did not stand at the first cast of Avenging Wrath or stood at the "
                           "second)";
                }

                // the two hits of Templar's Verdict and of Judgement, each one plain log
                int64 hits[4] = { 0, 0, 0, 0 };
                uint32 const hitSteps[4] = { kVerdictStep, kVerdictGlyphStep, kJudgementStep, kJudgementGlyphStep };
                uint32 const hitSpells[4] = { kTemplarsVerdict, kTemplarsVerdict, kJudgementHit, kJudgementHit };
                for (uint32 i = 0; i < 4; ++i)
                {
                    std::vector<HitLog> const logs = HitLogs(hitSteps[i], hitSpells[i]);
                    if (logs.size() != 1 || logs[0].crit || logs[0].absorb || logs[0].resist || !logs[0].damage)
                    {
                        return "INVALID(the cast of step " + U(hitSteps[i]) + " is not one plain hit: " +
                               U(uint32(logs.size())) + " damage logs)";
                    }
                    hits[i] = int64(logs[0].damage);
                }
                std::string const tv = RatioText(hits[0], hits[1], kVerdictGlyphPercent);
                std::string const jd = RatioText(hits[2], hits[3], kJudgementGlyphPercent);

                // the expertise each seal adds with the glyph on him
                int64 const base = Kept(st, kExpertiseStep, "base");
                std::string const expertise = std::to_string(Kept(st, kExpertiseStep, "truth") - base) + "/" +
                                              std::to_string(Kept(st, kExpertiseStep, "righteousness") - base) + "/" +
                                              std::to_string(Kept(st, kExpertiseStep, "justice") - base);
                bool const expertiseOk = Kept(st, kExpertiseStep, "glyph") == base &&
                                         Kept(st, kExpertiseStep, "truth") == base + kGlyphExpertise &&
                                         Kept(st, kExpertiseStep, "righteousness") == base + kGlyphExpertise &&
                                         Kept(st, kExpertiseStep, "justice") == base;

                // the cost percent each seal's glyph leaves, and the next seal's, as the modifiers make them
                std::string own;
                std::string other;
                bool costOk = true;
                for (uint32 i = 0; i < kSealCount; ++i)
                {
                    int64 const mine = Kept(st, kCostStep, (std::string("own") + U(i)).c_str());
                    int64 const next = Kept(st, kCostStep, (std::string("other") + U(i)).c_str());
                    own += (i ? "/" : "") + std::to_string(mine);
                    other += (i ? "/" : "") + std::to_string(next);
                    costOk = costOk && mine == kHalvedCost && next == kFullCost;
                }
                costOk = costOk && Kept(st, kCostStep, "none") == kFullCost;

                // the seconds Avenging Wrath's store holds with the rank and without it
                int64 const withRank = Kept(st, kWrathStep, "left");
                int64 const without = Kept(st, kWithoutRankStep, "left");
                if (withRank == -1 || without == -1)
                {
                    return "INVALID(his store held no cooldown of Avenging Wrath after the cast of step " +
                           U(withRank == -1 ? kWrathStep : kWithoutRankStep) + ")";
                }
                std::string const wrath = SecondsText(withRank, kWrathSeconds) + "/" +
                                          SecondsText(without, kPlainWrathSeconds);

                std::string const value = "tv=" + tv + ",jd=" + jd + ",expertise=" + expertise + ",cost=" + own + ":" +
                                          other + ",wrath=" + wrath;
                bool const ok = tv == std::to_string(100 + kVerdictGlyphPercent) &&
                                jd == std::to_string(100 + kJudgementGlyphPercent) && expertiseOk && costOk &&
                                wrath == std::to_string(kWrathSeconds) + "/" + std::to_string(kPlainWrathSeconds);
                std::string const detail =
                    "Glyph of Templar's Verdict adds 15 percent to the verdict's hit (" + std::to_string(hits[0]) +
                    " to " + std::to_string(hits[1]) + ") and Glyph of Judgement 10 percent to the judgement's (" +
                    std::to_string(hits[2]) + " to " + std::to_string(hits[3]) + "); Glyph of Seal of Truth gives 10 "
                    "expertise under Truth and Righteousness and none under Justice; each seal's glyph halves its own "
                    "cost and no other's; Sanctified Wrath's third rank takes 60 s off Avenging Wrath's 180";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// A spell modifier read: what his modifiers of `op` make of `value` for `spell`.
            static int64 Modified(Player& p, uint32 spell, SpellModOp op, int32 value)
            {
                if (SpellModMgr* mods = p.GetSpellMods())
                {
                    mods->ApplySpellMod(spell, op, value);
                }
                return int64(value);
            }

            /// The whole seconds `p`'s store holds for `spell` against the clock now; -1 when it holds none.
            static int64 StoredLeft(Player& p, uint32 spell)
            {
                SpellCooldowns const& stored = p.Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                SpellCooldowns::const_iterator held = stored.find(spell);
                return held == stored.end() ? -1 : (held->second.endMs - WorldClock::NowUnixMs()) / 1000;
            }

            /// The percent `with` is of `without` as the line prints it: `wanted` when `with` is within kSlack of
            /// `wanted` percent more than `without`, else the percent it is (rounded).
            static std::string RatioText(int64 without, int64 with, int32 wanted)
            {
                int64 const wantedHit = without * (100 + wanted) / 100;
                if (std::llabs(with - wantedHit) <= kSlack)
                {
                    return std::to_string(100 + wanted);
                }
                return std::to_string(without ? (with * 100 + without / 2) / without : 0);
            }

            /// `wanted` when `seconds` is within a second of it (the stored cooldown is read against a wall clock that
            /// may turn between the cast and the read), else `seconds`.
            static std::string SecondsText(int64 seconds, int64 wanted)
            {
                return std::to_string(std::llabs(seconds - wanted) <= 1 ? wanted : seconds);
            }

            /// Templar's Verdict at the Camel with 3 Holy Power, its armor off and a plain hit armed, the glyph of the
            /// verdict on him at the second of the two steps and taken off after the cast.
            void VerdictAct(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                camel.SetHealth(camel.GetMaxHealth());
                NoArmor(camel);
                HoldInCombat(p, camel);
                ReadyCast(p, kTemplarsVerdict);
                HoldWeaponDamage(p);
                bool const glyph = k == kVerdictGlyphStep;
                if (glyph)
                {
                    PutAura(&p, kVerdictGlyph, &p);
                }
                reads["glyph"] = Holds(&p, kVerdictGlyph);
                SetHolyPower(p, kMaxHolyPower);
                ForceCleanHit(p);
                reads["cast"] = CastAsHandler(&p, kTemplarsVerdict, &camel, uint8(k + 1)) ? 1 : 0;
                DropForced();
                p.Combat().AttackStop();
                p.Auras().RemoveAurasDueToSpell(kVerdictGlyph);
                m_rec.Note("step " + U(k) + ": Templar's Verdict, the glyph " + (glyph ? "on him" : "off him") +
                           ", the cast " + (reads["cast"] ? "was taken" : "was refused by the spellbook"));
            }

            /// Judgement under Seal of Justice at the Camel (its hit 54158), the glyph of Judgement on him at the
            /// second of the two steps and taken off after the cast.
            void JudgementAct(Player& p, Creature& camel, uint32 k, std::map<std::string, int64>& reads)
            {
                camel.SetHealth(camel.GetMaxHealth());
                if (k == kJudgementStep)
                {
                    SealsOff(p);
                    reads["seal"] = EnterSeal(p, kSealOfJustice) ? 1 : 0;
                }
                bool const glyph = k == kJudgementGlyphStep;
                if (glyph)
                {
                    PutAura(&p, kJudgementGlyph, &p);
                }
                reads["glyph"] = Holds(&p, kJudgementGlyph);
                ReadyCast(p, kJudgement);
                ArmSealRolls(p);
                reads["cast"] = CastAsHandler(&p, kJudgement, &camel, uint8(k + 1)) ? 1 : 0;
                p.Combat().AttackStop();
                p.Auras().RemoveAurasDueToSpell(kJudgementGlyph);
                m_rec.Note("step " + U(k) + ": Judgement under Seal of Justice, the glyph " +
                           (glyph ? "on him" : "off him") + ", the cast " +
                           (reads["cast"] ? "was taken" : "was refused by the spellbook"));
            }

            /// His expertise with no seal, with Glyph of Seal of Truth on him, and with each of three seals entered
            /// after it; the glyph and the seals taken off again.
            void ExpertiseAct(Player& p, std::map<std::string, int64>& reads)
            {
                SealsOff(p);
                reads["base"] = int64(p.GetUInt32Value(PLAYER_EXPERTISE));
                PutAura(&p, kTruthGlyph, &p);
                reads["glyph"] = int64(p.GetUInt32Value(PLAYER_EXPERTISE));
                struct Entry
                {
                    uint32 seal;
                    char const* key;
                };
                for (Entry const& entry : { Entry{ kSealOfTruth, "truth" },
                                            Entry{ kSealOfRighteousness, "righteousness" },
                                            Entry{ kSealOfJustice, "justice" } })
                {
                    SealsOff(p);
                    reads[std::string(entry.key) + "Held"] = EnterSeal(p, entry.seal) ? 1 : 0;
                    reads[entry.key] = int64(p.GetUInt32Value(PLAYER_EXPERTISE));
                }
                SealsOff(p);
                p.Auras().RemoveAurasDueToSpell(kTruthGlyph);
                m_rec.Note("his expertise " + U(uint32(reads["base"])) + " with no seal, " + U(uint32(reads["glyph"])) +
                           " with the glyph alone, " + U(uint32(reads["truth"])) + " under Truth, " +
                           U(uint32(reads["righteousness"])) + " under Righteousness and " +
                           U(uint32(reads["justice"])) + " under Justice");
            }

            /// Each seal's cost percent (100 at none) with its own cost glyph on him and with the next seal's glyph,
            /// and with no glyph at all.
            void CostAct(Player& p, std::map<std::string, int64>& reads)
            {
                reads["none"] = Modified(p, kSealOfTruth, SPELLMOD_COST, kFullCost);
                for (uint32 i = 0; i < kSealCount; ++i)
                {
                    uint32 const next = (i + 1) % kSealCount;
                    PutAura(&p, kCostGlyphs[i], &p);
                    reads[std::string("own") + U(i)] = Modified(p, kSeals[i], SPELLMOD_COST, kFullCost);
                    reads[std::string("other") + U(i)] = Modified(p, kSeals[next], SPELLMOD_COST, kFullCost);
                    p.Auras().RemoveAurasDueToSpell(kCostGlyphs[i]);
                }
                m_rec.Note("the seals' cost percent with their glyphs: " + U(uint32(reads["own0"])) + ", " +
                           U(uint32(reads["own1"])) + ", " + U(uint32(reads["own2"])) + " and " +
                           U(uint32(reads["own3"])));
            }

            /// Avenging Wrath cast at himself as the cast handler makes it (its cooldown, its category's and the
            /// global cooldown off first, his mana full), the whole seconds its store holds read at once; the rank
            /// taken off him by call first at the second of the two steps.
            void WrathAct(Player& p, uint32 k, std::map<std::string, int64>& reads)
            {
                if (k == kWithoutRankStep)
                {
                    p.removeSpell(kRankThree, false, false);
                    p.Auras().RemoveAurasDueToSpell(kRankThree);
                    reads["ranked"] = p.HasSpell(kRankThree) ? 1 : 0;
                }
                else if (!p.Auras().HasAura(kRankThree))
                {
                    // the stage teaches the rank, whose passive aura the learn casts; one that did not land is put on
                    // him by call (he its caster) so that the cast reads the modifier
                    PutAura(&p, kRankThree, &p);
                    m_rec.Note("the rank's aura did not stand after the teach: put on him by call");
                }
                reads["aura"] = Holds(&p, kRankThree);
                p.Auras().RemoveAurasDueToSpell(kAvengingWrath);
                ReadyCast(p, kAvengingWrath);
                reads["cast"] = CastAsHandler(&p, kAvengingWrath, &p, uint8(k + 1)) ? 1 : 0;
                reads["left"] = StoredLeft(p, kAvengingWrath);
                m_rec.Note("step " + U(k) + ": Avenging Wrath, the cast " +
                           (reads["cast"] ? "was taken" : "was refused by the spellbook") + ", the rank " +
                           (p.HasSpell(kRankThree) ? "known" : "not known"));
            }

            static constexpr uint32 kTemplarsVerdict = 85256;
            static constexpr uint32 kJudgementHit = 54158;
            static constexpr uint32 kAvengingWrath = 31884;
            static constexpr uint32 kRankThree = 53376;
            /// The glyphs: of Templar's Verdict (+15 percent), of Judgement (+10 percent), of Seal of Truth (+10
            /// expertise) and the four that halve a seal's cost, in the order of the seals: Truth, Righteousness,
            /// Justice, Insight.
            static constexpr uint32 kVerdictGlyph = 63220;
            static constexpr uint32 kJudgementGlyph = 54922;
            static constexpr uint32 kTruthGlyph = 56416;
            static constexpr uint32 kSealCount = 4;
            static constexpr uint32 kCostGlyphs[kSealCount] = { 57947, 89401, 57954, 57979 };
            static constexpr uint32 kSeals[kSealCount] =
            {
                kSealOfTruth, kSealOfRighteousness, kSealOfJustice, kSealOfInsight
            };
            static constexpr int32 kVerdictGlyphPercent = 15;
            static constexpr int32 kJudgementGlyphPercent = 10;
            static constexpr int64 kGlyphExpertise = 10;
            /// A cost in percent: whole, and with a glyph of -50.
            static constexpr int32 kFullCost = 100;
            static constexpr int32 kHalvedCost = 50;
            /// Avenging Wrath's cooldown in seconds: 180 s, and with the third rank's -60000 ms.
            static constexpr int64 kPlainWrathSeconds = 180;
            static constexpr int64 kWrathSeconds = 120;
            /// The points a glyph's hit may be off the engine's own reckoning of it.
            static constexpr int64 kSlack = 2;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kSetupStep = 0;
            static constexpr uint32 kVerdictStep = 1;
            static constexpr uint32 kVerdictGlyphStep = 2;
            static constexpr uint32 kJudgementStep = 3;
            static constexpr uint32 kJudgementGlyphStep = 4;
            static constexpr uint32 kExpertiseStep = 5;
            static constexpr uint32 kCostStep = 6;
            static constexpr uint32 kWrathStep = 7;
            static constexpr uint32 kWithoutRankStep = 8;
            static constexpr size_t kSteps = 9;

            bool m_hands = false;
        };
    }

    void RegisterPaladinRetributionGlyphKitScenarios(Runner& r)
    {
        r.Register(new PaladinRetributionGlyphKit());
    }
}
