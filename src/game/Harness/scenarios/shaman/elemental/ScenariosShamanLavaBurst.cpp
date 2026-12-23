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
 * @file ScenariosShamanLavaBurst.cpp
 * @brief Lava Burst's crit (1684): a sure crit on a victim holding the shaman's Flame Shock, for Lava Burst and for the copy
 * the Elemental overload casts.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Lava Burst (51505) and its overload copy (77451), Flame Shock (8050), the Elemental overload
        /// (77222), the Mastery passive (86478), the Elemental tree's primary spells (60188, 62099) and Precision (13843), as
        /// prints.py writes them from the client data.
        std::vector<SpellPrint> const& LavaBurstPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 51505: 26 fields, fnv a7771e5a
                { 51505, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1011 }, { "eff0.EffectBonusCoefficient", 1059112092 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 279 }, { "eff0.EffectRealPointsPerLevel", 1084647014 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77451: 26 fields, fnv daa46523
                { 77451, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1011 }, { "eff0.EffectBonusCoefficient", 1056025084 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 279 }, { "eff0.EffectRealPointsPerLevel", 1084647014 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8050: 49 fields, fnv 82ea7a2a
                { 8050, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 21 }, { "eff0.EffectBonusCoefficient", 1046160081 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectBonusCoefficient", 1036831949 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
         * S1684 `shaman-lava-burst-crit`: a level 85 dwarf shaman at 3000 spell power with one point in the Elemental tree,
         * Precision (13843), his spell crit at -100 and his Elemental mastery staged (the overload and the Mastery passive
         * learned, 8000 mastery rating added: the overload's chance is 100 percent or more, so every Lava Burst makes its
         * copy), and two Camels, A ten yards ahead and B four yards from A. A holds his Flame Shock (8050, put on it by call with him
         * as its caster, put again before each cast when it has run out), B holds none. Every act is his triggered cast, his
         * mana set to half its maximum, the Camel's health to its maximum and Lava Burst's cooldown taken off him by call first.
         * What each cast did is read in the logs of the step it is cast in (each step lasts 2 s). Steps:
         *  1. the staging: the overload and the Mastery passive learned, the rating added, Flame Shock put on A; the overload's
         *     amount read;
         *  2-4. Lava Burst (51505) at A;
         *  5-7. Lava Burst at B;
         *  8. a settle.
         * Each hit's crit flag is read from its damage log: Lava Burst's (51505) and the copy's (77451) apart.
         *
         * `lavaBurstCrit`: `A=burst=<crits>/<hits>,copy=<crits>/<hits>;B=burst=<crits>/<hits>,copy=<crits>/<hits>`. OK at
         * `A=burst=3/3,copy=3/3;B=burst=0/3,copy=0/3` with the overload's amount 100 or more: every hit on the Flame-Shocked
         * Camel crits, the copy's too, and no hit on the other does (the crit aura at -100 leaves no other chance). The master
         * crits Lava Burst on A by its family arm and rolls the copy's chance, which is none: BUG at
         * `A=burst=3/3,copy=0/3;B=burst=0/3,copy=0/3`.
         */
        class ShamanLavaBurstCrit : public ElementalProofScenario
        {
        public:
            ShamanLavaBurstCrit() : ElementalProofScenario("shaman-lava-burst-crit", 1684, "lavaBurstCrit") {}

        protected:
            std::vector<uint32> Spells() const override { return { kLavaBurstSpell, kFlameShock }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, 4.0f } };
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
                prints.insert(prints.end(), LavaBurstPrints().begin(), LavaBurstPrints().end());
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
                if (k == kStage)
                {
                    PutPrecision(*p);
                    StageElementalMastery(*p, kMasteryRatingStaged);
                    reads["amount"] = AmountOf(p, kOverloadMastery, EFFECT_INDEX_0);
                    m_rec.Note("the overload (" + U(kOverloadMastery) + ") and the Mastery passive (" + U(kMasteryPassiveSpell) + ") learned, " +
                               U(uint32(kMasteryRatingStaged)) + " mastery rating added: the overload's amount " + std::to_string(reads["amount"]));
                    return;
                }
                if (k == kSettle)
                {
                    return;
                }
                Creature* camelB = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                Creature* camel = k < kFirstAtB ? camelA : camelB;
                if (!camel)
                {
                    reads["camel"] = 0;
                    return;
                }
                reads["camel"] = 1;
                if (k < kFirstAtB && !camel->Auras().GetSpellAuraHolder(kFlameShock, p->GetObjectGuid()))
                {
                    PutAura(camel, kFlameShock, p);
                }
                reads["shocked"] = camel->Auras().GetSpellAuraHolder(kFlameShock, p->GetObjectGuid()) ? 1 : 0;
                camel->SetHealth(camel->GetMaxHealth());
                HalfMana(*p);
                p->Casting().RemoveSpellCooldown(kLavaBurstSpell, true);
                m_rec.Note(std::string("he casts Lava Burst at ") + (k < kFirstAtB ? "A" : "B") + ", triggered; the Camel " +
                           (reads["shocked"] ? "holds" : "holds no") + " Flame Shock of his");
                p->CastSpell(camel, kLavaBurstSpell, true);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, kFirstAtA, "camel") != 1 || Kept(st, kFirstAtB, "camel") != 1)
                {
                    return "BUG(the steps did not all run, or a Camel was missing)";
                }
                int64 const amount = Kept(st, kStage, "amount");
                Tally const a = TallyOf(kFirstAtA, kFirstAtB);
                Tally const b = TallyOf(kFirstAtB, kSettle);
                bool const shocked = Kept(st, kFirstAtA, "shocked") == 1 && Kept(st, kFirstAtA + 1, "shocked") == 1 &&
                                     Kept(st, kFirstAtA + 2, "shocked") == 1 && Kept(st, kFirstAtB, "shocked") == 0 &&
                                     Kept(st, kFirstAtB + 1, "shocked") == 0 && Kept(st, kFirstAtB + 2, "shocked") == 0;
                bool const staged = amount >= 100;
                bool const allHit = a.burstHits == kCasts && a.copyHits == kCasts && b.burstHits == kCasts && b.copyHits == kCasts;
                bool const ok = staged && shocked && allHit && a.burstCrits == kCasts && a.copyCrits == kCasts && b.burstCrits == 0 && b.copyCrits == 0;
                std::string const line = "A=burst=" + U(a.burstCrits) + "/" + U(a.burstHits) + ",copy=" + U(a.copyCrits) + "/" + U(a.copyHits) +
                                         ";B=burst=" + U(b.burstCrits) + "/" + U(b.burstHits) + ",copy=" + U(b.copyCrits) + "/" + U(b.copyHits);
                std::string const detail =
                    "Lava Burst (51505) and the overload's copy of it (77451) crit for certain on a victim that holds his Flame Shock and have no "
                    "crit chance of their own on one that does not (his crit aura is at -100); the overload's amount was " + std::to_string(amount) +
                    " (wanted 100 or more: every Lava Burst makes its copy: " + (staged ? "yes" : "no") + "); A held his Flame Shock at each of its "
                    "three casts and B at none: " + (shocked ? "yes" : "no") + "; every cast and every copy hit (" + U(a.burstHits) + " and " +
                    U(a.copyHits) + " on A, " + U(b.burstHits) + " and " + U(b.copyHits) + " on B, wanted " + U(kCasts) + " each): " + (allHit ? "yes" : "no");
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kFlameShock = 8050;
            static constexpr uint32 kCasts = 3;                        ///< Lava Bursts at each Camel
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kStage = 0;
            static constexpr uint32 kFirstAtA = 1;
            static constexpr uint32 kFirstAtB = kFirstAtA + kCasts;
            static constexpr uint32 kSettle = kFirstAtB + kCasts;
            static constexpr uint32 kSteps = kSettle + 1;

            /// The hits and crits of Lava Burst and of its copy over the steps `from` up to `to`.
            struct Tally
            {
                uint32 burstHits = 0;
                uint32 burstCrits = 0;
                uint32 copyHits = 0;
                uint32 copyCrits = 0;
            };

            Tally TallyOf(uint32 from, uint32 to) const
            {
                Tally tally;
                for (uint32 k = from; k < to; ++k)
                {
                    std::vector<HitLog> const bursts = HitLogsOf(k, kLavaBurstSpell);
                    std::vector<HitLog> const copies = HitLogsOf(k, kLavaBurstCopy);
                    tally.burstHits += uint32(bursts.size());
                    tally.copyHits += uint32(copies.size());
                    for (size_t i = 0; i < bursts.size(); ++i)
                    {
                        tally.burstCrits += bursts[i].crit ? 1 : 0;
                    }
                    for (size_t i = 0; i < copies.size(); ++i)
                    {
                        tally.copyCrits += copies[i].crit ? 1 : 0;
                    }
                }
                return tally;
            }

            static constexpr uint32 kLavaBurstCopy = 77451;
        };
    }

    void RegisterShamanLavaBurstScenarios(Runner& r)
    {
        r.Register(new ShamanLavaBurstCrit());
    }
}
