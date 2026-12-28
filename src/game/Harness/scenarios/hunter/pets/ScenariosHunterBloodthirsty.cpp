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

#include "Harness/scenarios/hunter/pets/HunterPetProcHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosHunterBloodthirsty.cpp
 * @brief Bloodthirsty off a pet's ability (3053).
 */

namespace Harness
{
    namespace
    {
        /**
         * S3053 `hunter-pet-bloodthirsty`: a wolf with Bloodthirsty's second rank (53187), its proc roll armed to land.
         * It casts Bite (17253) at the Camel: whether it holds the heal (54131). The heal is taken off, the roll armed
         * again and it casts Growl (2649), which deals no damage.
         *
         * `bite=<yes|no>,growl=<yes|no>`. BUG on master `bite=no,growl=no`; OK `bite=yes,growl=no`.
         */
        class HunterPetBloodthirsty : public HunterPetProcScenario
        {
        public:
            HunterPetBloodthirsty()
                : HunterPetProcScenario("hunter-pet-bloodthirsty", 3053, "hunterPetBloodthirsty") {}

        protected:
            std::vector<uint32> PetTalents() const override { return { kBloodthirsty }; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = ProcPrints(FAMILY_WOLF);
                std::vector<SpellPrint> const own =
                {
// 53187: 26 fields, fnv a3c007d4
{ 53187, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.EffectTriggerSpell", 54131 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54131: 26 fields, fnv 58385433
{ 54131, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 20 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
                return prints;
            }

            uint32 StepCount() const override { return 2; }

            void Act(Pet& pet, Creature& camel, uint32 /*k*/) override
            {
                // an instant ability asks for the roll as its cast ends and again at its hit
                ForceProc(pet, kBloodthirsty, true);
                ForceProc(pet, kBloodthirsty, true);
                SetPetFocus(pet, 100);
                pet.m_CreatureSpellCooldowns.clear();
                pet.m_CreatureCategoryCooldowns.clear();
                for (uint32 spell : { kBite, kGrowl })
                {
                    if (SpellEntry const* info = sSpellStore.LookupEntry(spell))
                    {
                        pet.GetCharmInfo()->GetGlobalCooldownMgr().CancelGlobalCooldown(info);
                    }
                }
                m_staged = Strike(pet, camel, kBite, false, false);
                m_line = std::string("bite=") + (pet.Auras().HasAura(kHeal) ? "yes" : "no");
                pet.Auras().RemoveAurasDueToSpell(kHeal);
                DropForcedProcs();
                ForceProc(pet, kBloodthirsty, true);
                ForceProc(pet, kBloodthirsty, true);
                pet.GetCharmInfo()->GetGlobalCooldownMgr().CancelGlobalCooldown(sSpellStore.LookupEntry(kGrowl));
                pet.CastSpell(&camel, kGrowl, false);
                m_line += std::string(",growl=") + (pet.Auras().HasAura(kHeal) ? "yes" : "no");
                pet.Auras().RemoveAurasDueToSpell(kHeal);
                DropForcedProcs();
                m_rec.Note(m_line);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (!m_staged)
                {
                    return m_line + "(BUG: the Bite did not hit)";
                }
                return Judged(m_line, "bite=yes,growl=no", "the pet's damaging abilities set off Bloodthirsty");
            }

        private:
            static constexpr uint32 kBloodthirsty = 53187;
            static constexpr uint32 kHeal = 54131;
            static constexpr uint32 kBite = 17253;
            static constexpr uint32 kGrowl = 2649;

            bool m_staged = false;
            std::string m_line;
        };
    }

    void RegisterHunterBloodthirstyScenarios(Runner& r)
    {
        r.Register(new HunterPetBloodthirsty());
    }
}
