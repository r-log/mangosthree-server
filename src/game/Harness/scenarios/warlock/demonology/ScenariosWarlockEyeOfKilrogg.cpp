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
#include "data/records/CreatureRecords.h"
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"
#include "maps/GridMap.h"
#include "maps/Map.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockEyeOfKilrogg.cpp
 * @brief The warlock's Eye of Kilrogg scenario, order 3672: the glyph's speed and flight.
 */

namespace Harness
{
    namespace
    {
        /**
         * S3672 `warlock-eye-of-kilrogg`: with Glyph of Eye of Kilrogg (58081) the Eye moves 50% faster and flies
         * where the warlock may. Staged: a level 85 warlock with the glyph and Flight Master's License (90267). He casts
         * Eye of Kilrogg (126); once the cast has finished, the Eye's run rate over its template's and its fly aura are
         * read, against whether he may start to fly here.
         *
         * `eye`: `run=<the Eye's run rate in percent of its template's>,fly=<the Eye holds a fly aura>/<he may fly
         * here>`. OK at run=150 and fly equal to may.
         */
        class WarlockEyeOfKilrogg : public StagedCasterScenario
        {
        public:
            WarlockEyeOfKilrogg()
                : StagedCasterScenario("warlock-eye-of-kilrogg", 3672, "eye", CLASS_WARLOCK) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }
            std::vector<uint32> Spells() const override { return { kEye, kLicense }; }
            std::vector<uint32> Glyphs() const override { return { kGlyph }; }

            std::vector<Step> Steps() const override { return { Wait(kCastMs), Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override { return std::vector<SpellPrint>(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (atRead || k >= kSteps)
                {
                    return;
                }
                if (k == 0)
                {
                    CastAsHandler(p, kEye, p, 1);
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Creature* eye = p->GetMap()->GetCreature(p->GetCharmGuid());
                uint32 zone = 0;
                uint32 area = 0;
                p->GetTerrain()->GetZoneAndAreaId(zone, area, p->Where().X(), p->Where().Y(), p->Where().Z());
                reads["may"] = p->CanStartFlyInArea(p->GetMapId(), zone, area) ? 1 : 0;
                if (!eye)
                {
                    m_rec.Note("no Eye");
                    return;
                }
                float const own = eye->GetCreatureInfo()->SpeedRun;
                reads["run"] = own > 0.0f ? int64(eye->GetSpeedRate(MOVE_RUN) * 100.0f / own + 0.5f) : -1;
                reads["fly"] = eye->Auras().HasAuraType(SPELL_AURA_FLY) ? 1 : 0;
                m_rec.Note("his Eye: run rate " + std::to_string(reads["run"]) + " percent of its template's, fly " +
                           std::to_string(reads["fly"]) + "; he may fly here " + std::to_string(reads["may"]));
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.size() != kSteps)
                {
                    return "BUG(steps missing)";
                }
                std::map<std::string, int64> const& reads = st.seen[1].reads;
                int64 const run = reads.count("run") ? reads.at("run") : -1;
                int64 const fly = reads.count("fly") ? reads.at("fly") : -1;
                int64 const may = reads.count("may") ? reads.at("may") : -1;
                bool const ok = run == 150 && fly == may;
                return "run=" + std::to_string(run) + ",fly=" + std::to_string(fly) + "/" + std::to_string(may) +
                       (ok ? "(OK: " : "(BUG: ") + "wanted 150 percent, and flight where he may fly)";
            }

        private:
            static constexpr uint32 kEye = 126;
            static constexpr uint32 kGlyph = 479;      ///< its row of GlyphProperties.dbc, whose spell is 58081
            static constexpr uint32 kLicense = 90267;
            static constexpr uint32 kCastMs = 6500;
            static constexpr uint32 kStepMs = 1000;
            static constexpr size_t kSteps = 2;
        };
    }

    void RegisterWarlockEyeOfKilroggScenarios(Runner& r)
    {
        r.Register(new WarlockEyeOfKilrogg());
    }
}
