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

#include "Harness/StagedCasterScenario.h"
#include "data/dbc/DBCStores.h"
#include "entities/unit/UnitAuras.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestDispelMagicPunished.cpp
 * @brief The priest's Dispel Magic at an aura that punishes its dispeller (4106).
 */

namespace Harness
{
    namespace
    {
        /**
         * S4106 `priest-dispel-magic-punished`: a level 85 priest with the Camel's Unstable Affliction (30108) on him,
         * put as the GM aura command puts it, casts Dispel Magic (527) at himself through the cast handler's calls, not
         * triggered. The dispel backlashes and silences him.
         *
         * `punished`: `gone=<30108 is off him>,silenced=<he is silenced>,mana=<his mana fell>,gcd=<527's global
         * cooldown runs>,go=<527 went and no failure was sent>`. OK at all five 1; a server that dispels as the cast
         * begins reads `mana=0`, `gcd=0` and `go=0`.
         */
        class PriestDispelMagicPunished : public StagedCasterScenario
        {
        public:
            PriestDispelMagicPunished()
                : StagedCasterScenario("priest-dispel-magic-punished", 4106, "punished", CLASS_PRIEST) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return std::vector<std::pair<uint32, uint32> >(); }
            std::vector<uint32> Spells() const override { return { kDispelMagic }; }

            std::vector<Step> Steps() const override { return { Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override { return std::vector<SpellPrint>(); }
            bool TakesDamage() const override { return true; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                SpellEntry const* dispel = sSpellStore.LookupEntry(kDispelMagic);
                if (atRead || k != 0 || !p || !camel || !dispel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                PutAura(p, kUnstableAffliction, camel);
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                CastAsHandler(p, kDispelMagic, p, 1);
                reads["gone"] = p->Auras().HasAura(kUnstableAffliction) ? 0 : 1;
                reads["silenced"] = p->Auras().HasAuraType(SPELL_AURA_MOD_SILENCE) ? 1 : 0;
                reads["mana"] = p->GetPower(POWER_MANA) < p->GetMaxPower(POWER_MANA) ? 1 : 0;
                reads["gcd"] = p->GetGlobalCooldownMgr().HasGlobalCooldown(dispel) ? 1 : 0;
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != 1 || st.seen.empty())
                {
                    return "BUG(the step did not run)";
                }
                std::string value;
                bool ok = true;
                for (char const* name : { "gone", "silenced", "mana", "gcd" })
                {
                    std::map<std::string, int64>::const_iterator i = st.seen[0].reads.find(name);
                    int64 const read = i == st.seen[0].reads.end() ? -2 : i->second;
                    ok = ok && read == 1;
                    value += std::string(name) + "=" + std::to_string(read) + ",";
                }
                bool const went = CastPathOf(0).failed != kDispelMagic && Triggered(st.seen[0], kDispelMagic);
                ok = ok && went;
                value += std::string("go=") + (went ? "1" : "0");
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the punishing aura is dispelled and the cast is paid for and goes)";
            }

        private:
            static constexpr uint32 kDispelMagic = 527;
            static constexpr uint32 kUnstableAffliction = 30108;
            static constexpr uint32 kStepMs = 2000;
        };
    }

    void RegisterPriestDispelMagicPunishedScenarios(Runner& r)
    {
        r.Register(new PriestDispelMagicPunished());
    }
}
