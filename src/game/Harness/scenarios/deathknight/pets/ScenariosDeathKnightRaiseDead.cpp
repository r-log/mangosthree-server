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

#include "Harness/scenarios/deathknight/pets/DeathKnightPetHelpers.h"
#include "entities/unit/UnitCasting.h"
#include "entities/unit/UnitCombat.h"
#include "maps/GridMap.h"
#include "maps/Map.h"
#include "spells/SpellCooldownMgr.h"
#include "Time/GameTime.h"
#include "State.h"
#include "session/handlers/entities/MovementHandlers.h"
#include "session/WorldSession.h"
#include "wire/TeleportCodec.h"
#include "WorldPacket.h"

#include <ctime>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightRaiseDead.cpp
 * @brief Raise Dead's scenario (2279): the guardian and the pet, a second cast of each, its cooldown, the guardian's
 * end and the loss of Master of Ghouls; the pet at the knight's teleport and death is read and noted, not judged.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2279 `deathknight-raise-dead`: a level 85 death knight, a Camel three yards ahead. Steps: Raise Dead (cooldown
         * taken off); again; a wait past the guardian's minute; Master of Ghouls learnt and Raise Dead; Raise Dead again
         * with the pet standing; a near teleport; a blow that kills him (he is resurrected); Master of Ghouls taken off
         * with the pet out; Master of Ghouls learnt again, the pet raised, put away and brought back, then put away,
         * the passive taken off and the pet asked back.
         *
         * `guardian=<ghoul guardians>,again=<after the second cast>,gone=<no guardian after the wait>,
         * pet=<1 with a ghoul pet>,refused=<the second cast with the pet refused>,cooldown=<Raise Dead ran 180 s after
         * the first cast and 120 s with Master of Ghouls>,lost=<the pet out ended with the passive>,forgotten=<the pet
         * put away did not come back>`. OK at `guardian=1,again=1,gone=yes,pet=1,refused=yes,cooldown=yes,lost=yes,
         * forgotten=yes`; with no handler for the dummies it reads `guardian=0,again=0,gone=yes,pet=0,refused=no,
         * cooldown=yes,lost=no,forgotten=no`. The logout that keeps the pet cannot be staged: a unit test holds its rule.
         */
        class DeathKnightRaiseDead : public DeathKnightPetScenario
        {
        public:
            DeathKnightRaiseDead() : DeathKnightPetScenario("deathknight-raise-dead", 2279, "deathknightRaiseDead") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(1500), Wait(1500), WaitRead(62000, 61000), Wait(1500), Wait(1500), WaitRead(2000, 1500),
                         Blow(1000000, SPELL_SCHOOL_MASK_NORMAL, 3000), Wait(1500), Wait(1500) };
            }

            bool Heals() const override { return true; }
            bool Dies() const override { return true; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p || !Mark(st, k, atRead))
                {
                    return;
                }
                if (!atRead)
                {
                    Act(k, *p);
                    return;
                }
                uint32 const guardians = uint32(Guardians(*p).size());
                Pet* pet = GhoulPet(*p);
                switch (k)
                {
                    case 0:
                        m_guardian = guardians;
                        m_cooldown = CooldownLeft(*p);
                        if (Pet* ghoul = Guardian(*p))
                        {
                            m_rec.Note("the guardian has " + U(uint32(ghoul->GetDuration())) + " ms left");
                        }
                        break;
                    case 1:
                        m_again = guardians;
                        break;
                    case 2:
                        m_gone = guardians == 0;
                        break;
                    case 3:
                        m_pet = pet ? 1 : 0;
                        m_petCooldown = CooldownLeft(*p);
                        break;
                    case 4:
                        m_refused = CastFailedResult(k, kRaiseDead) == int32(SPELL_FAILED_ALREADY_HAVE_SUMMON);
                        break;
                    case 5:
                        PlanExploration(st, *p);
                        m_rec.Note(std::string(LandTeleport(*p) ? "teleport acknowledged, " : "no teleport pending, ") +
                                   "the ghoul pet " + (GhoulPet(*p) ? "stands" : "is gone"));
                        break;
                    case 6:
                        m_rec.Note(std::string("after his death the ghoul pet ") + (pet ? "stands" : "is gone") +
                                   ", guardians " + U(guardians));
                        break;
                    case 7:
                        m_lost = m_hadOut && !pet;
                        break;
                    case 8:
                        m_forgotten = m_cameBack && !pet;
                        EndGhouls(*p);
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "guardian=" + std::to_string(m_guardian) + ",again=" + std::to_string(m_again) +
                                          ",gone=" + Word(m_gone) + ",pet=" + std::to_string(m_pet) + ",refused=" +
                                          Word(m_refused) + ",cooldown=" + Word(Cooled()) + ",lost=" + Word(m_lost) +
                                          ",forgotten=" + Word(m_forgotten);
                bool const ok = m_guardian == 1 && m_again == 1 && m_gone && m_pet == 1 && m_refused && Cooled() &&
                                m_lost && m_forgotten;
                std::string const detail = "Raise Dead raises one ghoul for a minute, or a pet with Master of Ghouls, "
                                           "a second cast with the pet standing is refused, and the pet ends for good "
                                           "with the passive";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr size_t kSteps = 9;

            void Act(uint32 k, Player& p)
            {
                switch (k)
                {
                    case 0:
                    case 1:
                    case 4:
                        Raise(p, k);
                        break;
                    case 3:
                        p.learnSpell(kMasterOfGhouls, false);
                        Raise(p, k);
                        break;
                    case 5:
                        p.NearTeleportTo(p.Where().X() - 5.0f, p.Where().Y(), p.Where().Z(), p.Where().Facing());
                        break;
                    case 7:
                        if (!GhoulPet(p))
                        {
                            Raise(p, k);
                        }
                        m_hadOut = GhoulPet(p) != NULL;
                        p.Auras().RemoveAurasDueToSpell(kMasterOfGhouls);
                        break;
                    case 8:
                        p.removeSpell(kMasterOfGhouls);
                        p.learnSpell(kMasterOfGhouls, false);
                        Raise(p, k);
                        p.UnsummonPetTemporaryIfAny();
                        p.ResummonPetTemporaryUnSummonedIfAny();
                        m_cameBack = GhoulPet(p) != NULL;
                        m_rec.Note(std::string("put away with the passive, the ghoul pet ") +
                                   (m_cameBack ? "came back" : "did not come back"));
                        p.UnsummonPetTemporaryIfAny();
                        p.Auras().RemoveAurasDueToSpell(kMasterOfGhouls);
                        p.ResummonPetTemporaryUnSummonedIfAny();
                        break;
                    default:
                        break;
                }
            }

            /// The seconds Raise Dead's cooldown still runs.
            static uint32 CooldownLeft(Player& p)
            {
                return uint32(p.Casting().GetSpellCooldownMgr().GetSpellCooldownDelay(kRaiseDead, time(NULL)));
            }

            /// Three minutes after the guardian's cast and two with Master of Ghouls, each read a few seconds late at most.
            bool Cooled() const
            {
                return m_cooldown > 170 && m_cooldown <= 180 && m_petCooldown > 110 && m_petCooldown <= 120;
            }

            /// The area he stands in, added to the areas his own movement explores (QuestPlan::exploredAreas): the landing
            /// of his near teleport, five yards off, explores it.
            static void PlanExploration(St& st, Player const& p)
            {
                uint32 const area = p.GetMap()->GetTerrain()->GetAreaId(p.Where().X(), p.Where().Y(), p.Where().Z());
                if (area)
                {
                    st.plan.exploredAreas.insert(area);
                }
            }

            /// His client's answer to a near teleport: CMSG_MOVE_TELEPORT_ACK with the pending counter, down the handler
            /// the client's own packet goes down. False when no near teleport is pending.
            static bool LandTeleport(Player& p)
            {
                if (!p.IsBeingTeleportedNear())
                {
                    return false;
                }
                Player const* seen = &p;
                Motion::PendingChange const* pending = seen->MotionState().Pending().Get(Motion::ChangeType::Teleport);
                Wire::TeleportAck ack;
                ack.counter = pending ? pending->counter : 0;
                ack.time = GameTime::GetGameTimeMS();
                ack.guid = p.GetObjectGuid().GetRawValue();
                WorldPacket packet(CMSG_MOVE_TELEPORT_ACK, 16);
                Wire::EncodeTeleportAck(packet, ack);
                packet.rpos(0);
                packet.ResetBitReader();
                MovementHandlers::HandleMoveTeleportAck(*SessionOf(p), packet);
                return true;
            }

            uint32 m_guardian = 0;
            uint32 m_again = 0;
            uint32 m_pet = 0;
            bool m_gone = false;
            bool m_refused = false;
            uint32 m_cooldown = 0;
            uint32 m_petCooldown = 0;
            bool m_hadOut = false;
            bool m_cameBack = false;
            bool m_lost = false;
            bool m_forgotten = false;
        };

        /**
         * S2280 `deathknight-ghoul-fights`: the guardian ghoul, three Camels in a line ahead of him (A, B and C) and a
         * fourth behind him made hostile, which he does not fight. Steps: Raise Dead and a wait while he fights
         * nothing; he attacks A; he turns to B while A lives; A dies; a wait. The ghoul's victim is read after each.
         *
         * `first=<victim after he attacks A>,turned=<after he turns to B>,next=<after A died>,idle=<while he fights
         * nothing>`. OK at `first=A,turned=A,next=B,idle=none`: it takes his target only when it has none. With no
         * ghoul every word is `none`.
         */
        class DeathKnightGhoulFights : public DeathKnightPetScenario
        {
        public:
            DeathKnightGhoulFights() : DeathKnightPetScenario("deathknight-ghoul-fights", 2280, "deathknightGhoulFights") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(4000, 3500), WaitRead(4000, 3500), WaitRead(4000, 3500), Kill(4000),
                         WaitRead(3000, 2500) };
            }

            uint32 TargetCount() const override { return 3; }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(-13.0f, 0.0f) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p || !Mark(st, k, atRead) || st.targets.size() < 4)
                {
                    return;
                }
                if (!atRead)
                {
                    if (k == 0)
                    {
                        if (Creature* hostile = p->GetMap()->GetCreature(st.targets[3]))
                        {
                            hostile->setFaction(14);
                        }
                        Raise(*p, k);
                    }
                    else if (k == 1 || k == 2)
                    {
                        Creature* camel = p->GetMap()->GetCreature(st.targets[k - 1]);
                        m_rec.Note(std::string("he attacks ") + (k == 1 ? "A" : "B") + ": " +
                                   Word(camel && p->Combat().Attack(camel, false)));
                        // he is on its threat list: A's death leaves him in combat with B, his victim
                        if (camel)
                        {
                            Engage(*p, *camel);
                        }
                    }
                    return;
                }
                switch (k)
                {
                    case 0:
                        m_idle = VictimName(st, *p);
                        break;
                    case 1:
                        m_first = VictimName(st, *p);
                        break;
                    case 2:
                        m_turned = VictimName(st, *p);
                        break;
                    case 4:
                        m_next = VictimName(st, *p);
                        EndGhouls(*p);
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "first=" + m_first + ",turned=" + m_turned + ",next=" + m_next + ",idle=" +
                                          m_idle;
                bool const ok = m_first == "A" && m_turned == "A" && m_next == "B" && m_idle == "none";
                std::string const detail = "the guardian ghoul attacks what he attacks, fights on until it dies, then "
                                           "takes his next, and pulls nothing by itself";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr size_t kSteps = 5;

            /// `camel` and `p` in combat with each other, as blows between them would put them; the silenced Camel does
            /// not strike.
            static void Engage(Player& p, Creature& camel)
            {
                camel.Combat().AddThreat(&p, 1.0f);
                camel.Combat().SetInCombatWith(&p);
                p.Combat().SetInCombatWith(&camel);
            }

            /// The letter of the Camel the guardian ghoul fights, `none` for none or with no ghoul.
            std::string VictimName(St const& st, Player& p) const
            {
                Pet* ghoul = Guardian(p);
                Unit* victim = ghoul ? ghoul->getVictim() : NULL;
                for (size_t i = 0; victim && i < st.targets.size(); ++i)
                {
                    if (victim->GetObjectGuid() == st.targets[i])
                    {
                        return std::string(1, char('A' + i));
                    }
                }
                return victim ? "other" : "none";
            }

            std::string m_first = "none";
            std::string m_turned = "none";
            std::string m_next = "none";
            std::string m_idle = "none";
        };
    }

    void RegisterDeathKnightRaiseDeadScenarios(Runner& r)
    {
        r.Register(new DeathKnightRaiseDead());
        r.Register(new DeathKnightGhoulFights());
    }
}
