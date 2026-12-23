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
#include "combat/ThreatManager.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockSoulshatter.cpp
 * @brief Soulshatter's (29858) threat cut. Order 1402.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1402 `warlock-soulshatter`: Soulshatter (29858: a dummy effect at the enemies within 50 yards whose script has
         * the caster cast 32835, MODIFY_THREAT_PERCENT -90, on each hostile creature) cast by a level 85 Destruction warlock
         * taught it, who holds 1,000 threat on the Camel six yards ahead (put on by call, UnitCombat::AddThreat). Steps, each a
         * wait whose act is named:
         *  1. at 0.3 s: the Camel's threat for him added (1,000), read, Soulshatter cast at himself; the step lasts 0.8 s;
         *  2. at 1.1 s: the step marks the end (its read keeps the threat after).
         * The Camel is made to attack him by call (UnitCombat::Attack at the first step, before the cast: threat alone starts no combat
         * in a Creature, which the box run showed), which makes it his enemy for Soulshatter's dummy: `EffectDummyGenericSoulshatter` casts 32835 only on a target hostile
         * to him (`SpellEffectDummyHandlers.cpp:798`), and the Camel's faction 7 is neutral, hostile only as his attacker
         * (`UnitHostility.cpp:63-64`). The plan therefore says he takes damage. Box run before the fix: threat=1000/1000, no 32835 cast, the Camel
         * without a victim.
         *
         * `soulshatter`: `soulshatter=threat=<before>/<after>`. OK at `threat=1000/100` (within 1): the text "Reduces
         * threat by 90% for all enemies within 50 yards" and 32835's -90 (`spell_info.py 32835`) leave a tenth. Source: #913's To prove 1. The master reads the
         * same rows: the line is the same on both trees.
         */
        class WarlockSoulshatter : public WarlockProofScenario
        {
        public:
            WarlockSoulshatter() : WarlockProofScenario("warlock-soulshatter", 1402, "soulshatter") {}

        protected:
            std::vector<uint32> Spells() const override { return { kSoulshatter }; }
            bool TakesDamage() const override { return true; }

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
                    if (k == kEndStep && camel)
                    {
                        reads["after"] = int64(camel->Combat().GetThreatManager().getThreat(p) + 0.5f);
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k != 0 || !camel)
                {
                    return;
                }
                camel->Combat().AddThreat(p, kThreat);
                // threat alone starts no combat in a Creature (box run: no victim, so the Camel was not hostile to him and the
                // dummy cast no 32835); the Camel made his attacker by call, as the Aftermath scenario does
                reads["victim"] = camel->Combat().Attack(p, false) && camel->getVictim() == p ? 1 : 0;
                reads["before"] = int64(camel->Combat().GetThreatManager().getThreat(p) + 0.5f);
                reads["cast"] = Cast(p, kSoulshatter, p, k);
                m_rec.Note(std::string("the Camel ") + (reads["victim"] ? "attacks him" : "does not attack him") + "; his threat on it " + std::to_string(reads["before"]) + "; he casts Soulshatter: cast " + U(uint32(reads["cast"])));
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
                ran = ran && Kept(st, 0, "cast") == int64(kSoulshatter) && Kept(st, 0, "victim") == 1;
                int64 const before = Kept(st, 0, "before");
                int64 const after = Kept(st, kEndStep, "after");
                bool const ok = ran && before == int64(kThreat) && after >= 99 && after <= 101;
                std::string const value = "soulshatter=threat=" + Num(before) + "/" + Num(after);
                std::string const detail =
                    "Soulshatter (" + U(kSoulshatter) + ") cuts the 1,000 threat he holds on the Camel by 90 percent (32835's -90), to 100";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSoulshatter = 29858;
            static constexpr float kThreat = 1000.0f;
            static constexpr uint32 kCastMs = 800;
            static constexpr uint32 kEndMs = 300;
            static constexpr uint32 kEndStep = 1;
            static constexpr size_t kSteps = 2;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 29858: 26 fields, fnv 5e264be4
                    { 29858, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", -90 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 27 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockSoulshatterScenarios(Runner& r)
    {
        r.Register(new WarlockSoulshatter());
    }
}
