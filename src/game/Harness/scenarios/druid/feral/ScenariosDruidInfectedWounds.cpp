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
 * @file ScenariosDruidInfectedWounds.cpp
 * @brief Infected Wounds (2477): which of the druid's strikes slow the target.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2477 `druid-infected-wounds`: a level 85 Feral druid with Infected Wounds rank 2 (48484) in Cat Form opens
         * with Ravage from Prowl at the back of the Camel, then strikes Shred at its back and Mangle, the slow (58180)
         * taken off before each. Each value is the speed percent of the slow after the strike, 0 when there is none.
         *
         * OK at `ravage=-50,shred=-50,mangle=-50`. BUG `ravage=0,shred=-50,mangle=-50`: the world database's row holds
         * no Ravage.
         */
        class DruidInfectedWounds : public DruidProofScenario
        {
        public:
            DruidInfectedWounds()
                : DruidProofScenario("druid-infected-wounds", 2477, "druidInfectedWounds") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return DruidTalents({ 24866, 17059, 48484 });
            }

            std::vector<uint32> KitSpells() const override { return { kCat, kProwl, kRavage, kShred }; }

            std::vector<Step> Steps() const override { return { Wait(1500) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5215: 49 fields, fnv 80b832da
{ 5215, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 16 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1084227584 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 33 }, { "eff1.EffectBasePoints", -30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 6785: 72 fields, fnv 47137434
{ 6785, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 625 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1085494264 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 80 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 5221: 72 fields, fnv 199fab74
{ 5221, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 425 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1079542546 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 33876: 72 fields, fnv 1ec77a41
{ 33876, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 255 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 285 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1080633065 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 48484: 26 fields, fnv b3b26cb7
{ 48484, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 58180 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 58180: 49 fields, fnv 2b355e21
{ 58180, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                bool const cat = EnterForm(*p, kCat);
                p->CastSpell(p, kProwl, true);
                reads["ready"] = cat && p->Auras().HasAura(kProwl) ? 1 : 0;
                reads["landed"] = Strike(*p, *camel, kRavage, true) ? 1 : 0;
                reads["ravage"] = Slow(*camel);
                reads["landed"] += Strike(*p, *camel, kShred, true) ? 1 : 0;
                reads["shred"] = Slow(*camel);
                reads["landed"] += Strike(*p, *camel, kMangle, false) ? 1 : 0;
                reads["mangle"] = Slow(*camel);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "ready") != 1 || Kept(st, 0, "landed") != 3)
                {
                    return "INVALID(Cat Form, Prowl or a strike did not hold)";
                }
                std::string const value = "ravage=" + std::to_string(Kept(st, 0, "ravage")) + ",shred=" +
                                          std::to_string(Kept(st, 0, "shred")) + ",mangle=" +
                                          std::to_string(Kept(st, 0, "mangle"));
                bool const ok = value == "ravage=-50,shred=-50,mangle=-50";
                return value + (ok ? "(OK: " : "(BUG: ") + "Ravage slows like Shred and Mangle)";
            }

        private:
            static constexpr uint32 kProwl = 5215;
            static constexpr uint32 kRavage = 6785;
            static constexpr uint32 kShred = 5221;
            static constexpr uint32 kMangle = 33876;
            static constexpr uint32 kSlow = 58180;
            static constexpr uint32 kCamelHealth = 50000000;

            /// The speed percent of the slow on `camel`; 0 when it holds none.
            static int64 Slow(Creature const& camel)
            {
                return Holds(&camel, kSlow) ? AmountOf(camel, kSlow, EFFECT_INDEX_0) : 0;
            }

            /// One strike of `p`, a plain hit armed, the Camel's slow taken off first; `behind` turns its back to him.
            /// True when it dealt damage.
            bool Strike(Player& p, Creature& camel, uint32 spell, bool behind)
            {
                camel.Auras().RemoveAurasDueToSpell(kSlow);
                ReadyCast(p, spell);
                p.SetInFront(&camel);
                if (behind)
                {
                    camel.Place().Face(p.Where().BearingTo(camel.Where()));
                }
                else
                {
                    camel.Place().Face(camel.Where().BearingTo(p.Where()));
                }
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, false);
                DropForced();
                p.Combat().AttackStop();
                return HitsSince(m_rec, from, spell) == 1;
            }
        };
    }

    void RegisterDruidInfectedWoundsScenarios(Runner& r)
    {
        r.Register(new DruidInfectedWounds());
    }
}
