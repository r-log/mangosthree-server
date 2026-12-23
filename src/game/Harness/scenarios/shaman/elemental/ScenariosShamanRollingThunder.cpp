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

#include <algorithm>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanRollingThunder.cpp
 * @brief Rolling Thunder (1680): the Lightning Shield charge and the 2 percent mana a Lightning Bolt or Chain Lightning hit
 * gives while the shield stands, from the spells and from their overload copies.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Lightning Shield (324) and its damage (26364), Rolling Thunder (88756, 88764) and its mana
        /// restore (88765), Lightning Bolt (403), Chain Lightning (421) and their overload copies (45284, 45297), the
        /// overload mastery (77222), the Mastery passive (86478) and Precision (13843), as prints.py writes them from the
        /// client data.
        std::vector<SpellPrint> const& RollingThunderPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 324: 26 fields, fnv 93c3c97a
                { 324, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 26364 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 26364: 26 fields, fnv f29e2e12
                { 26364, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1049146425 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 88756: 26 fields, fnv 1140e0c7
                { 88756, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 3 }, { "eff0.EffectTriggerSpell", 88765 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 88764: 26 fields, fnv 1140e0c7
                { 88764, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 3 }, { "eff0.EffectTriggerSpell", 88765 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 88765: 26 fields, fnv 82646003
                { 88765, { { "eff0.present", 1 }, { "eff0.Effect", 137 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 403: 26 fields, fnv f4bb39fb
                { 403, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1060554932 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 421: 26 fields, fnv 03f68b44
                { 421, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 190 }, { "eff0.EffectBonusCoefficient", 1058155790 }, { "eff0.EffectChainAmplitude", 1060320051 }, { "eff0.EffectChainTargets", 3 }, { "eff0.EffectDieSides", 27 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 45284: 26 fields, fnv b79b1adf
                { 45284, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1057568588 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1045220557 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 45297: 26 fields, fnv 931eab63
                { 45297, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 95 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1060320051 }, { "eff0.EffectChainTargets", 3 }, { "eff0.EffectDieSides", 13 }, { "eff0.EffectRealPointsPerLevel", 1064514355 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77451: 26 fields, fnv daa46523
                { 77451, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1011 }, { "eff0.EffectBonusCoefficient", 1056025084 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 279 }, { "eff0.EffectRealPointsPerLevel", 1084647014 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77222: 49 fields, fnv ee333e33
                { 77222, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1073741824 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags2", 32768 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 86478: 26 fields, fnv d7de8265
                { 86478, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1680 `shaman-rolling-thunder`: a level 85 dwarf shaman at 3000 spell power (the crit aura at -100) with one point in
         * the Elemental tree, Rolling Thunder rank 2 (88764: 60 percent, a cap of 9 charges in its effect 0; put on him by
         * call with him as its caster, lesson 22) and Precision (13843) so that no spell misses, and three Camels in a row
         * (A ten yards ahead, B and C four yards apart from it and each other, within Chain Lightning's jump). Every act is
         * his triggered cast, his mana set to half its maximum first and the Camel's health to its maximum, the bolt's
         * cooldown taken off him by call; each step lasts 0.9 s, which holds the bolt's flight and the mana restore that
         * follows a proc. Steps:
         *  1. Lightning Shield (324) cast at himself, three charges;
         *  2-11. ten Lightning Bolts at A, one a step;
         *  12. a settle, 1.6 s, at whose read (after its tick) the shield's charges are read;
         *  13. the shield taken off him;
         *  14-23. ten Lightning Bolts at A;
         *  24. a settle, whose act reads that he holds no shield;
         *  25. the shield cast again, and his Elemental mastery staged: the overload (77222) and the Mastery passive (86478)
         *      learned, then kMasteryRatingStaged (8000) mastery rating added, so that the overload's chance (2.0 x the
         *      mastery points, 104 percent) makes a copy of every bolt (Chain Lightning's copy rolls a third of it);
         *  26-30. five Lightning Bolts at A, each with its copy (45284);
         *  31. a settle, at whose read (after its tick) the shield's charges are read;
         *  32. the shield taken off him and cast again, three charges;
         *  33. Chain Lightning (421) at A, which jumps to B and C;
         *  34. a settle, at whose read (after its tick) the shield's charges are read.
         * The restore of 88765 sends no SPELL_GO (a triggered cast with no visual), so each proc is counted from its
         * SMSG_SPELLENERGIZELOG packet in the windows of the steps of the part.
         *
         * `rolling`: `rolling=shield=<charges after the first ten bolts>/<procs counted>,noShield=<procs counted with no
         * shield>,copies=<charges after the five bolts>/<procs counted>,chain=<procs counted at the Chain Lightning>`. OK when
         * the shield starts at 3 charges, holds after each part 3 plus the procs counted, at most 9 (each proc adds one charge
         * and one 88765 energize), at least one proc was counted of the first ten bolts (60 percent each: the chance of none
         * is 0.01 percent, ruling 5), the second ten bolts and the Chain Lightning's three hits count no proc that the shield
         * was not there for (none with no shield), the staging holds (the overload's amount 100 or more, every one of the five
         * bolts has its copy) and all of the ten, ten and five bolts hit. The rolls are counted, never judged: the chance of a
         * proc, and the copies of Chain Lightning. The master caps its charges at the shield's own 3 and gives mana with no
         * shield (the aura's 3.3.5 mask is the proc's only check): BUG at `shield=3/<n1>` and a `noShield` above 0.
         */
        class ShamanRollingThunder : public ElementalProofScenario
        {
        public:
            ShamanRollingThunder() : ElementalProofScenario("shaman-rolling-thunder", 1680, "rolling") {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, 4.0f }, { 0.0f, 8.0f } };
            }

            void AfterStage(Player& p) override
            {
                ElementalProofScenario::AfterStage(p);
                PutAura(&p, kRollingThunderRankTwo, &p);
                m_rec.Note(U(kRollingThunderRankTwo) + " put on him with him as its caster: " + HolderOf(&p, kRollingThunderRankTwo));
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(k == kSettleA || k == kSettleB || k == kSettleC || k == kSettleD ? kSettleMs : kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), RollingThunderPrints().begin(), RollingThunderPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                bool const settle = k == kSettleA || k == kSettleB || k == kSettleC || k == kSettleD;
                if (atRead)
                {
                    reads["read"] = 1;
                    // A settle's charges are read here, after its tick: an overload copy cast at the last bolt's hit
                    // travels and lands in the settle's tick, and its proc's charge with it (the W3 box, try 3).
                    if (settle)
                    {
                        reads["charges"] = ElementalChargesOf(p, kLightningShieldAura);
                        m_rec.Note("Lightning Shield holds " + std::to_string(reads["charges"]) + " charges at the settle's read");
                    }
                    return;
                }
                reads["ran"] = 1;
                PutPrecision(*p);
                if (k == kShieldStep || k == kShieldDStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kLightningShieldAura);
                    p->CastSpell(p, kLightningShieldAura, true);
                    reads["charges"] = ElementalChargesOf(p, kLightningShieldAura);
                    m_rec.Note("Lightning Shield cast at himself, triggered: " + std::to_string(reads["charges"]) + " charges");
                    return;
                }
                if (k == kOffStep)
                {
                    reads["held"] = Holds(p, kLightningShieldAura);
                    p->Auras().RemoveAurasDueToSpell(kLightningShieldAura);
                    reads["off"] = Holds(p, kLightningShieldAura) ? 0 : 1;
                    m_rec.Note(std::string("Lightning Shield ") + (reads["held"] ? "was on him and is taken off" : "was not on him"));
                    return;
                }
                if (k == kStageStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kLightningShieldAura);
                    p->CastSpell(p, kLightningShieldAura, true);
                    StageElementalMastery(*p, kMasteryRatingStaged);
                    reads["charges"] = ElementalChargesOf(p, kLightningShieldAura);
                    reads["amount"] = AmountOf(p, kOverloadMastery, EFFECT_INDEX_0);
                    reads["mastery"] = int64(p->GetFloatValue(PLAYER_MASTERY) * 100.0f);
                    m_rec.Note("Lightning Shield cast, " + std::to_string(reads["charges"]) + " charges; the overload (" + U(kOverloadMastery) +
                               ") and the Mastery passive (" + U(kMasteryPassiveSpell) + ") learned: " + HolderOf(p, kOverloadMastery) + "; " +
                               U(uint32(kMasteryRatingStaged)) + " mastery rating added: his mastery " + std::to_string(reads["mastery"]) +
                               " hundredths of a point, the overload's amount " + std::to_string(reads["amount"]));
                    return;
                }
                if (settle)
                {
                    m_rec.Note("Lightning Shield holds " + std::to_string(ElementalChargesOf(p, kLightningShieldAura)) +
                               " charges at the settle's act");
                    return;
                }
                // The other steps are a bolt or the Chain Lightning, cast at A with the mana and the Camel's health made ready.
                uint32 const spell = k == kChainStep ? kChainLightning : kLightningBolt;
                HalfMana(*p);
                camel->SetHealth(camel->GetMaxHealth());
                p->Casting().RemoveSpellCooldown(spell, true);
                p->CastSpell(camel, spell, true);
                m_rec.Note("he casts " + U(spell) + " at A, triggered; Lightning Shield holds " +
                           std::to_string(ElementalChargesOf(p, kLightningShieldAura)) + " charges");
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const first = Kept(st, kShieldStep, "charges");
                int64 const chargesA = Kept(st, kSettleA, "charges");
                int64 const chargesC = Kept(st, kSettleC, "charges");
                int64 const chargesD = Kept(st, kSettleD, "charges");
                uint32 const procsA = EnergizesIn(kFirstA, kSettleA, kRollingThunderMana);
                uint32 const procsB = EnergizesIn(kFirstB, kSettleB, kRollingThunderMana);
                uint32 const procsC = EnergizesIn(kFirstC, kSettleC, kRollingThunderMana);
                uint32 const procsD = EnergizesIn(kChainStep, kSettleD, kRollingThunderMana);
                uint32 const hitsA = HitsIn(kFirstA, kSettleA, kLightningBolt);
                uint32 const hitsB = HitsIn(kFirstB, kSettleB, kLightningBolt);
                uint32 const hitsC = HitsIn(kFirstC, kSettleC, kLightningBolt);
                uint32 const copies = HitsIn(kFirstC, kSettleC, kBoltCopy);
                uint32 const chainHits = HitsIn(kChainStep, kSettleD, kChainLightning);
                uint32 const chainCopies = HitsIn(kChainStep, kSettleD, kChainCopy);
                int64 const amount = Kept(st, kStageStep, "amount");

                bool const startsAtThree = first == kShieldCharges && Kept(st, kStageStep, "charges") == kShieldCharges &&
                                           Kept(st, kShieldDStep, "charges") == kShieldCharges;
                bool const noShield = Kept(st, kOffStep, "held") == 1 && Kept(st, kOffStep, "off") == 1 && Kept(st, kSettleB, "charges") == 0;
                bool const boltsHit = hitsA == kBoltsA && hitsB == kBoltsB && hitsC == kBoltsC;
                bool const staged = amount >= 100 && copies == kBoltsC;
                bool const aOk = procsA >= 1 && chargesA == Wanted(procsA);
                bool const bOk = procsB == 0;
                bool const cOk = chargesC == Wanted(procsC);
                bool const dOk = chargesD == Wanted(procsD);
                bool const ok = startsAtThree && noShield && boltsHit && staged && aOk && bOk && cOk && dOk;
                std::string const line = "shield=" + std::to_string(chargesA) + "/" + U(procsA) + ",noShield=" + U(procsB) + ",copies=" +
                                         std::to_string(chargesC) + "/" + U(procsC) + ",chain=" + U(procsD);
                std::string const detail =
                    "Rolling Thunder (88764: 60 percent) adds a charge to Lightning Shield, up to 9, and restores 2 percent mana, at a hit of "
                    "Lightning Bolt, Chain Lightning or their overload copies while the shield stands, and does nothing without it; "
                    "the shield began at 3 charges each time (" + std::string(startsAtThree ? "yes" : "no") + "); the first ten bolts all hit (" +
                    U(hitsA) + "), the second ten (" + U(hitsB) + ") and the five (" + U(hitsC) + "): " + (boltsHit ? "yes" : "no") +
                    "; after the first ten the shield held " + std::to_string(chargesA) + " charges for " + U(procsA) + " procs counted (wanted the " +
                    "lesser of 9 and 3 plus the procs: " + std::to_string(Wanted(procsA)) + "; one proc at least: " + (procsA >= 1 ? "yes" : "no") +
                    "); with no shield for ten bolts " + U(procsB) + " procs were counted (wanted none; the shield was off: " + (noShield ? "yes" : "no") +
                    "); with the overload staged (its amount " + std::to_string(amount) + ", wanted 100 or more; " + U(copies) + " bolt copies for " + U(kBoltsC) +
                    " bolts, wanted one each: " + (staged ? "yes" : "no") + ") the shield held " + std::to_string(chargesC) + " charges for " + U(procsC) +
                    " procs counted (wanted " + std::to_string(Wanted(procsC)) + ", the procs of the bolts and their copies); at the Chain Lightning (" +
                    U(chainHits) + " hits, " + U(chainCopies) + " copies, counted not judged) " + U(procsD) + " procs were counted and the shield held " +
                    std::to_string(chargesD) + " charges (wanted " + std::to_string(Wanted(procsD)) + ")";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The charges the shield holds after `procs` procs: the lesser of the cap (9, the aura's effect 0) and its 3 plus the procs.
            static int64 Wanted(uint32 procs)
            {
                int64 const raised = kShieldCharges + int64(procs);
                return raised < kCap ? raised : kCap;
            }

            static constexpr int64 kShieldCharges = 3;             ///< 324's proc charges
            static constexpr int64 kCap = 9;                       ///< 88764's effect 0
            static constexpr uint32 kBoltsA = 10;
            static constexpr uint32 kBoltsB = 10;
            static constexpr uint32 kBoltsC = 5;
            static constexpr uint32 kStepMs = 900;
            static constexpr uint32 kSettleMs = 1600;
            static constexpr uint32 kShieldStep = 0;
            static constexpr uint32 kFirstA = 1;
            static constexpr uint32 kSettleA = kFirstA + kBoltsA;
            static constexpr uint32 kOffStep = kSettleA + 1;
            static constexpr uint32 kFirstB = kOffStep + 1;
            static constexpr uint32 kSettleB = kFirstB + kBoltsB;
            static constexpr uint32 kStageStep = kSettleB + 1;
            static constexpr uint32 kFirstC = kStageStep + 1;
            static constexpr uint32 kSettleC = kFirstC + kBoltsC;
            static constexpr uint32 kShieldDStep = kSettleC + 1;
            static constexpr uint32 kChainStep = kShieldDStep + 1;
            static constexpr uint32 kSettleD = kChainStep + 1;
            static constexpr uint32 kSteps = kSettleD + 1;
        };
    }

    void RegisterShamanRollingThunderScenarios(Runner& r)
    {
        r.Register(new ShamanRollingThunder());
    }
}
