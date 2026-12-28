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

#include <string>
#include <vector>

/**
 * @file ScenariosHunterPetKept.cpp
 * @brief What a hunter's pet keeps: its passives when it is saved while out (2704) and when it is revived after a load
 * (2706), its health by its pet type and level (2705) and what a point of stamina gives it (2707); Revive Pet with the
 * corpse gone (3683).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kScalingHealth = 34902;
        constexpr uint32 kGreatStamina = 61688;
        constexpr uint32 kKindredSpirits = 56315;       ///< the owner's talent, second rank
        constexpr uint32 kKindredPassive = 88680;       ///< the pet's passive that Kindred Spirits fills

        /**
         * S2704 `hunter-pet-kept-while-out`: a cat in Call Pet slot 2, beside an owner held at 100000 maximum health,
         * saved as the periodic save does while it stays out. Its maximum health and Hunter Pet Scaling 01 are read
         * before and after.
         *
         * `health=<before>><after>,passive=<0|1>><0|1>`. OK at `health=73434>73434,passive=1>1`; the old save strips
         * every aura of a pet outside the first slot.
         */
        class HunterPetKeptWhileOut : public CatScenario
        {
        public:
            HunterPetKeptWhileOut() : CatScenario("hunter-pet-kept-while-out", 2704, "hunterPetKeptWhileOut") {}

        protected:
            uint32 StepCount() const override { return 1; }

            void Act(uint32 /*k*/, Player& p, Pet& pet) override
            {
                HoldOwner(p, 100000, 1.0f);
                pet.UpdateOwnerScaling();
                std::string const health = std::to_string(pet.GetMaxHealth());
                std::string const passive = Held(pet);
                pet.SetSlot(1);
                pet.SavePetToDB(PET_SAVE_AS_CURRENT);
                m_line = "health=" + health + ">" + std::to_string(pet.GetMaxHealth()) + ",passive=" + passive + ">" +
                         Held(pet);
                m_rec.Note(m_line);
            }

            // the saved row goes with the pet
            void Read(uint32 /*k*/, Player& /*p*/, Pet& pet) override { pet.SavePetToDB(PET_SAVE_AS_DELETED); }

            std::string Verdict() const override
            {
                return Judge(m_line, "health=73434>73434,passive=1>1", "a pet that stays out keeps its passives");
            }

        private:
            static std::string Held(Pet const& pet)
            {
                return pet.Auras().GetSpellAuraHolder(kScalingHealth) ? "1" : "0";
            }

            std::string m_line;
        };

        /**
         * S2705 `hunter-pet-health-types`: a turtle (Tenacity), a fox (Cunning) and a cat (Ferocity) of level 85 beside
         * an owner held at 100000 maximum health; then a cat of level 31 beside him at level 31, held at 1000.
         *
         * `turtle=<n>,fox=<n>,cat=<n>,low=<n>`, each a maximum health. OK at
         * `turtle=84598,fox=79016,cat=73434,low=1294`: (the level's base + int(owner x 0.637971 x the type's 1, 13/12
         * or 14/12 x (level - 1) / 84)) x 1.05.
         */
        class HunterPetHealthTypes : public StagedHunterPetScenario
        {
        public:
            HunterPetHealthTypes()
                : StagedHunterPetScenario("hunter-pet-health-types", 2705, "hunterPetHealthTypes") {}

        protected:
            std::vector<Step> Steps() const override { return std::vector<Step>(kPets, Wait(kActMs)); }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints();
                AppendPetPrints(prints, FAMILY_TURTLE);
                AppendPetPrints(prints, FAMILY_FOX);
                AppendPetPrints(prints, FAMILY_CAT);
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (atRead || !p || k >= kPets)
                {
                    return;
                }
                static uint32 const families[kPets] = { FAMILY_TURTLE, FAMILY_FOX, FAMILY_CAT, FAMILY_CAT };
                static char const* const names[kPets] = { "turtle", "fox", "cat", "low" };
                bool const low = k + 1 == kPets;
                if (low)
                {
                    SetLevelAsResetDoes(p, kLowLevel);
                }
                PetPlan plan;
                plan.family = families[k];
                plan.level = low ? kLowLevel : 85;
                if (Pet* pet = BuildHunterPet(*p, plan))
                {
                    HoldOwner(*p, low ? 1000 : 100000, 1.0f);
                    pet->UpdateOwnerScaling();
                    m_line += (k ? "," : "") + std::string(names[k]) + "=" + std::to_string(pet->GetMaxHealth());
                    m_rec.Note(m_line);
                    ++m_read;
                    EndPet(*p);
                }
                if (low)
                {
                    SetLevelAsResetDoes(p, 85);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_read != kPets)
                {
                    return "BUG(not every pet was built and read)";
                }
                bool const ok = m_line == "turtle=84598,fox=79016,cat=73434,low=1294";
                return m_line + (ok ? "(OK: " : "(BUG: ") + "the share goes by the pet's type and level)";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kPets = 4;
            static constexpr uint32 kLowLevel = 31;

            std::string m_line;
            uint32 m_read = 0;
        };

        /**
         * S2706 `hunter-pet-revived-passives`: a cat with Great Stamina, of a hunter with Kindred Spirits, dies and is
         * saved and put away; it is loaded dead from its row and revived. The talent's aura, the passive Kindred
         * Spirits fills and the maximum focus are read.
         *
         * `talent=<0|1>,kindred=<0|1>,focus=<n>`. OK at `talent=1,kindred=1,focus=110`; a pet loaded dead learns its
         * passives where no aura holds: `talent=0,kindred=0`.
         */
        class HunterPetRevivedPassives : public StagedHunterPetScenario
        {
        public:
            HunterPetRevivedPassives()
                : StagedHunterPetScenario("hunter-pet-revived-passives", 2706, "hunterPetRevivedPassives") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints({
// 56315: 49 fields, fnv 872ca0fa
{ 56315, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 35 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags2", 8388608 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 61688: 26 fields, fnv 9fbf717f
{ 61688, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 133 }, { "eff0.EffectBasePoints", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectMiscValue_1", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
                AppendPetPrints(prints, FAMILY_CAT);
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p || k >= 2)
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    Bury(*p);
                }
                else if (k == 1 && !atRead)
                {
                    Revive(*p);
                }
                else if (k == 1)
                {
                    if (Pet* pet = PetOf(*p))
                    {
                        m_line = std::string("talent=") + (pet->Auras().GetSpellAuraHolder(kGreatStamina) ? "1" : "0") +
                                 ",kindred=" + (pet->Auras().GetSpellAuraHolder(kKindredPassive) ? "1" : "0") +
                                 ",focus=" + std::to_string(pet->GetMaxPower(POWER_FOCUS));
                        m_rec.Note(m_line);
                        EndSavedPet(*p);
                    }
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_line.empty())
                {
                    return "BUG(no pet was loaded and read)";
                }
                bool const ok = m_line == "talent=1,kindred=1,focus=110";
                return m_line + (ok ? "(OK: " : "(BUG: ") + "a revived pet has its talents and passives)";
            }

        private:
            static constexpr uint32 kActMs = 1500;

            /// A dead cat's row saved, and the cat gone.
            void Bury(Player& p)
            {
                p.learnSpell(kKindredSpirits, false);
                PetPlan plan;
                plan.talents = { kGreatStamina };
                if (Pet* pet = BuildHunterPet(p, plan))
                {
                    pet->SetDeathState(JUST_DIED);
                    pet->SetHealth(0);
                    pet->SavePetToDB(PET_SAVE_AS_CURRENT);
                    EndPet(p);
                }
            }

            /// The cat loaded from its row, dead, and made alive as Revive Pet does.
            void Revive(Player& p)
            {
                Pet* pet = new Pet;
                if (!pet->LoadPetFromDB(&p, 0, 0, true))
                {
                    delete pet;
                    m_rec.Note("no pet row to load");
                    return;
                }
                pet->SetDeathState(ALIVE);
                pet->SetHealth(pet->GetMaxHealth());
            }

            std::string m_line;
        };

        /**
         * S3683 `hunter-revive-pet-no-corpse`: a cat dies, and its corpse goes as it does when its time is up. The
         * hunter then casts Revive Pet (982).
         *
         * `alive=<pet out after the cast>,health=<percent of its maximum>,near=<within 5 yards of him>`. OK at
         * `alive=1,health=15,near=1`; `alive=0` where the cast needs the corpse.
         */
        class HunterRevivePetNoCorpse : public StagedHunterPetScenario
        {
        public:
            HunterRevivePetNoCorpse()
                : StagedHunterPetScenario("hunter-revive-pet-no-corpse", 3683, "hunterRevivePetNoCorpse") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = HunterPrints();
                AppendPetPrints(prints, FAMILY_CAT);
                return prints;
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p || k >= 2)
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    PetPlan plan;
                    if (Pet* pet = BuildHunterPet(*p, plan))
                    {
                        pet->SetDeathState(JUST_DIED);
                        pet->SetHealth(0);
                        pet->Unsummon(PET_SAVE_AS_CURRENT, p);      // as Pet::Update ends a corpse; saved in the first slot
                        m_buried = !PetOf(*p);
                    }
                }
                else if (k == 1 && !atRead)
                {
                    p->CastSpell(p, kRevivePet, true);              // at once: the cast time is not the question
                }
                else if (k == 1)
                {
                    Pet* pet = PetOf(*p);
                    bool const alive = pet && pet->IsAlive();
                    uint32 const health = alive ? (pet->GetHealth() * 100 + pet->GetMaxHealth() / 2) / pet->GetMaxHealth() : 0;
                    bool const near5 = alive && p->Where().DistanceTo(pet->Where()) < 5.0f;
                    m_line = std::string("alive=") + (alive ? "1" : "0") + ",health=" + std::to_string(health) +
                             ",near=" + (near5 ? "1" : "0");
                    m_rec.Note(m_line);
                    EndSavedPet(*p);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (!m_buried || m_line.empty())
                {
                    return "INVALID(the cat was not built and buried)";
                }
                bool const ok = m_line == "alive=1,health=15,near=1";
                return m_line + (ok ? "(OK: " : "(BUG: ") + "Revive Pet needs no corpse and brings the pet to the hunter)";
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kRevivePet = 982;

            std::string m_line;
            bool m_buried = false;
        };

        /**
         * S2707 `hunter-pet-stamina-buff`: a full cat takes 100 stamina more.
         *
         * `gain=<maximum health more>,full=<0|1>`. OK at `gain=1470,full=1`: 14 a point, x 1.05 of the family's
         * passive, and a full pet stays full.
         */
        class HunterPetStaminaBuff : public CatScenario
        {
        public:
            HunterPetStaminaBuff() : CatScenario("hunter-pet-stamina-buff", 2707, "hunterPetStaminaBuff") {}

        protected:
            uint32 StepCount() const override { return 1; }

            void Act(uint32 /*k*/, Player& p, Pet& pet) override
            {
                HoldOwner(p, 100000, 1.0f);
                pet.UpdateOwnerScaling();
                pet.SetHealth(pet.GetMaxHealth());
                int64 const before = int64(pet.GetMaxHealth());
                pet.HandleStatModifier(UNIT_MOD_STAT_STAMINA, TOTAL_VALUE, 100.0f, true);
                m_line = "gain=" + std::to_string(int64(pet.GetMaxHealth()) - before) +
                         ",full=" + (pet.GetHealth() == pet.GetMaxHealth() ? "1" : "0");
                pet.HandleStatModifier(UNIT_MOD_STAT_STAMINA, TOTAL_VALUE, 100.0f, false);
                m_rec.Note(m_line);
            }

            void Read(uint32 /*k*/, Player& /*p*/, Pet& /*pet*/) override {}

            std::string Verdict() const override
            {
                return Judge(m_line, "gain=1470,full=1", "a point of stamina gives a hunter's pet 14 health");
            }

        private:
            std::string m_line;
        };
    }

    void RegisterHunterPetKeptScenarios(Runner& r)
    {
        r.Register(new HunterPetKeptWhileOut());
        r.Register(new HunterPetHealthTypes());
        r.Register(new HunterPetRevivedPassives());
        r.Register(new HunterPetStaminaBuff());
        r.Register(new HunterRevivePetNoCorpse());
    }
}
