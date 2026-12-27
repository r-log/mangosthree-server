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

#include "Harness/scenarios/hunter/survival/HunterSurvivalPrints.h"

#include <string>
#include <vector>

/**
 * @file ScenariosHunterShotsBeside.cpp
 * @brief The scenario of a hunter's own damage over time spells on one unit (2784).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2784 `hunter-shots-beside`: one hunter puts Black Arrow (3674) on the Camel and, 2 s later, Explosive Shot
         * (53301); 2 s after that the damage of Wyvern Sting (24131), and then Explosive Shot again. Each is cast
         * triggered with its hit forced, and what the Camel holds is read 1.5 s after the cast.
         *
         * `pair=<the ids held>,three=<the ids held>`: after the first Explosive Shot and after the second.
         *
         * BUG `pair=53301,three=53301`, OK `pair=3674+53301,three=3674+24131+53301`: they run on one target together,
         * as in a retail capture, where Black Arrow and Explosive Shot tick in turn on one player.
         */
        class HunterShotsBeside : public HunterProofScenario
        {
        public:
            HunterShotsBeside() : HunterProofScenario("hunter-shots-beside", 2784, "hunterShotsBeside") {}

        protected:
            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, WaitRead(kStepMs, kReadMs)); }

            std::vector<SpellPrint> Prints() const override { return HunterStingPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                static uint32 const casts[kSteps] = { kBlackArrow, kExplosiveShot, kWyvernDamage, kExplosiveShot };
                if (!atRead)
                {
                    camel->SetMaxHealth(kCamelHealth);
                    camel->SetHealth(kCamelHealth);
                    ReadyCast(*p, casts[k]);
                    ArmShot(*p, Combat::ForcedOutcome::Hit);
                    p->CastSpell(camel, casts[k], true);
                    return;
                }
                if (k == 1)
                {
                    m_pair = Held(*camel, *p);
                }
                else if (k == kSteps - 1)
                {
                    m_three = Held(*camel, *p);
                    m_rec.Note(Value());
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                bool const ok = Value() == "pair=3674+53301,three=3674+24131+53301";
                return Value() + (ok ? "(OK: " : "(BUG: ") + "Black Arrow, Explosive Shot and Wyvern Sting's damage "
                       "run on one target together)";
            }

        private:
            static constexpr uint32 kBlackArrow = 3674;
            static constexpr uint32 kWyvernDamage = 24131;
            static constexpr uint32 kExplosiveShot = 53301;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kStepMs = 2000;
            static constexpr uint32 kReadMs = 1500;         ///< the shot has landed, and Explosive Shot still runs
            static constexpr size_t kSteps = 4;

            /// The hunter's damage over time spells on the Camel, joined by `+`; `none` for none.
            static std::string Held(Creature const& camel, Player const& caster)
            {
                std::string held;
                for (uint32 spell : { kBlackArrow, kWyvernDamage, kExplosiveShot })
                {
                    if (camel.Auras().GetSpellAuraHolder(spell, caster.GetObjectGuid()))
                    {
                        held += (held.empty() ? "" : "+") + std::to_string(spell);
                    }
                }
                return held.empty() ? std::string("none") : held;
            }

            std::string Value() const { return "pair=" + m_pair + ",three=" + m_three; }

            std::string m_pair = "-";
            std::string m_three = "-";
        };
    }

    void RegisterHunterShotsBesideScenarios(Runner& r)
    {
        r.Register(new HunterShotsBeside());
    }
}
