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

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterPetProcs.cpp
 * @brief The scenarios of the procs of a hunter's pet (2690 to 2694): Frenzy, Culling the Herd, Rabid Power, Owl's
 * Focus and Cornered.
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kBite = 17253;
        constexpr uint32 kGrowl = 2649;
        constexpr uint32 kWolverineBite = 53508;
        constexpr uint32 kFrenzyTalent = 19623;
        constexpr uint32 kFrenzyEffect = 19615;
        constexpr uint32 kCullingTalent = 52858;
        constexpr uint32 kCullingBuff = 70893;
        constexpr uint32 kRabid = 53401;
        constexpr uint32 kRabidPower = 53403;
        constexpr uint32 kOwlsFocus = 53515;
        constexpr uint32 kOwlsFocusTalent = 53516;
        constexpr uint32 kCornered = 52234;

        /**
         * What the five share: step 0 builds a level 85 pet of PetFamily() with PetTalents(), 4 yd in front of the
         * hunter and 4 yd from the Camel; every later step casts or sets something (Act) and may read it at once or
         * 300 ms later (Read); the last step ends the pet. No scenario here lets the pet's own AI run.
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

        /**
         * S2690 `hunter-pet-frenzy`: a Beast Mastery hunter with Frenzy rank 3 (19623) and a wolf, which Bites the
         * Camel five times, no Bite a crit. Read after the first and the second: the stacks of Frenzy Effect (19615) on
         * the wolf; after the fifth: the stacks and its swing time, 2000 ms without them; five stacks of 6% swing every
         * 2000 / 1.3 = 1538 ms. `one=<n>,two=<n>,stacks=<n>,swing=<ms>`.
         * BUG `one=0,two=0,stacks=0,swing=2000`; OK `one=1,two=2,stacks=5,swing=1538`.
         */
        class HunterPetFrenzy : public HunterPetProcScenario
        {
        public:
            HunterPetFrenzy() : HunterPetProcScenario("hunter-pet-frenzy", 2690, "hunterPetFrenzy") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kBeastMastery, { kFrenzyTalent });
            }

            std::vector<SpellPrint> Prints() const override { return ProcPrints(FAMILY_WOLF); }

            uint32 StepCount() const override { return 6; }

            void Act(Pet& pet, Creature& camel, uint32 k) override
            {
                m_landed += Strike(pet, camel, kBite, false) ? 1u : 0u;
                if (k <= 2)
                {
                    m_first += std::string(k == 1 ? "one=" : "two=") +
                               std::to_string(StacksOf(pet, kFrenzyEffect)) + ",";
                }
                if (k + 1 == StepCount())
                {
                    m_value = m_first + "stacks=" + std::to_string(StacksOf(pet, kFrenzyEffect)) + ",swing=" +
                              std::to_string(uint32(pet.GetFloatValue(UNIT_FIELD_BASEATTACKTIME) + 0.5f));
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_value.empty() || m_landed != 5)
                {
                    return "BUG(five Bites did not land: " + std::to_string(m_landed) + ")";
                }
                return Judged(m_value, "one=1,two=2,stacks=5,swing=1538",
                              "each Basic Attack gives one stack of 6% attack speed, up to five");
            }

        private:
            uint32 m_landed = 0;
            std::string m_first;
            std::string m_value;
        };

        /**
         * S2691 `hunter-pet-culling`: a wolf with Culling the Herd rank 3 (52858). A Bite that crits, a Bite that does
         * not and a Wolverine Bite that crits (no Basic Attack), each followed at once by the percent of Culling the
         * Herd (70893) on the wolf, which is then taken off it and its owner. `crit=<p>,plain=<p>,other=<p>`; a
         * strike that did not land reads `none`.
         */
        class HunterPetCulling : public HunterPetProcScenario
        {
        public:
            HunterPetCulling() : HunterPetProcScenario("hunter-pet-culling", 2691, "hunterPetCulling") {}

        protected:
            std::vector<SpellPrint> Prints() const override { return ProcPrints(FAMILY_WOLF); }

            std::vector<uint32> PetTalents() const override { return { kCullingTalent }; }

            uint32 StepCount() const override { return 4; }

            void Act(Pet& pet, Creature& camel, uint32 k) override
            {
                static char const* const names[] = { "", "crit=", ",plain=", ",other=" };
                bool const landed = Strike(pet, camel, k == 3 ? kWolverineBite : kBite, k != 2);
                m_value += names[k] + (landed ? std::to_string(PercentOf(pet, kCullingBuff)) : std::string("none"));
                pet.Auras().RemoveAurasDueToSpell(kCullingBuff);
                if (Unit* owner = pet.GetOwner())
                {
                    owner->Auras().RemoveAurasDueToSpell(kCullingBuff);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                return Judged(m_value, "crit=3,plain=0,other=0", "only a Basic Attack that crits gives the 3%");
            }

        private:
            std::string m_value;
        };

        /**
         * S2692 `hunter-pet-rabid`: a cat with Rabid (53401), which casts it, and Rabid Power (53403) five times;
         * then Rabid is taken off it. `held=<stacks of Rabid Power after Rabid>`, OK at 0: a guard, the engine ends what
         * an aura started without a duration.
         */
        class HunterPetRabid : public HunterPetProcScenario
        {
        public:
            HunterPetRabid() : HunterPetProcScenario("hunter-pet-rabid", 2692, "hunterPetRabid") {}

        protected:
            std::vector<SpellPrint> Prints() const override { return ProcPrints(FAMILY_CAT); }

            uint32 PetFamily() const override { return FAMILY_CAT; }

            std::vector<uint32> PetTalents() const override { return { kRabid }; }

            uint32 StepCount() const override { return 3; }

            void Act(Pet& pet, Creature& /*camel*/, uint32 k) override
            {
                if (k == 1)
                {
                    pet.CastSpell(&pet, kRabid, true);
                    for (uint32 n = 0; n < 5; ++n)
                    {
                        pet.CastSpell(&pet, kRabidPower, true);
                    }
                    m_staged = pet.Auras().HasAura(kRabid) && StacksOf(pet, kRabidPower) == 5;
                    return;
                }
                pet.Auras().RemoveAurasDueToSpell(kRabid);
                m_value = "held=" + std::to_string(StacksOf(pet, kRabidPower));
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (!m_staged || m_value.empty())
                {
                    return "BUG(Rabid and five stacks of Rabid Power were not staged)";
                }
                return Judged(m_value, "held=0", "Rabid Power ends with Rabid");
            }

        private:
            bool m_staged = false;
            std::string m_value;
        };

        /**
         * S2693 `hunter-pet-owls-focus`: a wolf with the talent Owl's Focus (53516) and its buff (53515) put on it. It
         * Growls (no Basic Attack), then Bites with 100 focus, both cast as a player's order casts them; then it Bites
         * once more, the talent's chance forced to land. The talent's chance is forced to fail on the first two casts.
         * `special=held|used,bite=<focus after>,after=held|used,grant=held|none`: the buff after the Growl, the focus
         * and the buff after the first Bite, the buff after the second.
         * BUG `special=held,bite=0,after=used,grant=none` (a pet that holds no focus has its Bite refused once the buff
         * is gone); OK `special=held,bite=100,after=used,grant=held`.
         */
        class HunterPetOwl : public HunterPetProcScenario
        {
        public:
            HunterPetOwl() : HunterPetProcScenario("hunter-pet-owls-focus", 2693, "hunterPetOwl") {}

        protected:
            std::vector<SpellPrint> Prints() const override { return ProcPrints(FAMILY_WOLF); }

            std::vector<uint32> PetTalents() const override { return { kOwlsFocusTalent }; }

            uint32 StepCount() const override { return 4; }

            void Act(Pet& pet, Creature& camel, uint32 k) override
            {
                DropForcedProcs();
                // twice: the end of a cast rolls it before the hit does, and only the hit's roll can grant the buff
                ForceProc(pet, kOwlsFocusTalent, k == 3);
                ForceProc(pet, kOwlsFocusTalent, k == 3);
                if (k == 1)
                {
                    pet.CastSpell(&pet, kOwlsFocus, true);
                    m_staged = pet.Auras().HasAura(kOwlsFocus);
                    SetPetFocus(pet, 100);
                    DropForced();
                    Force(pet, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    pet.CastSpell(&camel, kGrowl, false);
                    m_growled = ForcedOutcomes::Pending() == 0;
                    DropForced();
                    m_special = pet.Auras().HasAura(kOwlsFocus) ? "held" : "used";
                    return;
                }
                SetPetFocus(pet, 100);
                pet.m_CreatureSpellCooldowns.clear();
                pet.m_CreatureCategoryCooldowns.clear();
                if (SpellEntry const* bite = sSpellStore.LookupEntry(kBite))
                {
                    pet.GetCharmInfo()->GetGlobalCooldownMgr().CancelGlobalCooldown(bite);
                }
                bool const landed = Strike(pet, camel, kBite, false, false);
                if (k == 2)
                {
                    uint32 const focus = PetFocus(pet);
                    m_bite = !landed && focus == 100 ? std::string("uncast") : std::to_string(focus);
                }
            }

            void Read(Pet& pet, Creature& /*camel*/, uint32 k) override
            {
                if (k == 2)
                {
                    m_after = pet.Auras().HasAura(kOwlsFocus) ? "held" : "used";
                }
                else if (k == 3)
                {
                    m_grant = pet.Auras().HasAura(kOwlsFocus) ? "held" : "none";
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (!m_staged || !m_growled || m_bite.empty() || m_after.empty() || m_grant.empty())
                {
                    return "BUG(Owl's Focus, the Growl or a Bite was not staged)";
                }
                return Judged("special=" + m_special + ",bite=" + m_bite + ",after=" + m_after + ",grant=" + m_grant,
                              "special=held,bite=100,after=used,grant=held",
                              "the talent grants a charge that only the next Basic Attack takes, at no focus");
            }

        private:
            bool m_staged = false;
            bool m_growled = false;
            std::string m_special;
            std::string m_bite;
            std::string m_after;
            std::string m_grant;
        };

        /**
         * S2694 `hunter-pet-cornered`: a cat with Cornered rank 1 (52234), in combat, its health set to 100%, to 30%
         * and to 50% of its maximum; 300 ms after each, the percent of damage Cornered adds and the percent it takes
         * off the chance to be critically hit. `<damage>/<crit>,<damage>/<crit>,<damage>/<crit>`.
         * BUG `0/0,0/0,0/0`; OK `0/0,25/-30,0/0`.
         */
        class HunterPetCornered : public HunterPetProcScenario
        {
        public:
            HunterPetCornered() : HunterPetProcScenario("hunter-pet-cornered", 2694, "hunterPetCornered") {}

        protected:
            std::vector<SpellPrint> Prints() const override { return ProcPrints(FAMILY_CAT); }

            uint32 PetFamily() const override { return FAMILY_CAT; }

            std::vector<uint32> PetTalents() const override { return { kCornered }; }

            uint32 StepCount() const override { return 4; }

            void Act(Pet& pet, Creature& camel, uint32 k) override
            {
                static uint32 const percent[] = { 100, 100, 30, 50 };
                pet.Combat().SetInCombatWith(&camel);                    // no health comes back in combat
                pet.SetHealth(pet.GetMaxHealth() * percent[k] / 100);
            }

            void Read(Pet& pet, Creature& /*camel*/, uint32 k) override
            {
                m_value += (k > 1 ? "," : "") + std::to_string(PercentOf(pet, kCornered, EFFECT_INDEX_0)) + "/" +
                           std::to_string(PercentOf(pet, kCornered, EFFECT_INDEX_1));
                m_rec.Note("health " + U(pet.GetHealth()) + " of " + U(pet.GetMaxHealth()));
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                return Judged(m_value, "0/0,25/-30,0/0",
                              "below 35% health and at no other, 25% more damage and 30% less to be critically hit");
            }

        private:
            std::string m_value;
        };
    }

    void RegisterHunterPetProcsScenarios(Runner& r)
    {
        r.Register(new HunterPetFrenzy());
        r.Register(new HunterPetCulling());
        r.Register(new HunterPetRabid());
        r.Register(new HunterPetOwl());
        r.Register(new HunterPetCornered());
    }
}
