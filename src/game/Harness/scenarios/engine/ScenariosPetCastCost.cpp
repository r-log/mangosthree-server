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
#include "ai/CreatureAI.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPetCastCost.cpp
 * @brief The scenario of what a pet's AI reckons a spell costs (3202): the owner's cost modifiers count.
 */

namespace Harness
{
    namespace
    {
        /**
         * S3202 `engine-pet-cast-cost`: a level 85 hunter with a cat three yards from a Camel 25 yards ahead of him, the
         * cat's focus at 0. Nothing is cast: the creature AI's check of a Claw (16827, 25 focus) is asked once as it is,
         * and once with Sic 'Em!'s buff (89388: -100% to the focus cost of the pet's Basic Attack) put on the hunter.
         *
         * `petCost`: `plain=<the answer>,buffed=<the answer>`, each the CanCastResult's number (0 ok, 5 no power). OK at
         * a plain answer of no power and a buffed answer that is not. A check that leaves the owner's cost modifiers out
         * answers no power both times (BUG).
         */
        class EnginePetCastCost : public StagedHunterPetScenario
        {
        public:
            EnginePetCastCost() : StagedHunterPetScenario("engine-pet-cast-cost", 3202, "petCost") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return std::vector<std::pair<uint32, uint32> >();
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kEndMs) };
            }

            float TargetDistance() const override { return 25.0f; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints({
// 16827: 26 fields, fnv 3284c579
{ 16827, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89388: 26 fields, fnv cc34783a
{ 89388, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 524288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
                AppendPetPrints(prints, FAMILY_CAT);
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    ++m_done;
                    if (k + 1 == kSteps)
                    {
                        EndPet(*p);
                    }
                    return;
                }
                if (k != 0)
                {
                    return;
                }
                PetPlan plan;
                plan.x = 22.0f;
                Pet* pet = BuildHunterPet(*p, plan);
                SpellEntry const* claw = sSpellStore.LookupEntry(kClaw);
                if (!pet || !claw)
                {
                    return;
                }
                SetPetFocus(*pet, 0);
                CreatureAI ai(pet);
                m_plain = int32(ai.CanCastSpell(camel, claw, false));
                PutReadyAura(p, kBuff, 10000);
                m_buffed = int32(ai.CanCastSpell(camel, claw, false));
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_done != kSteps || m_plain < 0)
                {
                    return "BUG(a step did not run, or there was no pet)";
                }
                std::string const value = "plain=" + std::to_string(m_plain) + ",buffed=" + std::to_string(m_buffed);
                bool const ok = m_plain == CAST_FAIL_POWER && m_buffed != CAST_FAIL_POWER;
                return value + (ok ? "(OK: " : "(BUG: ") + "the owner's cost modifiers count in the pet AI's check)";
            }

        private:
            static constexpr uint32 kClaw = 16827;
            static constexpr uint32 kBuff = 89388;
            static constexpr uint32 kSteps = 2;
            static constexpr uint32 kActMs = 300;
            static constexpr uint32 kEndMs = 500;

            uint32 m_done = 0;
            int32 m_plain = -1;
            int32 m_buffed = -1;
        };
    }

    void RegisterPetCastCostScenarios(Runner& r)
    {
        r.Register(new EnginePetCastCost());
    }
}
