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

#ifndef MANGOS_HARNESS_SCENARIOS_HUNTER_PETS_HUNTERPETPROCHELPERS_H
#define MANGOS_HARNESS_SCENARIOS_HUNTER_PETS_HUNTERPETPROCHELPERS_H

#include "Harness/StagedHunterPet.h"
#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"

#include <string>
#include <vector>

/**
 * @file HunterPetProcHelpers.h
 * @brief HunterPetProcScenario, the base of the pet-proc scenarios and of the Beast Mastery ones.
 */

namespace Harness
{
    /**
     * What the pet-proc and Beast Mastery scenarios share: step 0 builds a level 85 pet of PetFamily() with
     * PetTalents(), 4 yd in front of the hunter and 4 yd from the Camel; every later step casts or sets something
     * (Act) and may read it at once or 300 ms later (Read); the last step ends the pet. No scenario here lets the
     * pet's own AI run.
     */
    class HunterPetProcScenario : public StagedHunterPetScenario
    {
    public:
        HunterPetProcScenario(char const* name, int order, char const* ownCategory)
            : StagedHunterPetScenario(name, order, ownCategory) {}

    protected:
        static constexpr uint32 kStepMs = 1500;

        /// The spells these scenarios print besides every hunter's and the pet's family's.
        static std::vector<SpellPrint> ProcPrints(uint32 family)
        {
            std::vector<SpellPrint> prints = HunterPrints({
// 19577: 49 fields, fnv 8a0752c3
{ 19577, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 24394 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 1 }, { "eff1.Effect", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 5 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 24394: 49 fields, fnv e1c3579f
{ 24394, { { "eff0.present", 1 }, { "eff0.Effect", 63 }, { "eff0.EffectBasePoints", 580 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1101529088 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 87325: 49 fields, fnv 295b7372
{ 87325, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 167 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.EffectSpellClassMask.Flags", 4294975488 }, { "eff0.EffectSpellClassMask.Flags2", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 166 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 76657: 49 fields, fnv 5ea6cafd
{ 76657, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBonusCoefficient", 1070973583 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 167 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 35029: 26 fields, fnv 1ed2afcf
{ 35029, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19623: 49 fields, fnv cf0df6ea
{ 19623, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 2147483648 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 18 }, { "eff1.EffectSpellClassMask.Flags", 2147483648 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 52858: 26 fields, fnv 7a4f4b19
{ 52858, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 70893 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 70893: 26 fields, fnv ebff86a0
{ 70893, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 20 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53508: 26 fields, fnv 3284c579
{ 53508, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53401: 26 fields, fnv 6ea00de2
{ 53401, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 53403 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53403: 26 fields, fnv 3d438869
{ 53403, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 166 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53515: 49 fields, fnv 7780481d
{ 53515, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 72 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.EffectSpellClassMask.Flags", 721555055319799 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 57 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53516: 26 fields, fnv f5beb70e
{ 53516, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 53515 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 52234: 49 fields, fnv 7ff9e0df
{ 52234, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 197 }, { "eff1.EffectBasePoints", -30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            AppendPetPrints(prints, family);
            return prints;
        }

        virtual uint32 StepCount() const = 0;
        virtual uint32 PetFamily() const { return FAMILY_WOLF; }
        virtual std::vector<uint32> PetTalents() const { return std::vector<uint32>(); }
        virtual void Act(Pet& /*pet*/, Creature& /*camel*/, uint32 /*k*/) {}
        virtual void Read(Pet& /*pet*/, Creature& /*camel*/, uint32 /*k*/) {}

        float TargetDistance() const override { return 8.0f; }

        std::vector<Step> Steps() const override { return std::vector<Step>(StepCount(), Wait(kStepMs)); }

        void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* camel) override
        {
            if (k >= StepCount() || !p || !camel)
            {
                return;
            }
            if (k == 0)
            {
                if (!atRead)
                {
                    PetPlan plan;
                    plan.family = PetFamily();
                    plan.talents = PetTalents();
                    BuildHunterPet(*p, plan);
                }
                return;
            }
            Pet* pet = PetOf(*p);
            if (!pet)
            {
                return;
            }
            if (!atRead)
            {
                Act(*pet, *camel, k);
                return;
            }
            Read(*pet, *camel, k);
            if (k + 1 == StepCount())
            {
                EndPet(*p);
            }
        }

        /// The pet's next special attack armed to hit, with no block, and to crit when `crit`.
        static void ArmPet(Pet& pet, bool crit)
        {
            DropForced();
            Force(pet, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
            Force(pet, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
            Force(pet, Combat::ForcedRoll::SpecialCrit,
                  crit ? Combat::ForcedOutcome::Crit : Combat::ForcedOutcome::Hit);
        }

        /// `spell` cast by the pet at the Camel; whether the Camel's health fell at once.
        static bool Strike(Pet& pet, Creature& camel, uint32 spell, bool crit, bool triggered = true)
        {
            camel.SetHealth(camel.GetMaxHealth());
            ArmPet(pet, crit);
            pet.CastSpell(&camel, spell, triggered);
            DropForced();
            return camel.GetHealth() < camel.GetMaxHealth();
        }

        static uint32 StacksOf(Unit const& unit, uint32 spell)
        {
            SpellAuraHolder const* holder = unit.Auras().GetSpellAuraHolder(spell);
            return holder ? holder->GetStackAmount() : 0;
        }

        /// The amount of effect `index` of `spell` on `unit`; 0 when it holds none.
        static int32 PercentOf(Unit const& unit, uint32 spell, SpellEffectIndex index = EFFECT_INDEX_0)
        {
            SpellAuraHolder const* holder = unit.Auras().GetSpellAuraHolder(spell);
            Aura const* aura = holder ? holder->GetAuraByEffectIndex(index) : NULL;
            return aura ? aura->GetModifier()->m_amount : 0;
        }

        /// The verdict of a line `value` that is right when it reads `expected`.
        static std::string Judged(std::string const& value, std::string const& expected, char const* text)
        {
            return value + (value == expected ? "(OK: " : "(BUG: ") + text + ")";
        }
    };
}

#endif
