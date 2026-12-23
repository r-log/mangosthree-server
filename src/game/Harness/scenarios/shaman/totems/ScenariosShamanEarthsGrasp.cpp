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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanEarthsGrasp.cpp
 * @brief Earth's Grasp's scenario (1693): the root the Earthbind Totem casts when it is set down.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Earthbind Totem (2484), its passive (6474) and the Earthbind it triggers (3600), Earth's Grasp
        /// ranks 1 and 2 (51483, 51485), its root (64695) and Hit Me (100446), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& GraspPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 2484: 26 fields, fnv 0dc5573a
{ 2484, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2630 }, { "eff0.EffectMiscValue_1", 81 }, { "eff0.ImplicitTarget_0", 41 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 6474: 26 fields, fnv cfeeefc2
{ 6474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 3600 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3600: 26 fields, fnv 77354e88
{ 3600, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51483: 26 fields, fnv eccd251b
{ 51483, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 576460752304472064 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 51485: 26 fields, fnv 6ab7709b
{ 51485, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectSpellClassMask.Flags", 576460752304472064 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 64695: 26 fields, fnv 6ca6fb60
{ 64695, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 100446: 72 fields, fnv d831e1e8
{ 100446, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 184 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 186 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            };
            return prints;
        }

        /**
         * S1693 `shaman-earths-grasp`: a level 85 dwarf shaman at 3000 spell power (his crit taken to none) and three Camels with
         * Hit Me (+20 percent spell hit for whoever casts at it, so that no root misses): A 5 yards ahead of him, B 3 yards beside
         * A, both about 4 to 7 yards from the totem (it stands 3 yards from him), and the distant one 20 yards ahead, beyond the
         * root's 10 yards. He drops one totem with no rank of Earth's Grasp first; then the talent is put on him by call with him
         * as its caster: rank 2 (51485) first, rank 1 (51483) after. Each Earthbind Totem is his triggered cast of its summon (2484, whose totem casts 64695 as its second
         * spell); the summon's cooldown is taken off him by call before each drop (the store runs on time(NULL), which the harness
         * does not advance), and each totem is ended once it is read. A drop is read at the step after it, 2 s later (the root lasts 5 s).
         * Steps, each a wait whose act is named:
         *  1. no rank held; Earthbind Totem dropped;
         *  2. the drop read (no root wanted); the totem ended and the roots taken off; rank 2 put on him; Earthbind Totem
         *     dropped;
         *  3. the drop read (what each Camel holds of 64695: its presence and, for A, its duration within the 5 s of the data);
         *     the totem ended and the roots taken off; rank 2 taken off him and rank 1 put on him; the first of ten drops;
         *  4-12. each reads the drop before it (the roots, then taken off) and ends the totem; each but the last drops again;
         *  13. the tenth drop read; the totem ended.
         *
         * `grasp`: `none=<Camels rooted by the drop with no rank>/<Camels>,rank2=<Camels rooted by the drop>/<Camels>,rank1=<drops of
         * the ten that rooted A>`. OK at `none=0/3` (no rank, no root), `rank2=2/3` (A and
         * B, the Camels inside the 10 yards, hold the root; the distant one never does) and `rank1=<n>` with n counted, never judged
         * (the chance is 50 percent: the roll is the totem's cast check); every drop of rank 1 roots A and B together or neither
         * and never the distant Camel, which the detail's pairs and distant counts judge. With the world at 22.16.033 the master's
         * totem casts its root at every drop, its owner's rank or none: BUG at `none=2/3,rank2=2/3,rank1=10` (at 22.16.032 it
         * cast none).
         */
        class ShamanEarthsGrasp : public ShamanProofScenario
        {
        public:
            ShamanEarthsGrasp() : ShamanProofScenario("shaman-earths-grasp", 1693, "grasp") {}

        protected:
            float TargetDistance() const override { return kAheadYards; }
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kBesideYards }, { kFarYards, 0.0f } };
            }
            uint32 TargetAura() const override { return kHitMe; }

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
                for (SpellPrint const& print : GraspPrints())
                {
                    bool held = false;
                    for (SpellPrint const& have : prints)
                    {
                        held = held || have.spell == print.spell;
                    }
                    if (!held)
                    {
                        prints.push_back(print);
                    }
                }
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camelA) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                Creature* camelB = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                Creature* camelFar = st.targets.size() > 2 ? Get(st.targets[2]) : NULL;
                reads["camels"] = camelA && camelB && camelFar ? 1 : 0;
                if (!camelA || !camelB || !camelFar)
                {
                    return;
                }
                if (k == kFirstStep)
                {
                    reads["bare"] = !Holds(p, kRankTwo) && !Holds(p, kRankOne) ? 1 : 0;
                    m_rec.Note(std::string("no rank of Earth's Grasp on him: ") + (reads["bare"] ? "yes" : "no"));
                    Drop(*p);
                    return;
                }
                bool const rankTwoRead = k == kRankTwoReadStep;
                ReadRoots(reads, camelA, camelB, camelFar, rankTwoRead);
                Totem* standing = FirstTotem(*p);
                reads["entry"] = standing ? int64(standing->GetEntry()) : 0;
                m_rec.Note(TotemText(ReadTotem(standing)));
                EndTotems(p);
                for (Creature* camel : { camelA, camelB, camelFar })
                {
                    camel->Auras().RemoveAurasDueToSpell(kRoot);
                }
                if (k == kNoneReadStep)
                {
                    PutAura(p, kRankTwo, p);
                    reads["rank"] = Holds(p, kRankTwo);
                    m_rec.Note(U(kRankTwo) + " put on him with him as its caster: " + HolderOf(p, kRankTwo));
                }
                if (rankTwoRead)
                {
                    p->Auras().RemoveAurasDueToSpell(kRankTwo);
                    PutAura(p, kRankOne, p);
                    reads["rankOne"] = Holds(p, kRankOne);
                    m_rec.Note(U(kRankTwo) + " taken off him and " + U(kRankOne) + " put on him: " + HolderOf(p, kRankOne));
                }
                if (k != kLastStep)
                {
                    Drop(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const staged = Kept(st, kFirstStep, "camels") == 1 && Kept(st, kFirstStep, "bare") == 1 &&
                                    Kept(st, kNoneReadStep, "rank") == 1 && Kept(st, kRankTwoReadStep, "rankOne") == 1;
                int64 const none = Kept(st, kNoneReadStep, "a") + Kept(st, kNoneReadStep, "b") + Kept(st, kNoneReadStep, "distant");
                int64 const rooted = Kept(st, kRankTwoReadStep, "a") + Kept(st, kRankTwoReadStep, "b") + Kept(st, kRankTwoReadStep, "distant");
                int64 const timed = Kept(st, kRankTwoReadStep, "timed");
                int64 n = 0;
                int64 pairs = 0;
                int64 distantRoots = 0;
                for (uint32 k = kRankTwoReadStep + 1; k <= kLastStep; ++k)
                {
                    n += Kept(st, k, "a") == 1 ? 1 : 0;
                    pairs += Kept(st, k, "a") == Kept(st, k, "b") ? 1 : 0;
                    distantRoots += Kept(st, k, "distant");
                }
                bool const totems = Kept(st, kNoneReadStep, "entry") == int64(kEarthbindTotem) &&
                                    Kept(st, kRankTwoReadStep, "entry") == int64(kEarthbindTotem) && Kept(st, kLastStep, "entry") == int64(kEarthbindTotem);
                bool const two = Kept(st, kRankTwoReadStep, "a") == 1 && Kept(st, kRankTwoReadStep, "b") == 1 && Kept(st, kRankTwoReadStep, "distant") == 0 && timed == 1;
                bool const ones = pairs == kDrops && distantRoots == 0;
                bool const ok = staged && totems && none == 0 && two && ones;
                std::string const value = "none=" + std::to_string(none) + "/3,rank2=" + std::to_string(rooted) + "/3,rank1=" + std::to_string(n);
                std::string const detail =
                    "Earth's Grasp (" + U(kRankTwo) + ", " + U(kRankOne) + ") has the Earthbind Totem cast " + U(kRoot) + " when it is set down, a root of "
                    "5 s on the enemies within 10 yards of it: with no rank never (" + std::to_string(none) + " Camels rooted), rank 2 always (the Camels 5 yards from the drop held it, the one 20 yards off did "
                    "not), rank 1 on its 50 percent roll, " + std::to_string(n) + " of the ten drops, counted and not judged; every rank 1 drop rooted both close "
                    "Camels or neither (" + std::to_string(pairs) + " of " + std::to_string(kDrops) + ") and never the distant one (" + std::to_string(distantRoots) +
                    " roots); the staging held, the totem was the Earthbind Totem both times and the root lasted within its 5 s: " +
                    (staged && totems && timed == 1 ? "yes" : "no");
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kEarthbindTotemSpell = 2484;
            static constexpr uint32 kRankOne = 51483;
            static constexpr uint32 kRankTwo = 51485;
            static constexpr uint32 kRoot = 64695;
            static constexpr uint32 kHitMe = 100446;
            static constexpr int32 kRootMs = 5000;
            static constexpr float kAheadYards = 5.0f;
            static constexpr float kBesideYards = 3.0f;
            static constexpr float kFarYards = 15.0f;
            static constexpr uint32 kStepMs = 1000;
            static constexpr uint32 kFirstStep = 0;
            static constexpr uint32 kNoneReadStep = 1;
            static constexpr uint32 kRankTwoReadStep = 2;
            static constexpr uint32 kLastStep = 12;
            static constexpr int64 kDrops = 10;
            static constexpr size_t kSteps = 13;

            /// The Earthbind Totem's summon cast by him at himself, triggered, its cooldown taken off him first (the cast starts the
            /// spell's recovery, which would refuse the next drop).
            void Drop(Player& p)
            {
                p.Casting().RemoveSpellCooldown(kEarthbindTotemSpell, true);
                DropTotem(p, kEarthbindTotemSpell);
            }

            /// What each Camel holds of the root: `a`, `b` and `distant` (1 or 0) and, at the first read, whether A's holder has time
            /// left within the root's 5 s (`timed`).
            void ReadRoots(std::map<std::string, int64>& reads, Creature* camelA, Creature* camelB, Creature* camelFar, bool timed)
            {
                reads["a"] = Holds(camelA, kRoot);
                reads["b"] = Holds(camelB, kRoot);
                reads["distant"] = Holds(camelFar, kRoot);
                if (timed)
                {
                    SpellAuraHolder* holder = camelA->Auras().GetSpellAuraHolder(kRoot);
                    int32 const left = holder ? holder->GetAuraDuration() : 0;
                    reads["timed"] = holder && left > 0 && left <= kRootMs ? 1 : 0;
                    m_rec.Note(std::string("A's root has time left within its 5 s: ") + (reads["timed"] ? "yes" : "no"));
                }
                m_rec.Note("64695 held by A " + std::to_string(reads["a"]) + ", by B " + std::to_string(reads["b"]) + ", by the distant Camel " +
                           std::to_string(reads["distant"]));
            }
        };
    }

    void RegisterShamanEarthsGraspScenarios(Runner& r)
    {
        r.Register(new ShamanEarthsGrasp());
    }
}
