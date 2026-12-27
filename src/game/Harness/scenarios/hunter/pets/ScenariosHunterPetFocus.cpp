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

#include <cmath>
#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterPetFocus.cpp
 * @brief The focus of a hunter's pet: how fast it comes back (2660), the two fields its client counts with (2661), its
 * maximum with Kindred Spirits (2662) and what a called pet starts with (2663).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kBestialDiscipline = 82687;    ///< third rank: +30 on the passive 19589
        constexpr uint32 kKindredSpirits = 56315;       ///< second rank: +10 maximum focus, his and his pet's
        constexpr uint32 kCallPet = 883;
        constexpr uint32 kTamed = 13481;
        constexpr uint32 kTameChannel = 1515;           ///< Tame Beast, what triggers 13481
        constexpr float kHaste = 0.8f;

        /// What the four share: the prints of a cat and of the spells they stage.
        class HunterPetFocusScenario : public StagedHunterPetScenario
        {
        public:
            HunterPetFocusScenario(char const* name, int order, char const* ownCategory)
                : StagedHunterPetScenario(name, order, ownCategory) {}

        protected:
            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> const staged =
                {
// 883: 26 fields, fnv ac9bef40
{ 883, { { "eff0.present", 1 }, { "eff0.Effect", 56 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 32 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 13481: 26 fields, fnv 38f176c1
{ 13481, { { "eff0.present", 1 }, { "eff0.Effect", 55 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1065353216 }, { "eff0.ImplicitTarget_0", 77 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56315: 49 fields, fnv 872ca0fa
{ 56315, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 35 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectSpellClassMask.Flags2", 8388608 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 82687: 26 fields, fnv a5c752c5
{ 82687, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 536870912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                std::vector<SpellPrint> prints = HunterPrints(staged);
                AppendPetPrints(prints, FAMILY_CAT);
                return prints;
            }

            /// A cat of the hunter's, the one before it ended first.
            Pet* NewCat(Player& p)
            {
                EndPet(p);
                return BuildHunterPet(p, PetPlan());
            }

            /// The value each step kept, joined by `,` as `name=value`; BUG when a step kept none.
            std::string Line(std::vector<char const*> const& names, std::string const& wanted,
                             char const* meaning) const
            {
                EndForced();
                std::string value;
                for (size_t k = 0; k < names.size(); ++k)
                {
                    std::map<std::string, std::string>::const_iterator const i = m_kept.find(names[k]);
                    if (i == m_kept.end())
                    {
                        return std::string("BUG(no ") + names[k] + " was read)";
                    }
                    value += (k ? "," : "") + i->first + "=" + i->second;
                }
                return value + (value == wanted ? "(OK: " : "(BUG: ") + meaning + ")";
            }

            void Keep(char const* name, std::string const& value)
            {
                m_kept[name] = value;
                m_rec.Note(std::string(name) + "=" + value);
            }

            std::map<std::string, std::string> m_kept;
        };

        /**
         * S2660 `hunter-pet-focus-rate`: a cat whose focus is set to 0 and read 7.8 s later, to the nearest 5: idle;
         * held in combat with the Camel; with the hunter's and its own cast haste at 0.8; and a new one of a hunter
         * with Bestial Discipline (82687). One step reads the first payment, made by one call of its regeneration pass
         * for 400 ms.
         *
         * OK at `idle=40,combat=40,step=2,haste=40,talent=50`: 5 a second in steps of 2, haste nothing, the talent 1.5
         * a second.
         */
        class HunterPetFocusRate : public HunterPetFocusScenario
        {
        public:
            HunterPetFocusRate() : HunterPetFocusScenario("hunter-pet-focus-rate", 2660, "hunterPetFocusRate") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Span(), Span(), Wait(kShortMs), Span(), Span() };
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || k >= 5)
                {
                    return;
                }
                static char const* const names[5] = { "idle", "combat", "step", "haste", "talent" };
                Pet* pet = PetOf(*p);
                if (atRead)
                {
                    if (pet && k != 2)
                    {
                        bool const combatLost = k == 1 && !pet->IsInCombat();
                        Keep(names[k], combatLost ? std::string("no-combat") : U((PetFocus(*pet) + 2) / 5 * 5));
                    }
                    if (k == 4)
                    {
                        EndPet(*p);
                        p->removeSpell(kBestialDiscipline, false, false);
                    }
                    return;
                }
                if (k == 0)
                {
                    pet = NewCat(*p);
                }
                else if (k == 4)
                {
                    p->learnSpell(kBestialDiscipline, false);
                    pet = NewCat(*p);
                }
                if (!pet)
                {
                    return;
                }
                if (k == 1)
                {
                    camel->Combat().AddThreat(pet, 100.0f);
                    pet->Combat().SetInCombatWith(camel);
                    camel->Combat().SetInCombatWith(pet);
                }
                if (k == 3)
                {
                    HoldOwner(*p, p->GetMaxHealth(), kHaste);
                    pet->SetFloatValue(UNIT_MOD_CAST_HASTE, kHaste);
                }
                SetPetFocus(*pet, 0);
                if (k == 2)
                {
                    pet->RegenerateAll(400);
                    Keep(names[k], U(PetFocus(*pet)));
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                return Line({ "idle", "combat", "step", "haste", "talent" },
                            "idle=40,combat=40,step=2,haste=40,talent=50",
                            "5 a second in small steps, in and out of combat, haste nothing, Bestial Discipline 1.5");
            }

        private:
            static constexpr uint32 kShortMs = 1500;

            /// 7.8 s: 19 or 20 payments, 38 or 40 focus at 5 a second, 49 to 52 at 6.5.
            static Step Span() { return WaitRead(8000, 7800); }
        };

        /**
         * S2661 `hunter-pet-focus-field`: the flat modifier of focus of a cat and its interrupted one (at focus's
         * index, the first), read 1 s after it is made: without talent, then a new one of a hunter with Bestial
         * Discipline (82687); and whether the second holds UNIT_FLAG2_REGENERATE_POWER, without which its client does
         * not count with those fields. OK at `none=0.0,regen=1,talent=1.5`; a pair that differs is printed as both.
         */
        class HunterPetFocusField : public HunterPetFocusScenario
        {
        public:
            HunterPetFocusField() : HunterPetFocusScenario("hunter-pet-focus-field", 2661, "hunterPetFocusField") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(kActMs, kReadMs), WaitRead(kActMs, kReadMs) };
            }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p || k >= 2)
                {
                    return;
                }
                if (!atRead)
                {
                    if (k == 1)
                    {
                        p->learnSpell(kBestialDiscipline, false);
                    }
                    if (Pet* pet = NewCat(*p))
                    {
                        SetPetFocus(*pet, 0);
                    }
                    return;
                }
                if (Pet* pet = PetOf(*p))
                {
                    std::string const flat = Tenth(pet->GetFloatValue(UNIT_FIELD_POWER_REGEN_FLAT_MODIFIER));
                    std::string const held =
                        Tenth(pet->GetFloatValue(UNIT_FIELD_POWER_REGEN_INTERRUPTED_FLAT_MODIFIER));
                    Keep(k ? "talent" : "none", flat == held ? flat : flat + "/" + held);
                    Keep("regen", pet->HasFlag(UNIT_FIELD_FLAGS_2, UNIT_FLAG2_REGENERATE_POWER) ? "1" : "0");
                }
                EndPet(*p);
                if (k == 1)
                {
                    p->removeSpell(kBestialDiscipline, false, false);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                return Line({ "none", "regen", "talent" }, "none=0.0,regen=1,talent=1.5",
                            "the client counts with the flat field, which holds what Bestial Discipline adds");
            }

        private:
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kReadMs = 1000;         ///< the first payment, at 400 ms, writes the field

            static std::string Tenth(float value)
            {
                char text[16];
                std::snprintf(text, sizeof(text), "%.1f", value);
                return text;
            }
        };

        /**
         * S2662 `hunter-pet-focus-max`: the maximum focus of a cat of a hunter who knew Kindred Spirits (56315) when
         * it was made; of one made without it, after he learns it; and of that one after he loses it again.
         *
         * OK at `built=110,late=110,off=100`. The last two need a pet passive whose amount follows its owner's talents.
         */
        class HunterPetFocusMax : public HunterPetFocusScenario
        {
        public:
            HunterPetFocusMax() : HunterPetFocusScenario("hunter-pet-focus-max", 2662, "hunterPetFocusMax") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs), Wait(kActMs) }; }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p || k >= 3)
                {
                    return;
                }
                static char const* const names[3] = { "built", "late", "off" };
                if (!atRead)
                {
                    if (k == 0)
                    {
                        p->learnSpell(kKindredSpirits, false);
                        NewCat(*p);
                    }
                    else if (k == 1)
                    {
                        EndPet(*p);
                        p->removeSpell(kKindredSpirits, false, false);
                        if (NewCat(*p))
                        {
                            p->learnSpell(kKindredSpirits, false);
                        }
                    }
                    else
                    {
                        p->removeSpell(kKindredSpirits, false, false);
                    }
                    return;
                }
                if (Pet* pet = PetOf(*p))
                {
                    Keep(names[k], U(pet->GetMaxPower(POWER_FOCUS)));
                }
                if (k == 2)
                {
                    EndPet(*p);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                return Line({ "built", "late", "off" }, "built=110,late=110,off=100",
                            "Kindred Spirits' 10 comes and goes with the talent");
            }

        private:
            static constexpr uint32 kActMs = 1500;
        };

        /**
         * S2663 `hunter-pet-focus-called`: a cat of level 85 tamed by 13481 (its row saved), its focus set to 10 and
         * the pet dismissed, then called back by Call Pet 1 (883). OK at `called=100`; the row is deleted with the pet.
         */
        class HunterPetFocusCalled : public HunterPetFocusScenario
        {
        public:
            HunterPetFocusCalled() : HunterPetFocusScenario("hunter-pet-focus-called", 2663, "hunterPetFocusCalled") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kActMs), Wait(kActMs) }; }

            void ReadOwn(St& /*st*/, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p || k >= 3)
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    Tame(*p);
                }
                else if (k == 1 && !atRead)
                {
                    if (Pet* pet = PetOf(*p))
                    {
                        m_rec.Note("dismissed at " + U(SetPetFocus(*pet, 10)) + " focus");
                        pet->Unsummon(PET_SAVE_NOT_IN_SLOT, p);
                        m_dismissed = true;
                    }
                }
                else if (k == 2 && !atRead)
                {
                    if (m_dismissed && !PetOf(*p))
                    {
                        ReadyAgain(*p, kCallPet);
                        p->CastSpell(p, kCallPet, true);
                    }
                }
                else if (k == 2)
                {
                    if (Pet* pet = PetOf(*p))
                    {
                        Keep("called", U(PetFocus(*pet)));
                    }
                    EndSavedPet(*p);
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                return Line({ "called" }, "called=100", "a called pet starts with full focus");
            }

        private:
            static constexpr uint32 kActMs = 1500;

            /// A wild cat spawned in front of him and tamed by 13481, as the end of Tame Beast casts it.
            void Tame(Player& p)
            {
                uint32 const entry = EntryOf(FAMILY_CAT);
                float const facing = p.Where().Facing();
                float const x = p.Where().X() + 4.0f * std::cos(facing);
                float const y = p.Where().Y() + 4.0f * std::sin(facing);
                Load(x, y);
                Creature* beast = SpawnTarget(entry, 85, x, y, Ground(x, y, p.Where().Z()), facing);
                SpellEntry const* channel = sSpellStore.LookupEntry(kTameChannel);
                if (!beast || !channel)
                {
                    m_rec.Note("no beast to tame: creature " + U(entry));
                    return;
                }
                p.CastSpell(beast, kTamed, true, NULL, NULL, ObjectGuid(), channel);
            }

            bool m_dismissed = false;
        };
    }

    void RegisterHunterPetFocusScenarios(Runner& r)
    {
        r.Register(new HunterPetFocusRate());
        r.Register(new HunterPetFocusField());
        r.Register(new HunterPetFocusMax());
        r.Register(new HunterPetFocusCalled());
    }
}
