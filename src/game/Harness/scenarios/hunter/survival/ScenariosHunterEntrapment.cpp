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

#include "Harness/scenarios/hunter/survival/HunterSurvivalPrints.h"

#include <cmath>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterEntrapment.cpp
 * @brief The scenario of Entrapment's roots (2783).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2783 `hunter-entrapment` (Entrapment 2/2): two Camels stand where a trap is laid and a third walks in 3 s
         * later; an Ice Trap, then a Snake Trap, then an Explosive Trap.
         *
         * `ice=<ms of each Camel's root>,snake=..,late=<the third rooted after the Ice Trap>/<after the Snake Trap>,
         * explosive=<Camels rooted>`. OK `ice=4000/4000,snake=4000/4000,late=0/0,explosive=0`.
         */
        class HunterEntrapmentScenario : public HunterProofScenario
        {
        public:
            HunterEntrapmentScenario() : HunterProofScenario("hunter-entrapment", 2783, "hunterEntrapment") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kSurvival, { kEntrapment });
            }

            std::vector<SpellPrint> Prints() const override { return HunterEntrapmentPrints(); }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, WaitRead(3000, 1800)); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (k == 0 && !atRead)
                {
                    m_second = Spawn(*p, *camel, kTrapYards, 2.0f);
                    m_third = Spawn(*p, *camel, kFarYards, 0.0f);
                }
                Creature* second = p->GetMap()->GetCreature(m_second);
                Creature* third = p->GetMap()->GetCreature(m_third);
                if (!second || !third)
                {
                    return;
                }
                Fill(*camel);
                Fill(*second);
                Fill(*third);
                if (k == kIce || k == kSnake || k == kExplosive)
                {
                    if (!atRead)
                    {
                        Clear(*camel);
                        Clear(*second);
                        Clear(*third);
                        Move(*p, *third, kFarYards, 0.0f);
                        PlaceTarget(*p, *camel, kTrapYards);
                        Move(*p, *second, kTrapYards, 2.0f);
                        uint32 const trap = k == kIce ? kIceTrap : k == kSnake ? kSnakeTrap : kExplosiveTrap;
                        ReadyCast(*p, trap);
                        ArmMagicShot(*p, Combat::ForcedOutcome::Hit);
                        p->CastSpell(p, trap, false);
                        return;
                    }
                    if (k == kExplosive)
                    {
                        m_explosive = std::to_string(int(camel->Auras().HasAura(kRoot)) +
                                                     int(second->Auras().HasAura(kRoot)) +
                                                     int(third->Auras().HasAura(kRoot)));
                        return;
                    }
                    (k == kIce ? m_ice : m_snake) =
                        std::to_string(Length(*camel)) + "/" + std::to_string(Length(*second));
                }
                else
                {
                    if (!atRead)
                    {
                        Move(*p, *third, kTrapYards, -2.0f);
                        return;
                    }
                    m_late[k == kIceLate ? 0 : 1] = third->Auras().HasAura(kRoot) ? "1" : "0";
                    if (k == kSnakeLate)
                    {
                        Despawn(*p);
                    }
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "ice=" + m_ice + ",snake=" + m_snake + ",late=" + m_late[0] + "/" +
                                          m_late[1] + ",explosive=" + m_explosive;
                bool const ok = value == "ice=4000/4000,snake=4000/4000,late=0/0,explosive=0";
                std::string const detail = "an Ice or Snake Trap going off roots those in the area once";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kEntrapment = 19387;
            static constexpr uint32 kRoot = 64803;
            static constexpr uint32 kIceTrap = 13809;
            static constexpr uint32 kSnakeTrap = 34600;
            static constexpr uint32 kExplosiveTrap = 13813;
            static constexpr uint32 kViper = 19921;
            static constexpr uint32 kVenomousSnake = 19833;
            static constexpr uint32 kHealth = 50000000;
            static constexpr float kTrapYards = 4.0f;
            static constexpr float kFarYards = 40.0f;

            static constexpr uint32 kIce = 0;
            static constexpr uint32 kIceLate = 1;
            static constexpr uint32 kSnake = 2;
            static constexpr uint32 kSnakeLate = 3;
            static constexpr uint32 kExplosive = 4;
            static constexpr size_t kSteps = kExplosive + 1;

            static void Fill(Creature& camel)
            {
                camel.SetMaxHealth(kHealth);
                camel.SetHealth(kHealth);
            }

            static void Clear(Unit& unit)
            {
                unit.Auras().RemoveAurasDueToSpell(kRoot);
                unit.Auras().ClearDiminishings();
            }

            /// `camel` moved `yards` ahead of him and `side` yards to the side.
            void Move(Player const& p, Creature& camel, float yards, float side)
            {
                float const facing = p.Where().Facing();
                float const x = p.Where().X() + yards * std::cos(facing) - side * std::sin(facing);
                float const y = p.Where().Y() + yards * std::sin(facing) + side * std::cos(facing);
                camel.NearTeleportTo(x, y, Ground(x, y, p.Where().Z()), facing + 3.14159265f);
            }

            ObjectGuid Spawn(Player const& p, Creature const& camel, float yards, float side)
            {
                float const x = p.Where().X() + yards;
                float const y = p.Where().Y() + side;
                Creature* const spawned =
                    SpawnTarget(camel.GetEntry(), 85, x, y, Ground(x, y, p.Where().Z()), 3.14159f);
                return spawned ? spawned->GetObjectGuid() : ObjectGuid();
            }

            /// The whole duration of the root on `unit`; 0 for none.
            static int64 Length(Unit const& unit)
            {
                SpellAuraHolder const* holder = unit.Auras().GetSpellAuraHolder(kRoot);
                return holder ? int64(holder->GetAuraMaxDuration()) : 0;
            }

            /// The snakes of his Snake Trap taken away.
            static void Despawn(Player& p)
            {
                std::vector<Creature*> snakes;
                Map* const map = p.GetMap();
                p.CallForAllControlledUnits([&snakes, map](Unit* unit)
                {
                    if (unit->GetEntry() == kViper || unit->GetEntry() == kVenomousSnake)
                    {
                        if (Creature* snake = map->GetCreature(unit->GetObjectGuid()))
                        {
                            snakes.push_back(snake);
                        }
                    }
                }, CONTROLLED_GUARDIANS | CONTROLLED_MINIPET);
                for (Creature* snake : snakes)
                {
                    snake->ForcedDespawn();
                }
            }

            ObjectGuid m_second;
            ObjectGuid m_third;
            std::string m_ice = "none";
            std::string m_snake = "none";
            std::string m_late[2] = { "-", "-" };
            std::string m_explosive = "none";
        };
    }

    void RegisterHunterEntrapmentScenarios(Runner& r)
    {
        r.Register(new HunterEntrapmentScenario());
    }
}
