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

#include "Harness/scenarios/hunter/beast_mastery/HunterBeastHelpers.h"
#include "spells/auras/SpellAuras.h"

#include <string>
#include <vector>

/**
 * @file ScenariosHunterImprovedMendPet.cpp
 * @brief The scenario of Improved Mend Pet (2844).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kImprovedMendPet = 19573;
        constexpr uint32 kMendPet = 136;
        constexpr uint32 kShadowWordPain = 589;             ///< the magic effect on the pet

        /**
         * S2844 `hunter-improved-mend-pet`: a Beast Mastery hunter with Improved Mend Pet rank 2 (19573) and a wolf.
         * Twenty times Mend Pet of his and the Camel's Shadow Word: Pain are put on the wolf and Mend Pet is aged by
         * one tick; then twenty times without the talent. "some" when a tick took the Pain off. At the talent's 50%
         * none of twenty happens once in a million. `with=<some|none>,without=<some|none>`.
         * BUG `with=none,without=none`; OK `with=some,without=none`.
         */
        class HunterImprovedMendPet : public BeastScenario
        {
        public:
            HunterImprovedMendPet() : BeastScenario("hunter-improved-mend-pet", 2844, "hunterImprovedMendPet") {}

        protected:
            bool Heals() const override { return true; }            // Mend Pet's ticks

            std::vector<uint32> BeastTalents() const override { return { kImprovedMendPet }; }

            std::vector<SpellPrint> Prints() const override
            {
                return BeastPrints(FAMILY_WOLF, {
// 589: 26 fields, fnv cb49aeac
{ 589, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1042603311 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            uint32 StepCount() const override { return 2; }

            void Act(Pet& pet, Creature& camel, uint32 /*k*/) override
            {
                Player* him = StagedPlayer();
                if (!him)
                {
                    return;
                }
                std::string const with = Cleansed(*him, pet, camel);
                him->Auras().RemoveAurasDueToSpell(kImprovedMendPet);
                m_value = "with=" + with + ",without=" + Cleansed(*him, pet, camel);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                return Judged(m_value, "with=some,without=none",
                              "each tick of Mend Pet may take a magic effect off his pet");
            }

        private:
            static constexpr uint32 kTicks = 20;

            /// "some" or "none" of kTicks ticks of Mend Pet took the Pain off; "unstaged" when an aura did not stand.
            static std::string Cleansed(Player& him, Pet& pet, Creature& camel)
            {
                uint32 taken = 0;
                for (uint32 n = 0; n < kTicks; ++n)
                {
                    pet.Auras().RemoveAurasDueToSpell(kMendPet);
                    pet.Auras().RemoveAurasDueToSpell(kShadowWordPain);
                    PutAura(&pet, kMendPet, &him);
                    PutAura(&pet, kShadowWordPain, &camel);
                    SpellAuraHolder* mend = pet.Auras().GetSpellAuraHolder(kMendPet);
                    if (!mend || !pet.Auras().HasAura(kShadowWordPain))
                    {
                        return "unstaged";
                    }
                    mend->UpdateHolder(2000);
                    taken += pet.Auras().HasAura(kShadowWordPain) ? 0u : 1u;
                }
                pet.Auras().RemoveAurasDueToSpell(kMendPet);
                pet.Auras().RemoveAurasDueToSpell(kShadowWordPain);
                return taken ? "some" : "none";
            }

            std::string m_value;
        };
    }

    void RegisterHunterImprovedMendPetScenarios(Runner& r)
    {
        r.Register(new HunterImprovedMendPet());
    }
}
