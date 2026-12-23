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

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanGhostWolf.cpp
 * @brief Ghost Wolf and its speed floor (1652): his run speed in the form under a 50 and a 70 percent snare, and with the
 * form gone.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Ghost Wolf (2645: the form at effect 0 and +30 percent speed at effect 1), its speed floor
        /// (67116: aura 305 at 100) and Glyph of Ghost Wolf (59289), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& GhostWolfPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 2645: 49 fields, fnv 75c06644
                { 2645, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAmplitude", 1065353216 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 67116: 26 fields, fnv af65552c
                { 67116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 305 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 59289: 26 fields, fnv 6e3d4289
                { 59289, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /// `speed` in thousandths of a yard a second, whole; -1 for no unit.
        int64 Milli(Unit const* unit)
        {
            return unit ? int64(std::llround(double(unit->GetSpeed(MOVE_RUN)) * 1000.0)) : -1;
        }

        /// `milli` as a trace prints it, in tenths of a yard a second.
        std::string Tenths(int64 milli)
        {
            return milli < 0 ? std::string("none") : std::to_string((milli + 50) / 100);
        }

        /// Whether `got` is `base` x `num` / `den`, to within 15 thousandths of a yard a second.
        bool Near(int64 got, int64 base, double num, double den)
        {
            return got >= 0 && base >= 0 && std::llabs(got - int64(std::llround(double(base) * num / den))) <= 15;
        }

        /**
         * S1652 `shaman-ghost-wolf`: a level 85 dwarf shaman at 3000 spell power (the crit aura at -100) and a Camel 10 yards
         * ahead. Steps, each a wait whose act is named:
         *  1. at 0.3 s: his run speed read; Ghost Wolf (2645) cast at himself, triggered; the form, the speed floor (67116)
         *     and the run speed read;
         *  2. at 1.5 s: Hamstring's 50 percent snare (1715) put on him by the Camel, as a holder, for 20 s; the run speed read;
         *  3. at 2.7 s: the snare taken off and the 70 percent snare of Dazed (15571) put on him in its place; the run speed read;
         *  4. at 3.9 s: the form cancelled as the client's right-click does, the 70 percent snare left on him; the form, the
         *     floor and the run speed read.
         *
         * `ghostwolf`: `ghostwolf=speed=<before>/<form>/<50>/<70>/<after the form, in tenths of a yard a second>,floor=<held with
         * the form>/<held after it>`. OK when the form is Ghost Wolf and he holds 67116 with it, the run speed in the form is 1.30
         * times the speed before it (the 9.1 of the retail 4.3.4 sniff, build 15595, from 7.0), it stays at the speed before
         * the form under the 50 and the 70 percent snares (the floor of 67116, which the speed update reads as the least a slowed
         * unit runs at), and with the form gone and the snare still on him it is 0.30 times that speed and he holds no 67116.
         * The master's form casts 67116 itself (Aura::HandleShapeshiftBoosts), so the line reads OK there too: the record
         * holds the floor under a 70 percent snare.
         */
        class ShamanGhostWolf : public ShamanProofScenario
        {
        public:
            ShamanGhostWolf() : ShamanProofScenario("shaman-ghost-wolf", 1652, "ghostwolf") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), SelfRemoval(kGhostWolf, kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), GhostWolfPrints().begin(), GhostWolfPrints().end());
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
                if (k == kFormStep)
                {
                    reads["before"] = Milli(p);
                    p->CastSpell(p, kGhostWolf, true);
                    reads["form"] = int64(p->GetShapeshiftForm());
                    reads["floor"] = Holds(p, kSpeedFloor);
                    reads["speed"] = Milli(p);
                    m_rec.Note("his run speed " + Tenths(reads["before"]) + " before; after Ghost Wolf: form " + std::to_string(reads["form"]) +
                               ", he " + (reads["floor"] ? "holds " : "does not hold ") + U(kSpeedFloor) + ", run speed " + Tenths(reads["speed"]));
                    return;
                }
                if (k == kSnareFiftyStep)
                {
                    PutReadyAura(p, kHamstring, kSnareMs, camel);
                }
                else if (k == kSnareSeventyStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kHamstring);
                    PutReadyAura(p, kDazed, kSnareMs, camel);
                }
                reads["form"] = int64(p->GetShapeshiftForm());
                reads["floor"] = Holds(p, kSpeedFloor);
                reads["snare"] = AmountOf(p, k == kSnareFiftyStep ? kHamstring : kDazed, EFFECT_INDEX_0);
                reads["speed"] = Milli(p);
                m_rec.Note("form " + std::to_string(reads["form"]) + ", he " + (reads["floor"] ? "holds " : "does not hold ") + U(kSpeedFloor) +
                           "; his snare " + std::to_string(reads["snare"]) + " percent; run speed " + Tenths(reads["speed"]));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const before = Kept(st, kFormStep, "before");
                int64 const form = Kept(st, kFormStep, "speed");
                int64 const fifty = Kept(st, kSnareFiftyStep, "speed");
                int64 const seventy = Kept(st, kSnareSeventyStep, "speed");
                int64 const after = Kept(st, kEndStep, "speed");
                bool const staged = Kept(st, kFormStep, "form") == kGhostWolfForm && Kept(st, kSnareFiftyStep, "snare") == -50 &&
                                    Kept(st, kSnareSeventyStep, "snare") == -70;
                bool const floorHeld = Kept(st, kFormStep, "floor") == 1 && Kept(st, kSnareFiftyStep, "floor") == 1 &&
                                       Kept(st, kSnareSeventyStep, "floor") == 1;
                bool const floorGone = Kept(st, kEndStep, "floor") == 0 && Kept(st, kEndStep, "form") == 0;
                bool const speeds = Near(form, before, 130.0, 100.0) && Near(fifty, before, 1.0, 1.0) && Near(seventy, before, 1.0, 1.0) &&
                                    Near(after, before, 30.0, 100.0);
                bool const ok = staged && floorHeld && floorGone && speeds;
                std::string const value = "ghostwolf=speed=" + Tenths(before) + "/" + Tenths(form) + "/" + Tenths(fifty) + "/" + Tenths(seventy) + "/" +
                                          Tenths(after) + ",floor=" + std::to_string(Kept(st, kFormStep, "floor")) + "/" +
                                          std::to_string(Kept(st, kEndStep, "floor"));
                std::string const detail =
                    "Ghost Wolf (2645) runs 30 percent faster and comes with 67116, whose minimum-speed aura keeps a slow from taking him "
                    "below his normal speed; with the form gone the snare slows him again" +
                    (staged ? std::string() : std::string("; the staging did not hold (the form or a snare)"));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kGhostWolf = 2645;
            static constexpr uint32 kSpeedFloor = 67116;
            static constexpr uint32 kHamstring = 1715;             ///< a 50 percent snare (aura 33 at -50)
            static constexpr uint32 kDazed = 15571;                ///< a 70 percent snare (aura 33 at -70)
            static constexpr int64 kGhostWolfForm = 16;            ///< FORM_GHOSTWOLF
            static constexpr int32 kSnareMs = 20000;
            static constexpr uint32 kStepMs = 1200;
            static constexpr uint32 kFormStep = 0;
            static constexpr uint32 kSnareFiftyStep = 1;
            static constexpr uint32 kSnareSeventyStep = 2;
            static constexpr uint32 kEndStep = 3;
            static constexpr uint32 kSteps = 4;
        };
    }

    void RegisterShamanGhostWolfScenarios(Runner& r)
    {
        r.Register(new ShamanGhostWolf());
    }
}
