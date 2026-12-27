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

/**
 * @file ScenariosHunterLastArms.cpp
 * @brief A guard over what four hunter and pet spells do, whichever code does it: Feeding Frenzy, the Glyph of
 * Freezing Trap, Last Stand, and one aspect at a time.
 */

#include "Harness/scenarios/hunter/beast_mastery/HunterBeastHelpers.h"

#include <cmath>
#include <string>
#include <vector>

// Scenario block 2830 on.

namespace Harness
{
    namespace
    {
        constexpr uint32 kFeedingFrenzy = 53512;
        constexpr uint32 kFeedingFrenzyBuff = 60097;
        constexpr uint32 kGlyphOfFreezingTrap = 56845;
        constexpr uint32 kFreezingTrap = 3355;
        constexpr uint32 kFrozenWake = 61394;
        constexpr uint32 kLastStand = 53478;
        constexpr uint32 kLastStandHealth = 53479;
        constexpr uint32 kSerpentSting = 1978;
        constexpr uint32 kAspectOfTheFox = 82661;
        constexpr uint32 kAspectOfTheHawk = 13165;

        /**
         * S2846 `hunter-last-arms`: a Beast Mastery hunter and a wolf with Feeding Frenzy rank 2, before a Camel.
         * The wolf attacks the Camel at 20% health (`feed`: the amount of 60097); with the Glyph of Freezing Trap,
         * Freezing Trap is taken off the Camel (`wake`: the amount of 61394 on it); the wolf casts Last Stand
         * (`stand`: 53479 over its maximum health before, percent); he puts Serpent Sting on the Camel, then Aspect of
         * the Fox and Aspect of the Hawk on himself (`aspects`: how many he holds).
         * A guard, the same before and after: `feed=16,wake=-70,stand=30,aspects=1`.
         */
        class HunterLastArms : public BeastScenario
        {
        public:
            HunterLastArms() : BeastScenario("hunter-last-arms", 2846, "hunterLastArms") {}

        protected:
            std::vector<uint32> BeastTalents() const override { return std::vector<uint32>(); }
            std::vector<uint32> PetTalents() const override { return { kFeedingFrenzy }; }

            std::vector<SpellPrint> Prints() const override
            {
                return BeastPrints(FAMILY_WOLF, {
// 1978: 49 fields, fnv 44fb29fb
{ 1978, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 271 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.EffectSpellClassMask.Flags", -8610318433772209657 }, { "eff1.EffectSpellClassMask.Flags2", 4440577 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 13165: 49 fields, fnv 01b55312
{ 13165, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 124 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 9 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 3355: 49 fields, fnv e7e5fe0d
{ 3355, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 308 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", -8610300841585804659 }, { "eff1.EffectSpellClassMask.Flags2", 4378441 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 56845: 26 fields, fnv d861d025
{ 56845, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 131072 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 61394: 26 fields, fnv 19564556
{ 61394, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53478: 26 fields, fnv 1b2f1172
{ 53478, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53479: 26 fields, fnv bf1320f0
{ 53479, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 34 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53512: 26 fields, fnv 2862243f
{ 53512, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 16 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7295 }, { "eff0.EffectSpellClassMask.Flags", 562975723226114 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 60097: 26 fields, fnv 246e330d
{ 60097, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 16 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7295 }, { "eff0.EffectSpellClassMask.Flags", 562975723226114 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            uint32 StepCount() const override { return 5; }

            /// Three seconds a step, read at its end: a tick of Feeding Frenzy comes every two.
            std::vector<Step> Steps() const override { return std::vector<Step>(StepCount(), WaitRead(3000, 2700)); }

            void Act(Pet& pet, Creature& camel, uint32 k) override
            {
                Player* him = StagedPlayer();
                if (!him)
                {
                    return;
                }
                if (k == 1)
                {
                    camel.SetHealth(camel.GetMaxHealth() / 5);
                    SetVictim(pet, &camel);
                    // in combat it regains no health
                    camel.Combat().SetInCombatWith(&pet);
                    pet.Combat().SetInCombatWith(&camel);
                    return;
                }
                SetVictim(pet, NULL);
                camel.SetHealth(camel.GetMaxHealth());
                if (k == 2)
                {
                    him->CastSpell(him, kGlyphOfFreezingTrap, true);
                    Force(*him, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    him->CastSpell(&camel, kFreezingTrap, true);
                    DropForced();
                    m_frozen = camel.Auras().HasAura(kFreezingTrap);
                    camel.Auras().RemoveAurasDueToSpell(kFreezingTrap);
                    m_wake = PercentOf(camel, kFrozenWake);
                    camel.Auras().RemoveAurasDueToSpell(kFrozenWake);
                    return;
                }
                if (k == 3)
                {
                    uint32 const before = pet.GetMaxHealth();
                    pet.CastSpell(&pet, kLastStand, true);
                    int32 const added = PercentOf(pet, kLastStandHealth);
                    m_stand = before ? int32(std::lround(added * 100.0 / before)) : -1;
                    return;
                }
                Force(*him, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                him->CastSpell(&camel, kSerpentSting, true);
                him->CastSpell(him, kAspectOfTheFox, true);
                him->CastSpell(him, kAspectOfTheHawk, true);
                m_aspects = int32(him->Auras().HasAura(kAspectOfTheFox)) +
                            int32(him->Auras().HasAura(kAspectOfTheHawk));
            }

            void Read(Pet& pet, Creature& camel, uint32 k) override
            {
                if (k == 1)
                {
                    m_feed = PercentOf(pet, kFeedingFrenzyBuff);
                }
                if (k == 4)
                {
                    DropForced();
                    m_stung = camel.Auras().HasAura(kSerpentSting);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (!m_frozen || !m_stung)
                {
                    return "INVALID(frozen " + std::to_string(int32(m_frozen)) + ", stung " +
                           std::to_string(int32(m_stung)) + ")";
                }
                return Judged("feed=" + std::to_string(m_feed) + ",wake=" + std::to_string(m_wake) +
                              ",stand=" + std::to_string(m_stand) + ",aspects=" + std::to_string(m_aspects),
                              "feed=16,wake=-70,stand=30,aspects=1",
                              "Feeding Frenzy, the trap glyph's slow, Last Stand's health and one aspect at a time");
            }

        private:
            bool m_frozen = false;
            bool m_stung = false;
            int32 m_feed = 0;
            int32 m_wake = 0;
            int32 m_stand = -1;
            int32 m_aspects = -1;
        };
    }

    void RegisterHunterLastArmsScenarios(Runner& r)
    {
        r.Register(new HunterLastArms());
    }
}
