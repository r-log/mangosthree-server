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
#include <vector>

/**
 * @file ScenariosHunterPetGuards.cpp
 * @brief Roar of Sacrifice (53480), Intervene (53476) and Ferocious Inspiration (34460) on a hunter's pet.
 */

namespace Harness
{
    namespace
    {
        /// The packet reader of the hunter proof scenarios, for the share's log.
        struct GuardLog : HunterProofScenario
        {
            using HunterProofScenario::DamagesSince;
        };

        /**
         * What the scenarios of the pet's aid to others share: the prints.
         */
        class HunterPetGuardScenario : public StagedHunterPetScenario
        {
        public:
            HunterPetGuardScenario(char const* name, int order, char const* ownCategory)
                : StagedHunterPetScenario(name, order, ownCategory) {}

        protected:
            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints();
                AppendPetPrints(prints, FAMILY_CAT);
                std::vector<SpellPrint> const own =
                {
// 53480: 49 fields, fnv 9359faf4
{ 53480, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectAura", 197 }, { "eff0.EffectBasePoints", -10000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAmplitude", 1065353216 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 67481: 26 fields, fnv 57644fa3
{ 67481, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53476: 49 fields, fnv 94230c62
{ 53476, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 57 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 69 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 57 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 34460: 26 fields, fnv b1620113
{ 34460, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.EffectSpellClassMask.Flags", 137438953472 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 75447: 26 fields, fnv 4fa2a43e
{ 75447, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 67108864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
                return prints;
            }
        };

        /**
         * S2684 `hunter-pet-sacrifice`: a cat casts Roar of Sacrifice (53480) on the hunter, then the Camel hits him
         * for 1000 by call; what the pet and the hunter lose, and the source of the share's damage log. Then a new cat
         * with its own AI casts it, and the hunter falls for 1000, damage with no enemy; what the pet loses and whom it
         * attacks after. The pet's nature resistance is held at 500, which takes a part of every other nature hit.
         *
         * `pet=<n>,hunter=<n>,log=<hunter|other|none>,fall=<n>,victim=<none|hunter|other>`.
         * BUG `pet=0,hunter=1000,log=none,fall=0,victim=none`;
         * OK `pet=200,hunter=1000,log=hunter,fall=200,victim=none`.
         */
        class HunterPetSacrifice : public HunterPetGuardScenario
        {
        public:
            HunterPetSacrifice() : HunterPetGuardScenario("hunter-pet-sacrifice", 2684, "hunterPetSacrifice") {}

        protected:
            bool TakesDamage() const override { return true; }
            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs) }; }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k > 1 || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    EndPet(*p);
                    return;
                }
                PetPlan plan;
                plan.talents = { kRoar };
                plan.keepAI = k == 1;                       // the pet's own AI answers an attack on it
                Pet* pet = BuildHunterPet(*p, plan);
                if (!pet)
                {
                    return;
                }
                p->Auras().RemoveAurasDueToSpell(kRoar);
                pet->CastSpell(p, kRoar, true);
                if (!p->Auras().HasAura(kRoar))
                {
                    m_rec.Note("Roar of Sacrifice is not on him");
                    return;
                }
                m_rec.Note("the pet, creature " + std::to_string(pet->GetEntry()) + ", has nature resistance " +
                           std::to_string(pet->GetResistance(SPELL_SCHOOL_NATURE)));
                pet->SetResistance(SPELL_SCHOOL_NATURE, 500);
                p->SetHealth(p->GetMaxHealth());
                uint32 const held = p->GetHealth();
                uint32 const petHeld = pet->GetHealth();
                size_t const from = m_rec.Packets().size();
                if (k == 0)
                {
                    uint32 damage = kHit;
                    uint32 absorb = 0;
                    camel->Combat().DealDamageMods(p, damage, &absorb);
                    camel->Combat().DealDamage(p, damage, NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                    char const* log = !GuardLog::DamagesSince(m_rec, from, *p, kShare).empty() ? "hunter"
                                      : !GuardLog::DamagesSince(m_rec, from, *camel, kShare).empty() ? "other"
                                                                                                    : "none";
                    m_hit = "pet=" + std::to_string(petHeld - pet->GetHealth()) +
                            ",hunter=" + std::to_string(held - p->GetHealth()) + ",log=" + log;
                    m_rec.Note(m_hit);
                    return;
                }
                p->EnvironmentalDamage(DAMAGE_FALL, kHit);
                Unit const* victim = pet->getVictim();
                m_fall = "fall=" + std::to_string(petHeld - pet->GetHealth()) +
                         ",victim=" + (!victim ? "none" : victim == p ? "hunter" : "other");
                m_rec.Note(m_fall);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_hit.empty() || m_fall.empty())
                {
                    return "BUG(no hit or no fall under Roar of Sacrifice was made)";
                }
                std::string const value = m_hit + "," + m_fall;
                bool const ok = value == "pet=200,hunter=1000,log=hunter,fall=200,victim=none";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the pet takes 20% of the damage too, from the hunter, and does not turn on him)";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kRoar = 53480;
            static constexpr uint32 kHit = 1000;
            static constexpr uint32 kShare = 67481;

            std::string m_hit;
            std::string m_fall;
        };

        /**
         * S2685 `hunter-pet-intervene`: a cat casts Intervene (53476) on the hunter; the absorb on him, in percent of
         * the pet's maximum health.
         *
         * BUG `absorb=50 points`; OK `absorb=50%`.
         */
        class HunterPetIntervene : public HunterPetGuardScenario
        {
        public:
            HunterPetIntervene() : HunterPetGuardScenario("hunter-pet-intervene", 2685, "hunterPetIntervene") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k != 0 || !p)
                {
                    return;
                }
                if (!atRead)
                {
                    PetPlan plan;
                    plan.talents = { kIntervene };
                    if (Pet* pet = BuildHunterPet(*p, plan))
                    {
                        pet->CastSpell(p, kIntervene, true);
                    }
                    return;
                }
                Pet* pet = PetOf(*p);
                if (!pet)
                {
                    return;
                }
                SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kIntervene);
                Aura const* absorb = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_1) : NULL;
                if (absorb)
                {
                    int64 const amount = absorb->GetModifier()->m_amount;
                    int64 const health = pet->GetMaxHealth();
                    m_value = amount == 50 ? std::string("absorb=50 points")
                                           : "absorb=" + std::to_string((amount * 100 + health / 2) / health) + "%";
                    m_rec.Note(m_value + ", amount " + std::to_string(amount) + " of " + std::to_string(health));
                }
                EndPet(*p);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_value.empty())
                {
                    return "BUG(no Intervene absorb on him)";
                }
                bool const ok = m_value == "absorb=50%";
                return m_value + (ok ? "(OK: " : "(BUG: ") + "the absorb is half of the pet's health)";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kIntervene = 53476;

            std::string m_value;
        };

        /**
         * S2686 `hunter-pet-ferocious`: the hunter learns Ferocious Inspiration (34460) and a cat is built, given its
         * owner's pet auras as a loaded pet is: whether the pet and the hunter hold 75447. Step 1 takes the talent
         * away with the pet out, step 2 teaches it again.
         *
         * BUG `pet=0,hunter=0,gone=0,again=0`; OK `pet=1,hunter=1,gone=0,again=1`. The pet aura is the world database's
         * `spell_pet_auras` row of 34460.
         */
        class HunterPetFerocious : public HunterPetGuardScenario
        {
        public:
            HunterPetFerocious() : HunterPetGuardScenario("hunter-pet-ferocious", 2686, "hunterPetFerocious") {}

        protected:
            std::vector<uint32> SpellsLearnedLater() const override { return { kFerocious }; }
            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs), Wait(kActMs) }; }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p || k > 2)
                {
                    return;
                }
                if (!atRead)
                {
                    if (k == 1)
                    {
                        p->removeSpell(kFerocious, false, false);
                        return;
                    }
                    p->learnSpell(kFerocious, false);
                    if (k == 0)
                    {
                        if (Pet* pet = BuildHunterPet(*p, PetPlan()))
                        {
                            pet->CastPetAuras(true);
                        }
                    }
                    return;
                }
                Pet* pet = PetOf(*p);
                if (!pet)
                {
                    return;
                }
                bool const onPet = pet->Auras().HasAura(kInspiration);
                bool const onHunter = p->Auras().HasAura(kInspiration);
                if (k == 0)
                {
                    m_value = std::string("pet=") + (onPet ? "1" : "0") + ",hunter=" + (onHunter ? "1" : "0");
                }
                else if (k == 1)
                {
                    m_value += std::string(",gone=") + (onPet || onHunter ? "1" : "0");
                }
                else
                {
                    m_value += std::string(",again=") + (onPet ? "1" : "0");
                    m_done = true;
                    EndPet(*p);
                    p->removeSpell(kFerocious, false, false);
                }
                m_rec.Note(m_value);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (!m_done)
                {
                    return "BUG(not every step was made and read)";
                }
                bool const ok = m_value == "pet=1,hunter=1,gone=0,again=1";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "the pet gives its owner the raid's damage aura while he has the talent)";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kFerocious = 34460;
            static constexpr uint32 kInspiration = 75447;

            std::string m_value;
            bool m_done = false;
        };
    }

    void RegisterHunterPetGuardsScenarios(Runner& r)
    {
        r.Register(new HunterPetSacrifice());
        r.Register(new HunterPetIntervene());
        r.Register(new HunterPetFerocious());
    }
}
