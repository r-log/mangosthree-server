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
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockHowlOfTerror.cpp
 * @brief Howl of Terror's (5484) fear inside its ten yards and not outside them. Order 1405.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1405 `warlock-howl-of-terror`: Howl of Terror (5484: a cast of 1,500 ms whose first effect is a fear aura of 8,000
         * ms on the enemies within the 10 yards of SpellRadius 13 about the caster) cast by a level 85 Destruction warlock
         * taught it, with Camel A six yards ahead and Camel B fourteen yards ahead, outside the ten yards. His mana is set
         * to its maximum before the cast. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Howl of Terror at himself; the step lasts 3.0 s, past the cast;
         *  2. at 3.3 s: the fear aura (5484) on each Camel read.
         *
         * `howl`: `howl=a=<1 when A holds 5484>/<its whole duration, ms>,b=<1 when B holds it>`. OK at `howl=a=1/8000,b=0`:
         * the data's duration is 8,000 ms (`spell_info.py 5484`) and the radius 10 yards (SpellRadius 13), so that A is
         * feared and B is not. Source: #913's To prove 2 (Howl of Terror was only in a unit test). The glyph's cooldown is
         * 1407's. The master reads the same rows: the line is the same on both trees.
         */
        class WarlockHowlOfTerror : public WarlockProofScenario
        {
        public:
            WarlockHowlOfTerror() : WarlockProofScenario("warlock-howl-of-terror", 1405, "howl") {}

        protected:
            std::vector<uint32> Spells() const override { return { kHowl }; }

            /// Camel B eight yards beyond A, fourteen from him.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { kBeyondYards, 0.0f } };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kCastMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(PrintsWith({}), Extra());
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
                if (k == 0)
                {
                    reads["cast"] = Cast(p, kHowl, p, k);
                    m_rec.Note("he casts Howl of Terror at himself: cast " + U(uint32(reads["cast"])));
                    return;
                }
                Creature* second = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                SpellAuraHolder* holderA = camel ? camel->Auras().GetSpellAuraHolder(kHowl, p->GetObjectGuid()) : NULL;
                reads["a"] = holderA ? 1 : 0;
                reads["aWhole"] = holderA ? int64(holderA->GetAuraMaxDuration()) : -1;
                reads["b"] = second && second->Auras().GetSpellAuraHolder(kHowl, p->GetObjectGuid()) ? 1 : 0;
                reads["both"] = camel && second ? 1 : 0;
                m_rec.Note(std::string("Camel A holds the fear: ") + (reads["a"] ? "yes" : "no") + ", whole " + std::to_string(reads["aWhole"]) +
                           " ms; Camel B (fourteen yards out): " + (reads["b"] ? "yes" : "no"));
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
                ran = ran && Kept(st, 0, "cast") == int64(kHowl) && Kept(st, 1, "both") == 1;
                int64 const a = Kept(st, 1, "a");
                int64 const whole = Kept(st, 1, "aWhole");
                int64 const b = Kept(st, 1, "b");
                bool const ok = ran && a == 1 && whole == kFearMs && b == 0;
                std::string const value = "howl=a=" + std::to_string(a) + "/" + std::to_string(whole) + ",b=" + std::to_string(b);
                std::string const detail =
                    "Howl of Terror (" + U(kHowl) + ") fears the Camel six yards from him for 8,000 ms and not the Camel fourteen yards out (its radius is 10 yards)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHowl = 5484;
            static constexpr float kBeyondYards = 8.0f;
            static constexpr int64 kFearMs = 8000;              ///< 5484's duration (`spell_info.py 5484`)
            static constexpr uint32 kCastMs = 3000;             ///< a cast of 1,500 ms and the margin
            static constexpr uint32 kEndMs = 300;
            static constexpr size_t kSteps = 2;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 5484: 49 fields, fnv a5eb681f
                    { 5484, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockHowlOfTerrorScenarios(Runner& r)
    {
        r.Register(new WarlockHowlOfTerror());
    }
}
