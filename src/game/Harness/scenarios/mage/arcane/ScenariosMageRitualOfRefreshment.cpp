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
#include "Harness/RecordedScenario.h"
#include "Harness/SpellRecorder.h"
#include "Harness/QuestFixture.h"
#include "Harness/SpellScenario.h"
#include "Harness/StagedCasterScenario.h"
#include "entities/creature/Creature.h"
#include "entities/gameobject/GameObject.h"
#include "social/groups/Group.h"
#include "maps/GridMap.h"
#include "data/world/ObjectMgr.h"
#include "entities/player/Player.h"
#include "entities/player/PlayerRegistry.h"
#include "dbscripts/ScriptMgr.h"
#include "spells/pipeline/Spell.h"
#include "spells/pipeline/SpellRules.h"
#include "spells/auras/SpellAuras.h"
#include "spells/data/SpellMgr.h"
#include "combat/HitInheritance.h"
#include "spells/handlers/SpellHandlerRegistry.h"
#include "combat/SpellBonus.h"
#include "data/hooks/GameConfig.h"
#include "data/dbc/DBCStores.h"
#include "Opcodes.h"
#include "entities/creature/Pet.h"
#include "entities/object/UpdateData.h"
#include "Harness/HarnessAI.h"
#include "session/WorldSession.h"
#include "WorldPacket.h"
#include "maps/Map.h"
#include "maps/MapManager.h"
#include "maps/MapPhase.h"
#include "maps/grid/CellImpl.h"
#include "maps/grid/GridNotifiers.h"
#include "maps/grid/GridNotifiersImpl.h"
#include "movement/MoveSpline.h"
#include "session/handlers/entities/MovementHandlers.h"
#include "session/handlers/entities/PetHandlers.h"
#include "session/handlers/spells/SpellHandlers.h"
#include "session/packets/spells/CastTargetsPacket.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <ctime>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosMageRitualOfRefreshment.cpp
 * @brief Scenarios mirroring `spells/classes/mage/arcane/RitualOfRefreshment.cpp`: MageRitualOfRefreshment (1122)
 * and the helpers of its portal (3760).
 */

namespace Harness
{
    /**
     * S1122 `mage-ritual-of-refreshment`: Ritual of Refreshment (43987) on a staged mage of level 85. Its one effect is
     * a dummy at himself; each of its three ranks summons a Refreshment Portal (a summoning ritual) at his feet: 74650
     * the portal 186811, whose table gives the Conjured Mana Biscuit (level 65), 92824 the portal 207385 (the Conjured
     * Mana Strudel, level 80) and 92827 the portal 207388 (the Conjured Mana Cake, level 85). Staged with Improved
     * Counterspell (11255, rank 1 of 2, an Arcane talent that touches none of these spells), so the stage learns the
     * Arcane tree's spells; Ritual of Refreshment learned through Player::learnSpell, as the stage learns its spells.
     * One step: Ritual of Refreshment cast by him at himself, triggered, read kReadMs after it and kEndMs before the
     * end. A triggered cast takes no reagent (two Arcane Powder) and no mana and waits for no global cooldown, none of
     * which the dummy or a rank reads; it still starts the 300 s cooldown of the category the ritual shares with its
     * three ranks (1177) before the dummy runs, as the client's cast does, and the dummy takes that cooldown off the
     * rank it casts. At the read the scenario keeps how many of each portal stand within kPortalRange yards of him, the
     * spell in his channel slot (0 for none) and his channel spell field.
     *
     * `ritual`: `portal=<the entries of the portals at the read, in kPortals' order, each once for each portal of it,
     * joined by +; none for none>`, then the channel slot and field, which the verdict does not judge. OK at
     * `portal=207388`, the portal of the rank for level 85.
     */
    class MageRitualOfRefreshment : public MageProcScenario
    {
    public:
        MageRitualOfRefreshment() : MageRitualOfRefreshment("mage-ritual-of-refreshment", 1122, "ritual") {}
        MageRitualOfRefreshment(char const* name, int order, char const* ownCategory)
            : MageProcScenario(name, order, ownCategory) {}

    protected:
        std::vector<std::pair<uint32, uint32> > Talents() const override { return { { 9166, 0 } }; }
        std::vector<uint32> Spells() const override { return { kRitual }; }
        uint32 CastReadMs() const override { return kReadMs; }

        std::vector<Step> Steps() const override
        {
            return { SelfAura(kRitual, kEndMs) };
        }

        std::vector<SpellPrint> Prints() const override
        {
            return {
                // 43987: 26 fields, fnv 1b2f1172
                { 43987, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 92827: 26 fields, fnv 517e5beb
                { 92827, { { "eff0.present", 1 }, { "eff0.Effect", 50 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 207388 }, { "eff0.EffectRadiusIndex_0", 8 }, { "eff0.ImplicitTarget_0", 47 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79684: 26 fields, fnv 8068d7f8
                { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79683: 26 fields, fnv 0d0f7f9c
                { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 79808: 26 fields, fnv 0d0f7f9c
                { 79808, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71761: 26 fields, fnv 6b2bec1a
                { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 71757: 26 fields, fnv 73f2d232
                { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 11255: 26 fields, fnv cb63d629
                { 11255, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 18469 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 18469: 26 fields, fnv 3204750c
                { 18469, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 27 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
        }

        /// At the read: how many of each portal (kPortals) stand within kPortalRange yards of him, the spell in his
        /// channel slot (0 for none) and his channel spell field, kept in Seen::reads.
        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
        {
            if (!atRead)
            {
                return;
            }
            std::map<std::string, int64>& reads = st.seen[k].reads;
            std::string text;
            for (uint32 entry : kPortals)
            {
                std::list<GameObject*> found;
                MaNGOS::GameObjectEntryInPosRangeCheck check(*p, entry, p->Where().X(), p->Where().Y(), p->Where().Z(),
                                                             kPortalRange);
                MaNGOS::GameObjectListSearcher<MaNGOS::GameObjectEntryInPosRangeCheck> searcher(found, check);
                Cell::VisitGridObjects(p, searcher, kPortalRange);
                reads[PortalKey(entry)] = int64(found.size());
                text += (text.empty() ? "" : ", ") + U(entry) + " x" + U(uint64(found.size()));
            }
            Spell const* channel = p->Casting().GetCurrentSpell(CURRENT_CHANNELED_SPELL);
            reads["slot"] = channel ? int64(channel->m_spellInfo->ID) : 0;
            reads["field"] = int64(p->GetUInt32Value(UNIT_CHANNEL_SPELL));
            m_rec.Note("at the read: the portals within " + U(uint32(kPortalRange)) + " yards of him " + text +
                       "; his channel slot " + std::to_string(reads["slot"]) + ", his channel spell field " +
                       std::to_string(reads["field"]));
        }

        std::string Own(St const& st) const override
        {
            if (st.steps.size() != kSteps)
            {
                return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
            }
            std::map<std::string, int64> const& reads = st.seen[0].reads;
            std::string portal;
            for (uint32 entry : kPortals)
            {
                std::map<std::string, int64>::const_iterator i = reads.find(PortalKey(entry));
                for (int64 n = i == reads.end() ? 0 : i->second; n > 0; --n)
                {
                    portal += (portal.empty() ? "" : "+") + U(entry);
                }
            }
            if (reads.empty())
            {
                portal = "unread";
            }
            else if (portal.empty())
            {
                portal = "none";
            }
            const bool ok = portal == U(kCakePortal);
            return (ok ? "OK(" : "BUG(") + std::string("portal=") + portal + "; the Refreshment Portals within " +
                   U(uint32(kPortalRange)) + " yards of him " + U(kReadMs) + " ms after the cast, " + U(kCakePortal) +
                   " wanted, the portal of the rank for level 85 (92827); his channel slot " +
                   std::to_string(Kept(st, "slot")) + ", his channel spell field " + std::to_string(Kept(st, "field")) +
                   ")";
        }

    protected:
        static constexpr uint32 kRitual = 43987;
        static constexpr uint32 kCakePortal = 207388;
        static constexpr uint32 kPortals[] = { 186811, 207385, kCakePortal };
        static constexpr float kPortalRange = 10.0f;
        static constexpr uint32 kReadMs = 500;
        static constexpr uint32 kEndMs = 1000;
        static constexpr size_t kSteps = 1;

    private:

        /// The key under which ReadOwn keeps the count of the portal `entry`.
        static std::string PortalKey(uint32 entry)
        {
            return "portal" + U(entry);
        }

        /// The read ReadOwn kept under `name`; -1 when it kept none of that name.
        static int64 Kept(St const& st, char const* name)
        {
            std::map<std::string, int64>::const_iterator i = st.seen[0].reads.find(name);
            return i == st.seen[0].reads.end() ? -1 : i->second;
        }
    };

    /**
     * S3760 `mage-refreshment-helpers`: 1122's mage and two priests of level 85 in one in-memory group with him. He casts
     * the ritual, then the priests use the portal (207388, three participants with him). A helper counts only while he
     * channels at it.
     *
     * Steps, each read kReadMs after its act:
     *  0. the ritual cast;
     *  1. priest A uses the portal, and uses it again;
     *  2. A is moved kStepYards (Map::PlayerRelocation), then priest B uses the portal;
     *  3. B casts Inner Fire (588), then A uses the portal again;
     *  4. B uses the portal again.
     * `helpers`: `two=<participants>/<A's channel spell>,walked=<participants>/<tables>,cast=<participants>/<tables>,
     * done=<tables>`, a table being a Refreshment Table (207387) within kPortalRange yards of the mage. OK at
     * `two=2/92827,walked=2/0,cast=2/0,done=1`. A server that counts a helper at his click answers
     * `two=2/0,walked=0/1` (BUG).
     */
    class MageRefreshmentHelpers : public MageRitualOfRefreshment
    {
    public:
        MageRefreshmentHelpers() : MageRitualOfRefreshment("mage-refreshment-helpers", 3760, "helpers") {}

        void Prepare() override
        {
            m_party.reset();
            m_helpers[0] = ObjectGuid();
            m_helpers[1] = ObjectGuid();
            MageRitualOfRefreshment::Prepare();
        }

    protected:
        void AfterStage(Player& p) override
        {
            m_party.reset(new Group());
            p.SetGroup(m_party.get(), 0);
            for (uint32 i = 0; i < 2; ++i)
            {
                float const y = P0.y + kHelperOffset * float(i + 1);
                Player* mate = SpawnPlayer(P0.x, y, Ground(P0.x, y, P0.z), PlayerFacing(), CLASS_PRIEST);
                if (!mate)
                {
                    m_rec.Note("a priest did not spawn");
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
            return { SelfAura(kRitual, kEndMs), Wait(kEndMs), Wait(kEndMs), Wait(kEndMs), Wait(kEndMs) };
        }

        void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
        {
            Player* a = sPlayerRegistry.Find(m_helpers[0]);
            Player* b = sPlayerRegistry.Find(m_helpers[1]);
            GameObject* portal = Nearest(*p, kCakePortal);
            std::map<std::string, int64>& reads = st.seen[k].reads;
            if (!atRead)
            {
                if (!a || !b || !portal)
                {
                    return;
                }
                if (k == 1)
                {
                    portal->Use(a);
                    portal->Use(a);
                }
                else if (k == 2)
                {
                    uint32 const area = a->GetMap()->GetTerrain()->GetAreaId(a->Where().X(), a->Where().Y(), a->Where().Z());
                    if (area)
                    {
                        st.plan.exploredAreas.insert(area);
                    }
                    a->GetMap()->PlayerRelocation(a, a->Where().X() + kStepYards, a->Where().Y(), a->Where().Z(),
                                                  a->Where().Facing());
                    portal->Use(b);
                }
                else if (k == 3)
                {
                    b->CastSpell(b, kInnerFire, false);
                    portal->Use(a);
                }
                else if (k == 4)
                {
                    portal->Use(b);
                }
                return;
            }
            reads["count"] = portal ? int64(portal->GetUniqueUseCount()) : 0;
            reads["channel"] = a ? int64(a->GetUInt32Value(UNIT_CHANNEL_SPELL)) : -1;
            reads["tables"] = Nearest(*p, kTable) ? 1 : 0;
            m_rec.Note("step " + U(k) + ": participants " + std::to_string(reads["count"]) + ", A's channel spell " +
                       std::to_string(reads["channel"]) + ", tables " + std::to_string(reads["tables"]));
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
            if (st.steps.size() != 5)
            {
                return "BUG(" + U(st.steps.size()) + " steps, 5 wanted)";
            }
            std::string const value = "two=" + Read(st, 1, "count") + "/" + Read(st, 1, "channel") + ",walked=" +
                                      Read(st, 2, "count") + "/" + Read(st, 2, "tables") + ",cast=" +
                                      Read(st, 3, "count") + "/" + Read(st, 3, "tables") + ",done=" +
                                      Read(st, 4, "tables");
            bool const ok = value == "two=2/92827,walked=2/0,cast=2/0,done=1";
            return value + (ok ? "(OK: " : "(BUG: ") + "a helper counts only while he channels at the portal)";
        }

    private:
        static constexpr uint32 kInnerFire = 588;
        static constexpr uint32 kTable = 207387;
        static constexpr float kHelperOffset = 2.0f;
        static constexpr float kStepYards = 2.0f;

        static std::string Read(St const& st, size_t k, char const* name)
        {
            std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
            return i == st.seen[k].reads.end() ? std::string("unread") : std::to_string(i->second);
        }

        static GameObject* Nearest(Player& p, uint32 entry)
        {
            std::list<GameObject*> found;
            MaNGOS::GameObjectEntryInPosRangeCheck check(p, entry, p.Where().X(), p.Where().Y(), p.Where().Z(),
                                                         kPortalRange);
            MaNGOS::GameObjectListSearcher<MaNGOS::GameObjectEntryInPosRangeCheck> searcher(found, check);
            Cell::VisitGridObjects(&p, searcher, kPortalRange);
            return found.empty() ? NULL : found.front();
        }

        std::unique_ptr<Group> m_party;
        ObjectGuid m_helpers[2];
    };

    void RegisterMageRitualOfRefreshmentScenarios(Runner& r)
    {
        r.Register(new MageRitualOfRefreshment());
        r.Register(new MageRefreshmentHelpers());
    }
}
