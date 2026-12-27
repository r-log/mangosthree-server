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

#include "Harness/scenarios/rogue/RogueScenarioHelpers.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosRogueLegendary.cpp
 * @brief The scenario of the legendary daggers (2897): the chance of a stack on a hit, Fury of the Destroyer and the
 * points its finishing moves give back, and the lesser stage's stacks without Fury.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2897 `rogue-legendary`: a level 85 orc Subtlety rogue and a Camel 3 yards ahead. One step, all of it in one
         * act: with 109939, 400 forced plain swings of the main hand, the stacks counted by the aura updates of 109941
         * (110 expected at 27.5%, ok from 65 to 155: neither every hit nor Combat's 9.5%); then 48 stacks by hand and
         * swings until one more (49 stacks start Fury for certain): its buff up with no stacks left, and the points;
         * within its 6 s Eviscerate and Slice and Dice, the points after each; then 109956 alone, 220 swings (60
         * expected, ok from 27 to 94, never Fury).
         *
         * `rate=<ok|low|high>,fury=<0|1>,points=<n>,evis=<n>,slice=<n>,first=<ok|low|high|fury>`
         */
        class RogueLegendary : public RogueProofScenario
        {
        public:
            RogueLegendary() : RogueProofScenario("rogue-legendary", 2897, "rogueLegendary") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<uint32> KitSpells() const override { return { kEviscerate, kSliceAndDice }; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kSubtlety); }

            bool TakesDamage() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(kSubtlety, {
// 31211: 49 fields, fnv 1ac895a9
{ 31211, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 229 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 134217728 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 2098: 26 fields, fnv 5d7c86de
{ 2098, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectPointsPerResource", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5171: 26 fields, fnv 59188506
{ 5171, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 319 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 109939: 26 fields, fnv 58d8e727
{ 109939, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.EffectTriggerSpell", 109941 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 109941: 26 fields, fnv 327a1c2b
{ 109941, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 17 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 109949: 49 fields, fnv 8b4227db
{ 109949, { { "eff0.present", 1 }, { "eff0.Effect", 80 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 576460790962192384 }, { "eff1.EffectTriggerSpell", 109950 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 109950: 26 fields, fnv 0e3057a1
{ 109950, { { "eff0.present", 1 }, { "eff0.Effect", 80 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 109956: 26 fields, fnv ce7eb307
{ 109956, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.EffectTriggerSpell", 109955 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 109955: 26 fields, fnv ebe641ea
{ 109955, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 109960: 26 fields, fnv 504f5c63
{ 109960, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.EffectTriggerSpell", 109959 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 109959: 26 fields, fnv ff0d08bb
{ 109959, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                camel->SetMaxHealth(kCamelHealth);
                DropForcedProcs();

                // the chance of a stack
                p->CastSpell(p, kLastStage, true);
                uint32 const rated = Swings(*p, *camel, kShadows, kRateSwings);
                std::string const rate = rated > kRateHigh ? "high" : rated < kRateLow ? "low" : "ok";

                // Fury
                Clear(*p);
                for (uint32 n = 0; n < kByHand; ++n)
                {
                    p->CastSpell(p, kShadows, true);
                }
                uint32 const before = Doses(*p, kShadows, p->GetObjectGuid());
                uint32 swings = 0;
                while (swings < kUntilOneMore && Doses(*p, kShadows, p->GetObjectGuid()) == before)
                {
                    Land(*p, *camel);
                    ++swings;
                }
                uint32 const left = Doses(*p, kShadows, p->GetObjectGuid());
                int64 const fury = Holds(p, kFury) && !left ? 1 : 0;
                uint32 const points = p->GetComboPoints();

                // the finishing moves under it
                ArmStrike(*p, Combat::ForcedOutcome::Hit);
                ReadyAgain(*p, kEviscerate);
                SpellCastResult const evisResult = Strike(*p, *camel, kEviscerate);
                uint32 const evis = p->GetComboPoints();
                DropForced();
                ReadyAgain(*p, kSliceAndDice);
                SpellCastResult const sliceResult = Strike(*p, *p, kSliceAndDice);
                uint32 const slice = p->GetComboPoints();

                // the first stage: stacks and no Fury
                Clear(*p);
                p->Auras().RemoveAurasDueToSpell(kLastStage);
                p->CastSpell(p, kFirstStage, true);
                uint32 const lesser = Swings(*p, *camel, kNightmare, kFirstSwings);
                std::string const first = Holds(p, kFury) ? "fury"
                                          : lesser > kFirstHigh ? "high" : lesser < kFirstLow ? "low" : "ok";

                m_value = "rate=" + rate + ",fury=" + std::to_string(fury) + ",points=" + std::to_string(points) +
                          ",evis=" + std::to_string(evis) + ",slice=" + std::to_string(slice) + ",first=" + first;
                m_rec.Note("last stage: " + std::to_string(rated) + " stacks of " + std::to_string(kRateSwings) +
                           " swings; by hand " + std::to_string(before) + ", " + std::to_string(swings) +
                           " swings more, " + std::to_string(left) + " stacks left; Eviscerate " +
                           RefusalName(int32(evisResult)) + ", Slice and Dice " + RefusalName(int32(sliceResult)) +
                           "; first stage: " + std::to_string(lesser) + " stacks of " + std::to_string(kFirstSwings) +
                           " swings");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                bool const ok = m_value == "rate=ok,fury=1,points=5,evis=5,slice=5,first=ok";
                std::string const detail = "a hit gives a stack by chance; past 30 stacks Fury takes them, gives five "
                                           "points and gives them back after each finishing move; the first stage "
                                           "never gives Fury";
                return m_value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// One landed white swing of the main hand.
            static void Land(Player& p, Creature& camel)
            {
                camel.SetHealth(camel.GetMaxHealth());
                Swing(p, camel, BASE_ATTACK, Combat::ForcedOutcome::Hit);
            }

            /// The aura updates of `aura` that `count` landed swings bring: one for each stack gained.
            uint32 Swings(Player& p, Creature& camel, uint32 aura, uint32 count)
            {
                size_t const from = m_rec.Packets().size();
                for (uint32 n = 0; n < count; ++n)
                {
                    Land(p, camel);
                }
                return AurasSince(m_rec, from, aura);
            }

            /// The stacks, Fury and the points gone.
            static void Clear(Player& p)
            {
                p.Auras().RemoveAurasDueToSpell(kShadows);
                p.Auras().RemoveAurasDueToSpell(kFury);
                p.ClearComboPoints();
            }

            static constexpr uint32 kLastStage = 109939;
            static constexpr uint32 kShadows = 109941;
            static constexpr uint32 kFury = 109949;
            static constexpr uint32 kFirstStage = 109956;
            static constexpr uint32 kNightmare = 109955;
            static constexpr uint32 kEviscerate = 2098;
            static constexpr uint32 kSliceAndDice = 5171;

            static constexpr uint32 kRateSwings = 400;
            static constexpr uint32 kRateLow = 65;
            static constexpr uint32 kRateHigh = 155;
            static constexpr uint32 kByHand = 48;
            static constexpr uint32 kUntilOneMore = 200;
            static constexpr uint32 kFirstSwings = 220;
            static constexpr uint32 kFirstLow = 27;
            static constexpr uint32 kFirstHigh = 94;

            static constexpr uint32 kCamelHealth = 100000000;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            std::string m_value;
        };
    }

    void RegisterRogueLegendaryScenarios(Runner& r)
    {
        r.Register(new RogueLegendary());
    }
}
