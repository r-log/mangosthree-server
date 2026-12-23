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
#include "combat/ThreatManager.h"
#include "data/world/ObjectMgr.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanElementalOverload.cpp
 * @brief Elemental Overload (1686): the copy a Lightning Bolt, a Chain Lightning and a Lava Burst of an Elemental shaman
 * make at the unit they struck, at 75 percent of the original and with no threat of its own.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Lightning Bolt (403), Chain Lightning (421), Lava Burst (51505) and the copies of the three
        /// (45284, 45297, 77451), the Elemental overload (77222), the Mastery passive (86478), the Elemental tree's primary
        /// spells (60188, 62099) and Precision (13843), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& ElementalOverloadPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 403: 26 fields, fnv f4bb39fb
                { 403, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectBonusCoefficient", 1060554932 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.EffectRealPointsPerLevel", 1053609165 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 421: 26 fields, fnv 03f68b44
                { 421, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 190 }, { "eff0.EffectBonusCoefficient", 1058155790 }, { "eff0.EffectChainAmplitude", 1060320051 }, { "eff0.EffectChainTargets", 3 }, { "eff0.EffectDieSides", 27 }, { "eff0.EffectRealPointsPerLevel", 1072902963 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 45284: 26 fields, fnv b79b1adf
                { 45284, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1057568588 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1045220557 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 45297: 26 fields, fnv 931eab63
                { 45297, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 95 }, { "eff0.EffectBonusCoefficient", 1054582243 }, { "eff0.EffectChainAmplitude", 1060320051 }, { "eff0.EffectChainTargets", 3 }, { "eff0.EffectDieSides", 13 }, { "eff0.EffectRealPointsPerLevel", 1064514355 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 51505: 26 fields, fnv a7771e5a
                { 51505, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1011 }, { "eff0.EffectBonusCoefficient", 1059112092 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 279 }, { "eff0.EffectRealPointsPerLevel", 1084647014 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 77451: 26 fields, fnv daa46523
                { 77451, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1011 }, { "eff0.EffectBonusCoefficient", 1056025084 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 279 }, { "eff0.EffectRealPointsPerLevel", 1084647014 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
         * S1686 `shaman-elemental-overload`: a level 85 dwarf shaman at 3000 spell power with one point in the Elemental tree,
         * Precision (13843) and his spell crit at -100, and three Camels in a row (A ten yards ahead, B and C four yards apart
         * from it and each other, within Chain Lightning's jump). Every act is his triggered cast, his mana set to half its
         * maximum, the Camel's health to its maximum and the spell's cooldown taken off him by call first. A step lasts 2 s, so
         * that a cast, its hit, the copy it makes and the copy's flight land in the step's own windows; what an act did is read
         * in the act of the step after it. Steps:
         *  1. Precision put on him; a control Lightning Bolt at A with no mastery staged (no copy: the mastery holds 0);
         *  2. the control bolt's threat on A read (the threat per point of its damage); his Elemental mastery staged: the
         *     overload (77222) and the Mastery passive (86478) learned, then 8000 mastery rating added (104 percent: every
         *     roll lands); the overload's amount read;
         *  3-7. five Lightning Bolts (403) at A, each with its copy (45284) at A;
         *  8. the threat on A read; Chain Lightning (421) at A, which jumps to B and C: each target it hits rolls a third of the
         *     chance for a copy (45297), which jumps in its turn;
         *  9-11. three Lava Bursts (51505) at A, each with its copy (77451);
         *  12. a settle.
         * The threat of the five bolts is judged against the control: the threat A holds of him after them is the control's
         * threat per point of damage times the damage of the six originals, the copies having none of their own. Each copy's
         * amount is judged against its own range: the spell's scaled base at his level (Spell.dbc's scaling row and the
         * client's gtSpellScaling value, with the variance as UnitCombat::CalculateSpellDamage reckons it) through the engine's
         * done-damage reckoning of his spell power and percents, and is refused when it falls in the original's range (the
         * copy's coefficients are 75 percent of the original's).
         *
         * `overload`: `bolts=<copies>/<bolts>,threat=<threat the copies added>,chain=<hits of the Chain Lightning copies>,
         * bursts=<copies>/<bursts>`. OK at `bolts=5/5,threat=0,chain=<n>,bursts=3/3` on both trees (a move-only proof, as 1663
         * was): each of the five bolts and each of the three Lava Bursts hits once and makes one copy at the overload's
         * amount of 100 or more, the copies' amounts are the 75 percent ones, the copies add no threat, and the Chain
         * Lightning hits its three Camels. The Chain Lightning copies are counted, never judged (each target rolls a third of
         * the chance); the master rolls 33 hundredths of it, the head a third: the count may differ between the trees by the
         * one roll that falls on 34.
         */
        class ShamanElementalOverload : public ElementalProofScenario
        {
        public:
            ShamanElementalOverload() : ElementalProofScenario("shaman-elemental-overload", 1686, "overload") {}

        protected:
            std::vector<uint32> Spells() const override { return { kLightningBolt, kChainLightning, kLavaBurstSpell }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, 4.0f }, { 0.0f, 8.0f } };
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
                prints.insert(prints.end(), ElementalOverloadPrints().begin(), ElementalOverloadPrints().end());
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
                    return;
                }
                reads["ran"] = 1;
                PutPrecision(*p);
                if (k == kControlStep)
                {
                    CastAtA(*p, camel, kLightningBolt);
                    return;
                }
                if (k == kStageStep)
                {
                    // The control bolt has landed: his threat on A, in thousandths.
                    reads["controlThreat"] = int64(camel->Combat().GetThreatManager().getThreat(p) * 1000.0f);
                    StageElementalMastery(*p, kMasteryRatingStaged);
                    reads["amount"] = AmountOf(p, kOverloadMastery, EFFECT_INDEX_0);
                    KeepRange(reads, "boltCopy", RangeOf(*p, camel, kBoltCopy));
                    KeepRange(reads, "boltOriginal", RangeOf(*p, camel, kLightningBolt));
                    KeepRange(reads, "burstCopy", RangeOf(*p, camel, kLavaBurstCopy));
                    KeepRange(reads, "burstOriginal", RangeOf(*p, camel, kLavaBurstSpell));
                    m_rec.Note("the control bolt's threat on A read; the overload (" + U(kOverloadMastery) + ") and the Mastery passive (" +
                               U(kMasteryPassiveSpell) + ") learned, " + U(uint32(kMasteryRatingStaged)) + " mastery rating added: the overload's amount " +
                               std::to_string(reads["amount"]));
                    return;
                }
                if (k >= kFirstBolt && k < kChainStep)
                {
                    CastAtA(*p, camel, kLightningBolt);
                    return;
                }
                if (k == kChainStep)
                {
                    reads["threat"] = int64(camel->Combat().GetThreatManager().getThreat(p) * 1000.0f);
                    m_rec.Note("his threat on A read after the five bolts and their copies");
                    CastAtA(*p, camel, kChainLightning);
                    return;
                }
                if (k >= kFirstBurst && k < kSettle)
                {
                    CastAtA(*p, camel, kLavaBurstSpell);
                    return;
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const amount = Kept(st, kStageStep, "amount");

                // The bolts: each makes its copy at A.
                uint32 const bolts = HitsIn(kFirstBolt, kChainStep, kLightningBolt);
                uint32 const boltCopies = HitsIn(kFirstBolt, kChainStep, kBoltCopy);
                uint32 const bursts = HitsIn(kFirstBurst, kSettle, kLavaBurstSpell);
                uint32 const burstCopies = HitsIn(kFirstBurst, kSettle, kLavaBurstCopy);
                uint32 const chainHits = HitsIn(kChainStep, kFirstBurst - 1, kChainLightning);
                uint32 const chainCopies = HitsIn(kChainStep, kFirstBurst - 1, kChainCopy);
                uint32 const controlHits = HitsIn(kControlStep, kControlStep, kLightningBolt);
                uint32 const controlCopies = HitsIn(kControlStep, kControlStep, kBoltCopy);

                // The threat: the control's per point of damage times the damage of the six originals.
                std::vector<HitLog> const control = HitLogsOf(kControlStep, kLightningBolt);
                int64 const controlDamage = control.empty() ? 0 : int64(control[0].damage);
                int64 const controlThreat = Kept(st, kStageStep, "controlThreat");
                int64 originals = controlDamage;
                for (uint32 k = kFirstBolt; k < kChainStep; ++k)
                {
                    std::vector<HitLog> const hits = HitLogsOf(k, kLightningBolt);
                    for (size_t i = 0; i < hits.size(); ++i)
                    {
                        originals += int64(hits[i].damage);
                    }
                }
                int64 const threat = Kept(st, kChainStep, "threat");
                bool const threatKnown = controlDamage > 0 && controlThreat > 0 && threat > 0;
                double const perPoint = threatKnown ? double(controlThreat) / double(controlDamage) : 0.0;
                double const wanted = perPoint * double(originals);
                double const added = threatKnown ? double(threat) - wanted : 0.0;
                bool const threatFree = threatKnown && std::fabs(added) <= kThreatMarginThousandths;

                // The copies' amounts.
                bool const amountsOk = CopiesAreRight(st, kFirstBolt, kChainStep, kBoltCopy, "boltCopy", "boltOriginal") &&
                                       CopiesAreRight(st, kFirstBurst, kSettle, kLavaBurstCopy, "burstCopy", "burstOriginal");

                bool const staged = amount >= 100 && controlHits == 1 && controlCopies == 0;
                bool const ok = staged && bolts == kBolts && boltCopies == kBolts && bursts == kBursts && burstCopies == kBursts &&
                                chainHits == 3 && threatFree && amountsOk;
                std::string const line = "bolts=" + U(boltCopies) + "/" + U(bolts) + ",threat=" +
                                         (threatFree ? std::string("0") : std::to_string(int64(added / 1000.0 + 0.5))) + ",chain=" + U(chainCopies) +
                                         ",bursts=" + U(burstCopies) + "/" + U(bursts);
                std::string const detail =
                    "Elemental Overload (77222) casts a copy of each Lightning Bolt, Chain Lightning and Lava Burst hit at the unit it struck, at "
                    "75 percent of the original, at no threat; the overload's amount was " + std::to_string(amount) + " (wanted 100 or more: every "
                    "roll lands) and the control bolt with no mastery made " + U(controlCopies) + " copies (wanted none): " + (staged ? "yes" : "no") +
                    "; five bolts hit " + U(bolts) + " times with " + U(boltCopies) + " copies and three Lava Bursts " + U(bursts) + " times with " +
                    U(burstCopies) + " copies (wanted " + U(kBolts) + " and " + U(kBursts) + " each); the threat on A after the bolts was " +
                    std::to_string(int64(threat)) + " thousandths for the six originals' damage of " + std::to_string(originals) + " at the control's " +
                    std::to_string(int64(perPoint * 1000.0)) + " thousandths a point, which wants " + std::to_string(int64(wanted)) +
                    ": the copies added none: " + (threatFree ? "yes" : "no") + "; each copy's amount is in its own range and out of the original's: " +
                    (amountsOk ? "yes" : "no") + "; the Chain Lightning hit " + U(chainHits) + " Camels (wanted 3) and its copies hit " +
                    U(chainCopies) + " times (counted, not judged: each target rolls a third of the chance)";
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kLavaBurstCopy = 77451;
            static constexpr uint32 kBolts = 5;
            static constexpr uint32 kBursts = 3;
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kControlStep = 0;
            static constexpr uint32 kStageStep = 1;
            static constexpr uint32 kFirstBolt = 2;
            static constexpr uint32 kChainStep = kFirstBolt + kBolts;
            static constexpr uint32 kFirstBurst = kChainStep + 2;
            static constexpr uint32 kSettle = kFirstBurst + kBursts;
            static constexpr uint32 kSteps = kSettle + 1;
            static constexpr double kThreatMarginThousandths = 2000.0;   ///< two points of threat, for the roundings of six hits

            /// A cast of `spell` at A with the mana, the Camel's health and the spell's cooldown made ready.
            void CastAtA(Player& p, Creature* camel, uint32 spell)
            {
                HalfMana(p);
                camel->SetHealth(camel->GetMaxHealth());
                p.Casting().RemoveSpellCooldown(spell, true);
                p.CastSpell(camel, spell, true);
                m_rec.Note("he casts " + U(spell) + " at A, triggered");
            }

            /// The range, in the damage the log shows, of one hit of `spell` on `target` for `p` at his level: Spell.dbc's
            /// scaling row and the client's gtSpellScaling value give the base (and its variance), as UnitCombat::CalculateSpellDamage
            /// reckons them; the engine's done-damage reckoning then adds his spell power and applies his percents.
            struct AmountRange
            {
                bool known = false;
                int64 low = 0;
                int64 high = 0;
            };

            static AmountRange RangeOf(Player& p, Unit* target, uint32 spell)
            {
                AmountRange range;
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                SpellScalingEntry const* scaling = info ? info->GetSpellScaling() : NULL;
                if (!scaling || !scaling->Coefficient[0] || !target)
                {
                    return range;
                }
                uint32 const level = p.getLevel();
                if (level < scaling->CastTimeMaxLevel || level < scaling->NerfMaxLevel)
                {
                    return range;
                }
                uint32 const row = int32(scaling->Class) == -1 ? uint32(MAX_CLASSES - 1) : scaling->Class - 1;
                GtSpellScalingEntry const* gt = sGtSpellScalingStore.LookupEntry(row * GT_MAX_LEVEL + level - 1);
                if (!gt)
                {
                    return range;
                }
                int32 const points = int32(scaling->Coefficient[0] * gt->value);
                int32 const random = int32(scaling->Coefficient[0] * gt->value * scaling->Variance[0]);
                range.low = int64(p.Combat().SpellDamageBonusDone(target, info, uint32(points - random / 2), SPELL_DIRECT_DAMAGE));
                range.high = int64(p.Combat().SpellDamageBonusDone(target, info, uint32(points + random / 2), SPELL_DIRECT_DAMAGE));
                range.known = true;
                return range;
            }

            /// Keeps `range` in `reads` under `name`: its low and its high, and 1 when it is known.
            static void KeepRange(std::map<std::string, int64>& reads, std::string const& name, AmountRange const& range)
            {
                reads[name + "Known"] = range.known ? 1 : 0;
                reads[name + "Low"] = range.low;
                reads[name + "High"] = range.high;
            }

            /// Whether every hit of `copy` in steps `from` up to `to` (exclusive) is within the copy's range (two points
            /// over) and below the original's, the ranges being the ones the stage step kept under `own` and `mother`.
            bool CopiesAreRight(St const& st, uint32 from, uint32 to, uint32 copy, char const* own, char const* mother) const
            {
                std::string const ownName(own);
                std::string const motherName(mother);
                if (Kept(st, kStageStep, (ownName + "Known").c_str()) != 1 || Kept(st, kStageStep, (motherName + "Known").c_str()) != 1)
                {
                    return false;
                }
                int64 const low = Kept(st, kStageStep, (ownName + "Low").c_str());
                int64 const high = Kept(st, kStageStep, (ownName + "High").c_str());
                int64 const originalLow = Kept(st, kStageStep, (motherName + "Low").c_str());
                uint32 seen = 0;
                for (uint32 k = from; k < to; ++k)
                {
                    std::vector<HitLog> const hits = HitLogsOf(k, copy);
                    for (size_t i = 0; i < hits.size(); ++i)
                    {
                        int64 const whole = int64(hits[i].damage) + int64(hits[i].absorbed) + int64(hits[i].resisted);
                        if (whole < low - kAmountMargin || whole > high + kAmountMargin || whole >= originalLow)
                        {
                            return false;
                        }
                        ++seen;
                    }
                }
                return seen > 0;
            }

            static constexpr int64 kAmountMargin = 2;
        };
    }

    void RegisterShamanElementalOverloadScenarios(Runner& r)
    {
        r.Register(new ShamanElementalOverload());
    }
}
