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
#include "entities/player/talents/TalentMgr.h"
#include "spells/pipeline/Spell.h"

#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanCallOfTheElements.cpp
 * @brief Call of the Elements' scenario (1732): the mana the four totems it drops take, and the quarter Totemic Recall gives back.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Call of the Elements (66842), Totemic Recall (36936) and its energize (39104), of the four totem
        /// spells (Searing Totem 3599, Stoneskin Totem 8071, Healing Stream Totem 5394 in the totem table, Windfury Totem 8512) and of
        /// what the totems cast or carry (Stoneskin 8072, Searing Bolt 3606, Windfury 8515; Healing Stream's 5672 is in the table),
        /// as prints.py writes them from the client data.
        std::vector<SpellPrint> const& CallOfTheElementsPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 66842: 26 fields, fnv 367b9c66
                { 66842, { { "eff0.present", 1 }, { "eff0.Effect", 97 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.EffectSpellClassMask.Flags", 2 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 36936: 26 fields, fnv 9e3ddaa1
                { 36936, { { "eff0.present", 1 }, { "eff0.Effect", 110 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 39104: 49 fields, fnv 3c7263b1
                { 39104, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 3599: 26 fields, fnv 16f6ada6
                { 3599, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2523 }, { "eff0.EffectMiscValue_1", 63 }, { "eff0.ImplicitTarget_0", 44 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8071: 26 fields, fnv 6bbf0c66
                { 8071, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5873 }, { "eff0.EffectMiscValue_1", 81 }, { "eff0.ImplicitTarget_0", 41 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8512: 26 fields, fnv 176a4c9d
                { 8512, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6112 }, { "eff0.EffectMiscValue_1", 83 }, { "eff0.ImplicitTarget_0", 43 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8072: 26 fields, fnv a88460d3
                { 8072, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBasePoints", 95 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 3606: 26 fields, fnv 12de2463
                { 3606, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1043005964 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 8515: 49 fields, fnv d2f26f2b
                { 8515, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 319 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 23 }, { "eff0.EffectRadiusIndex_1", 23 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 320 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 23 }, { "eff1.EffectRadiusIndex_1", 23 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1732 `shaman-call-of-the-elements-cost`: the Restoration stage, Call of the Elements (66842), Totemic Recall (36936) and the
         * four totem spells learnt (Searing Totem 3599, 5 percent of his base mana; Stoneskin Totem 8071, 10; Healing Stream Totem
         * 5394, 3; Windfury Totem 8512, 11), the four on his first totem bar (Player::addActionButton, ACTION_BUTTON_SHAMAN_TOTEMS_BAR),
         * the Camel 40 yards away. Two steps, each a wait whose act is named, 2.0 s apart (past the global cooldown):
         *  0. his mana full, each totem's cost read (the client's rule: its percent of his base mana; the engine's own
         *     Spell::CalculatePowerCost; the cost modifiers he holds, none: Totemic Focus is not on this stage), then Call of the
         *     Elements cast as his client casts it; the mana the four took is his mana lost in the call (an instant cast takes it
         *     in the call) and the four totems are read in their slots;
         *  1. Totemic Recall cast as his client casts it: the mana it gave back is the amount of its energize log (39104's
         *     SMSG_SPELLENERGIZELOG, read in this step's windows); the step lasts 1.5 s.
         *
         * `cost`: `cost=<the mana the cast took>,refund=<the energize's amount>`. OK when the four totems stand, the mana taken is
         * the sum of the four costs (each the client's rule, to 1: the engine truncates the percent of the base mana) and the refund
         * is the sum of a quarter of each cost (the text: "25% of the mana required to cast each totem"), each within a point of
         * cost x 25 / 100 whether the engine truncates or rounds, so the sum is within a point for each of the four. The master drops the four for nothing and gives back nothing: BUG at
         * `cost=0,refund=0`.
         */
        class ShamanCallOfTheElementsCost : public RestorationProofScenario
        {
        public:
            ShamanCallOfTheElementsCost() : RestorationProofScenario("shaman-call-of-the-elements-cost", 1732, "cost") {}

        protected:
            float TargetDistance() const override { return kCamelYards; }

            std::vector<uint32> Spells() const override
            {
                return { kCall, kRecall, kTotemSpells[0], kTotemSpells[1], kTotemSpells[2], kTotemSpells[3] };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kEveryMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = RestorationPrintsFor({ kTotemSpells[2], kHealingStreamAura, kHealingStreamTick, kHealingStreamHeal });
                prints.insert(prints.end(), CallOfTheElementsPrints().begin(), CallOfTheElementsPrints().end());
                return prints;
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
                    if (k == kSteps - 1)
                    {
                        EndTotems(p);
                    }
                    return;
                }
                reads["ran"] = 1;
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == 0)
                {
                    int64 placed = 0;
                    for (uint32 i = 0; i < 4; ++i)
                    {
                        placed += p->addActionButton(p->GetTalentMgr().ActiveSpec(), uint8(ACTION_BUTTON_SHAMAN_TOTEMS_BAR + i), kTotemSpells[i], ACTION_BUTTON_SPELL) ? 1 : 0;
                    }
                    reads["buttons"] = placed;
                    reads["baseMana"] = int64(p->GetCreateMana());
                    int64 sum = 0;
                    int64 rule = 0;
                    int64 mods = 0;
                    for (uint32 i = 0; i < 4; ++i)
                    {
                        SpellEntry const* info = sSpellStore.LookupEntry(kTotemSpells[i]);
                        int64 const engine = info ? int64(Spell::CalculatePowerCost(info, p)) : -1;
                        int64 const clientRule = info ? int64(info->GetManaCostPercentage()) * reads["baseMana"] / 100 : -1;
                        reads["engine" + U(i)] = engine;
                        reads["rule" + U(i)] = clientRule;
                        sum += engine;
                        rule += clientRule;
                        mods += ModifiedPercent(*p, kTotemSpells[i], SPELLMOD_COST) == 100 ? 0 : 1;
                    }
                    mods += int64(p->Auras().GetAurasByType(SPELL_AURA_MOD_POWER_COST_SCHOOL).size() + p->Auras().GetAurasByType(SPELL_AURA_MOD_POWER_COST_SCHOOL_PCT).size());
                    reads["sum"] = sum;
                    reads["rule"] = rule;
                    reads["mods"] = mods;
                    m_rec.Note("his base mana " + std::to_string(reads["baseMana"]) + "; the four costs the engine reckons " + std::to_string(reads["engine0"]) + "/" +
                               std::to_string(reads["engine1"]) + "/" + std::to_string(reads["engine2"]) + "/" + std::to_string(reads["engine3"]) + ", the client's rule " +
                               std::to_string(rule) + " in all; " + std::to_string(mods) + " cost modifiers on him; " + std::to_string(placed) + " buttons placed");
                    p->Casting().RemoveSpellCooldown(kCall, true);
                    int64 const before = int64(p->GetPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kCall, p, 1));
                    reads["fall"] = before - int64(p->GetPower(POWER_MANA));
                    int64 standing = 0;
                    for (uint32 slot = 0; slot < 4; ++slot)
                    {
                        Totem* totem = TotemIn(*p, slot);
                        standing += totem && totem->GetEntry() == kTotemEntries[slot] ? 1 : 0;
                    }
                    reads["standing"] = standing;
                    m_rec.Note("Call of the Elements cast: cast " + U(uint32(reads["cast"])) + "; his mana fell by " + std::to_string(reads["fall"]) + "; " +
                               std::to_string(standing) + " of his four totems stand");
                    return;
                }
                p->Casting().RemoveSpellCooldown(kRecall, true);
                reads["cast"] = int64(CastAsHandler(p, kRecall, p, 2));
                int64 left = 0;
                for (uint32 slot = 0; slot < 4; ++slot)
                {
                    left += TotemIn(*p, slot) ? 1 : 0;
                }
                reads["left"] = left;
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "buttons") != 4 || Kept(st, 0, "cast") != int64(kCall) || Kept(st, 1, "cast") != int64(kRecall))
                {
                    return "BUG(staging: the steps did not all run, the four buttons were not placed or a cast did not start)";
                }
                if (Kept(st, 0, "mods") != 0)
                {
                    return "BUG(staging: he holds a cost modifier the scenario does not judge: " + std::to_string(Kept(st, 0, "mods")) + ")";
                }
                int64 const sum = Kept(st, 0, "sum");
                int64 const fall = Kept(st, 0, "fall");
                int64 const refund = Amount(EnergizeAmounts(1, kEnergize));
                bool rulesHold = true;
                bool shares = true;
                int64 wantRefund = 0;
                for (uint32 i = 0; i < 4; ++i)
                {
                    int64 const engine = Kept(st, 0, ("engine" + U(i)).c_str());
                    rulesHold = rulesHold && engine > 0 && std::llabs(engine - Kept(st, 0, ("rule" + U(i)).c_str())) <= 1;
                    wantRefund += engine * kRecallPercent / 100;
                }
                // each totem's share is a quarter of its cost to a point whatever the rounding (down or to nearest), so the refund is
                // the sum of the quarters to a point for each of the four
                shares = std::llabs(refund * 4 - sum) <= 4 * 4 + 3;
                bool const ok = Kept(st, 0, "standing") == 4 && rulesHold && sum > 0 && fall == sum && refund >= 0 && shares && std::llabs(refund - wantRefund) <= 4 &&
                                Kept(st, 1, "left") == 0;
                std::string const value = "cost=" + std::to_string(fall) + ",refund=" + std::to_string(refund < 0 ? 0 : refund);
                std::string const detail =
                    "Call of the Elements takes the cost of each of the four totems it drops (the percent of his base mana: " + std::to_string(sum) + " in all, the "
                    "client's rule " + std::to_string(Kept(st, 0, "rule")) + ") and Totemic Recall gives back a quarter of each (" + std::to_string(wantRefund) + " wanted, "
                    "a quarter of the sum " + std::to_string(sum / 4) + "); the master drops them for nothing and gives back nothing";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// `amounts` (the amounts of one spell's energize logs in a step, joined by `+`) as the one amount it holds; -1 for
            /// none or for more than one.
            static int64 Amount(std::string const& amounts)
            {
                return amounts.empty() || amounts.find('+') != std::string::npos ? -1 : int64(std::atoll(amounts.c_str()));
            }

            static constexpr uint32 kCall = 66842;
            static constexpr uint32 kRecall = 36936;
            static constexpr uint32 kEnergize = 39104;               ///< what Totemic Recall casts to give the mana back
            static constexpr uint32 kHealingStreamAura = 5672;
            static constexpr uint32 kHealingStreamTick = 52041;      ///< what 5672 triggers; its own heal is kHealingStreamHeal (52042)
            static constexpr int64 kRecallPercent = 25;              ///< 36936's value: the share of each totem's cost it gives back
            /// The four totem spells in the order of his slots (fire, earth, water, air), and the creature entry each sets down.
            static constexpr uint32 kTotemSpells[4] = { 3599, 8071, 5394, 8512 };
            static constexpr uint32 kTotemEntries[4] = { kSearingTotem, kStoneskinTotem, kHealingStreamTotem, kWindfuryTotem };
            static constexpr float kCamelYards = 40.0f;
            static constexpr uint32 kEveryMs = 2000;
            static constexpr uint32 kEndMs = 1500;
            static constexpr size_t kSteps = 2;
        };
    }

    void RegisterShamanCallOfTheElementsScenarios(Runner& r)
    {
        r.Register(new ShamanCallOfTheElementsCost());
    }
}
