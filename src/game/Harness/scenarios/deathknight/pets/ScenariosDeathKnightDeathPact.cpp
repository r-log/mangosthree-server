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

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightDeathPact.cpp
 * @brief Death Pact (2282): with no ghoul, with a ghoul and nothing selected, with a ghoul and a Camel selected.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2282 `deathknight-death-pact`: a level 85 death knight of 100000 maximum health, a Camel ahead. Each step sets
         * his health to 40000 and his runic power full and casts Death Pact: with no ghoul; with the guardian ghoul
         * (46585 by call) and nothing selected; with another and the Camel selected.
         *
         * `none=<refused or Death Pact's heal, as its heal log says it>,free=...,enemy=...`. OK at `none=refused,free=25000,enemy=25000` with the
         * ghoul dead each time; a survivor is written `-alive`.
         */
        class DeathKnightDeathPact : public DeathKnightPetScenario
        {
        public:
            DeathKnightDeathPact() : DeathKnightPetScenario("deathknight-death-pact", 2282, "deathknightDeathPact") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kDeathPact }; }

            std::vector<Step> Steps() const override { return { Wait(1500), Wait(1500), Wait(1500) }; }

            bool Heals() const override { return true; }

            void AfterStage(Player& p) override
            {
                m_rec.Note("maximum health " + U(StageMaxHealth(p, 100000)));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !Mark(st, k, atRead) || k >= kSteps)
                {
                    return;
                }
                if (atRead)
                {
                    if (k + 1 == kSteps)
                    {
                        EndGhouls(*p);
                    }
                    return;
                }
                Pet* ghoul = NULL;
                if (k)
                {
                    ReadyAgain(*p, kGuardianSummon);
                    p->CastSpell(p, kGuardianSummon, true);
                    ghoul = Guardian(*p);
                }
                p->SetSelectionGuid(k == 2 && camel ? camel->GetObjectGuid() : ObjectGuid());
                p->SetHealth(40000);
                SetRunicPower(*p, 1000);
                ReadyAgain(*p, kDeathPact);
                size_t const from = m_rec.Packets().size();
                CastAsHandler(p, kDeathPact, p, uint8(k + 1));
                uint32 const gained = HealSince(from);
                m_result[k] = gained ? std::to_string(gained) : "refused";
                if (gained && ghoul && ghoul->IsAlive())
                {
                    m_result[k] += "-alive";
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "none=" + m_result[0] + ",free=" + m_result[1] + ",enemy=" + m_result[2];
                bool const ok = m_result[0] == "refused" && m_result[1] == "25000" && m_result[2] == "25000";
                std::string const detail = "Death Pact takes his own ghoul whatever he has selected, and heals a quarter "
                                           "of his maximum health";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr size_t kSteps = 3;

            /// The heal of Death Pact's first heal log since `from`, health regenerated between the steps being none of
            /// it; 0 for no log.
            uint32 HealSince(size_t from) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = from; i < packets.size(); ++i)
                {
                    std::string fields;
                    if (packets[i].opcode != SMSG_SPELLHEALLOG || packets[i].payload.empty() ||
                        !Trace::DecodeSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), m_rec.Roles(),
                                                   fields) ||
                        fields.find(" spell=" + std::to_string(kDeathPact) + " ") == std::string::npos)
                    {
                        continue;
                    }
                    size_t const at = fields.find(" heal=");
                    return at == std::string::npos ? 0 : uint32(std::stoul(fields.substr(at + 6)));
                }
                return 0;
            }

            std::string m_result[kSteps];
        };
    }

    void RegisterDeathKnightDeathPactScenarios(Runner& r)
    {
        r.Register(new DeathKnightDeathPact());
    }
}
