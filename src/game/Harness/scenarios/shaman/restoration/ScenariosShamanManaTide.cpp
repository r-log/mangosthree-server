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

#include "scenarios/shaman/ShamanScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanManaTide.cpp
 * @brief Mana Tide Totem's scenario (1604): the health of its totem.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /**
         * S1604 `shaman-mana-tide-health`: a level 85 dwarf shaman at 3000 spell power, Mana Tide Totem (16190, a talent's
         * active spell: cast at himself by call, triggered) dropped; the totem's maximum health read at once, before the
         * totem has ticked, then the totem ended. The client's text: "Summons a Mana Tide Totem with $16190s2% of the
         * caster's health", effect 1's value being 10. One step, a wait whose act is named:
         *  1. at 0.3 s: the totem dropped; his maximum health and the totem's maximum health and level read; the totem ended;
         *     the step lasts 1.5 s.
         *
         * `health`: `health=<the totem's maximum health>/<his maximum health>,want=<his maximum health x 10 / 100>`. OK at
         * the totem's maximum health equal to `want`, his maximum health x 10 / 100 rounded down as the engine's integer
         * arithmetic does; every number names his own maximum health (a level 85 shaman with no gear). The master takes the
         * summon effect's value, 5, for the totem's health: BUG at `health=5/<his>`.
         */
        class ShamanManaTideHealth : public ShamanProofScenario
        {
        public:
            ShamanManaTideHealth() : ShamanProofScenario("shaman-mana-tide-health", 1604, "health") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kTotemMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsFor({ kManaTideTotemSpell, kManaTide, kManaTideTick });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                DropTotem(*p, kManaTideTotemSpell);
                Totem* totem = FirstTotem(*p);
                TotemRead const read = ReadTotem(totem);
                reads["totem"] = read.present && read.entry == kManaTideTotem ? 1 : 0;
                reads["totemHealth"] = int64(read.maxHealth);
                reads["totemLevel"] = int64(read.level);
                reads["his"] = int64(p->GetMaxHealth());
                m_rec.Note(TotemText(read) + "; his maximum health " + std::to_string(reads["his"]));
                EndTotems(p);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                int64 const his = Kept(st, 0, "his");
                int64 const want = his * kPercent / 100;
                bool const ok = Kept(st, 0, "totem") == 1 && his > 0 && Kept(st, 0, "totemHealth") == want;
                std::string const value = "health=" + std::to_string(Kept(st, 0, "totemHealth")) + "/" + std::to_string(his) + ",want=" + std::to_string(want);
                std::string const detail =
                    "Mana Tide Totem has 10 percent of the shaman's maximum health (the text of 16190: \"with $16190s2% of the caster's health\", effect 1's 10), "
                    "not the summon's own value of 5";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kManaTide = 16191;
            static constexpr uint32 kManaTideTick = 39610;  ///< the dummy spell the totem's aura triggers every 2 s
            static constexpr int64 kPercent = 10;           ///< 16190's effect 1: the percent of the caster's health the totem has
            static constexpr uint32 kTotemMs = 1500;
            static constexpr size_t kSteps = 1;
        };
    }

    void RegisterShamanManaTideScenarios(Runner& r)
    {
        r.Register(new ShamanManaTideHealth());
    }
}
