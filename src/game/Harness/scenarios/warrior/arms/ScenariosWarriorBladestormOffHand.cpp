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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"

#include <cmath>
#include <string>
#include <vector>
#include <map>

/**
 * @file ScenariosWarriorBladestormOffHand.cpp
 * @brief Bladestorm's off-hand hit (4102) beside Whirlwind's, with a weapon in each hand.
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S4102 `warrior-bladestorm-off-hand`: a warrior with a one-hander in each hand and a Camel without armour 3 yards
         * ahead. Bladestorm's off-hand hit (95738), then Whirlwind's (44949), each cast by call with a plain hit armed.
         * Each hit's band comes from his off hand's normalized damage (which holds the off hand's half) and the spell's
         * own percent: 95738 is due twice its client percent (75), 44949 its own.
         *
         * `offHand`: `bladestorm=<1 when 95738's hit lies in the band of 150 percent>,whirlwind=<1 when 44949's hit lies
         * in the band of its own percent>`. OK at `bladestorm=1,whirlwind=1`; a server that halves Bladestorm's off hand
         * twice reads `bladestorm=0`.
         */
        class WarriorBladestormOffHand : public WarriorStrikeScenario
        {
        public:
            WarriorBladestormOffHand() : WarriorStrikeScenario("warrior-bladestorm-off-hand", 4102, "bladestormOffHand") {}

        protected:
            void AfterStage(Player& p) override
            {
                WarriorStrikeScenario::AfterStage(p);
                m_dual = GiveDualWield(p);
            }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, WaitRead(2500, 1800)); }

            std::vector<SpellPrint> Prints() const override { return std::vector<SpellPrint>(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || k >= kSteps || !p || !camel)
                {
                    return;
                }
                uint32 const spell = k == 0 ? kBladestormOffHand : kWhirlwindOffHand;
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    std::vector<int64> const hits = AmountsIn(k, spell);
                    reads["hits"] = int64(hits.size());
                    reads["damage"] = hits.empty() ? 0 : hits.front();
                    return;
                }
                camel->SetArmor(0);
                camel->SetHealth(camel->GetMaxHealth());
                HoldInCombat(*p, *camel);
                ForceCleanHits(*p, 1);
                float low = 0.0f;
                float high = 0.0f;
                static_cast<Unit&>(*p).CalculateMinMaxDamage(OFF_ATTACK, true, low, high);
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                if (!info)
                {
                    return;
                }
                int32 const points = info->CalculateSimpleValue(EFFECT_INDEX_1);
                double const percent = k == 0 ? 1.5 : double(p->Combat().CalculateSpellDamage(camel, info, EFFECT_INDEX_1, &points)) / 100.0;
                double const done = double(p->Combat().MeleeDamageBonusDone(camel, kDoneDamage, OFF_ATTACK, info, SPELL_DIRECT_DAMAGE)) /
                                    double(kDoneDamage);
                reads["low"] = int64(std::floor(std::floor(double(low)) * percent * done * 0.98)) - 3;
                reads["high"] = int64(std::ceil(std::ceil(double(high)) * percent * done * 1.02)) + 3;
                p->CastSpell(p, spell, true);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_dual)
                {
                    return "INVALID(a one-hander did not hold in each hand)";
                }
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "hits") != 1 || Kept(st, 1, "hits") != 1)
                {
                    return "BUG(a step did not run, or an off-hand hit did not land once)";
                }
                std::string value;
                std::string bands;
                bool ok = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    int64 const damage = Kept(st, k, "damage");
                    bool const in = damage >= Kept(st, k, "low") && damage <= Kept(st, k, "high");
                    ok = ok && in;
                    value += std::string(k == 0 ? "bladestorm=" : ",whirlwind=") + (in ? "1" : "0");
                    bands += " " + std::to_string(damage) + " in " + std::to_string(Kept(st, k, "low")) + " to " +
                             std::to_string(Kept(st, k, "high"));
                }
                return value + (ok ? "(OK:" : "(BUG:") + bands + ")";
            }

        private:
            static constexpr uint32 kDoneDamage = 10000;
            static constexpr uint32 kBladestormOffHand = 95738;
            static constexpr uint32 kWhirlwindOffHand = 44949;
            static constexpr uint32 kSteps = 2;
            bool m_dual = false;
        };
    }

    void RegisterWarriorBladestormOffHandScenarios(Runner& r)
    {
        r.Register(new WarriorBladestormOffHand());
    }
}
