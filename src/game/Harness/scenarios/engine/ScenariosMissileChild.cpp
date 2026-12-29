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


/**
 * @file ScenariosMissileChild.cpp
 * @brief The scenario of the spell a missile launches as it arrives (3831).
 */

#include "Harness/StagedCasterScenario.h"
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace Harness
{
    using namespace SpellScenarioTools;

    namespace
    {
        /**
         * S3831 `engine-missile-child`: a level 85 human priest and a Camel 40 yards in front of him with a million
         * health. He casts Hurl Boulder (62306, 40 yards a second), triggered, at the Camel's place: its missile
         * arrives after one second and launches 62307, which has no speed of its own and does not fly again. The
         * Camel's health is read 1.5 s and 3.5 s after the cast.
         *
         * `boulder`: `early=<hurt at 1.5 s>,late=<hurt at 3.5 s>`. OK at `early=1,late=1`; a launched spell that flies a
         * second time reads `early=0,late=1`.
         */
        class EngineMissileChild : public StagedCasterScenario
        {
        public:
            EngineMissileChild() : StagedCasterScenario("engine-missile-child", 3831, "boulder", CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            float TargetDistance() const override { return 40.0f; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(1600, 1500), Wait(1900) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
// 62306: 26 fields, fnv 822226ca
{ 62306, { { "eff0.present", 1 }, { "eff0.Effect", 32 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 14 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.EffectTriggerSpell", 62307 }, { "eff0.ImplicitTarget_0", 89 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 62307: 72 fields, fnv 255aab32
{ 62307, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 26999 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 6001 }, { "eff0.EffectRadiusIndex_0", 9 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 1 }, { "eff1.Effect", 87 }, { "eff1.EffectBasePoints", 1799 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 401 }, { "eff1.EffectRadiusIndex_0", 15 }, { "eff1.ImplicitTarget_0", 52 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectBasePoints", 13500 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 65045 }, { "eff2.ImplicitTarget_0", 87 }, { "eff2.EffectIndex", 2 } } },
// 65045: 49 fields, fnv 52d04b4d
{ 65045, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 62297 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 18 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 8 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 18 }, { "eff1.ImplicitTarget_0", 8 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                if (k >= kSteps || !target)
                {
                    return;
                }
                if (atRead)
                {
                    st.seen[k].reads["hurt"] = target->GetHealth() < kHealth ? 1 : 0;
                }
                else if (k == 0)
                {
                    target->SetMaxHealth(kHealth);
                    target->SetHealth(kHealth);
                    p->CastSpell(target->Where().X(), target->Where().Y(), target->Where().Z(), kBoulder, true);
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                std::string const value = "early=" + Hurt(st, 0) + ",late=" + Hurt(st, 1);
                bool const ok = value == "early=1,late=1";
                return value + (ok ? "(OK: " : "(BUG: ") + "the spell a missile launches hits as the missile arrives)";
            }

        private:
            static std::string Hurt(St const& st, uint32 k)
            {
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find("hurt");
                return i == st.seen[k].reads.end() ? std::string("-") : std::to_string(i->second);
            }

            static constexpr uint32 kBoulder = 62306;
            static constexpr uint32 kHealth = 1000000;
            static constexpr size_t kSteps = 2;
        };
    }

    void RegisterMissileChildScenarios(Runner& r)
    {
        r.Register(new EngineMissileChild());
    }
}
