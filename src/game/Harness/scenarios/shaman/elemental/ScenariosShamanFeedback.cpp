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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "data/world/ObjectMgr.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanFeedback.cpp
 * @brief Feedback (1690): the Elemental Mastery cooldown a Lightning Bolt or a Chain Lightning cast cuts, by the rank he holds.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Elemental Mastery and its buff (16166, 64701), Lightning Bolt (403), Chain Lightning (421), Feedback
        /// ranks 1 and 3 (86183, 86185), the Elemental
        /// overload (77222), the Mastery passive (86478), the Elemental tree's primary spells (60188, 62099) and Precision (13843),
        /// as prints.py writes them from the client data.
        std::vector<SpellPrint> const& FeedbackPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 16166: 49 fields, fnv c11aae5e
                { 16166, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 52778975100931 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 17592186044419 }, { "eff1.EffectTriggerSpell", 64701 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 64701: 72 fields, fnv 604a9b35
                { 64701, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 24 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 28 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 403: 26 fields, fnv f4bb39fb
                { 403, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1060554932 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 421: 26 fields, fnv 03f68b44
                { 421, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 190 }, { "eff0.EffectBonusCoefficient", 1058155790 }, { "eff0.EffectChainAmplitude", 1060320051 }, { "eff0.EffectChainTargets", 3 }, { "eff0.EffectDieSides", 27 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 86183: 26 fields, fnv 11288053
                { 86183, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", -1000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 86185: 26 fields, fnv 093b0df9
                { 86185, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", -3000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77222: 49 fields, fnv ee333e33
                { 77222, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1073741824 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags2", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 86478: 26 fields, fnv d7de8265
                { 86478, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 60188: 49 fields, fnv 480072b3
                { 60188, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15 }, { "eff0.EffectSpellClassMask.Flags", 1178679974560771 }, { "eff0.EffectSpellClassMask.Flags2", 2654208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 62099: 72 fields, fnv 6ebbb652
                { 62099, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 24 }, { "eff0.EffectSpellClassMask.Flags", 17592186044419 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 27 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 24 }, { "eff1.EffectSpellClassMask.Flags2", 32768 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", -500 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 17592186044419 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1690 `shaman-feedback`: a level 85 dwarf shaman at 3000 spell power with one point in the Elemental tree, Precision
         * (13843), his spell crit at -100 and Feedback rank 3 (86185: 3 s a cast, put on him by call with him as its caster, lesson
         * 22), and three Camels in a row (A ten yards ahead, B and C four yards apart from it and each other, within Chain
         * Lightning's jump). Elemental Mastery (16166) is cast at the first step and its aura taken off by call: the spell is
         * disabled while its aura stands, and the removal starts its 180 s category cooldown, the engine's own write (the store
         * runs on time(NULL), which the harness does not advance); the scenario keeps the stored end of it; a cast cuts
         * the end by whole seconds, so the cut is the difference of the ends, whatever the real clock did between reads. Every act
         * is his triggered cast with his mana set to half its maximum, the Camel's health to its maximum and the spell's cooldown
         * taken off him by call. A step lasts 2 s, so that a bolt's flight lands in the step's windows. Steps:
         *  1. Elemental Mastery cast and its aura taken off, the cooldown's end kept;
         *  2-3. two Lightning Bolts (403) at A;
         *  4. a Chain Lightning (421) at A, which jumps to B and C;
         *  5. a settle, at whose read the end is read;
         *  6. rank 3 taken off him and rank 1 (86183: 1 s a cast) put on him, one Lightning Bolt at A;
         *  7. a settle, at whose read the end is read.
         *
         * `feedback`: `left=<the cooldown's seconds after the three casts>,rank1=<its seconds after the fourth>`, each the 180 s
         * of the cooldown less the cut the stored end shows. OK at `left=171,rank1=170`: the two bolts and the one Chain
         * Lightning (once for the cast, not for each of its three targets) cut 3 s each, and rank 1's bolt cuts 1 s more. The
         * master cuts nothing: BUG at `left=180,rank1=180`.
         */
        class ShamanFeedback : public ElementalProofScenario
        {
        public:
            ShamanFeedback() : ElementalProofScenario("shaman-feedback", 1690, "feedback") {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, 4.0f }, { 0.0f, 8.0f } };
            }

            void AfterStage(Player& p) override
            {
                ElementalProofScenario::AfterStage(p);
                PutAura(&p, kFeedbackRankThree, &p);
                m_rec.Note(U(kFeedbackRankThree) + " put on him with him as its caster: " + HolderOf(&p, kFeedbackRankThree));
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

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), FeedbackPrints().begin(), FeedbackPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k == kSettleA || k == kSettleB)
                    {
                        reads["end"] = StoredEnd(*p);
                        m_rec.Note("at the settle's read: Elemental Mastery's cooldown is " + std::string(reads["end"] >= 0 ? "stored" : "not stored"));
                    }
                    return;
                }
                reads["ran"] = 1;
                PutPrecision(*p);
                if (k == kStageStep)
                {
                    // Elemental Mastery cast for real: while its aura stands the store holds its infinity mark (the spell is
                    // disabled while active); the aura's removal by call starts the 180 s category cooldown through
                    // UnitCasting::SendCooldownEvent, the engine's own write that Feedback cuts
                    p->CastSpell(p, kElementalMastery, true);
                    reads["mastery"] = Holds(p, kElementalMastery);
                    reads["onHold"] = StoredEnd(*p) - int64(WorldClock::NowUnix()) > int64(SpellCooldownMgr::infinityCooldownDelayCheck) ? 1 : 0;
                    p->Auras().RemoveAurasDueToSpell(kElementalMastery);
                    reads["end0"] = StoredEnd(*p);
                    int64 const left = reads["end0"] - int64(WorldClock::NowUnix());
                    reads["started"] = reads["end0"] >= 0 && left >= kCooldownSeconds - 1 && left <= kCooldownSeconds ? 1 : 0;
                    reads["rank3"] = Holds(p, kFeedbackRankThree);
                    reads["total"] = kCooldownSeconds;
                    m_rec.Note(std::string("Elemental Mastery cast: its aura held ") + (reads["mastery"] ? "yes" : "no") +
                               ", its cooldown on hold while it stood " + (reads["onHold"] ? "yes" : "no") +
                               ", its 180 s cooldown started at the aura's removal " + (reads["started"] ? "yes" : "no"));
                    return;
                }
                if (k == kRankStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kFeedbackRankThree);
                    PutAura(p, kFeedbackRankOne, p);
                    reads["rank1"] = Holds(p, kFeedbackRankOne);
                    reads["rank3Gone"] = Holds(p, kFeedbackRankThree) ? 0 : 1;
                    m_rec.Note("rank 3 taken off him and rank 1 put on him: " + HolderOf(p, kFeedbackRankOne));
                }
                if (k == kSettleA || k == kSettleB)
                {
                    return;
                }
                uint32 const spell = k == kChainStep ? kChainLightning : kLightningBolt;
                HalfMana(*p);
                camel->SetHealth(camel->GetMaxHealth());
                p->Casting().RemoveSpellCooldown(spell, true);
                p->CastSpell(camel, spell, true);
                m_rec.Note("he casts " + U(spell) + " at A, triggered");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const total = Kept(st, kStageStep, "total");
                int64 const end0 = Kept(st, kStageStep, "end0");
                int64 const endA = Kept(st, kSettleA, "end");
                int64 const endB = Kept(st, kSettleB, "end");
                bool const stored = end0 >= 0 && endA >= 0 && endB >= 0;
                int64 const cutA = stored ? end0 - endA : 0;
                int64 const cutB = stored ? end0 - endB : 0;
                uint32 const bolts = HitsIn(kFirstBolt, kChainStep - 1, kLightningBolt);
                uint32 const chainHits = HitsIn(kChainStep, kSettleA, kChainLightning);
                uint32 const lastBolt = HitsIn(kRankStep, kSettleB, kLightningBolt);
                bool const staged = stored && Kept(st, kStageStep, "mastery") == 1 && Kept(st, kStageStep, "onHold") == 1 &&
                                    Kept(st, kStageStep, "started") == 1 && Kept(st, kStageStep, "rank3") == 1 && Kept(st, kRankStep, "rank1") == 1 &&
                                    Kept(st, kRankStep, "rank3Gone") == 1 && bolts == 2 && chainHits == 3 && lastBolt == 1;
                bool const ok = staged && cutA == kCutA && cutB == kCutB;
                std::string const line = "left=" + std::to_string(total - cutA) + ",rank1=" + std::to_string(total - cutB);
                std::string const detail =
                    "Feedback (86185: 3 s) takes 3 s off Elemental Mastery's cooldown at each Lightning Bolt and Chain Lightning cast, and rank 1 "
                    "(86183) 1 s; the stored end of the " + std::to_string(total) + " s cooldown fell " + std::to_string(cutA) + " s after two bolts and a "
                    "Chain Lightning (wanted " + std::to_string(kCutA) + ": the Chain Lightning once, not for each of its three targets) and " +
                    std::to_string(cutB) + " s after rank 1's bolt (wanted " + std::to_string(kCutB) + "); the staging held, the cooldown stored, rank 3 "
                    "and then rank 1 held, two bolts hit once each, the Chain Lightning hit three Camels and rank 1's bolt hit once: " +
                    (staged ? "yes" : "no") + " (bolts " + U(bolts) + ", chain hits " + U(chainHits) + ", last bolt " + U(lastBolt) + ")";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kElementalMastery = 16166;
            static constexpr uint32 kFeedbackRankOne = 86183;
            static constexpr uint32 kFeedbackRankThree = 86185;
            static constexpr time_t kCooldownSeconds = 180;        ///< Elemental Mastery's category cooldown
            static constexpr int64 kCutA = 9;                      ///< three casts of 3 s
            static constexpr int64 kCutB = 10;                     ///< and one cast of 1 s
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kStageStep = 0;
            static constexpr uint32 kFirstBolt = 1;
            static constexpr uint32 kChainStep = 3;
            static constexpr uint32 kSettleA = 4;
            static constexpr uint32 kRankStep = 5;
            static constexpr uint32 kSettleB = 6;
            static constexpr uint32 kSteps = 7;

            /// The end of Elemental Mastery's stored cooldown in seconds on the clock the store keeps; -1 when the store holds none.
            /// Only differences of it are judged or printed.
            static int64 StoredEnd(Player& p)
            {
                SpellCooldowns const& held = p.Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                SpellCooldowns::const_iterator const found = held.find(kElementalMastery);
                return found == held.end() ? -1 : int64(found->second.endMs) / 1000;
            }
        };
    }

    void RegisterShamanFeedbackScenarios(Runner& r)
    {
        r.Register(new ShamanFeedback());
    }
}
