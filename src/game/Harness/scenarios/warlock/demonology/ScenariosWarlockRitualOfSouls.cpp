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

#include "Harness/Scenario.h"
#include "Harness/Harness.h"
#include "Harness/SpellScenario.h"
#include "Harness/StagedWarlockScenario.h"
#include "entities/gameobject/GameObject.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/player/inventory/InventoryMgr.h"
#include "maps/Map.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "social/groups/Group.h"

#include <list>
#include <map>
#include <memory>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockRitualOfSouls.cpp
 * @brief Ritual of Souls: the Soul Portal's ritual makes a Soulwell that hands out Healthstones (3890).
 */

namespace Harness
{
    /**
     * S3890 `warlock-soulwell`: a warlock of level 85 and two more in one in-memory group with him. He casts Ritual of
     * Souls (29893), which summons the Soul Portal (181622, three participants with him), the two use it and its spell
     * (Create Soulwell, 29886) puts a Soulwell (181621) beside him; then the first of them uses the Soulwell once.
     *
     * Steps, each read kReadMs after its act:
     *  0. the ritual cast, triggered;
     *  1. warlock A uses the portal;
     *  2. warlock B uses the portal;
     *  3. A uses the Soulwell.
     * `soulwell`: `two=<participants>/<A's channel spell>,made=<Soulwells>,stones=<A's Healthstones>,used=<the
     * Soulwell's charges taken>`, a Soulwell being within kRange yards of the warlock. OK at
     * `two=2/29893,made=1,stones=1,used=1`. A portal whose ritual spell the client lacks answers
     * `two=2/29893,made=0,stones=0,used=unread` (BUG).
     */
    class WarlockSoulwell : public StagedWarlockScenario
    {
    public:
        WarlockSoulwell() : StagedWarlockScenario("warlock-soulwell", 3890, "soulwell") {}

        void Prepare() override
        {
            m_party.reset();
            m_helpers[0] = ObjectGuid();
            m_helpers[1] = ObjectGuid();
            StagedWarlockScenario::Prepare();
        }

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override
        {
            return std::vector<std::pair<uint32, uint32> >();
        }
        std::vector<uint32> Spells() const override { return { kRitual }; }
        uint32 CastReadMs() const override { return kReadMs; }

        void AfterStage(Player& p) override
        {
            m_party.reset(new Group());
            p.SetGroup(m_party.get(), 0);
            for (uint32 i = 0; i < 2; ++i)
            {
                float const y = P0.y + kHelperOffset * float(i + 1);
                Player* mate = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_WARLOCK);
                if (!mate)
                {
                    m_rec.Note("a warlock did not spawn");
                    return;
                }
                mate->SetLevel(85);
                mate->InitStatsForLevel(true);
                mate->SetGroup(m_party.get(), 0);
                m_helpers[i] = mate->GetObjectGuid();
            }
        }

        std::vector<Step> Steps() const override
        {
            return { SelfAura(kRitual, kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 29893: 26 fields, fnv e6dd5245
                { 29893, { { "eff0.present", 1 }, { "eff0.Effect", 50 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 181622 }, { "eff0.EffectRadiusIndex_0", 8 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 29886: 26 fields, fnv 8e5d6504
                { 29886, { { "eff0.present", 1 }, { "eff0.Effect", 50 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 181621 }, { "eff0.EffectRadiusIndex_0", 8 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 34130: 26 fields, fnv d940de83
                { 34130, { { "eff0.present", 1 }, { "eff0.Effect", 24 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectItemType", 5512 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
        {
            Player* a = sPlayerRegistry.Find(m_helpers[0]);
            Player* b = sPlayerRegistry.Find(m_helpers[1]);
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (!atRead)
            {
                GameObject* portal = Nearest(*p, kPortal);
                GameObject* well = Nearest(*p, kSoulwell);
                if (k == 1 && a && portal)
                {
                    portal->Use(a);
                }
                else if (k == 2 && b && portal)
                {
                    portal->Use(b);
                }
                else if (k == 3 && a && well)
                {
                    well->Use(a);
                }
                return;
            }
            GameObject* portal = Nearest(*p, kPortal);
            GameObject* well = Nearest(*p, kSoulwell);
            reads["count"] = portal ? int64(portal->GetUniqueUseCount()) : 0;
            reads["channel"] = a ? int64(a->GetUInt32Value(UNIT_CHANNEL_SPELL)) : -1;
            reads["made"] = int64(Count(*p, kSoulwell));
            reads["stones"] = a ? int64(a->GetInventoryMgr().GetItemCount(kStone)) : -1;
            if (well)
            {
                reads["used"] = int64(well->GetUseCount());
            }
            m_rec.Note("step " + U(k) + ": participants " + std::to_string(reads["count"]) + ", Soulwells " +
                       std::to_string(reads["made"]) + ", A's Healthstones " + std::to_string(reads["stones"]));
            if (k + 1 == st.steps.size())
            {
                // the group ends before the players are taken out of the world
                for (Player* member : { a, b, p })
                {
                    if (member)
                    {
                        member->SetGroup(NULL);
                    }
                }
                m_party.reset();
            }
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != 4)
            {
                return "BUG(" + U(st.steps.size()) + " steps, 4 wanted)";
            }
            std::string const value = "two=" + Read(st, 1, "count") + "/" + Read(st, 1, "channel") + ",made=" +
                                      Read(st, 2, "made") + ",stones=" + Read(st, 3, "stones") + ",used=" +
                                      Read(st, 3, "used");
            bool const ok = value == "two=2/29893,made=1,stones=1,used=1";
            return value + (ok ? "(OK: " : "(BUG: ") + "the ritual of the Soul Portal makes a Soulwell, one use one stone)";
        }

    private:
        static constexpr uint32 kRitual = 29893;
        static constexpr uint32 kPortal = 181622;
        static constexpr uint32 kSoulwell = 181621;
        static constexpr uint32 kStone = 5512;
        static constexpr float kRange = 10.0f;
        static constexpr float kHelperOffset = 2.0f;
        static constexpr uint32 kReadMs = 500;
        static constexpr uint32 kStepMs = 1000;

        static std::string Read(St const& st, size_t k, char const* name)
        {
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? std::string("unread") : std::to_string(i->second);
        }

        static std::list<GameObject*> Around(Player& p, uint32 entry)
        {
            std::list<GameObject*> found;
            MaNGOS::GameObjectEntryInPosRangeCheck check(p, entry, p.Where().X(), p.Where().Y(), p.Where().Z(), kRange);
            MaNGOS::GameObjectListSearcher<MaNGOS::GameObjectEntryInPosRangeCheck> searcher(found, check);
            Cell::VisitGridObjects(&p, searcher, kRange);
            return found;
        }

        static GameObject* Nearest(Player& p, uint32 entry)
        {
            std::list<GameObject*> const found = Around(p, entry);
            return found.empty() ? NULL : found.front();
        }

        static size_t Count(Player& p, uint32 entry)
        {
            return Around(p, entry).size();
        }

        std::unique_ptr<Group> m_party;
        ObjectGuid m_helpers[2];
    };

    void RegisterWarlockRitualOfSoulsScenarios(Runner& r)
    {
        r.Register(new WarlockSoulwell());
    }
}
