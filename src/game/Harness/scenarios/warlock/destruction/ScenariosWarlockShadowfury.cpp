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
 * @file ScenariosWarlockShadowfury.cpp
 * @brief Shadowfury's scenario: its hit and its stun on the Camels in its eight yards and not on one outside them.
 * Order 1375.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1375 `warlock-shadowfury-stun`: Shadowfury (30283: a hit of Shadow damage and a 3,000 ms stun, both effects at
         * the target type 16 of enemies in an area, a radius of 8 yards: SpellRadius 14) cast at the place of Camel A, six
         * yards from a level 85 Destruction warlock who is taught it, with Camel B three yards across from A and Camel C
         * twelve yards across from A, outside the radius. His mana is set to its maximum before the cast. Steps, each a
         * wait whose act is named:
         *  1. at 0.3 s: Shadowfury at A's place, an instant cast (the client's data: cast time 0); the step's read, 0.3 s
         *     later, finds what each Camel holds of 30283; the step lasts 3.5 s;
         *  2. at 3.8 s: the step marks the end.
         *
         * `shadowfury`: `shadowfury=stun=<A>,<B>,<C>,hits=<damage logs of 30283 in step 1's windows>`, each Camel's stun as
         * `<1 when it holds his 30283>/<its whole duration in ms>`. OK at `stun=1/3000,1/3000,0/-1,hits=2`: the stun's
         * duration is the spell's 3,000 ms (`spell_info.py 30283`: durationMs 3000; the text "stunning all enemies within
         * $a1 yds for $d"), A and B stand inside the 8 yards of the point and each takes the hit and the stun, and C, twelve
         * yards from it, takes neither. The master reads the same rows (this wave changes no engine code): the line proves
         * the area and the stun on both trees. The end of the stun is not read: a Camel with no victim walks home when a
         * control effect ends.
         */
        class WarlockShadowfuryStun : public WarlockProofScenario
        {
        public:
            WarlockShadowfuryStun() : WarlockProofScenario("warlock-shadowfury-stun", 1375, "shadowfury") {}

        protected:
            std::vector<uint32> Spells() const override { return { kShadowfury }; }

            /// Camel B three yards across from A, Camel C twelve.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kBesideYards }, { 0.0f, kOutsideYards } };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kShadowfuryMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(PrintsWith({}), Extra());
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Creature* camels[3] = { NULL, NULL, NULL };
                for (size_t i = 0; i < 3 && i < st.targets.size(); ++i)
                {
                    camels[i] = Get(st.targets[i]);
                }
                ObjectGuid const own = p->GetObjectGuid();
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k == 0)
                    {
                        for (uint32 i = 0; i < 3; ++i)
                        {
                            std::string const key = std::string("c") + U(i);
                            ReadHolder(reads, camels[i], kShadowfury, own, key);
                            m_rec.Note("Camel " + U(i) + " holds his 30283: " + std::string(reads[key + ".held"] ? "held" : "not held") + ", whole " +
                                       std::to_string(reads[key + ".whole"]) + " ms");
                        }
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == 0)
                {
                    if (!camels[0] || !camels[1] || !camels[2])
                    {
                        m_rec.Note("a Camel did not spawn");
                        return;
                    }
                    reads["cast"] = 1;
                    CastAtPoint(p, kShadowfury, camels[0]->Where().X(), camels[0]->Where().Y(), camels[0]->Where().Z(), uint8(k + 1));
                }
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
                ran = ran && Kept(st, 0, "cast") == 1;
                std::string text;
                bool stunned[3] = { false, false, false };
                for (uint32 i = 0; i < 3; ++i)
                {
                    std::string const key = std::string("c") + U(i);
                    int64 const held = Kept(st, 0, (key + ".held").c_str());
                    int64 const whole = Kept(st, 0, (key + ".whole").c_str());
                    stunned[i] = held == 1 && whole == kStunMs;
                    text += (i ? "," : "") + std::to_string(held) + "/" + std::to_string(whole);
                }
                size_t const hits = HitAmounts(0, kShadowfury).size();
                bool const ok = ran && stunned[0] && stunned[1] && Kept(st, 0, "c2.held") == 0 && hits == 2;
                std::string const value = "shadowfury=stun=" + text + ",hits=" + U(uint32(hits));
                std::string const detail =
                    "Shadowfury (" + U(kShadowfury) + ") cast at Camel A's place hits and stuns A and B, inside its 8 yards, for the spell's 3000 ms, and not C, 12 yards "
                    "from the point";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kShadowfury = 30283;
            static constexpr int64 kStunMs = 3000;              ///< 30283's duration
            static constexpr float kBesideYards = 3.0f;
            static constexpr float kOutsideYards = 12.0f;
            static constexpr uint32 kShadowfuryMs = 3500;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 2;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 30283: 49 fields, fnv 727deabb
                    { 30283, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 342 }, { "eff0.EffectBonusCoefficient", 1046160081 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 65 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRealPointsPerLevel", 1070386381 }, { "eff0.ImplicitTarget_0", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 12 }, { "eff1.EffectRadiusIndex_0", 14 }, { "eff1.ImplicitTarget_0", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockShadowfuryScenarios(Runner& r)
    {
        r.Register(new WarlockShadowfuryStun());
    }
}
