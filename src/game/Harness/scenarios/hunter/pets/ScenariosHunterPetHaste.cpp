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

#include "Harness/scenarios/hunter/pets/HunterPetScalingHelpers.h"
#include "spells/auras/SpellAuras.h"

#include <cmath>
#include <cstdio>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterPetHaste.cpp
 * @brief The haste a hunter's pet takes of its owner: its cast haste and swing, and an aura both hold. Orders 2655 and
 * 2656.
 */

namespace Harness
{
    namespace
    {

        /// `swing` (UNIT_FIELD_BASEATTACKTIME, ms) to the nearest millisecond.
        inline int64 Milliseconds(float swing) { return int64(std::floor(swing + 0.5f)); }

        /**
         * S2655 `hunter-pet-haste`: the owner's cast haste held at 0.8; then Serpent Swiftness's second rank (61683,
         * 10%) on the pet.
         *
         * `cast=<pet cast haste>,swing=<ms>,swift=<ms with 61683>`. OK at `cast=0.80,swing=1600,swift=1455`; the old
         * code at `cast=1.00,swing=2000,swift=1818`.
         */
        class HunterPetHaste : public CatScenario
        {
        public:
            HunterPetHaste() : CatScenario("hunter-pet-haste", 2655, "hunterPetHaste") {}

        protected:
            uint32 StepCount() const override { return 2; }

            std::vector<SpellPrint> Extras() const override
            {
                return {
// 61683: 26 fields, fnv 2e448aad
{ 61683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 342 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void Act(uint32 k, Player& p, Pet& pet) override
            {
                if (k == 1)
                {
                    pet.learnSpell(kSerpentSwiftness);
                }
                HoldOwner(p, 100000, 0.8f);
            }

            void Read(uint32 k, Player& /*p*/, Pet& pet) override
            {
                PetRead const read = ReadPet(pet);
                m_cast[k] = read.castHaste;
                m_swing[k] = Milliseconds(read.swing);
                m_rec.Note("pet cast haste " + std::to_string(m_cast[k]) + ", swing " + std::to_string(m_swing[k]));
            }

            std::string Verdict() const override
            {
                char cast[16];
                std::snprintf(cast, sizeof(cast), "%.2f", m_cast[0]);
                std::string const line = std::string("cast=") + cast + ",swing=" + std::to_string(m_swing[0]) +
                                         ",swift=" + std::to_string(m_swing[1]);
                return Judge(line, "cast=0.80,swing=1600,swift=1455",
                             "the pet casts and swings at its owner's haste, its own percents on top");
            }

        private:
            static constexpr uint32 kSerpentSwiftness = 61683;

            float m_cast[2] = {};
            int64 m_swing[2] = {};
        };

        /**
         * S2656 `hunter-pet-shared-haste`: Heroism (32182, 30%) put on the owner and on the pet; the pet's swing.
         *
         * `swing=<ms>`. A guard, OK on both trees at `swing=1538`: 2000 ms by one Heroism, not two.
         */
        class HunterPetSharedHaste : public CatScenario
        {
        public:
            HunterPetSharedHaste() : CatScenario("hunter-pet-shared-haste", 2656, "hunterPetSharedHaste") {}

        protected:
            uint32 StepCount() const override { return 1; }

            std::vector<SpellPrint> Extras() const override
            {
                return {
// 32182: 72 fields, fnv 9585b365
{ 32182, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 192 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 61 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 65 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRadiusIndex_0", 12 }, { "eff2.ImplicitTarget_0", 56 }, { "eff2.EffectIndex", 2 } } },
                };
            }

            void Act(uint32 /*k*/, Player& p, Pet& pet) override
            {
                PutAura(&p, kHeroism);
                PutAura(&pet, kHeroism);
            }

            void Read(uint32 /*k*/, Player& p, Pet& pet) override
            {
                m_swing = Milliseconds(ReadPet(pet).swing);
                m_rec.Note("owner cast haste " + std::to_string(p.GetFloatValue(UNIT_MOD_CAST_HASTE)) +
                           ", pet swing " + std::to_string(m_swing));
            }

            std::string Verdict() const override
            {
                return Judge("swing=" + std::to_string(m_swing), "swing=1538",
                             "a haste aura on both speeds the pet's swing once");
            }

        private:
            static constexpr uint32 kHeroism = 32182;

            int64 m_swing = 0;
        };
    }

    void RegisterHunterPetHasteScenarios(Runner& r)
    {
        r.Register(new HunterPetHaste());
        r.Register(new HunterPetSharedHaste());
    }
}
