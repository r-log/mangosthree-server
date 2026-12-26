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
#include <vector>

/**
 * @file ScenariosDruidEnragedDefense.cpp
 * @brief Enraged Defense (2520): the tier 10 Feral four-piece bonus at Enrage.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2520 `druid-enraged-defense`: a level 85 druid with no talents holds the tier 10 four-piece bonus (70726).
         * In Bear Form a blow of kBlow from the Camel is put through his damage-taken steps before Enrage (5229), under
         * it, and after he leaves the form, which ends Enrage.
         *
         * OK at `before=10000,under=8800,after=10000`: the client's 70725, 12 percent less damage taken for Enrage's
         * time. BUG on a tree where the bonus does nothing at Enrage.
         */
        class DruidEnragedDefense : public DruidProofScenario
        {
        public:
            DruidEnragedDefense() : DruidProofScenario("druid-enraged-defense", 2520, "druidEnragedDefense") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBear, kEnrage }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5229: 72 fields, fnv 918b6699
{ 5229, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 30 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 94 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 70726: 49 fields, fnv 8986d7b3
{ 70726, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 4096 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 70725: 26 fields, fnv a82a3b22
{ 70725, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                PutAura(p, kSetBonus);
                reads["set"] = Holds(p, kSetBonus);
                reads["bear"] = EnterForm(*p, kBear) ? 1 : 0;
                reads["before"] = p->Combat().MeleeDamageBonusTaken(camel, kBlow, BASE_ATTACK);
                ReadyAgain(*p, kEnrage);
                p->CastSpell(p, kEnrage, true);
                reads["enraged"] = Holds(p, kEnrage);
                reads["under"] = p->Combat().MeleeDamageBonusTaken(camel, kBlow, BASE_ATTACK);
                CancelForm(*p);
                reads["ended"] = Holds(p, kEnrage) ? 0 : 1;
                reads["after"] = p->Combat().MeleeDamageBonusTaken(camel, kBlow, BASE_ATTACK);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 1) || Kept(st, 0, "set") != 1 || Kept(st, 0, "bear") != 1 ||
                    Kept(st, 0, "enraged") != 1 || Kept(st, 0, "ended") != 1)
                {
                    return "INVALID(the bonus, Bear Form or Enrage did not hold, or Enrage outlived the form)";
                }
                std::string const value = "before=" + std::to_string(Kept(st, 0, "before")) +
                                          ",under=" + std::to_string(Kept(st, 0, "under")) +
                                          ",after=" + std::to_string(Kept(st, 0, "after"));
                bool const ok = value == "before=10000,under=8800,after=10000";
                return value + (ok ? "(OK: " : "(BUG: ") + "the set takes 12% off all damage while Enrage lasts)";
            }

        private:
            static constexpr uint32 kSetBonus = 70726;
            static constexpr uint32 kEnrage = 5229;
            static constexpr uint32 kBlow = 10000;
            static constexpr uint32 kActMs = 1500;
        };
    }

    void RegisterDruidEnragedDefenseScenarios(Runner& r)
    {
        r.Register(new DruidEnragedDefense());
    }
}
