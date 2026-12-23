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
 * @file ScenariosShamanLavaFlows.cpp
 * @brief Lava Flows (1687): the spell haste a dispelled Flame Shock gives its shaman, by the rank he holds.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Flame Shock (8050), Lava Flows ranks 1 to 3 (51480, 51481, 51482) and the haste they cast (65264),
        /// the Elemental overload (77222), the Mastery passive (86478), the Elemental tree's primary spells (60188, 62099) and
        /// Precision (13843), as prints.py writes them from the client data (64694 and 65263, which the old table named for
        /// ranks 1 and 2, are not in the 4.3.4 data).
        std::vector<SpellPrint> const& LavaFlowsPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 8050: 49 fields, fnv 82ea7a2a
                { 8050, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 21 }, { "eff0.EffectBonusCoefficient", 1046160081 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectBonusCoefficient", 1036831949 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 51480: 72 fields, fnv c5f22242
                { 51480, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 268435456 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.EffectSpellClassMask.Flags", 17592186044416 }, { "eff1.EffectSpellClassMask.Flags2", 4194304 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 20 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 268435456 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 51481: 72 fields, fnv 7512957a
                { 51481, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 268435456 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 16 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.EffectSpellClassMask.Flags", 17592186044416 }, { "eff1.EffectSpellClassMask.Flags2", 4194304 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 40 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 268435456 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 51482: 72 fields, fnv b70845c0
                { 51482, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 90 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 268435456 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 24 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.EffectSpellClassMask.Flags", 17592186044416 }, { "eff1.EffectSpellClassMask.Flags2", 4194304 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 60 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 22 }, { "eff2.EffectSpellClassMask.Flags", 268435456 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                // 65264: 26 fields, fnv b69eade3
                { 65264, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 268435456 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
         * S1687 `shaman-lava-flows`: a level 85 dwarf shaman at 3000 spell power with one point in the Elemental tree, his spell
         * crit at -100, a friend (a level 85 mage in his group) who dispels, and one Camel ten yards ahead. Each step is one
         * case, with his Lava Flows rank put on him by call with him as its caster (lesson 22; the talent is not taught) and any
         * older haste and rank taken off first, his Flame Shock (8050) put on the Camel with him as its caster, and the Camel's
         * Flame Shock taken off by a dispel of the friend's: UnitAuras::RemoveAuraHolderDueToSpellByDispel, the engine's dispel path.
         * What the dispel cast is read at the step's read: his haste holder (65264), its first effect's amount and its
         * duration. Steps:
         *  1. rank 3 (51482);
         *  2. rank 2 (51481);
         *  3. rank 1 (51480);
         *  4. no rank.
         *
         * `lavaFlows`: `r3=<amount>,r2=<amount>,r1=<amount>,none=<amount>`, each the haste holder's amount or `none` for no
         * holder. OK at `r3=90,r2=60,r1=30,none=none` with each holder's duration 6 s: the haste is the rank's own amount, and
         * a shaman with no rank gets none. The master casts 65264 at its own 10 for rank 3 and, for ranks 1 and 2, the spells
         * 64694 and 65263 that the data does not hold: BUG at `r3=10,r2=none,r1=none,none=none`.
         */
        class ShamanLavaFlows : public ElementalProofScenario
        {
        public:
            ShamanLavaFlows() : ElementalProofScenario("shaman-lava-flows", 1687, "lavaFlows") {}

        protected:
            std::vector<uint32> Spells() const override { return { kFlameShock }; }

            void AfterStage(Player& p) override
            {
                ElementalProofScenario::AfterStage(p);
                bool const staged = StageFriend(p, kFriendYards);
                m_rec.Note(std::string("the friend, a level ") + U(kFriendLevel) + " mage, " + (staged ? "spawned" : "was not spawned") +
                           " in his group, " + std::to_string(int(kFriendYards)) + " yards away");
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
                prints.insert(prints.end(), LavaFlowsPrints().begin(), LavaFlowsPrints().end());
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
                    SpellAuraHolder* haste = p->Auras().GetSpellAuraHolder(kHaste);
                    reads["amount"] = AmountOf(p, kHaste, EFFECT_INDEX_0);
                    reads["seconds"] = haste ? int64(haste->GetAuraMaxDuration() / 1000) : -1;
                    m_rec.Note(std::string("at the read: his haste holder ") + (haste ? "is on him" : "is not on him") + ", first effect " +
                               std::to_string(reads["amount"]) + ", " + std::to_string(reads["seconds"]) + " s");
                    if (k == kSteps - 1)
                    {
                        LeaveTheGroup(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                PutPrecision(*p);
                Player* friendPlayer = Friend();
                reads["friend"] = friendPlayer ? 1 : 0;
                if (!friendPlayer || !camel)
                {
                    m_rec.Note("the friend or the Camel was missing");
                    return;
                }
                uint32 const rank = RankOf(k);
                p->Auras().RemoveAurasDueToSpell(kHaste);
                for (uint32 held : { kRankOne, kRankTwo, kRankThree })
                {
                    p->Auras().RemoveAurasDueToSpell(held);
                }
                if (rank)
                {
                    PutAura(p, rank, p);
                }
                PutAura(camel, kFlameShock, p);
                reads["rankHeld"] = rank ? Holds(p, rank) : 1;
                reads["shocked"] = camel->Auras().GetSpellAuraHolder(kFlameShock, p->GetObjectGuid()) ? 1 : 0;
                reads["clean"] = Holds(p, kHaste) ? 0 : 1;
                camel->Auras().RemoveAuraHolderDueToSpellByDispel(kFlameShock, 1, p->GetObjectGuid(), friendPlayer);
                reads["dispelled"] = camel->Auras().GetSpellAuraHolder(kFlameShock, p->GetObjectGuid()) ? 0 : 1;
                m_rec.Note(std::string("he holds ") + (rank ? U(rank) : std::string("no Lava Flows rank")) + "; his Flame Shock on the Camel is taken off "
                           "by the friend's dispel: " + (reads["dispelled"] ? "gone" : "still on"));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool staged = true;
                bool seconds = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    staged = staged && Kept(st, k, "friend") == 1 && Kept(st, k, "rankHeld") == 1 && Kept(st, k, "shocked") == 1 &&
                             Kept(st, k, "clean") == 1 && Kept(st, k, "dispelled") == 1;
                    int64 const amount = Kept(st, k, "amount");
                    seconds = seconds && (amount == kNone ? Kept(st, k, "seconds") == -1 : Kept(st, k, "seconds") == kSecondsWanted);
                }
                int64 const r3 = Kept(st, 0, "amount");
                int64 const r2 = Kept(st, 1, "amount");
                int64 const r1 = Kept(st, 2, "amount");
                int64 const none = Kept(st, 3, "amount");
                bool const ok = staged && seconds && r3 == 90 && r2 == 60 && r1 == 30 && none == kNone;
                std::string const line = "r3=" + Shown(r3) + ",r2=" + Shown(r2) + ",r1=" + Shown(r1) + ",none=" + Shown(none);
                std::string const detail =
                    "a Flame Shock of his taken off the Camel by a dispel gives him Lava Flows' haste (65264) at the held rank's own first effect "
                    "(51482: 90, 51481: 60, 51480: 30) for 6 s, and none with no rank; every step held the rank, the Flame Shock and the friend, "
                    "had no haste before the dispel and saw the Flame Shock go: " + std::string(staged ? "yes" : "no") + "; each holder's "
                    "duration was 6 s (and none where there was no holder): " + (seconds ? "yes" : "no");
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kFlameShock = 8050;
            static constexpr uint32 kRankOne = 51480;
            static constexpr uint32 kRankTwo = 51481;
            static constexpr uint32 kRankThree = 51482;
            static constexpr uint32 kHaste = 65264;
            static constexpr float kFriendYards = 5.0f;
            static constexpr uint32 kStepMs = 1000;
            static constexpr uint32 kSteps = 4;
            static constexpr int64 kNone = -9999;
            static constexpr int64 kSecondsWanted = 6;

            /// The Lava Flows rank step k puts on him; 0 for none.
            static uint32 RankOf(uint32 k)
            {
                return k == 0 ? kRankThree : k == 1 ? kRankTwo : k == 2 ? kRankOne : 0;
            }

            /// The amount of a haste holder, or `none` for no holder.
            static std::string Shown(int64 amount)
            {
                return amount == kNone ? std::string("none") : std::to_string(amount);
            }
        };
    }

    void RegisterShamanLavaFlowsScenarios(Runner& r)
    {
        r.Register(new ShamanLavaFlows());
    }
}
