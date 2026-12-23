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
#include "spells/pipeline/Spell.h"

#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanTotemicRecall.cpp
 * @brief Totemic Recall's scenario (1619): the mana it gives back for four totems he put down by their casts, with
 * Totemic Focus, and with Glyph of Totemic Recall.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of the four totems he casts, with what each puts on him: Flametongue Totem (8227, 52109),
        /// Strength of Earth Totem (8075, 8076), Mana Spring Totem (5675, 5677) and Wrath of Air Totem (3738, 2895), of
        /// Totemic Recall (36936) and the energize it casts (39104), of Glyph of Totemic Recall (55438) and of Totemic
        /// Focus, rank 2 (16222), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& RecallPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 8227: 26 fields, fnv 86f027a1
{ 8227, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5950 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.ImplicitTarget_0", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 52109: 26 fields, fnv 76cd4814
{ 52109, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 317 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8075: 26 fields, fnv edca673d
{ 8075, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5874 }, { "eff0.EffectMiscValue_1", 81 }, { "eff0.ImplicitTarget_0", 41 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8076: 49 fields, fnv 4f1c8918
{ 8076, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 29 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectRadiusIndex_0", 23 }, { "eff1.EffectRadiusIndex_1", 23 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5675: 26 fields, fnv ac229b37
{ 5675, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3573 }, { "eff0.EffectMiscValue_1", 82 }, { "eff0.ImplicitTarget_0", 42 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5677: 26 fields, fnv 4c6e0e8a
{ 5677, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 85 }, { "eff0.EffectBasePoints", 16 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3738: 26 fields, fnv f409b3b0
{ 3738, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 15447 }, { "eff0.EffectMiscValue_1", 83 }, { "eff0.ImplicitTarget_0", 43 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2895: 26 fields, fnv 85ee716c
{ 2895, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 36936: 26 fields, fnv 9e3ddaa1
{ 36936, { { "eff0.present", 1 }, { "eff0.Effect", 110 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 39104: 49 fields, fnv 3c7263b1
{ 39104, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55438: 49 fields, fnv 3899a25a
{ 55438, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags2", 134217728 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 16222: 49 fields, fnv d9f688c7
{ 16222, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 537399320 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 40 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 537399320 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1619 `shaman-totemic-recall`: a level 85 dwarf shaman at 3000 spell power who has learned Flametongue Totem (8227,
         * 11% of his base mana), Strength of Earth Totem (8075, 10%), Mana Spring Totem (5675, 4%), Wrath of Air Totem (3738,
         * 11%) and Totemic Recall (36936), and holds Totemic Focus, rank 2 (16222: -30% to the cost of his totems) put on him by
         * call, with a Camel 25 yards away. Each totem is cast as his client casts it (not triggered), his mana full before
         * it, and the mana the cast took is what his mana lost in the call (an instant cast takes it in the call), so that the
         * cost is read from the cast itself; the cost the engine reckons with no modifier (Spell::CalculatePowerCost with no
         * spell) is read beside it. Steps, each a wait whose act is named, 2.0 s apart (past the global cooldown):
         *  1.-4. the four totems cast, one in each slot, in the order above;
         *  5. Totemic Recall cast: the mana it gave back is the amount of its energize log (39104's SMSG_SPELLENERGIZELOG);
         *  6.-9. the four totems cast again, his cooldowns of them taken off by call;
         *  10. Glyph of Totemic Recall (55438) put on him by call, and Totemic Recall cast again; the step lasts 1.0 s.
         *
         * `recall`: `recall=cost:<the four costs>,base:<the four costs with no modifier>,refund:<got>/<the client's rule>,
         * glyph:<got>/<the client's rule>`; the client's rule is 25 percent (75 with the glyph) of what each cast took, each
         * rounded to the nearest point (the text: "25% of the mana required to cast each totem", the glyph "an additional 50%"). OK when
         * every totem stands in its slot, each cost is the base less 30% (Totemic Focus) and both refunds are the rule's.
         * For a base mana of 23,430 (gtOCTBaseMPByClass at level 85) the four bases are 2577 / 2343 / 937 / 2577, the costs
         * 1803 / 1640 / 655 / 1803 (the engine truncates the 30% off), the refund 451 + 410 + 164 + 451 = 1476 and, with
         * the glyph, 1352 + 1230 + 491 + 1352 = 4425; the retail log of 2011 shows 450 / 410 / 164 / 450, the same four to
         * within a point (the engine's costs are whole mana, and 1803 x 25 percent is 450.75, which the nearest point makes 451). The master gives back 25 percent of the base mana times each cost
         * percent, with no Totemic Focus and no glyph (644 + 585 + 234 + 644 = 2107 for the bases above, twice): BUG.
         */
        class ShamanTotemicRecall : public ShamanProofScenario
        {
        public:
            ShamanTotemicRecall() : ShamanProofScenario("shaman-totemic-recall", 1619, "recall") {}

        protected:
            float TargetDistance() const override { return kCamelYards; }
            std::vector<uint32> Spells() const override
            {
                return { kFlametongueTotemSpell, kStrengthOfEarthTotemSpell, kManaSpringTotemSpell, kWrathOfAirTotemSpell, kRecall };
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps - 1, Wait(kEveryMs));
                steps.push_back(Wait(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), RecallPrints().begin(), RecallPrints().end());
                return prints;
            }

            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                PutAura(&p, kTotemicFocus);
                m_rec.Note("his " + U(kTotemicFocus) + " put on him by call: " + HolderOf(&p, kTotemicFocus) + ", amount " +
                           std::to_string(AmountOf(&p, kTotemicFocus, EFFECT_INDEX_0)));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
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
                if (k == kFirstRecallStep || k == kSecondRecallStep)
                {
                    if (k == kSecondRecallStep)
                    {
                        PutAura(p, kGlyph);
                        m_rec.Note("his " + U(kGlyph) + " put on him by call: " + HolderOf(p, kGlyph) + ", amount " + std::to_string(AmountOf(p, kGlyph, EFFECT_INDEX_0)));
                    }
                    p->Casting().RemoveSpellCooldown(kRecall, true);
                    reads["standing"] = Standing(*p);
                    reads["cast"] = int64(CastAsHandler(p, kRecall, p, uint8(k + 1)));
                    reads["left"] = Standing(*p);
                    m_rec.Note("he casts Totemic Recall as the client does: cast " + U(uint32(reads["cast"])) + "; " + std::to_string(reads["standing"]) +
                               " totems stood, " + std::to_string(reads["left"]) + " stand after it");
                    return;
                }
                uint32 const slot = (k < kFirstRecallStep ? k : k - kFirstRecallStep - 1);
                uint32 const spell = kTotemSpells[slot];
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                p->Casting().RemoveSpellCooldown(spell, true);
                reads["base"] = info ? int64(Spell::CalculatePowerCost(info, p)) : -1;
                int64 const before = int64(p->GetPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(p, spell, p, uint8(k + 1)));
                reads["cost"] = before - int64(p->GetPower(POWER_MANA));
                Totem* totem = TotemIn(*p, slot);
                reads["placed"] = totem && totem->GetEntry() == kTotemEntries[slot] ? 1 : 0;
                m_rec.Note("he casts " + U(spell) + " as the client does: cast " + U(uint32(reads["cast"])) + "; the cast took " + std::to_string(reads["cost"]) +
                           " mana of the " + std::to_string(reads["base"]) + " the engine reckons with no modifier; " + TotemText(ReadTotem(totem)));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool ok = true;
                std::string costs;
                std::string bases;
                int64 want[2] = { 0, 0 };
                for (uint32 round = 0; round < 2; ++round)
                {
                    uint32 const first = round ? kFirstRecallStep + 1 : 0;
                    for (uint32 slot = 0; slot < 4; ++slot)
                    {
                        uint32 const k = first + slot;
                        int64 const cost = Kept(st, k, "cost");
                        int64 const base = Kept(st, k, "base");
                        // Totemic Focus: 30 percent off the base (the engine takes the percent off whole mana, to within 1)
                        bool const focused = base > 0 && cost > 0 && cost < base && std::llabs(cost - base * 70 / 100) <= 1;
                        ok = ok && Kept(st, k, "cast") == int64(kTotemSpells[slot]) && Kept(st, k, "placed") == 1 && focused;
                        want[round] += (cost * (round ? 75 : 25) + 50) / 100;
                        if (round == 0)
                        {
                            costs += (slot ? "/" : "") + std::to_string(cost);
                            bases += (slot ? "/" : "") + std::to_string(base);
                        }
                    }
                }
                int64 const refund[2] = { Amount(EnergizeAmounts(kFirstRecallStep, kEnergize)), Amount(EnergizeAmounts(kSecondRecallStep, kEnergize)) };
                ok = ok && Kept(st, kFirstRecallStep, "cast") == int64(kRecall) && Kept(st, kFirstRecallStep, "standing") == 4 && Kept(st, kFirstRecallStep, "left") == 0 &&
                     Kept(st, kSecondRecallStep, "cast") == int64(kRecall) && Kept(st, kSecondRecallStep, "standing") == 4 && Kept(st, kSecondRecallStep, "left") == 0 &&
                     refund[0] == want[0] && refund[1] == want[1] && want[0] > 0 && want[1] > want[0];
                std::string const value = "recall=cost:" + costs + ",base:" + bases + ",refund:" + std::to_string(refund[0]) + "/" + std::to_string(want[0]) +
                                          ",glyph:" + std::to_string(refund[1]) + "/" + std::to_string(want[1]);
                std::string const detail =
                    "Totemic Recall (" + U(kRecall) + ") gives back 25 percent of the mana each of his four totems took when he cast it, Totemic Focus (" +
                    U(kTotemicFocus) + ", -30% to the cost) taken off, and 75 percent with Glyph of Totemic Recall (" + U(kGlyph) + "); the master gives back "
                    "25 percent of his base mana times each totem's cost percent, with no Totemic Focus and no glyph";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// How many of his four slots hold a totem.
            static int64 Standing(Player& p)
            {
                int64 standing = 0;
                for (uint32 slot = 0; slot < 4; ++slot)
                {
                    standing += TotemIn(p, slot) ? 1 : 0;
                }
                return standing;
            }

            /// `amounts` (the amounts of one spell's energize logs in a step, joined by `+`) as the one amount it holds; -1 for
            /// none or for more than one.
            static int64 Amount(std::string const& amounts)
            {
                return amounts.empty() || amounts.find('+') != std::string::npos ? -1 : int64(std::atoll(amounts.c_str()));
            }

            static constexpr uint32 kFlametongueTotemSpell = 8227;       ///< fire slot, 11%
            static constexpr uint32 kStrengthOfEarthTotemSpell = 8075;   ///< earth slot, 10%
            static constexpr uint32 kManaSpringTotemSpell = 5675;        ///< water slot, 4%
            static constexpr uint32 kWrathOfAirTotemSpell = 3738;        ///< air slot, 11%
            static constexpr uint32 kRecall = 36936;
            static constexpr uint32 kEnergize = 39104;                   ///< what Totemic Recall casts to give the mana back
            static constexpr uint32 kGlyph = 55438;                      ///< Glyph of Totemic Recall: +50 to the share
            static constexpr uint32 kTotemicFocus = 16222;               ///< rank 2: -30% cost, +40% duration of his totems
            /// The four totems in the order of his slots (fire, earth, water, air), by summon spell and by creature entry.
            static constexpr uint32 kTotemSpells[4] = { kFlametongueTotemSpell, kStrengthOfEarthTotemSpell, kManaSpringTotemSpell, kWrathOfAirTotemSpell };
            static constexpr uint32 kTotemEntries[4] = { kFlametongueTotem, kStrengthOfEarthTotem, kManaSpringTotem, kWrathOfAirTotem };
            static constexpr float kCamelYards = 25.0f;
            static constexpr uint32 kEveryMs = 2000;
            static constexpr uint32 kEndMs = 1000;
            static constexpr uint32 kFirstRecallStep = 4;
            static constexpr uint32 kSecondRecallStep = 9;
            static constexpr size_t kSteps = 10;
        };
    }

    void RegisterShamanTotemicRecallScenarios(Runner& r)
    {
        r.Register(new ShamanTotemicRecall());
    }
}
