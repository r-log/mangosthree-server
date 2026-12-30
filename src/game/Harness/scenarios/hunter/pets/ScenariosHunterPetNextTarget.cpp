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

#include "Harness/StagedHunterPet.h"
#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"
#include "WorldPacket.h"
#include "entities/creature/Pet.h"
#include "entities/motion/MotionMaster.h"
#include "entities/player/Player.h"
#include "entities/unit/CharmInfo.h"
#include "entities/unit/UnitCombat.h"
#include "session/WorldSession.h"
#include "session/handlers/entities/PetHandlers.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterPetNextTarget.cpp
 * @brief An Assist pet goes on to its hunter's next target: one he shoots while the pet walks back from a kill (2708),
 * one he has begun to shoot before the pet's own target dies (2709), and none when he calls it back (2712).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2708 `hunter-pet-next-target`: a level 85 orc hunter's cat runs its own AI in Assist. Camel A stands 25 yards
         * ahead of him, Camel B ten yards beside it. He shoots A, the cat fights it, A is killed, and 0.8 s later, the
         * cat on its way back, he shoots B. Then seven reads, one a second.
         *
         * S2709 `hunter-pet-next-target-early`: he shoots B first and A is killed 1.2 s later, before the three seconds
         * an Assist pet waits to leave a living target are over.
         *
         * S2712 `hunter-pet-next-target-called-back`: he shoots B while the cat fights A, and half a second later presses
         * Follow and stops shooting. A lives, so the cat was told to leave it: it comes back and takes neither.
         *
         * `on=<the first read with B its victim>,at=<the first read within reach of B>`, `-` for none.
         */
        class HunterPetNextTarget : public StagedHunterPetScenario
        {
        public:
            enum class Case { AfterTheKill, BeforeTheKill, CalledBack };

            HunterPetNextTarget(char const* name, int order, char const* ownCategory, Case which)
                : StagedHunterPetScenario(name, order, ownCategory), m_case(which) {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override { return { { 0.0f, 10.0f } }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps = { Wait(1000), WaitRead(5500, 5000) };
                if (m_case == Case::BeforeTheKill)
                {
                    steps.push_back(WaitRead(1200, 1100));
                    steps.push_back(Kill(100));
                }
                else if (m_case == Case::CalledBack)
                {
                    steps.push_back(WaitRead(500, 400));
                    steps.push_back(WaitRead(100, 50));
                }
                else
                {
                    steps.push_back(Kill(800));
                    steps.push_back(WaitRead(100, 50));
                }
                steps.insert(steps.end(), kReads, WaitRead(1000, 900));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints();
                AppendPetPrints(prints, FAMILY_CAT);
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* a) override
            {
                Creature* b = st.targets.size() > 1 ? Get(st.targets[1]) : NULL;
                if (!p || !b)
                {
                    return;
                }
                if (!atRead)
                {
                    Act(k, *p, a, *b);
                    return;
                }
                Pet* pet = PetOf(*p);
                if (!pet)
                {
                    return;
                }
                Unit* victim = pet->getVictim();
                bool const onB = victim == b;
                float const yards = pet->Where().DistanceTo(b->Where());
                m_rec.Note("read " + U(k) + ": the pet's victim is " + (onB ? "B" : victim ? "A" : "none") + ", " +
                           U(uint32(yards)) + " yards from B, " + U(uint32(pet->Where().DistanceTo(p->Where()))) +
                           " from him, movement " + U(uint32(pet->GetMotionMaster()->ActiveKind())) + ", follow " +
                           U(uint32(pet->FollowLatched())) + ", he fights " + U(uint32(p->IsInCombat())));
                m_foughtA = m_foughtA || (k == 1 && victim && victim == a);
                if (k >= kFirstRead)
                {
                    uint32 const read = k - kFirstRead + 1;
                    m_on = !m_on && onB ? read : m_on;
                    m_at = !m_at && onB && InMeleeReach(*pet, *b) ? read : m_at;
                    m_idle += victim ? 0 : 1;
                    if (read == kReads)
                    {
                        m_home = pet->Where().DistanceTo(p->Where()) < 6.0f;
                        m_done = true;
                        StopAutoShot(*p);
                        EndPet(*p);
                    }
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (!m_done || !m_foughtA)
                {
                    return "BUG(the pet was not built, did not fight A, or was not read)";
                }
                if (m_case == Case::CalledBack)
                {
                    return "on=" + Read(m_on) + ",none=" + U(m_idle) + ",home=" + U(uint32(m_home)) +
                           (m_idle == kReads && m_home ? "(OK: " : "(BUG: ") +
                           "called back from a living target, the pet takes no other and comes to him)";
                }
                bool const ok = m_on && m_on <= 2 && m_at && m_at <= 5;
                return "on=" + Read(m_on) + ",at=" + Read(m_at) + (ok ? "(OK: " : "(BUG: ") +
                       "the pet turns to his next target within two seconds and reaches it)";
            }

        private:
            static constexpr uint32 kReads = 7;
            static constexpr uint32 kFirstRead = 4;

            static std::string Read(uint32 read) { return read ? std::to_string(read) : std::string("-"); }

            void Act(uint32 k, Player& p, Creature* a, Creature& b)
            {
                if (k == 0)
                {
                    PetPlan plan;
                    plan.keepAI = true;
                    if (Pet* pet = BuildHunterPet(p, plan))
                    {
                        pet->GetCharmInfo()->SetReactState(REACT_ASSIST);
                    }
                    for (Creature* camel : { a, &b })
                    {
                        if (camel)
                        {
                            camel->SetMaxHealth(1000000);
                            camel->SetHealth(1000000);
                        }
                    }
                }
                else if (k == 1 && a)
                {
                    m_rec.Note(std::string("Auto Shot at A: ") + (StartAutoShot(p, *a) ? "on" : "refused"));
                }
                else if (k == 3 && m_case == Case::CalledBack)
                {
                    StopAutoShot(p);
                    WorldPacket packet(CMSG_PET_ACTION, 8 + 4 + 8 + 4 * 3);
                    packet << p.GetPet()->GetObjectGuid() << uint32(MAKE_UNIT_ACTION_BUTTON(COMMAND_FOLLOW, ACT_COMMAND));
                    packet << ObjectGuid() << float(0.0f) << float(0.0f) << float(0.0f);
                    PetHandlers::HandlePetAction(*SessionOf(p), packet);
                    m_rec.Note("Follow pressed");
                }
                else if (k == (m_case == Case::AfterTheKill ? 3u : 2u))
                {
                    StopAutoShot(p);
                    m_rec.Note(std::string("Auto Shot at B: ") + (StartAutoShot(p, b) ? "on" : "refused"));
                }
            }

            Case const m_case;
            bool m_foughtA = false;
            bool m_done = false;
            uint32 m_on = 0;
            uint32 m_at = 0;
            uint32 m_idle = 0;                      ///< the reads with no victim
            bool m_home = false;                    ///< at the last read it is beside him
        };
    }

    void RegisterHunterPetNextTargetScenarios(Runner& r)
    {
        r.Register(new HunterPetNextTarget("hunter-pet-next-target", 2708, "hunterPetNextTarget",
                                           HunterPetNextTarget::Case::AfterTheKill));
        r.Register(new HunterPetNextTarget("hunter-pet-next-target-early", 2709, "hunterPetNextTargetEarly",
                                           HunterPetNextTarget::Case::BeforeTheKill));
        r.Register(new HunterPetNextTarget("hunter-pet-next-target-called-back", 2712, "hunterPetCalledBack",
                                           HunterPetNextTarget::Case::CalledBack));
    }
}
