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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightUnholyCommand.cpp
 * @brief The scenario of Unholy Command: a kill that gives experience ends Death Grip's cooldown (2353).
 */

namespace Harness
{
    namespace
    {
        /// The fingerprints beyond the base prints, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& UnholyCommandPrints()
        {
            static std::vector<SpellPrint> const prints = DeathKnightPrints(
            {
// 49588: 26 fields, fnv 7f4a4026
{ 49588, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -5000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49589: 26 fields, fnv 27ee69c2
{ 49589, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -10000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49576: 26 fields, fnv 486cb2c3
{ 49576, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49560: 72 fields, fnv 32cc7726
{ 49560, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 49575 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 6 }, { "eff0.EffectRadiusIndex_1", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff0.ImplicitTarget_1", 47 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 11 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 114 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 49575: 26 fields, fnv 3966ecbe
{ 49575, { { "eff0.present", 1 }, { "eff0.Effect", 42 }, { "eff0.EffectAmplitude", 1115422720 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 150 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2353 `deathknight-unholy-command`: a level 85 human death knight with no talents, a Camel three yards
         * ahead, a second Camel of his level and a boar of level 10 beside it, and Unholy Command's second rank (49589)
         * put on him. He Death Grips (49576) the first Camel so that the cooldown runs:
         *  - `kill`: the second Camel dies by him, a kill that gives experience;
         *  - `grey`: the boar dies by him after another grip, a kill that gives none.
         *
         * Each field says whether Death Grip's cooldown runs after the kill. OK at `kill=ready,grey=runs`; at the
         * base (BUG) `kill=runs,grey=runs`.
         */
        class DeathKnightUnholyCommand : public DeathKnightProofScenario
        {
        public:
            DeathKnightUnholyCommand()
                : DeathKnightProofScenario("deathknight-unholy-command", 2353, "deathknightUnholyCommand") {}

        protected:
            std::vector<SpellPrint> Prints() const override { return UnholyCommandPrints(); }
            std::vector<uint32> KitSpells() const override { return { kDeathGrip }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, 2.0f), std::make_pair(0.0f, -2.0f) };
            }

            std::pair<uint32, uint32> ExtraTarget(size_t camel) const override
            {
                return camel == 1 ? std::make_pair(kGreyEntry, kGreyLevel)
                                  : std::make_pair(TargetEntry(), TargetLevel());
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps = { Wait(kActMs) };
                for (uint32 camel = 1; camel < kSteps; ++camel)
                {
                    Step kill = Kill(kActMs);
                    kill.target = camel;
                    steps.push_back(kill);
                }
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || st.targets.empty())
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == 0)
                {
                    PutAura(p, kTalent);
                }
                else
                {
                    // the kill has been made: its procs ran with it
                    reads["cd"] = Running(*p);
                    m_rec.Note("kill " + U(k) + ": Death Grip's cooldown " + (reads["cd"] ? "runs" : "ready"));
                }
                if (k + 1 < kSteps)
                {
                    Creature* camel = p->GetMap()->GetCreature(st.targets.front());
                    if (!camel)
                    {
                        return;
                    }
                    ReadyCast(*p, kDeathGrip);
                    DropForced();
                    for (uint32 n = 0; n < 2; ++n)
                    {
                        Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    }
                    p->CastSpell(camel, kDeathGrip, false);
                    reads["gripped"] = Running(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                if (Kept(st, 0, "gripped") != 1 || Kept(st, 1, "gripped") != 1)
                {
                    return "INVALID(a Death Grip left no cooldown)";
                }
                std::string const value = std::string("kill=") + Text(st, 1) + ",grey=" + Text(st, 2);
                bool const ok = value == "kill=ready,grey=runs";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a kill that gives experience ends Death Grip's cooldown, another does not)";
            }

        private:
            static int64 Running(Player& p)
            {
                return p.Casting().GetSpellCooldownMgr().HasSpellCooldown(kDeathGrip, WorldClock::NowUnixMs()) ? 1 : 0;
            }

            static char const* Text(St const& st, uint32 k) { return Kept(st, k, "cd") ? "runs" : "ready"; }

            static constexpr uint32 kDeathGrip = 49576;
            static constexpr uint32 kTalent = 49589;
            static constexpr uint32 kGreyEntry = 1984;              ///< a boar: the Camel has no level 10 stats
            static constexpr uint32 kGreyLevel = 10;
            static constexpr uint32 kActMs = 2500;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterDeathKnightUnholyCommandScenarios(Runner& r)
    {
        r.Register(new DeathKnightUnholyCommand());
    }
}
