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
 * @file ScenariosCategoryCooldown.cpp
 * @brief The scenario of the category cooldown aura, 341 (3832).
 */

#include "Harness/StagedCasterScenario.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCasting.h"
#include "spells/SpellCooldownMgr.h"

#include <ctime>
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
         * S3832 `engine-category-cooldown`: a level 85 human priest. Hasty Hearth (83944), which takes 900 s off the
         * category cooldown of Hearthstone (1176, 1800 s), is put on him by call, and the server's own cooldown of
         * Hearthstone (8690, of the item 6948) is started as its cast starts it.
         *
         * `hearth`: `left=<900 when 895 to 900 s are left, else the seconds>`. OK at `left=900`; an aura that does not
         * shorten the server's cooldown reads `left=1800` or 1799.
         */
        class EngineCategoryCooldown : public StagedCasterScenario
        {
        public:
            EngineCategoryCooldown()
                : StagedCasterScenario("engine-category-cooldown", 3832, "hearth", CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
// 83944: 26 fields, fnv 30d94306
{ 83944, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 341 }, { "eff0.EffectBasePoints", -900000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1176 }, { "eff0.EffectSpellClassMask.Flags2", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k != 0 || atRead)
                {
                    return;
                }
                SpellEntry const* hearth = sSpellStore.LookupEntry(kHearthstone);
                if (!hearth)
                {
                    return;
                }
                PutAura(p, kHastyHearth);
                p->Casting().AddSpellAndCategoryCooldowns(hearth, kHearthstoneItem);
                st.seen[k].reads["left"] =
                    int64(p->Casting().GetSpellCooldownMgr().GetSpellCooldownDelay(kHearthstone, time(NULL)));
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.empty() || st.seen[0].reads.find("left") == st.seen[0].reads.end())
                {
                    return "BUG(the step did not run)";
                }
                int64 const left = st.seen[0].reads.find("left")->second;
                bool const ok = left >= 895 && left <= 900;
                std::string const value = "left=" + (ok ? std::string("900") : std::to_string(left));
                return value + (ok ? "(OK: " : "(BUG: ") + "Hasty Hearth takes 900 s off Hearthstone's cooldown)";
            }

        private:
            static constexpr uint32 kHastyHearth = 83944;
            static constexpr uint32 kHearthstone = 8690;
            static constexpr uint32 kHearthstoneItem = 6948;
            static constexpr uint32 kStepMs = 500;
        };
    }

    void RegisterCategoryCooldownScenarios(Runner& r)
    {
        r.Register(new EngineCategoryCooldown());
    }
}
