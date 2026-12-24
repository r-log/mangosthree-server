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
#include "Opcodes.h"
#include "entities/unit/UnitCombat.h"
#include "wire/MonsterMoveCodec.h"

#include <initializer_list>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightGhoulAbilities.cpp
 * @brief The ghoul's abilities (2281): the pet casts each by call, then a guardian ghoul fights for ten seconds.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2281 `deathknight-ghoul-abilities`: a Camel A three yards ahead and a Camel B twenty-one. Steps: Master of
         * Ghouls learnt and Raise Dead (the pet, its Claw taken off autocast so that no global cooldown of its own stands
         * before an ordered cast); Claw and Gnaw at A, Leap at B (made its victim, and read before a run could reach it),
         * Huddle, each as the pet's own cast;
         * the pet ended, Master of Ghouls taken off, Raise Dead (the guardian) and his attack on A, read after ten
         * seconds.
         *
         * `claw=<91776 lands>,gnaw=<A holds 91800>,leap=<the pet stands by B>,huddle=<it holds 91838>,self=<the
         * guardian's own Claws>,known=<of Claw, Gnaw, Leap and Huddle the pet knows>,strikes=<of their eight strike spells
         * it knows>`. OK at `claw=1,gnaw=1,leap=1,huddle=1,self=4..5,known=4,strikes=0`; with no ghoul every number is 0.
         * The guardian starts with 100 energy and regains 10 a second: 4 or 5 Claws of 40 in the ten seconds.
         */
        class DeathKnightGhoulAbilities : public DeathKnightPetScenario
        {
        public:
            DeathKnightGhoulAbilities()
                : DeathKnightPetScenario("deathknight-ghoul-abilities", 2281, "deathknightGhoulAbilities") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(2500, 2000), WaitRead(1500, 1200), WaitRead(1500, 1200), WaitRead(3000, 900),
                         WaitRead(1500, 1200), WaitRead(11000, 10000) };
            }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(18.0f, 0.0f) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p || !Mark(st, k, atRead) || st.targets.size() < 2)
                {
                    return;
                }
                Creature* first = p->GetMap()->GetCreature(st.targets[0]);
                Creature* distant = p->GetMap()->GetCreature(st.targets[1]);
                if (!first || !distant)
                {
                    return;
                }
                Pet* pet = GhoulPet(*p);
                if (!atRead)
                {
                    m_from = m_rec.Packets().size();
                    switch (k)
                    {
                        case 0:
                            p->learnSpell(kMasterOfGhouls, false);
                            Raise(*p, k);
                            if (Pet* raised = GhoulPet(*p))
                            {
                                if (raised->HasSpell(kClaw))
                                {
                                    raised->ToggleAutocast(kClaw, false);
                                }
                            }
                            break;
                        case 1:
                            Call(*p, pet, kClaw, first, k);
                            break;
                        case 2:
                            Call(*p, pet, kGnaw, first, k);
                            break;
                        case 3:
                            if (pet)
                            {
                                pet->Combat().Attack(distant, true);
                            }
                            Call(*p, pet, kLeap, distant, k);
                            break;
                        case 4:
                            Call(*p, pet, kHuddle, pet, k);
                            break;
                        case 5:
                            EndGhouls(*p);
                            p->Auras().RemoveAurasDueToSpell(kMasterOfGhouls);
                            Raise(*p, k);
                            m_rec.Note(std::string("he attacks A: ") + Word(p->Combat().Attack(first, false)));
                            break;
                        default:
                            break;
                    }
                    return;
                }
                switch (k)
                {
                    case 0:
                        for (uint32 spell : { kClaw, kGnaw, kLeap, kHuddle })
                        {
                            m_known += pet && pet->HasSpell(spell) ? 1 : 0;
                        }
                        for (uint32 spell : { 91776u, 91778u, 91797u, 91800u, 91802u, 91809u, 91837u, 91838u })
                        {
                            m_strikes += pet && pet->HasSpell(spell) ? 1 : 0;
                        }
                        break;
                    case 1:
                        m_claw = LinesSince(m_rec, m_from, kClawStrike);
                        break;
                    case 2:
                        m_gnaw = uint32(Holds(first, kGnawStrike));
                        break;
                    case 3:
                        if (pet)
                        {
                            float const gap = pet->Where().DistanceTo(distant->Where());
                            m_leap = gap < 6.0f ? 1 : 0;
                            NoteMoves(*distant);
                            m_rec.Note("after Leap the ghoul is " + std::to_string(gap) + " yards from B, " +
                                       std::to_string(pet->Where().DistanceTo(first->Where())) + " from A; extents " +
                                       std::to_string(pet->Where().Extent()) + " and " +
                                       std::to_string(distant->Where().Extent()) + ", B " +
                                       std::to_string(distant->Where().DistanceTo(first->Where())) + " from A");
                        }
                        break;
                    case 4:
                        m_huddle = uint32(Holds(pet, kHuddleCrouch));
                        break;
                    case 5:
                        if (Pet* guardian = Guardian(*p))
                        {
                            m_self = CastsSince(m_rec, m_from, *guardian, kClaw);
                        }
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
                std::string const value = "claw=" + std::to_string(m_claw) + ",gnaw=" + std::to_string(m_gnaw) +
                                          ",leap=" + std::to_string(m_leap) + ",huddle=" + std::to_string(m_huddle) +
                                          ",self=" + std::to_string(m_self) + ",known=" + std::to_string(m_known) +
                                          ",strikes=" + std::to_string(m_strikes);
                bool const ok = m_claw == 1 && m_gnaw == 1 && m_leap == 1 && m_huddle == 1 &&
                                m_self >= 4 && m_self <= 5 && m_known == 4 && m_strikes == 0;
                std::string const detail = "Claw, Gnaw, Leap and Huddle do their work, and the guardian ghoul claws by "
                                           "itself";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// Notes each SMSG_MONSTER_MOVE since the step's start: whether it is a jump, its length, its duration and how
            /// far from `aim` it ends.
            void NoteMoves(Creature const& aim)
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    if (packets[i].opcode != SMSG_MONSTER_MOVE || packets[i].payload.empty())
                    {
                        continue;
                    }
                    ByteBuffer body;
                    body.append(&packets[i].payload[0], packets[i].payload.size());
                    Wire::MonsterMove move;
                    if (!Wire::DecodeMonsterMove(body, SMSG_MONSTER_MOVE, move).ok())
                    {
                        continue;
                    }
                    Wire::Vec3 const& to = move.path == Wire::SplinePath::Linear
                                               ? move.destination
                                               : (move.points.empty() ? move.start : move.points.back());
                    Geometry::Vector3 const start(move.start.x, move.start.y, move.start.z);
                    Geometry::Vector3 const end(to.x, to.y, to.z);
                    bool const jump = (move.flags & Wire::kSplineFlagTrajectory) != 0;
                    m_rec.Note(std::string(jump ? "a jump" : "a move") + " of " + std::to_string((end - start).length()) +
                               " yards in " + std::to_string(move.duration) + " ms that ends " +
                               std::to_string((end - aim.Where().Pos()).length()) + " yards from B");
                }
            }

            static constexpr size_t kSteps = 6;

            /// The pet's cast of `spell` at `target` as its owner's client orders it, its hit certain; nothing with no
            /// pet.
            void Call(Player& p, Pet* pet, uint32 spell, Unit* target, uint32 k)
            {
                if (!pet)
                {
                    m_rec.Note("no ghoul pet");
                    return;
                }
                DropForced();
                ForceCleanHit(*pet);
                PetCastAsHandler(&p, pet, spell, target ? target : pet, uint8(k + 1));
            }

            size_t m_from = 0;
            uint32 m_claw = 0;
            uint32 m_gnaw = 0;
            uint32 m_leap = 0;
            uint32 m_huddle = 0;
            uint32 m_self = 0;
            uint32 m_known = 0;
            uint32 m_strikes = 0;
        };
    }

    void RegisterDeathKnightGhoulAbilitiesScenarios(Runner& r)
    {
        r.Register(new DeathKnightGhoulAbilities());
    }
}
