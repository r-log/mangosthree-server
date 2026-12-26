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

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidFurySwipes.cpp
 * @brief Fury Swipes (2476): in which forms a white swing strikes again, and how often.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2476 `druid-fury-swipes`: a level 85 Feral druid with Fury Swipes rank 3 (80553), its chance forced to land
         * at every white swing. Four swings in Cat Form 0.9 s apart, a fifth 4 s after the fourth, then one in caster
         * form. `cat`: the Fury Swipes (80861) of the first four swings; `later`: of the first five; `caster`: of the
         * sixth.
         *
         * OK at `cat=1,later=2,caster=0`: once in 3 s, Cat or Bear Form only. BUG `cat=4,later=5,caster=1`: the strike
         * is cast by the aura, which no form check refuses. The 3 s come from the world database's row of the first
         * rank, which the loader gives the higher ranks.
         */
        class DruidFurySwipes : public DruidProofScenario
        {
        public:
            DruidFurySwipes() : DruidProofScenario("druid-fury-swipes", 2476, "druidFurySwipes") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return DruidTalents({ 24866, 17059, 80553 });
            }

            std::vector<uint32> KitSpells() const override { return { kCat }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(900), Wait(900), Wait(900), Wait(4000), Wait(4000), Wait(1500) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 80553: 26 fields, fnv 83695480
{ 80553, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 274877906944 }, { "eff0.EffectTriggerSpell", 80861 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 80861: 49 fields, fnv 09a9e92a
{ 80861, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 310 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84840: 26 fields, fnv 2a1aaa36
{ 84840, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                NoArmor(*camel);
                if (k == 0)
                {
                    reads["form"] = EnterForm(*p, kCat) ? 1 : 0;
                }
                else if (k == kCaster)
                {
                    reads["form"] = EnterForm(*p, 0) ? 1 : 0;
                }
                else
                {
                    reads["form"] = 1;
                }
                p->SetInFront(camel);
                DropForcedProcs();
                ForceProcs(*p, kPassive, true);
                ArmStrike(*p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                SwingRead const swing = StrikeRead(*p, camel);
                reads["swung"] = swing.answered && swing.damage > 0 ? 1 : 0;
                reads["swipes"] = int64(HitsSince(m_rec, from, kSwipeStrike));
                DropForced();
                DropForcedProcs();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                int64 cat = 0;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "form") != 1 || Kept(st, k, "swung") != 1)
                    {
                        return "INVALID(a form or a swing did not hold)";
                    }
                    cat += k < 4 ? Kept(st, k, "swipes") : 0;
                }
                std::string const value = "cat=" + std::to_string(cat) + ",later=" +
                                          std::to_string(cat + Kept(st, 4, "swipes")) + ",caster=" +
                                          std::to_string(Kept(st, kCaster, "swipes"));
                bool const ok = value == "cat=1,later=2,caster=0";
                return value + (ok ? "(OK: " : "(BUG: ") + "a Fury Swipe once in 3 s, in Cat or Bear Form only)";
            }

        private:
            static constexpr uint32 kPassive = 80553;
            static constexpr uint32 kSwipeStrike = 80861;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kCaster = 5;
            static constexpr uint32 kSteps = 6;
        };
    }

    void RegisterDruidFurySwipesScenarios(Runner& r)
    {
        r.Register(new DruidFurySwipes());
    }
}
