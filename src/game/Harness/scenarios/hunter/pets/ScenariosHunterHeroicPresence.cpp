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
#include "combat/HitInheritance.h"

#include <cmath>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterHeroicPresence.cpp
 * @brief The draenei's Heroic Presence (6562, 28878) on a hunter and his pet (3571).
 */

namespace Harness
{
    namespace
    {
        /**
         * S3571 `hunter-heroic-presence`: a level 85 hunter with no hit of his own and a cat. One step: he casts Heroic
         * Presence 6562 on himself as the learnt passive does, is read, loses it, and takes the other rank, 28878.
         *
         * `heroic=<ranged>/<melee>/<spell>,pet=<melee>,other=<ranged>/<melee>/<spell>`, the hit gained in hundredths of
         * a percent. OK `heroic=100/100/100,pet=100,other=100/100/100`; BUG all zero (the effect did nothing).
         */
        class HunterHeroicPresence : public CatScenario
        {
        public:
            HunterHeroicPresence() : CatScenario("hunter-heroic-presence", 3571, "hunterHeroicPresence") {}

        protected:
            uint32 StepCount() const override { return 1; }

            std::vector<SpellPrint> Extras() const override
            {
                return {
// 6562: 49 fields, fnv f0518990
{ 6562, { { "eff0.present", 1 }, { "eff0.Effect", 174 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 174 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 28878: 49 fields, fnv ca3092bc
{ 28878, { { "eff0.present", 1 }, { "eff0.Effect", 174 }, { "eff0.EffectAura", 55 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 174 }, { "eff1.EffectAura", 54 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }

            void Act(uint32 /*k*/, Player& p, Pet& pet) override
            {
                Hit const before = HitOf(p);
                float const petBefore = Combat::OwnerShareOf(pet).melee;
                p.CastSpell(&p, kRank, true);
                Hit const held = HitOf(p);
                float const petHeld = Combat::OwnerShareOf(pet).melee;
                p.Auras().RemoveAurasDueToSpell(kRank);
                Hit const bare = HitOf(p);
                p.CastSpell(&p, kOtherRank, true);
                Hit const other = HitOf(p);
                p.Auras().RemoveAurasDueToSpell(kOtherRank);
                m_line = "heroic=" + Gain(before, held) + ",pet=" + Hundredths(petHeld - petBefore) +
                         ",other=" + Gain(bare, other);
                m_rec.Note("Heroic Presence: " + m_line);
            }

            void Read(uint32 /*k*/, Player& /*p*/, Pet& /*pet*/) override {}

            std::string Verdict() const override
            {
                return Judge(m_line, "heroic=100/100/100,pet=100,other=100/100/100",
                             "the passive gives 1 percent of hit to him and so to his pet");
            }

        private:
            static constexpr uint32 kRank = 6562;
            static constexpr uint32 kOtherRank = 28878;

            struct Hit
            {
                float ranged;
                float melee;
                float spell;
            };

            static Hit HitOf(Player const& p)
            {
                return { p.Combat().m_modRangedHitChance, p.Combat().m_modMeleeHitChance,
                         p.Combat().m_modSpellHitChance };
            }

            static std::string Hundredths(float percent)
            {
                return std::to_string(int64(std::lround(percent * 100.0f)));
            }

            static std::string Gain(Hit const& from, Hit const& to)
            {
                return Hundredths(to.ranged - from.ranged) + "/" + Hundredths(to.melee - from.melee) + "/" +
                       Hundredths(to.spell - from.spell);
            }

            std::string m_line;
        };
    }

    void RegisterHunterHeroicPresenceScenarios(Runner& r)
    {
        r.Register(new HunterHeroicPresence());
    }
}
