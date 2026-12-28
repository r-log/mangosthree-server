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
 * @file ScenariosEraScripts.cpp
 * @brief The fixes of the 2011 hotfix lists to old dungeon scripts, each on the script the world database binds.
 */

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"

#include "ai/CreatureAI.h"
#include "maps/InstanceData.h"
#include "maps/MapManager.h"
#include "maps/MapPersistentStateMgr.h"

#include <string>
#include <vector>


namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// A new instance of `mapId` for `p`, with the script data the world database binds to the map; NULL if none
        /// was made. The player is not moved into it.
        Map* NewInstance(Player* p, uint32 mapId)
        {
            Map* map = sMapMgr.CreateMap(mapId, p);
            return map && map->GetInstanceData() ? map : NULL;
        }

        /// The row the instance's creation and its saves left in `instance`.
        void DropInstanceRow(Map* map)
        {
            MapPersistentStateManager::DeleteInstanceFromDB(map->GetInstanceId());
        }

        /**
         * S3560 `engine-brood-afflictions-leave-lair`: a level 85 human warrior holds the five Brood Afflictions
         * (23153, 23154, 23155, 23169, 23170), and Blackwing Lair's instance script is told he leaves its map, as
         * Map::Remove tells it.
         *
         * `lair`: `held=<auras before>,left=<auras after>`. OK at `held=5,left=0`; BUG `held=5,left=5`.
         */
        class EngineBroodAfflictionsLeaveLair : public WarriorProofScenario
        {
        public:
            EngineBroodAfflictionsLeaveLair() : WarriorProofScenario("engine-brood-afflictions-leave-lair", 3560, "lair") {}

        protected:
            bool TakesDamage() const override { return true; }      // the afflictions burn while they are held

            std::vector<Step> Steps() const override { return { Wait(kReadMs) }; }

            std::vector<SpellPrint> Prints() const override { return WarriorPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || !p || atRead)
                {
                    return;
                }
                for (uint32 spell : kAfflictions)
                {
                    PutAura(p, spell);
                }
                m_held = Count(*p);
                Map* lair = NewInstance(p, kLair);
                if (lair)
                {
                    lair->GetInstanceData()->OnPlayerLeave(p);
                    m_left = Count(*p);
                    m_readIt = true;
                    DropInstanceRow(lair);
                }
                for (uint32 spell : kAfflictions)
                {
                    p->Auras().RemoveAurasDueToSpell(spell);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 1) || !m_readIt)
                {
                    return "BUG(the step did not run or the lair was not made)";
                }
                std::string const value = "held=" + U(m_held) + ",left=" + U(m_left);
                bool const ok = m_held == 5 && m_left == 0;
                return value + (ok ? "(OK: " : "(BUG: ") + "leaving Blackwing Lair ends the Brood Afflictions)";
            }

        private:
            static constexpr uint32 kLair = 469;
            static constexpr uint32 kAfflictions[5] = { 23153, 23154, 23155, 23169, 23170 };
            static constexpr uint32 kReadMs = 500;

            static uint32 Count(Player& p)
            {
                uint32 n = 0;
                for (uint32 spell : kAfflictions)
                {
                    n += p.Auras().HasAura(spell) ? 1 : 0;
                }
                return n;
            }

            uint32 m_held = 0;
            uint32 m_left = 0;
            bool m_readIt = false;
        };

        constexpr uint32 EngineBroodAfflictionsLeaveLair::kAfflictions[5];

        /**
         * S3561 `engine-zulfarrak-door-without-weegli`: two new instances of Zul'Farrak, their end doors loaded. The
         * script hears the deaths of Weegli Blastfuse (7607), Nekrum (7796) and Shadowpriest Sezz'ziz (7275), which
         * end the pyramid event: in the first Weegli dies before the two, in the second after them.
         *
         * `door`: `before=<the first's doors>,cleared=<the second's, Weegli alive>,after=<the second's, Weegli dead>`,
         * each `open` when both copies of the End Door (146084) stand open. OK at
         * `before=open,cleared=shut,after=open`; BUG `before=shut,cleared=shut,after=shut`.
         */
        class EngineZulFarrakDoorWithoutWeegli : public WarriorProofScenario
        {
        public:
            EngineZulFarrakDoorWithoutWeegli() : WarriorProofScenario("engine-zulfarrak-door-without-weegli", 3561, "door") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kReadMs) }; }

            std::vector<SpellPrint> Prints() const override { return WarriorPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || !p || atRead)
                {
                    return;
                }
                // the three stand on the harness map: the script reads only which creature died
                float const x = p->Where().X() + 30.0f;
                Creature* weegli = Spawn(kWeegli, x, p->Where().Y(), p->Where().Z(), 0.0f);
                Creature* nekrum = Spawn(kNekrum, x, p->Where().Y() + 3.0f, p->Where().Z(), 0.0f);
                Creature* sezzziz = Spawn(kSezzziz, x, p->Where().Y() + 6.0f, p->Where().Z(), 0.0f);
                Map* first = NewInstance(p, kZulFarrak);
                Map* second = NewInstance(p, kZulFarrak);
                if (!weegli || !nekrum || !sezzziz || !first || !second)
                {
                    return;
                }
                first->ForceLoadGrid(kDoorX, kDoorY);
                second->ForceLoadGrid(kDoorX, kDoorY);

                InstanceData* before = first->GetInstanceData();
                before->OnCreatureDeath(weegli);
                before->OnCreatureDeath(nekrum);
                before->OnCreatureDeath(sezzziz);
                m_before = Doors(*first);

                InstanceData* after = second->GetInstanceData();
                after->OnCreatureDeath(nekrum);
                after->OnCreatureDeath(sezzziz);
                m_cleared = Doors(*second);
                after->OnCreatureDeath(weegli);
                m_after = Doors(*second);

                DropInstanceRow(first);
                DropInstanceRow(second);
                m_readIt = true;
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 1) || !m_readIt)
                {
                    return "BUG(the step did not run or an instance was not made)";
                }
                std::string const value = "before=" + m_before + ",cleared=" + m_cleared + ",after=" + m_after;
                bool const ok = m_before == "open" && m_cleared == "shut" && m_after == "open";
                return value + (ok ? "(OK: " : "(BUG: ") + "the end door opens by itself once Weegli cannot blow it)";
            }

        private:
            static constexpr uint32 kZulFarrak = 209;
            static constexpr uint32 kWeegli = 7607;
            static constexpr uint32 kNekrum = 7796;
            static constexpr uint32 kSezzziz = 7275;
            static constexpr uint32 kEndDoor = 146084;
            static constexpr float kDoorX = 1854.86f;
            static constexpr float kDoorY = 1142.53f;
            static constexpr uint32 kReadMs = 500;

            /// `open` when both spawns of the End Door are open, `shut` when neither is, else what was seen.
            static std::string Doors(Map& map)
            {
                uint32 found = 0;
                uint32 open = 0;
                for (uint32 guid : { 19263u, 189741u })
                {
                    if (GameObject* door = map.GetGameObject(ObjectGuid(HIGHGUID_GAMEOBJECT, kEndDoor, guid)))
                    {
                        ++found;
                        open += door->GetGoState() == GO_STATE_ACTIVE ? 1 : 0;
                    }
                }
                if (found == 2 && (open == 2 || open == 0))
                {
                    return open ? "open" : "shut";
                }
                return "found" + U(found) + "open" + U(open);
            }

            std::string m_before;
            std::string m_cleared;
            std::string m_after;
            bool m_readIt = false;
        };

        /**
         * S3562 `engine-zumrah-cleans-up`: Witch Doctor Zum'rah (7271, boss_zumrah) forty yards from a level 85 human
         * warrior, out of the nine yards at which he turns on a player. A zombie, a dead hero, a skeleton and a ward
         * are summoned beside him; he evades (which resets his script); four more are summoned; he dies.
         *
         * `clean`: `raised=<standing>,reset=<standing after the evade>,again=<standing>,died=<standing after his
         * death>`. OK at `raised=4,reset=0,again=4,died=0`; BUG `raised=4,reset=4,again=8,died=8`.
         */
        class EngineZumrahCleansUp : public WarriorProofScenario
        {
        public:
            EngineZumrahCleansUp() : WarriorProofScenario("engine-zumrah-cleans-up", 3562, "clean") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs), Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override { return WarriorPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || !p)
                {
                    return;
                }
                Map* map = p->GetMap();
                if (atRead)
                {
                    uint32 standing = 0;
                    for (ObjectGuid const& guid : m_raised)
                    {
                        Creature* c = map->GetCreature(guid);
                        standing += c && c->IsAlive() ? 1 : 0;
                    }
                    if (k < 4)
                    {
                        m_standing[k] = standing;
                    }
                    return;
                }
                float const x = p->Where().X() + kYards;
                float const y = p->Where().Y();
                float const z = p->Where().Z();
                if (k == 0)
                {
                    Creature* boss = Spawn(kZumrah, x, y, z, 3.14159f);
                    if (!boss)
                    {
                        return;
                    }
                    m_boss = boss->GetObjectGuid();
                }
                Creature* boss = map->GetCreature(m_boss);
                if (!boss)
                {
                    return;
                }
                if (k == 0 || k == 2)
                {
                    float offset = 2.0f;
                    for (uint32 entry : { 7286u, 7276u, 7786u, 7785u })
                    {
                        if (Creature* c = p->SummonCreature(entry, x + 3.0f, y + offset, z, 0.0f,
                                                            TEMPSPAWN_TIMED_DESPAWN, kLifeMs))
                        {
                            m_raised.push_back(c->GetObjectGuid());
                        }
                        offset += 2.0f;
                    }
                }
                else if (k == 1)
                {
                    boss->AI()->EnterEvadeMode();
                }
                else
                {
                    boss->AI()->JustDied(p);
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 4))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "raised=" + U(m_standing[0]) + ",reset=" + U(m_standing[1]) +
                                          ",again=" + U(m_standing[2]) + ",died=" + U(m_standing[3]);
                bool const ok = m_standing[0] == 4 && m_standing[1] == 0 && m_standing[2] == 4 && m_standing[3] == 0;
                return value + (ok ? "(OK: " : "(BUG: ") + "what he raised leaves when the fight resets and when he dies)";
            }

        private:
            static constexpr uint32 kZumrah = 7271;
            static constexpr float kYards = 40.0f;
            static constexpr uint32 kStepMs = 500;
            static constexpr uint32 kLifeMs = 60000;

            ObjectGuid m_boss;
            std::vector<ObjectGuid> m_raised;
            uint32 m_standing[4] = { 0, 0, 0, 0 };
        };

        /**
         * S3563 `engine-akilzon-static-disruption`: Akil'zon (23574, boss_akilzon) fights a level 85 human warrior,
         * with the Camel second on his threat list (Static Disruption is cast at a target other than the first). Both
         * are kept at full health; his casts of Static Disruption (43622) are read every half second for 47 seconds,
         * before his first Electrical Storm.
         *
         * `disruption`: `casts=<n>,gaps=<ms between the casts>`. OK when at least three casts follow one another by 11.5
         * to 14.5 seconds every time (12 seconds, plus a cast it waits for); BUG when a gap is outside that, as with
         * one drawn from 7 to 14 seconds.
         */
        class EngineAkilzonStaticDisruption : public WarriorProofScenario
        {
        public:
            EngineAkilzonStaticDisruption() : WarriorProofScenario("engine-akilzon-static-disruption", 3563, "disruption") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override { return std::vector<Step>(kPolls, Wait(kPollMs)); }

            std::vector<SpellPrint> Prints() const override { return WarriorPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel || atRead)
                {
                    return;
                }
                if (k == 0)
                {
                    Creature* boss = Spawn(kAkilzon, p->Where().X() + 4.0f, p->Where().Y(), p->Where().Z(), 3.14159f);
                    if (!boss)
                    {
                        return;
                    }
                    m_boss = boss->GetObjectGuid();
                    camel->setFaction(p->getFaction());             // a second enemy of his
                    boss->AI()->AttackStart(p);
                    boss->Combat().AddThreat(p, 1000000.0f);
                    boss->Combat().AddThreat(camel, 1.0f);
                    boss->Combat().SetInCombatWith(camel);
                }
                Creature* boss = p->GetMap()->GetCreature(m_boss);
                if (!boss || !boss->IsAlive())
                {
                    return;
                }
                // his blows and the disruption beside him kill a warrior of this level, and the dead are not second of two
                p->SetMaxHealth(kHealth);
                p->SetHealth(kHealth);
                camel->SetHealth(camel->GetMaxHealth());

                Spell const* cast = boss->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                bool const disrupting = cast && cast->m_spellInfo->ID == kStaticDisruption;
                if (disrupting && !m_disrupting)
                {
                    m_starts.push_back(k * kPollMs);
                }
                m_disrupting = disrupting;
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kPolls))
                {
                    return "BUG(a step did not run)";
                }
                std::string gaps;
                bool ok = m_starts.size() >= 3;
                for (size_t i = 1; i < m_starts.size(); ++i)
                {
                    uint32 const gap = m_starts[i] - m_starts[i - 1];
                    gaps += (i > 1 ? " " : "") + U(gap);
                    ok = ok && gap >= 11500 && gap <= 14500;
                }
                std::string const value = "casts=" + U(uint32(m_starts.size())) + ",gaps=" + gaps;
                return value + (ok ? "(OK: " : "(BUG: ") + "Akil'zon casts Static Disruption every twelve seconds)";
            }

        private:
            static constexpr uint32 kHealth = 2000000;
            static constexpr uint32 kAkilzon = 23574;
            static constexpr uint32 kStaticDisruption = 43622;
            static constexpr uint32 kPollMs = 500;
            static constexpr uint32 kPolls = 94;

            ObjectGuid m_boss;
            std::vector<uint32> m_starts;
            bool m_disrupting = false;
        };
    }

    void RegisterEraScriptsScenarios(Runner& r)
    {
        r.Register(new EngineBroodAfflictionsLeaveLair());
        r.Register(new EngineZulFarrakDoorWithoutWeegli());
        r.Register(new EngineZumrahCleansUp());
        r.Register(new EngineAkilzonStaticDisruption());
    }
}
