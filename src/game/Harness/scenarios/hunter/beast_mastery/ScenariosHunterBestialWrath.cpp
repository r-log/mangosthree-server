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

#include <memory>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterBestialWrath.cpp
 * @brief The scenarios of Bestial Wrath (2837), The Beast Within (2838) and the mastery on his pet (2839).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kBestialWrath = 19574;
        constexpr uint32 kBeastWithinTalent = 34692;
        constexpr uint32 kBeastWithin = 34471;
        constexpr uint32 kEntanglingRoots = 339;            ///< root
        constexpr uint32 kHamstring = 1715;                 ///< snare
        constexpr uint32 kFear = 5782;
        constexpr uint32 kHammerOfJustice = 853;            ///< stun
        constexpr uint32 kTamedPetPassive = 8875;           ///< the pet's damage percent of the mastery
        constexpr uint32 kFireBreath = 37985;               ///< a periodic of the class mask of 8875's effect 1
        constexpr uint32 kHunterMastery = 86472;            ///< aura 318 MASTERY, 8 points; the stage teaches none
        constexpr int32 kMasteryRating = 1435;              ///< 8 more points: 179.28 rating a point at level 85

        /**
         * What the scenarios of this file share: the casts the Camel makes at the wolf or the hunter, and the cast of
         * Bestial Wrath.
         */
        class WrathScenario : public BeastScenario
        {
        public:
            WrathScenario(char const* name, int order, char const* ownCategory)
                : BeastScenario(name, order, ownCategory) {}

        protected:
            /// `spell` cast by the Camel at `target`, triggered, its hit rolls forced to land; whether it is held.
            static bool Struck(Creature& camel, Unit& target, uint32 spell)
            {
                DropForced();
                Force(camel, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(camel, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                Force(camel, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                Force(camel, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                Force(camel, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                camel.CastSpell(&target, spell, true);
                DropForced();
                return target.Auras().HasAura(spell);
            }

            /// Bestial Wrath cast by him, ready and at 100 focus; `ok` or the refusal's result.
            static std::string Wrath(Player& him)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kBestialWrath);
                if (!info)
                {
                    return "no-spell";
                }
                ReadyAgain(him, kBestialWrath);
                SetFocus(him, 100);
                SpellCastTargets targets;
                targets.setUnitTarget(&him);
                std::unique_ptr<Spell> probe(new Spell(&him, info, false));
                probe->m_targets = targets;
                SpellCastResult const result = probe->CheckCast(true);
                him.CastSpell(&him, kBestialWrath, false);
                return result == SPELL_CAST_OK ? "ok" : "result" + std::to_string(int32(result));
            }

            static char const* YesNo(bool value) { return value ? "yes" : "no"; }
        };

        /**
         * S2837 `hunter-bestial-wrath`: a Beast Mastery hunter with Bestial Wrath (19574) and a wolf, at which the Camel
         * casts Entangling Roots, Hamstring, Fear and Hammer of Justice. Root, snare and fear are put on the wolf, then
         * he casts Bestial Wrath: how many are left. Under it each of the four is cast: held or not. It is taken off,
         * the diminishing returns cleared and the four cast again. `freed=<left>,during=<r>/<s>/<f>/<st>,
         * after=<r>/<s>/<f>/<st>`.
         * BUG `freed=3,during=1/1/1/0,after=1/1/1/1`; OK `freed=0,during=0/0/0/0,after=1/1/1/1`.
         */
        class HunterBestialWrath : public WrathScenario
        {
        public:
            HunterBestialWrath() : WrathScenario("hunter-bestial-wrath", 2837, "hunterBestialWrath") {}

        protected:
            std::vector<uint32> BeastTalents() const override { return { kBestialWrath }; }

            std::vector<SpellPrint> Prints() const override
            {
                return BeastPrints(FAMILY_WOLF, {
// 339: 26 fields, fnv 73d36d68
{ 339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1715: 26 fields, fnv 5ca4e43e
{ 1715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5782: 72 fields, fnv 0a17642c
{ 5782, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 26 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 853: 26 fields, fnv 67da24d9
{ 853, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                uint32 const spells[] = { kEntanglingRoots, kHamstring, kFear, kHammerOfJustice };
                pet.Auras().ClearDiminishings();
                uint32 staged = 0;
                for (uint32 n = 0; n < 3; ++n)
                {
                    staged += Struck(camel, pet, spells[n]) ? 1u : 0u;
                }
                std::string const cast = Wrath(*him);
                uint32 left = 0;
                for (uint32 n = 0; n < 3; ++n)
                {
                    left += pet.Auras().HasAura(spells[n]) ? 1u : 0u;
                    pet.Auras().RemoveAurasDueToSpell(spells[n]);
                }
                m_staged = staged == 3 && cast == "ok" && pet.Auras().HasAura(kBestialWrath);
                m_value = "freed=" + std::to_string(left) + ",during=" + Each(pet, camel);
                pet.Auras().RemoveAurasDueToSpell(kBestialWrath);
                m_value += ",after=" + Each(pet, camel);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (!m_staged)
                {
                    return m_value + "(BUG: the controls or Bestial Wrath were not staged)";
                }
                return Judged(m_value, "freed=0,during=0/0/0/0,after=1/1/1/1",
                              "nothing controls or slows his pet under Bestial Wrath, and what it had falls off");
            }

        private:
            /// Root, snare, fear and stun cast one after the other, each read and taken off: `<r>/<s>/<f>/<st>`.
            static std::string Each(Pet& pet, Creature& camel)
            {
                std::string text;
                pet.Auras().ClearDiminishings();
                for (uint32 spell : { kEntanglingRoots, kHamstring, kFear, kHammerOfJustice })
                {
                    text += std::string(text.empty() ? "" : "/") + (Struck(camel, pet, spell) ? "1" : "0");
                    pet.Auras().RemoveAurasDueToSpell(spell);
                }
                return text;
            }

            bool m_staged = false;
            std::string m_value;
        };

        /**
         * S2838 `hunter-beast-within`: a Beast Mastery hunter with Bestial Wrath and The Beast Within (34692) and a
         * wolf. The Camel stuns him with Hammer of Justice and he casts Bestial Wrath: the cast's answer, whether he is
         * still stunned and holds 34471. The stun is taken off, then Kill Command is cast at the wolf's victim: the
         * focus it takes and the amount of 34471's damage percent. The Camel stuns him again, then Bestial Wrath is
         * taken off the wolf. `cast=<answer>,stunned=<>,buff=<>,spent=<focus>,more=<percent>,again=<stunned>,
         * end=<34471 held>`.
         * BUG `cast=ok,stunned=yes,buff=no,spent=40,more=0,again=yes,end=no`;
         * OK `cast=ok,stunned=no,buff=yes,spent=20,more=10,again=yes,end=no`.
         */
        class HunterBeastWithin : public WrathScenario
        {
        public:
            HunterBeastWithin() : WrathScenario("hunter-beast-within", 2838, "hunterBeastWithin") {}

        protected:
            std::vector<uint32> BeastTalents() const override { return { kBestialWrath, kBeastWithinTalent }; }

            bool TakesDamage() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                return BeastPrints(FAMILY_WOLF, {
// 853: 26 fields, fnv 67da24d9
{ 853, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                him->Auras().ClearDiminishings();
                m_staged = Struck(camel, *him, kHammerOfJustice);
                m_value = "cast=" + Wrath(*him);
                m_value += std::string(",stunned=") + YesNo(him->Auras().HasAura(kHammerOfJustice));
                m_value += std::string(",buff=") + YesNo(him->Auras().HasAura(kBeastWithin));
                him->Auras().RemoveAurasDueToSpell(kHammerOfJustice);

                SetVictim(pet, &camel);
                uint32 spent = 0;
                SpellCastResult const command = CommandPet(*him, pet, Blow::Hit, 100, spent);
                m_staged = m_staged && command == SPELL_CAST_OK;
                m_value += ",spent=" + std::to_string(spent);
                m_value += ",more=" + std::to_string(PercentOf(*him, kBeastWithin, EFFECT_INDEX_1));

                him->Auras().ClearDiminishings();
                m_value += std::string(",again=") + YesNo(Struck(camel, *him, kHammerOfJustice));
                him->Auras().RemoveAurasDueToSpell(kHammerOfJustice);
                pet.Auras().RemoveAurasDueToSpell(kBestialWrath);
                m_value += std::string(",end=") + YesNo(him->Auras().HasAura(kBeastWithin));
                SetVictim(pet, NULL);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (!m_staged)
                {
                    return m_value + "(BUG: the stun or Kill Command was not staged)";
                }
                return Judged(m_value, "cast=ok,stunned=no,buff=yes,spent=20,more=10,again=yes,end=no",
                              "The Beast Within frees him once and halves his costs while his pet is enraged");
            }

        private:
            bool m_staged = false;
            std::string m_value;
        };

        /**
         * S2839 `hunter-pet-mastery`: a Beast Mastery hunter with a wolf. He learns Mastery (86472) and, at the next
         * update of the wolf, the amount of its 8875 is read, and the damage a 1000 periodic of 37985 does at the Camel
         * over the wolf's damage percents but 8875's. Mastery rating takes his mastery from 8 to 16 points and both
         * are read again. `amount=<a>,dot=<d>,amount2=<a>,dot2=<d>`.
         * A guard: `amount=18,dot=1179,amount2=31,dot2=1310` on the old engine and on the head; 5 of each amount is
         * Command (20576), the orc's own. The ticks are 18 and 31% above 1000, the first one short by a truncation.
         */
        class HunterPetMastery : public BeastScenario
        {
        public:
            HunterPetMastery() : BeastScenario("hunter-pet-mastery", 2839, "hunterPetMastery") {}

        protected:
            std::vector<uint32> BeastTalents() const override { return std::vector<uint32>(); }

            std::vector<uint32> SpellsLearnedLater() const override { return { kHunterMastery }; }

            std::vector<SpellPrint> Prints() const override
            {
                return BeastPrints(FAMILY_WOLF, {
// 86472: 26 fields, fnv d7de8265
{ 86472, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 37985: 49 fields, fnv 8e3937a8
{ 37985, { { "eff0.present", 1 }, { "eff0.Effect", 64 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 38309 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 227 }, { "eff1.EffectAuraPeriod", 1000 }, { "eff1.EffectBasePoints", 37 }, { "eff1.EffectBonusCoefficient", 1041395352 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 38309 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 38309: 26 fields, fnv 2bb0c883
{ 38309, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 22 }, { "eff0.EffectBonusCoefficient", 1041395352 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 4 }, { "eff0.EffectRadiusIndex_0", 8 }, { "eff0.ImplicitTarget_0", 24 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            uint32 StepCount() const override { return 3; }

            void Act(Pet& /*pet*/, Creature& /*camel*/, uint32 k) override
            {
                Player* him = StagedPlayer();
                if (!him)
                {
                    return;
                }
                if (k == 1)
                {
                    him->learnSpell(kHunterMastery, false);
                }
                else
                {
                    him->ApplyRatingMod(CR_MASTERY, kMasteryRating, true);
                }
            }

            void Read(Pet& pet, Creature& camel, uint32 k) override
            {
                std::string const n = k == 1 ? "" : "2";
                SpellEntry const* breath = sSpellStore.LookupEntry(kFireBreath);
                uint32 dot = 0;
                if (breath)
                {
                    float const done = float(pet.Combat().SpellDamageBonusDone(&camel, breath, 1000, DOT));
                    dot = uint32(done / PetPercent(pet, kTamedPetPassive, SPELL_SCHOOL_MASK_FIRE) + 0.5f);
                }
                m_value += std::string(m_value.empty() ? "" : ",") + "amount" + n + "=" +
                           std::to_string(PercentOf(pet, kTamedPetPassive)) + ",dot" + n + "=" + std::to_string(dot);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                return Judged(m_value, "amount=18,dot=1179,amount2=31,dot2=1310",
                              "his mastery raises his pet's damage, periodic damage too, and counts once");
            }

        private:
            std::string m_value;
        };
    }

    void RegisterHunterBestialWrathScenarios(Runner& r)
    {
        r.Register(new HunterBestialWrath());
        r.Register(new HunterBeastWithin());
        r.Register(new HunterPetMastery());
    }
}
