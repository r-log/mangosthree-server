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
 * @file ScenariosDayCooldown.cpp
 * @brief The category cooldowns that count days and end at the daily reset (4400 to 4404): transmutes, the cloths of a
 *        week, a relog, the arena's clear, and an ordinary category beside them.
 *
 * Each cooldown is started as a finished cast starts it; the reset is the daily quests' (ResetSchedule).
 */

#include "Harness/StagedCasterScenario.h"
#include "Utilities/WorldClock.h"
#include "data/dbc/DBCStores.h"
#include "data/hooks/ResetSchedule.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitCasting.h"
#include "persistence/characters/spells/SpellCooldownRepository.h"
#include "spells/SpellCooldownMgr.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

namespace Harness
{
    using namespace SpellScenarioTools;

    namespace
    {
        uint32 const kTruegold = 80243;         // Transmute: Truegold, category 310, 1000
        uint32 const kIronToGold = 11479;       // Transmute: Iron to Gold, category 310
        uint32 const kEternalLife = 53771;      // Transmute: Eternal Life to Shadow, category 310
        uint32 const kDreamOfSkywall = 75141;   // category 1278, 7000
        uint32 const kDreamOfDeepholm = 75142;  // category 1281, 7000
        uint32 const kHearthstone = 8690;       // category 1176, 1800000 ms
        uint32 const kHearthstoneItem = 6948;
        uint32 const kLaterMs = 5000;           // longer than the 1 s and 7 s the raw numbers would be in milliseconds
        int64 const kDayMs = int64(DAY) * IN_MILLISECONDS;

        /**
         * A level 85 human priest. The first step starts the cooldowns of Casts() and notes the next daily reset; the
         * second, 5 s later, reads what the own category judges.
         */
        class DayCooldownScenario : public StagedCasterScenario
        {
        public:
            DayCooldownScenario(char const* name, int order, char const* category)
                : StagedCasterScenario(name, order, category, CLASS_PRIEST) {}

        protected:
            virtual std::vector<uint32> Casts() const = 0;
            virtual void Read(std::map<std::string, int64>& reads, Player& p, int64 reset) = 0;
            virtual std::string Judge(std::map<std::string, int64> const& reads) const = 0;

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kLaterMs), Wait(600) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return std::vector<SpellPrint>();
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (atRead || !p)
                {
                    return;
                }
                if (k == 0)
                {
                    int64 const now = WorldClock::NowUnixMs();
                    m_reset = int64(sResetSchedule.nextDailyQuestReset) * IN_MILLISECONDS;
                    while (m_reset <= now)
                    {
                        m_reset += kDayMs;
                    }
                    for (uint32 id : Casts())
                    {
                        if (SpellEntry const* spell = sSpellStore.LookupEntry(id))
                        {
                            p->Casting().AddSpellAndCategoryCooldowns(spell, id == kHearthstone ? kHearthstoneItem : 0);
                        }
                    }
                    return;
                }
                Read(st.seen[k].reads, *p, m_reset);
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.size() < 2 || st.seen[1].reads.empty())
                {
                    return "BUG(the step did not run)";
                }
                return Judge(st.seen[1].reads);
            }

            static int64 End(Player& p, uint32 spell)
            {
                SpellCooldowns const& map = p.Casting().GetSpellCooldownMgr().GetSpellCooldownMap();
                SpellCooldowns::const_iterator const itr = map.find(spell);
                return itr == map.end() ? 0 : itr->second.endMs;
            }

            static int64 Get(std::map<std::string, int64> const& reads, char const* key)
            {
                std::map<std::string, int64>::const_iterator const itr = reads.find(key);
                return itr == reads.end() ? -1 : itr->second;
            }

            static std::string Result(std::string const& value, bool ok, char const* rule)
            {
                return value + (ok ? "(OK: " : "(BUG: ") + rule + ")";
            }

        private:
            int64 m_reset = 0;
        };

        /**
         * S4400 `engine-day-cooldown-transmute`: Transmute: Truegold. `transmute`: the other transmutes held 5 s later,
         * whether they end at the reset, and whether one is free from it on. OK at `held=1/1,atReset=1,freeAfter=1`.
         */
        class DayCooldownTransmute : public DayCooldownScenario
        {
        public:
            DayCooldownTransmute() : DayCooldownScenario("engine-day-cooldown-transmute", 4400, "transmute") {}

        protected:
            std::vector<uint32> Casts() const override
            {
                return { kTruegold };
            }

            void Read(std::map<std::string, int64>& reads, Player& p, int64 reset) override
            {
                SpellCooldownMgr const& cooldowns = p.Casting().GetSpellCooldownMgr();
                reads["iron"] = p.HasSpellCooldown(kIronToGold) ? 1 : 0;
                reads["life"] = p.HasSpellCooldown(kEternalLife) ? 1 : 0;
                reads["atReset"] = End(p, kTruegold) == reset && End(p, kIronToGold) == reset ? 1 : 0;
                reads["freeAfter"] = cooldowns.HasSpellCooldown(kIronToGold, reset - 1) &&
                                     !cooldowns.HasSpellCooldown(kIronToGold, reset) ? 1 : 0;
            }

            std::string Judge(std::map<std::string, int64> const& reads) const override
            {
                std::string const value = "held=" + std::to_string(Get(reads, "iron")) + "/" +
                                          std::to_string(Get(reads, "life")) + ",atReset=" +
                                          std::to_string(Get(reads, "atReset")) + ",freeAfter=" +
                                          std::to_string(Get(reads, "freeAfter"));
                return Result(value, value == "held=1/1,atReset=1,freeAfter=1",
                              "a transmute holds the others until the daily reset");
            }
        };

        /**
         * S4401 `engine-day-cooldown-week`: Dream of Skywall. `week`: the days after the next reset at which it ends,
         * and whether Dream of Deepholm, of another category, is held. OK at `days=6,other=0`.
         */
        class DayCooldownWeek : public DayCooldownScenario
        {
        public:
            DayCooldownWeek() : DayCooldownScenario("engine-day-cooldown-week", 4401, "week") {}

        protected:
            std::vector<uint32> Casts() const override
            {
                return { kDreamOfSkywall };
            }

            void Read(std::map<std::string, int64>& reads, Player& p, int64 reset) override
            {
                int64 const end = End(p, kDreamOfSkywall);
                reads["days"] = end >= reset && (end - reset) % kDayMs == 0 ? (end - reset) / kDayMs : -1;
                reads["other"] = p.HasSpellCooldown(kDreamOfDeepholm) ? 1 : 0;
            }

            std::string Judge(std::map<std::string, int64> const& reads) const override
            {
                std::string const value = "days=" + std::to_string(Get(reads, "days")) +
                                          ",other=" + std::to_string(Get(reads, "other"));
                return Result(value, value == "days=6,other=0", "a cloth of a week ends at the seventh daily reset");
            }
        };

        /**
         * S4402 `engine-day-cooldown-relog`: Truegold and Dream of Skywall, then each saved row (its end in whole
         * seconds, as the save writes it) loaded into an empty store, as a login after a restart loads it. `relog`:
         * whether each is loaded with its end. OK at `transmute=1,cloth=1`.
         */
        class DayCooldownRelog : public DayCooldownScenario
        {
        public:
            DayCooldownRelog() : DayCooldownScenario("engine-day-cooldown-relog", 4402, "relog") {}

        protected:
            std::vector<uint32> Casts() const override
            {
                return { kTruegold, kDreamOfSkywall };
            }

            void Read(std::map<std::string, int64>& reads, Player& p, int64 reset) override
            {
                reads["transmute"] = Reloaded(p, kTruegold, reset);
                reads["cloth"] = Reloaded(p, kDreamOfSkywall, reset + 6 * kDayMs);
            }

            std::string Judge(std::map<std::string, int64> const& reads) const override
            {
                std::string const value = "transmute=" + std::to_string(Get(reads, "transmute")) +
                                          ",cloth=" + std::to_string(Get(reads, "cloth"));
                return Result(value, value == "transmute=1,cloth=1", "a relog keeps a day cooldown");
            }

        private:
            static int64 Reloaded(Player& p, uint32 spell, int64 expected)
            {
                int64 const now = WorldClock::NowUnixMs();
                int64 const end = End(p, spell);
                // the save drops an ended cooldown and one held as without end
                if (end <= now || end - now > int64(SpellCooldownMgr::infinityCooldownDelayCheck) * IN_MILLISECONDS)
                {
                    return 0;
                }
                SpellCooldownRow row;
                row.spell = spell;
                row.item = 0;
                row.end = uint64((end + IN_MILLISECONDS - 1) / IN_MILLISECONDS);
                SpellCooldownMgr loaded;
                loaded.LoadRow(row, now, p.GetGUIDLow());
                return loaded.HasSpellCooldown(spell, expected - 1) && !loaded.HasSpellCooldown(spell, expected) ? 1 : 0;
            }
        };

        /**
         * S4403 `engine-day-cooldown-arena`: Truegold and Dream of Skywall, then the arena's clear of short cooldowns.
         * `arena`: whether each is still held. OK at `transmute=1,cloth=1`.
         */
        class DayCooldownArena : public DayCooldownScenario
        {
        public:
            DayCooldownArena() : DayCooldownScenario("engine-day-cooldown-arena", 4403, "arena") {}

        protected:
            std::vector<uint32> Casts() const override
            {
                return { kTruegold, kDreamOfSkywall };
            }

            void Read(std::map<std::string, int64>& reads, Player& p, int64 /*reset*/) override
            {
                p.RemoveArenaSpellCooldowns();
                reads["transmute"] = p.HasSpellCooldown(kTruegold) ? 1 : 0;
                reads["cloth"] = p.HasSpellCooldown(kDreamOfSkywall) ? 1 : 0;
            }

            std::string Judge(std::map<std::string, int64> const& reads) const override
            {
                std::string const value = "transmute=" + std::to_string(Get(reads, "transmute")) +
                                          ",cloth=" + std::to_string(Get(reads, "cloth"));
                return Result(value, value == "transmute=1,cloth=1", "a day cooldown is not a short one");
            }
        };

        /**
         * S4404 `engine-day-cooldown-ordinary`: Hearthstone, of a category that counts milliseconds. `ordinary`: the
         * seconds left 5 s later. OK at `left=1795` (1794 to 1796).
         */
        class DayCooldownOrdinary : public DayCooldownScenario
        {
        public:
            DayCooldownOrdinary() : DayCooldownScenario("engine-day-cooldown-ordinary", 4404, "ordinary") {}

        protected:
            std::vector<uint32> Casts() const override
            {
                return { kHearthstone };
            }

            void Read(std::map<std::string, int64>& reads, Player& p, int64 /*reset*/) override
            {
                reads["left"] = int64(p.GetSpellCooldownDelay(kHearthstone));
            }

            std::string Judge(std::map<std::string, int64> const& reads) const override
            {
                int64 const left = Get(reads, "left");
                bool const ok = left >= 1794 && left <= 1796;
                return Result("left=" + (ok ? std::string("1795") : std::to_string(left)), ok,
                              "an ordinary category keeps its milliseconds");
            }
        };
    }

    void RegisterDayCooldownScenarios(Runner& r)
    {
        r.Register(new DayCooldownTransmute());
        r.Register(new DayCooldownWeek());
        r.Register(new DayCooldownRelog());
        r.Register(new DayCooldownArena());
        r.Register(new DayCooldownOrdinary());
    }
}
