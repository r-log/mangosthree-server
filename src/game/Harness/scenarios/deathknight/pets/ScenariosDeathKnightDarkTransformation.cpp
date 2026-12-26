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

#include "Harness/scenarios/deathknight/pets/DeathKnightPetHelpers.h"
#include "entities/unit/UnitCombat.h"

#include <cmath>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightDarkTransformation.cpp
 * @brief Shadow Infusion (2340) and Dark Transformation (2341, 2342): the stacks a Death Coil gives the ghoul, the
 * transformation that takes them, and the abilities of the transformed ghoul.
 */

namespace Harness
{
    namespace
    {
        /// What the three scenarios share: the ids, the prints, the coil and the stacks read.
        class DeathKnightTransformationScenario : public DeathKnightPetScenario
        {
        public:
            DeathKnightTransformationScenario(char const* name, int order, char const* ownCategory)
                : DeathKnightPetScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kDeathCoil = 47541;
            static constexpr uint32 kShadowInfusionTalent = 49572;    ///< rank 3, the chance 100
            static constexpr uint32 kStacks = 91342;
            static constexpr uint32 kReady = 93426;
            static constexpr uint32 kDarkTransformation = 63560;
            static constexpr uint32 kSweepingClaws = 91778;
            static constexpr uint32 kMonstrousBlow = 91797;
            static constexpr uint32 kShamblingRush = 91802;
            static constexpr uint32 kLeapJump = 91809;
            static constexpr uint32 kPutridBulwark = 91837;
            static constexpr uint32 kRunicPower = 1000;              ///< tenths

            std::vector<uint32> KitSpells() const override { return { kRaiseDead, kDeathCoil }; }
            std::vector<uint32> SpellsLearnedLater() const override
            {
                return { kMasterOfGhouls, kShadowInfusionTalent, kDarkTransformation };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> const own =
                {
// 48965: 26 fields, fnv 9c0bd7db
{ 48965, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68719476736 }, { "eff0.EffectTriggerSpell", 91342 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49571: 26 fields, fnv 9c0bd7db
{ 49571, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68719476736 }, { "eff0.EffectTriggerSpell", 91342 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49572: 26 fields, fnv 9c0bd7db
{ 49572, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 68719476736 }, { "eff0.EffectTriggerSpell", 91342 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91342: 49 fields, fnv b8a9249d
{ 91342, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 68719476736 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 61 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 5 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 93426: 26 fields, fnv 7762ed3e
{ 93426, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 63560: 49 fields, fnv 5a9377a0
{ 63560, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 56 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 31411 }, { "eff1.ImplicitTarget_0", 5 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 47541: 26 fields, fnv 00dd029a
{ 47541, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 167 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 47632: 26 fields, fnv 111117a2
{ 47632, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 600 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 47633: 26 fields, fnv fc72450d
{ 47633, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 900 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91778: 26 fields, fnv aefbef29
{ 91778, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectChainTargets", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91797: 49 fields, fnv d79d3731
{ 91797, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 125 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 91802: 49 fields, fnv c0d87caf
{ 91802, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 16 }, { "eff1.EffectRadiusIndex_1", 16 }, { "eff1.EffectSpellClassMask.Flags", 1142562095622 }, { "eff1.EffectTriggerSpell", 91807 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 91807: 49 fields, fnv 35229854
{ 91807, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 91837: 49 fields, fnv bb572aa3
{ 91837, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
                std::vector<SpellPrint> prints = DeathKnightPetScenario::Prints();
                prints.insert(prints.end(), own.begin(), own.end());
                return prints;
            }

            /// The stacks of Shadow Infusion on `unit`; 0 with none or no unit.
            static int64 Stacks(Unit* unit)
            {
                SpellAuraHolder* holder = unit ? unit->Auras().GetSpellAuraHolder(kStacks) : NULL;
                return holder ? int64(holder->GetStackAmount()) : 0;
            }

            /// A Death Coil at `target` with runic power for it, its hit certain and never a crit or a resist; false
            /// when it did not go off.
            bool Coil(Player& p, Unit* target)
            {
                ReadyCast(p, kDeathCoil);
                SetRunicPower(p, kRunicPower);
                DropForced();
                for (uint32 n = 0; n < 2; ++n)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                size_t const from = m_rec.Packets().size();
                p.CastSpell(target, kDeathCoil, false);
                return CastsSince(m_rec, from, p, kDeathCoil) == 1;
            }
        };

        /**
         * S2340 `deathknight-shadow-infusion`: Shadow Infusion rank 3 (chance 100). Steps: Master of Ghouls and the
         * talent learnt and Raise Dead (the pet); five Death Coils at the Camel; the stacks taken off and one coil
         * at the ghoul; the pet ended, Master of Ghouls taken off and Raise Dead (the guardian); one coil at the
         * Camel; Master of Ghouls learnt again and Raise Dead (the pet); five stacks and 93426 put on by hand, then
         * the pet put away and brought back.
         *
         * `coils=<stacks after each>,button=<93426 on him after the fifth>,heal=<stacks after the coil at the
         * ghoul>,temporary=<stacks on the guardian>,away=<93426 two seconds after the ghoul came back>`. OK at
         * `coils=1/2/3/4/5,button=yes,heal=1,temporary=0,away=gone`; with no script
         * `coils=0/0/0/0/0,button=no,heal=0,temporary=0,away=kept`.
         */
        class DeathKnightShadowInfusion : public DeathKnightTransformationScenario
        {
        public:
            DeathKnightShadowInfusion()
                : DeathKnightTransformationScenario("deathknight-shadow-infusion", 2340,
                                                    "deathknightShadowInfusion") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps, WaitRead(2500, 1500));
                steps[0] = WaitRead(2500, 2000);
                steps[7] = WaitRead(2500, 2000);
                steps[9] = WaitRead(2500, 2000);
                steps[10] = WaitRead(2500, 2000);
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                Pet* pet = GhoulPet(*p);
                if (!atRead)
                {
                    if (k == 0)
                    {
                        p->learnSpell(kMasterOfGhouls, false);
                        p->learnSpell(kShadowInfusionTalent, false);
                        Raise(*p, k);
                    }
                    else if (k <= 5)
                    {
                        m_went += Coil(*p, camel) ? 1 : 0;
                    }
                    else if (k == 6 && pet)
                    {
                        pet->Auras().RemoveAurasDueToSpell(kStacks);
                        m_went += Coil(*p, pet) ? 1 : 0;
                    }
                    else if (k == 7)
                    {
                        EndGhouls(*p);
                        p->Auras().RemoveAurasDueToSpell(kMasterOfGhouls);
                        Raise(*p, k);
                    }
                    else if (k == 8)
                    {
                        m_went += Coil(*p, camel) ? 1 : 0;
                    }
                    else if (k == 9)
                    {
                        p->removeSpell(kMasterOfGhouls);
                        p->learnSpell(kMasterOfGhouls, false);
                        Raise(*p, k);
                    }
                    else if (k == 10)
                    {
                        PutAway(*p, pet);
                    }
                    return;
                }
                if (k == 0)
                {
                    m_pet = pet != NULL;
                }
                else if (k <= 5)
                {
                    m_coils.push_back(Stacks(pet));
                    m_button = k == 5 ? Holds(p, kReady) : m_button;
                }
                else if (k == 6)
                {
                    m_heal = Stacks(pet);
                }
                else if (k == 7)
                {
                    m_guardian = Guardian(*p) != NULL;
                }
                else if (k == 8)
                {
                    m_temporary = Stacks(Guardian(*p));
                    EndGhouls(*p);
                }
                else if (k == 10)
                {
                    m_away = Holds(p, kReady);
                    EndGhouls(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_pet || !m_guardian || m_went != kCoils)
                {
                    return "INVALID(no pet, no guardian ghoul or a Death Coil did not go off)";
                }
                if (!m_putAway)
                {
                    return "INVALID(the pet did not hold five stacks with 93426 on him, or did not come back)";
                }
                std::string const value = "coils=" + Slashed(m_coils) + ",button=" + Word(m_button == 1) +
                                          ",heal=" + std::to_string(m_heal) +
                                          ",temporary=" + std::to_string(m_temporary) +
                                          ",away=" + (m_away == 1 ? "kept" : "gone");
                bool const ok = value == "coils=1/2/3/4/5,button=yes,heal=1,temporary=0,away=gone";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "each landed Death Coil stacks Shadow Infusion on the permanent ghoul, five light Dark "
                       "Transformation and putting the ghoul away puts it out)";
            }

        private:
            static constexpr size_t kSteps = 11;
            static constexpr uint32 kCoils = 7;

            /// Five stacks and 93426 put on by hand, then the pet put away and brought back as a flight does it.
            void PutAway(Player& p, Pet* pet)
            {
                for (uint32 n = 0; n < 5; ++n)
                {
                    p.CastSpell(&p, kStacks, true);
                }
                p.CastSpell(&p, kReady, true);
                bool const staged = pet && Stacks(pet) == 5 && Holds(&p, kReady) == 1;
                p.UnsummonPetTemporaryIfAny();
                p.ResummonPetTemporaryUnSummonedIfAny();
                m_putAway = staged && GhoulPet(p);
            }

            std::vector<int64> m_coils;
            int64 m_button = 0;
            int64 m_heal = 0;
            int64 m_temporary = 0;
            int64 m_away = 0;
            uint32 m_went = 0;
            bool m_pet = false;
            bool m_guardian = false;
            bool m_putAway = false;
        };

        /**
         * S2341 `deathknight-dark-transformation`: Steps: the talents learnt and Raise Dead (the pet); Shadow Infusion
         * cast on the ghoul five times, triggered; one Death Coil at the Camel; Dark Transformation as the client's
         * handler casts it; one more Death Coil; thirty seconds.
         *
         * `cast=<its refusal>,stacks=<after it landed>,button=<93426 then>,damage=<the ghoul's damage percents as a
         * product, in percent>,coil=<stacks after one more coil>,ends=<the product after its time>`. OK at
         * `cast=none,stacks=0,button=no,damage=160,coil=0,ends=100`; with no script
         * `cast=caster-aurastate,stacks=5,button=no,damage=130,coil=5,ends=100`.
         */
        class DeathKnightDarkTransformation : public DeathKnightTransformationScenario
        {
        public:
            DeathKnightDarkTransformation()
                : DeathKnightTransformationScenario("deathknight-dark-transformation", 2341,
                                                    "deathknightDarkTransformation") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(2500, 2000), WaitRead(2500, 1500), WaitRead(2500, 1500), WaitRead(2500, 1500),
                         WaitRead(2500, 1500), WaitRead(30000, 29000) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                Pet* pet = GhoulPet(*p);
                if (!atRead)
                {
                    switch (k)
                    {
                        case 0:
                            p->learnSpell(kMasterOfGhouls, false);
                            p->learnSpell(kShadowInfusionTalent, false);
                            p->learnSpell(kDarkTransformation, false);
                            Raise(*p, k);
                            break;
                        case 1:
                            for (uint32 n = 0; n < 5; ++n)
                            {
                                p->CastSpell(p, kStacks, true);
                            }
                            break;
                        case 2:
                        case 4:
                            m_went += Coil(*p, camel) ? 1 : 0;
                            break;
                        case 3:
                            ReadyRunes(*p);
                            ReadyAgain(*p, kDarkTransformation);
                            CastAsHandler(p, kDarkTransformation, p, uint8(k + 1));
                            break;
                        default:
                            break;
                    }
                    return;
                }
                switch (k)
                {
                    case 1:
                        m_staged = pet && Stacks(pet) == 5;
                        break;
                    case 3:
                        m_stacks = Stacks(pet);
                        m_button = Holds(p, kReady);
                        m_damage = DamagePercent(pet);
                        break;
                    case 4:
                        m_coil = Stacks(pet);
                        break;
                    case 5:
                        m_ends = DamagePercent(pet);
                        EndGhouls(*p);
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged || m_went != 2)
                {
                    return "INVALID(the ghoul did not hold five stacks or a Death Coil did not go off)";
                }
                std::string const value = "cast=" + RefusalName(CastFailedResult(3, kDarkTransformation)) +
                                          ",stacks=" + std::to_string(m_stacks) + ",button=" + Word(m_button == 1) +
                                          ",damage=" + std::to_string(m_damage) + ",coil=" + std::to_string(m_coil) +
                                          ",ends=" + std::to_string(m_ends);
                bool const ok = value == "cast=none,stacks=0,button=no,damage=160,coil=0,ends=100";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Dark Transformation takes the stacks and the button, and the ghoul deals 60% more for its "
                       "time)";
            }

        private:
            static constexpr size_t kSteps = 6;

            /// The product of the ghoul's damage percents (aura 79), in percent; 0 with no ghoul.
            static int64 DamagePercent(Pet* pet)
            {
                if (!pet)
                {
                    return 0;
                }
                double product = 100.0;
                for (Aura const* aura : pet->Auras().GetAurasByType(SPELL_AURA_MOD_DAMAGE_PERCENT_DONE))
                {
                    product *= (100 + aura->GetModifier()->m_amount) / 100.0;
                }
                return int64(std::llround(product));
            }

            int64 m_stacks = 0;
            int64 m_button = 0;
            int64 m_damage = 0;
            int64 m_coil = 0;
            int64 m_ends = 0;
            uint32 m_went = 0;
            bool m_staged = false;
        };

        /**
         * S2342 `deathknight-dark-transformation-abilities`: a Camel A three yards ahead and a Camel B twenty-one.
         * Steps: the talents learnt and Raise Dead (the pet, its Claw off autocast); 93426 and Dark Transformation cast
         * triggered; Claw and Gnaw at A, Leap at B, Huddle, each as the pet's own cast.
         *
         * `claw=<the Claw spell that dealt damage>,gnaw=<the stun A holds>,leap=<the leaping spell the ghoul
         * cast>,huddle=<the aura it holds>`. OK at `claw=91778,gnaw=91797,leap=91802,huddle=91837`; with no script
         * `claw=91776,gnaw=91800,leap=91809,huddle=91838`.
         */
        class DeathKnightTransformedAbilities : public DeathKnightTransformationScenario
        {
        public:
            DeathKnightTransformedAbilities()
                : DeathKnightTransformationScenario("deathknight-dark-transformation-abilities", 2342,
                                                    "deathknightTransformedAbilities") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(2500, 2000), WaitRead(2500, 2000), WaitRead(1500, 1200), WaitRead(1500, 1200),
                         WaitRead(3000, 900), WaitRead(1500, 1200) };
            }

            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { std::make_pair(18.0f, 0.0f) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p || !Mark(st, k, atRead) || st.targets.size() < 2)
                {
                    return;
                }
                Creature* first = p->GetMap()->GetCreature(st.targets[0]);
                Creature* distant = p->GetMap()->GetCreature(st.targets[1]);
                if (!first || !distant)
                {
                    return;
                }
                Pet* pet = GhoulPet(*p);
                if (!atRead)
                {
                    m_from = m_rec.Packets().size();
                    switch (k)
                    {
                        case 0:
                            p->learnSpell(kMasterOfGhouls, false);
                            p->learnSpell(kDarkTransformation, false);
                            Raise(*p, k);
                            if (Pet* raised = GhoulPet(*p))
                            {
                                if (raised->HasSpell(kClaw))
                                {
                                    raised->ToggleAutocast(kClaw, false);
                                }
                            }
                            break;
                        case 1:
                            p->CastSpell(p, kReady, true);
                            p->CastSpell(p, kDarkTransformation, true);
                            break;
                        case 2:
                            Call(*p, pet, kClaw, first, k);
                            break;
                        case 3:
                            Call(*p, pet, kGnaw, first, k);
                            break;
                        case 4:
                            if (pet)
                            {
                                pet->Combat().Attack(distant, true);
                            }
                            Call(*p, pet, kLeap, distant, k);
                            break;
                        case 5:
                            Call(*p, pet, kHuddle, pet, k);
                            break;
                        default:
                            break;
                    }
                    return;
                }
                switch (k)
                {
                    case 1:
                        m_transformed = Holds(pet, kDarkTransformation) == 1;
                        break;
                    case 2:
                        m_claw = LinesSince(m_rec, m_from, kSweepingClaws) ? kSweepingClaws
                                 : LinesSince(m_rec, m_from, kClawStrike) ? kClawStrike : 0;
                        break;
                    case 3:
                        m_gnaw = Holds(first, kMonstrousBlow) ? kMonstrousBlow
                                 : Holds(first, kGnawStrike) ? kGnawStrike : 0;
                        break;
                    case 4:
                        if (pet)
                        {
                            m_leap = CastsSince(m_rec, m_from, *pet, kShamblingRush) ? kShamblingRush
                                     : CastsSince(m_rec, m_from, *pet, kLeapJump) ? kLeapJump : 0;
                        }
                        break;
                    case 5:
                        m_huddle = Holds(pet, kPutridBulwark) ? kPutridBulwark
                                   : Holds(pet, kHuddleCrouch) ? kHuddleCrouch : 0;
                        EndGhouls(*p);
                        break;
                    default:
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_transformed)
                {
                    return "INVALID(the ghoul was not transformed)";
                }
                std::string const value = "claw=" + std::to_string(m_claw) + ",gnaw=" + std::to_string(m_gnaw) +
                                          ",leap=" + std::to_string(m_leap) + ",huddle=" + std::to_string(m_huddle);
                bool const ok = value == "claw=91778,gnaw=91797,leap=91802,huddle=91837";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the transformed ghoul's four abilities are the stronger ones)";
            }

        private:
            static constexpr size_t kSteps = 6;

            /// The pet's cast of `spell` at `target` as its owner's client orders it, its hit certain; nothing with no
            /// pet.
            void Call(Player& p, Pet* pet, uint32 spell, Unit* target, uint32 k)
            {
                if (!pet)
                {
                    m_rec.Note("no ghoul pet");
                    return;
                }
                DropForced();
                ForceCleanHit(*pet);
                PetCastAsHandler(&p, pet, spell, target ? target : pet, uint8(k + 1));
            }

            size_t m_from = 0;
            uint32 m_claw = 0;
            uint32 m_gnaw = 0;
            uint32 m_leap = 0;
            uint32 m_huddle = 0;
            bool m_transformed = false;
        };
    }

    void RegisterDeathKnightDarkTransformationScenarios(Runner& r)
    {
        r.Register(new DeathKnightShadowInfusion());
        r.Register(new DeathKnightDarkTransformation());
        r.Register(new DeathKnightTransformedAbilities());
    }
}
