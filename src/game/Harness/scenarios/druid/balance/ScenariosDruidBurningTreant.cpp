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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"
#include "entities/creature/Pet.h"

#include <algorithm>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidBurningTreant.cpp
 * @brief The Burning Treant of tier 12, two pieces: when it is called and what it does (2452).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2452 `druid-burning-treant`: a druid with 99019, its chance forced. He casts Wrath at the Camel, a second at
         * once, and a Starfire 46 s after the first.
         *
         * `called=<a>/<b>/<c>,seeds=<n>,flat=<yes|no>,melee=<n>`: the new treants after each cast, the Fireseeds the
         * first one dealt in its 15 s, whether the least and the most of them lie inside 5192 to 6035 (critical strikes
         * forced not to land), and its white swings. OK at `called=1/0/1,seeds=7,flat=yes,melee=0`: once in 45 s, a 2 s
         * cast, so seven inside 15 s. BUG where the proc asks for a class mask neither nuke has:
         * `called=0/0/0,seeds=0,flat=no,melee=0`.
         */
        class DruidBurningTreant : public DruidProofScenario
        {
        public:
            DruidBurningTreant() : DruidProofScenario("druid-burning-treant", 2452, "druidBurningTreant") {}

        protected:
            static constexpr uint32 kWrath = 5176;
            static constexpr uint32 kStarfire = 2912;
            static constexpr uint32 kBonus = 99019;
            static constexpr uint32 kFireseed = 99026;
            static constexpr uint32 kEntry = 53432;
            static constexpr uint32 kCamelHealth = 50000000;

            std::vector<uint32> KitSpells() const override { return { kWrath, kStarfire, kBonus }; }

            bool TakesDamage() const override { return true; }      // he fights a creature

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 99019: 26 fields, fnv 1c2de179
{ 99019, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.EffectTriggerSpell", 99035 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99035: 26 fields, fnv 5b1ebd98
{ 99035, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectAmplitude", 1203982208 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 53432 }, { "eff0.EffectMiscValue_1", 2909 }, { "eff0.EffectRadiusIndex_0", 15 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99026: 49 fields, fnv 4cfd9202
{ 99026, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 5191 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 844 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5176: 49 fields, fnv 271acc0b
{ 5176, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1063323173 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 13 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 2912: 49 fields, fnv 509d745a
{ 2912, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067290984 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(3500, 3200), WaitRead(3500, 3200), WaitRead(43000, 13000), WaitRead(5000, 4500) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                if (!atRead)
                {
                    if (k == 0)
                    {
                        camel->SetMaxHealth(kCamelHealth);
                        camel->SetHealth(kCamelHealth);
                        m_from = m_rec.Packets().size();
                    }
                    if (k != 2)
                    {
                        DropForced();
                        DropForcedProcs();
                        ForceProcs(*p, kBonus, true);
                        Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                        uint32 const spell = k == 3 ? kStarfire : kWrath;
                        ReadyAgain(*p, spell);
                        p->CastSpell(camel, spell, false);
                        for (Pet* treant : Treants(*p))
                        {
                            ForceSeeds(*treant);
                        }
                    }
                    return;
                }
                if (k == 2)
                {
                    ReadSeeds();
                    return;
                }
                uint32 called = 0;
                for (Pet* treant : Treants(*p))
                {
                    uint64 const guid = treant->GetObjectGuid().GetRawValue();
                    if (std::find(m_seen.begin(), m_seen.end(), guid) != m_seen.end())
                    {
                        continue;
                    }
                    m_seen.push_back(guid);
                    ++called;
                    if (k == 0)
                    {
                        ForceSeeds(*treant);
                    }
                }
                m_called[k == 3 ? 2 : k] = called;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 4))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "called=" + std::to_string(m_called[0]) + "/" + std::to_string(m_called[1]) +
                                          "/" + std::to_string(m_called[2]) + ",seeds=" + std::to_string(m_seeds) +
                                          ",flat=" + Word(m_flat) + ",melee=" + std::to_string(m_melee);
                bool const ok = value == "called=1/0/1,seeds=7,flat=yes,melee=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "called once in 45 s, it throws Fireseeds with no spell power and never swings)";
            }

        private:
            /// Its next ten Fireseeds hit and are no critical strikes.
            static void ForceSeeds(Pet const& treant)
            {
                for (uint32 n = 0; n < 10; ++n)
                {
                    Force(treant, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(treant, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
            }

            static std::vector<Pet*> Treants(Player& p)
            {
                std::vector<Pet*> found;
                p.CallForAllControlledUnits([&found](Unit* unit)
                {
                    Pet* pet = unit->GetEntry() == kEntry ? unit->GetMap()->GetPet(unit->GetObjectGuid()) : NULL;
                    if (pet)
                    {
                        found.push_back(pet);
                    }
                }, CONTROLLED_PET | CONTROLLED_GUARDIANS);
                return found;
            }

            /// The attacker of an SMSG_ATTACKERSTATEUPDATE: the packed guid after the hit info word (a mask of the
            /// bytes present, then those bytes); 0 when it is cut short.
            static uint64 AttackerOf(std::vector<uint8> const& payload)
            {
                size_t pos = 4;
                if (pos >= payload.size())
                {
                    return 0;
                }
                uint8 const mask = payload[pos++];
                uint64 guid = 0;
                for (uint32 byte = 0; byte < 8; ++byte)
                {
                    if ((mask & (1 << byte)) && pos < payload.size())
                    {
                        guid |= uint64(payload[pos++]) << (8 * byte);
                    }
                }
                return guid;
            }

            /// The first treant's Fireseeds and white swings since the first cast.
            void ReadSeeds()
            {
                if (m_seen.empty())
                {
                    return;
                }
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                bool inside = true;
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    std::vector<uint8> const& payload = packets[i].payload;
                    if (payload.empty())
                    {
                        continue;
                    }
                    Trace::SpellDamageLog hit;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG &&
                        Trace::ReadSpellDamageLog(&payload[0], payload.size(), hit) && hit.attacker == m_seen.front() &&
                        hit.spell == kFireseed)
                    {
                        ++m_seeds;
                        uint32 const amount = hit.damage + hit.absorb + hit.resist;
                        inside = inside && amount >= 5192 && amount <= 6035;
                        m_rec.Note("Fireseed for " + std::to_string(amount));
                    }
                    if (packets[i].opcode == SMSG_ATTACKERSTATEUPDATE && AttackerOf(payload) == m_seen.front())
                    {
                        ++m_melee;
                    }
                }
                m_flat = m_seeds > 0 && inside;
            }

            size_t m_from = 0;
            std::vector<uint64> m_seen;             ///< the treants called, by guid
            uint32 m_called[3] = { 0, 0, 0 };
            uint32 m_seeds = 0;
            uint32 m_melee = 0;
            bool m_flat = false;
        };
    }

    void RegisterDruidBurningTreantScenarios(Runner& r)
    {
        r.Register(new DruidBurningTreant());
    }
}
