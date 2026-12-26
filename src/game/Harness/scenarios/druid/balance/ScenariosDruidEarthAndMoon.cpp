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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"
#include "entities/creature/Creature.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidEarthAndMoon.cpp
 * @brief Earth and Moon (48506): what the blast of Wild Mushroom: Detonate puts on, and what Starsurge does not (2455).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2455 `druid-earth-and-moon-mushrooms`: a druid with Earth and Moon (48506) casts a mushroom (88747,
         * triggered) under the Camel and detonates it (88751, the spell hit forced), then casts Starsurge (78674,
         * triggered, the spell hit forced) at a second Camel ten yards off the first.
         *
         * `detonate=<the first Camel holds 60433>,starsurge=<the second does>`. OK at `detonate=yes,starsurge=no`: the
         * client's text names "Wrath, Starfire and Wild Mushroom: Detonate". BUG where the blast puts nothing on:
         * `detonate=no,starsurge=no`.
         */
        class DruidEarthAndMoonMushrooms : public DruidProofScenario
        {
        public:
            DruidEarthAndMoonMushrooms()
                : DruidProofScenario("druid-earth-and-moon-mushrooms", 2455, "druidEarthAndMoon") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kBalance, { kEarthAndMoon });
            }

            std::vector<uint32> KitSpells() const override { return { kWildMushroom, kDetonate, kStarsurge }; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(0.0f, kSecondSide) };
            }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(2000, 1000), WaitRead(2500, 1500), WaitRead(3000, 2500) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 16814: 26 fields, fnv f84a7c16
{ 16814, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -150 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 48506: 49 fields, fnv d5a766c4
{ 48506, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 60433 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 126 }, { "eff1.EffectSpellClassMask.Flags", 140810502799362 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 60433: 26 fields, fnv e613ddc8
{ 60433, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 88747: 72 fields, fnv 6850baf3
{ 88747, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 47649 }, { "eff0.EffectMiscValue_1", 3069 }, { "eff0.ImplicitTarget_0", 87 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 88751: 26 fields, fnv 1b2f1172
{ 88751, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78777: 26 fields, fnv ee360cdb
{ 78777, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1058696017 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 29 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 92853: 26 fields, fnv 6ffc35f9
{ 92853, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1500 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 51744 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51744: 26 fields, fnv c780279a
{ 51744, { { "eff0.present", 1 }, { "eff0.Effect", 1 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 78674: 72 fields, fnv 221ecc66
{ 78674, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067265819 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 12 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 86605: 26 fields, fnv c9a1ca96
{ 86605, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || st.targets.size() < 2 || !Mark(st, k, atRead))
                {
                    return;
                }
                Creature* second = Get(st.targets[1]);
                if (!second)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead && k == 0)
                {
                    float const x = camel->Where().X();
                    float const y = camel->Where().Y();
                    p->CastSpell(x, y, Ground(x, y, P0.z), kWildMushroom, true);
                }
                else if (!atRead)
                {
                    DropForced();
                    Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    m_from = m_rec.Packets().size();
                    if (k == 1)
                    {
                        p->CastSpell(p, kDetonate, true);
                    }
                    else
                    {
                        p->CastSpell(second, kStarsurge, true);
                    }
                }
                else if (k == 1)
                {
                    reads["hit"] = HitsSince(m_rec, m_from, kBlast) > 0;
                    reads["held"] = Holds(camel, kDebuff);
                }
                else if (k == 2)
                {
                    reads["hit"] = HitsSince(m_rec, m_from, kStarsurge) > 0;
                    reads["held"] = Holds(second, kDebuff);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 3) || Kept(st, 1, "hit") != 1 || Kept(st, 2, "hit") != 1)
                {
                    return "INVALID(a step did not run, or the blast or Starsurge did not land)";
                }
                std::string const value = std::string("detonate=") + Word(Kept(st, 1, "held") == 1) +
                                          ",starsurge=" + Word(Kept(st, 2, "held") == 1);
                bool const ok = value == "detonate=yes,starsurge=no";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the blast of a mushroom puts Earth and Moon on, Starsurge does not)";
            }

        private:
            static constexpr uint32 kEarthAndMoon = 48506;
            static constexpr uint32 kDebuff = 60433;
            static constexpr uint32 kWildMushroom = 88747;
            static constexpr uint32 kDetonate = 88751;
            static constexpr uint32 kBlast = 78777;
            static constexpr uint32 kStarsurge = 78674;
            static constexpr float kSecondSide = 10.0f;

            size_t m_from = 0;      ///< the packets recorded before the step's cast
        };
    }

    void RegisterDruidEarthAndMoonScenarios(Runner& r)
    {
        r.Register(new DruidEarthAndMoonMushrooms());
    }
}
