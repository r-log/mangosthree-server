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
#include "data/dbc/DBCStores.h"
#include "entities/unit/UnitCombat.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosCreatureShare.cpp
 * @brief The attack power share of the two creatures that take one, by the attack power of their level (4131).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S4131 `engine-creature-attack-power-share`: the player summons Lord Melenas (2038, level 7, unit class 2) and
         * Warrior-Matic NX-01 (38518, level 10, unit class 1), and each works out the damage of 100 of its own spell
         * (Rake 1822, Thunder Clap 69304) against the Camel.
         *
         * `share`: `rake=<done damage of 100>,clap=<done damage of 100>`. OK at 104 and 112 (0.147 of 28 and 0.228 of
         * 32 attack power, the second with the 5% of 21156, the passive of its Battle Stance 7165); a server that takes
         * the template's attack power (1 and 4) reads 100 and 105.
         */
        class CreatureAttackPowerShare : public WarriorProofScenario
        {
        public:
            CreatureAttackPowerShare() : WarriorProofScenario("engine-creature-attack-power-share", 4131, "share") {}

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(1000, 500) }; }

            std::vector<SpellPrint> Prints() const override { return WarriorPrints(); }
            bool TakesDamage() const override { return true; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                st.seen[k].reads["rake"] = Done(*p, *camel, kMelenas, kRake);
                st.seen[k].reads["clap"] = Done(*p, *camel, kNx01, kThunderClap);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                int64 const rake = Kept(st, 0, "rake");
                int64 const clap = Kept(st, 0, "clap");
                return "rake=" + std::to_string(rake) + ",clap=" + std::to_string(clap) +
                       (rake == 104 && clap == 112 ? "(OK: " : "(BUG: ") +
                       "each takes its share of its level's attack power)";
            }

        private:
            static constexpr uint32 kMelenas = 2038;
            static constexpr uint32 kNx01 = 38518;
            static constexpr uint32 kRake = 1822;
            static constexpr uint32 kThunderClap = 69304;

            /// The damage 100 of `spell` does when a summoned `entry` casts it at `target`; -1 with no creature or spell.
            static int64 Done(Player& summoner, Creature& target, uint32 entry, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                Creature* caster = summoner.SummonCreature(entry, summoner.Where().X(), summoner.Where().Y() + 3.0f,
                                                           summoner.Where().Z(), 0.0f, TEMPSPAWN_TIMED_DESPAWN, 2000);
                if (!info || !caster)
                {
                    return -1;
                }
                return caster->Combat().SpellDamageBonusDone(&target, info, 100, SPELL_DIRECT_DAMAGE);
            }
        };
    }

    void RegisterCreatureShareScenarios(Runner& r)
    {
        r.Register(new CreatureAttackPowerShare());
    }
}
