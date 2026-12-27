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

#include "Harness/scenarios/hunter/beast_mastery/HunterBeastHelpers.h"

#include <cmath>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterKillingStreak.cpp
 * @brief The scenario of Killing Streak (2835).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kKillingStreak = 82749;
        constexpr uint32 kStreakBuff = 94007;

        /**
         * S2835 `hunter-killing-streak`: a Beast Mastery hunter with Killing Streak rank 2 (82749) and a wolf, at
         * 10000 ranged attack power against a Camel without armor. Eight Kill Commands with the wolf's blow forced:
         * crit, crit, crit, crit, hit, crit, dodge, crit. After each: whether he holds 94007, and the focus the cast
         * took. `third` is the third blow, an empowered crit: twice a hit of 6008 to 6156 times the wolf's percents,
         * and a fifth more. `lit=<0|1>/...,spent=<focus>/...,third=<in|out|none>`.
         * BUG `lit=0/0/0/0/0/0/0/0,spent=40/40/40/40/40/40/40/40,third=none`;
         * OK `lit=0/1/0/1/0/0/0/0,spent=40/40/30/40/30/40/40/40,third=in`.
         */
        class HunterKillingStreak : public BeastScenario
        {
        public:
            HunterKillingStreak() : BeastScenario("hunter-killing-streak", 2835, "hunterKillingStreak") {}

        protected:
            std::vector<uint32> BeastTalents() const override { return { kKillingStreak }; }

            std::vector<SpellPrint> Prints() const override
            {
                return BeastPrints(FAMILY_WOLF, std::vector<SpellPrint>());
            }

            uint32 StepCount() const override { return 9; }

            void Act(Pet& pet, Creature& camel, uint32 k) override
            {
                static Blow const blows[] = { Blow::Crit, Blow::Crit, Blow::Crit, Blow::Crit,
                                              Blow::Hit, Blow::Crit, Blow::Dodge, Blow::Crit };
                Player* him = StagedPlayer();
                if (!him)
                {
                    return;
                }
                HoldRangedPower(*him, 10000);
                NoArmor(camel);
                camel.SetHealth(camel.GetMaxHealth());
                SetVictim(pet, &camel);

                float const percent = PetPercent(pet);
                size_t const from = m_rec.Packets().size();
                uint32 spent = 0;
                SpellCastResult const result = CommandPet(*him, pet, blows[k - 1], 100, spent);
                char const* const between = k == 1 ? "" : "/";
                m_lit += between + std::string(him->Auras().HasAura(kStreakBuff) ? "1" : "0");
                m_spent += between + (result == SPELL_CAST_OK ? std::to_string(spent)
                                                              : "result" + std::to_string(int32(result)));
                if (k == 3)
                {
                    float const twice = 2.0f * 1.2f * percent;
                    m_third = CommandDamage(m_rec, from, pet, std::floor(6008.0f * twice) - 3.0f,
                                            std::ceil(6156.0f * twice) + 3.0f);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                return Judged("lit=" + m_lit + ",spent=" + m_spent + ",third=" + m_third,
                              "lit=0/1/0/1/0/0/0/0,spent=40/40/30/40/30/40/40/40,third=in",
                              "two critical Kill Commands in a row make the next one stronger and cheaper");
            }

        private:
            std::string m_lit;
            std::string m_spent;
            std::string m_third = "none";
        };
    }

    void RegisterHunterKillingStreakScenarios(Runner& r)
    {
        r.Register(new HunterKillingStreak());
    }
}
