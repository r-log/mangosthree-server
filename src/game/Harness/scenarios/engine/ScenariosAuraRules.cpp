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

#include "Harness/scenarios/engine/ProcStackScenario.h"
#include "data/dbc/DBCStores.h"
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"

#include <string>

/**
 * @file ScenariosAuraRules.cpp
 * @brief The scenarios of single aura rules (3850 on), on the staging of the proc and stacking ones: a level 85 human
 * priest with no talents and a Camel ten yards ahead.
 */

namespace Harness
{
    using namespace PriestScenarios;
    using namespace ProcStacking;

    namespace
    {
        /**
         * S3850 `aura-bladestorm-refuses-control`: Bladestorm (46924) put on the priest, then asked what it refuses of
         * Hammer of Justice (853, a stun), Fear (5782), Polymorph (118) and Disarm (676). Its text reads "cannot be
         * stopped unless killed or disarmed". OK at `held=1,stun=1,fear=1,polymorph=1,disarm=0`.
         */
        class BladestormRefusals : public ProcStackScenario
        {
        public:
            BladestormRefusals() : ProcStackScenario("aura-bladestorm-refuses-control", 3850, "bladestormRefusals") {}

        protected:
            void Act(uint32 /*k*/, Player& p, Creature& /*camel*/, Reads& reads) override
            {
                PutReadyAura(&p, 46924, kAuraMs);
                reads["held"] = Held(p, 46924);
                reads["stun"] = Refuses(p, 853);
                reads["fear"] = Refuses(p, 5782);
                reads["polymorph"] = Refuses(p, 118);
                reads["disarm"] = Refuses(p, 676);
                p.Auras().RemoveAurasDueToSpell(46924);
            }

            std::string Judge(Reads const& reads, bool& ok) const override
            {
                ok = Read(reads, "held") == 1 && Read(reads, "stun") == 1 && Read(reads, "fear") == 1 &&
                     Read(reads, "polymorph") == 1 && Read(reads, "disarm") == 0;
                return Fields(reads, { "held", "stun", "fear", "polymorph", "disarm" });
            }

        private:
            static int64 Refuses(Player& p, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                return info && p.IsImmuneToSpell(info, false) ? 1 : 0;
            }
        };
    }

    void RegisterAuraRulesScenarios(Runner& r)
    {
        r.Register(new BladestormRefusals());
    }
}
