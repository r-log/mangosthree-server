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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockImprovedImmolate.cpp
 * @brief Improved Immolate's and Glyph of Immolate's scenario: the first tick of Immolate with neither, with the talent's
 * third rank and with the glyph beside it. Order 1374.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1374 `warlock-improved-immolate`: Improved Immolate's third rank (17834: two ADD_PCT_MODIFIER effects of 30, the
         * first of the damage operation, misc 0, the second of the damage over time, misc 22, both on Immolate's class
         * mask) and Glyph of Immolate (56228: ADD_PCT_MODIFIER 10 of the damage over time, on Immolate) put on a level 85
         * Destruction warlock by call (the warlock as their caster; not taught), whose Immolate (348) is cast at the Camel
         * six yards ahead with neither, with the talent and with both, and the amount of the first tick of each read. His
         * mana is set to its maximum before each cast, which is the cast handler's (CastAsHandler); the Camel's Immolate is
         * taken off it before each cast but the first. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Immolate at the Camel, a cast of about 1.9 s and a first tick at about 5.2 s; the step lasts 6 s;
         *  2. at 6.3 s: the Camel's Immolate taken off, the talent put on him, then Immolate; 6 s;
         *  3. at 12.3 s: the Camel's Immolate taken off, the glyph put on him, then Immolate; 6 s;
         *  4. at 18.3 s: the Camel's Immolate taken off; the step marks the end.
         *
         * `improvedimmolate`: `improvedimmolate=tick=<no talent>/<talent>/<talent and glyph>,percent=<talent over none>/
         * <both over none>`, the percents in whole percent (rounded). OK when the talent's tick is 130 percent of the plain
         * one and the tick with the glyph 140 percent, each within 2 points of the amount: the percent modifiers of one
         * operation add (the client's data: the text "Increases the damage done by your Immolate spell by $s1%" with the
         * talent's second effect of the damage over time at 30, and the glyph's "Increases the periodic damage of your
         * Immolate by 10%"), and a tick takes the damage-over-time operation alone (`UnitCombatBonus.cpp` applies
         * SPELLMOD_DOT for a periodic tick, SPELLMOD_DAMAGE otherwise). The direct hit is not judged: its base rolls in a
         * band. The master reads the same rows (this wave changes no engine code): the line proves the data on both trees.
         */
        class WarlockImprovedImmolate : public WarlockProofScenario
        {
        public:
            WarlockImprovedImmolate() : WarlockProofScenario("warlock-improved-immolate", 1374, "improvedimmolate") {}

        protected:
            std::vector<uint32> Spells() const override { return { kImmolate }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kImmolateMs), Wait(kImmolateMs), Wait(kImmolateMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(PrintsWith({ kImmolate }), Extra());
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
                if (k > 0)
                {
                    camel->Auras().RemoveAurasDueToSpell(kImmolate);
                    m_rec.Note("the Camel's Immolate taken off: " + HolderOf(camel, kImmolate));
                }
                if (k == 1)
                {
                    PutAura(p, kImprovedImmolate, p);
                    m_rec.Note("his Improved Immolate (" + U(kImprovedImmolate) + ") put on him by call: " + HolderOf(p, kImprovedImmolate));
                }
                else if (k == 2)
                {
                    PutAura(p, kGlyphOfImmolate, p);
                    m_rec.Note("his Glyph of Immolate (" + U(kGlyphOfImmolate) + ") put on him by call: " + HolderOf(p, kGlyphOfImmolate));
                }
                if (k == kSteps - 1)
                {
                    return;
                }
                reads["cast"] = Cast(p, kImmolate, camel, k);
                m_rec.Note("he casts Immolate at the Camel: cast " + U(uint32(reads["cast"])));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                for (uint32 k = 0; k + 1 < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "cast") == int64(kImmolate);
                }
                int64 tick[3] = { 0, 0, 0 };
                for (uint32 k = 0; k < 3; ++k)
                {
                    std::vector<uint32> const ticks = TickAmounts(k, kImmolate);
                    tick[k] = ticks.empty() ? 0 : int64(ticks.front());
                }
                bool const ticked = tick[0] > 0 && tick[1] > 0 && tick[2] > 0;
                int64 const talent = ticked ? (tick[1] * 100 + tick[0] / 2) / tick[0] : 0;
                int64 const both = ticked ? (tick[2] * 100 + tick[0] / 2) / tick[0] : 0;
                bool const ok = ran && ticked && Within(tick[1], tick[0] * 130 / 100, 2) && Within(tick[2], tick[0] * 140 / 100, 2);
                std::string const value = "improvedimmolate=tick=" + std::to_string(tick[0]) + "/" + std::to_string(tick[1]) + "/" + std::to_string(tick[2]) +
                                          ",percent=" + std::to_string(talent) + "/" + std::to_string(both);
                std::string const detail =
                    "Immolate's first tick (" + U(kImmolate) + ") is 130 percent of the plain one with Improved Immolate's third rank (" + U(kImprovedImmolate) +
                    ": +30 on the damage over time) and 140 percent with Glyph of Immolate (" + U(kGlyphOfImmolate) + ": +10 more), the percents of one operation "
                    "adding";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kImprovedImmolate = 17834;  ///< rank 3: +30 percent to Immolate's damage and to its damage over time
            static constexpr uint32 kGlyphOfImmolate = 56228;   ///< +10 percent to Immolate's damage over time
            static constexpr uint32 kImmolateMs = 6000;         ///< a cast of about 1.9 s, the first tick at about 5.2 s
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 4;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 17834: 72 fields, fnv 7bab775c
                    { 17834, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 286 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 36028797018963968 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 56228: 26 fields, fnv 8a14c7c3
                    { 56228, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockImprovedImmolateScenarios(Runner& r)
    {
        r.Register(new WarlockImprovedImmolate());
    }
}
