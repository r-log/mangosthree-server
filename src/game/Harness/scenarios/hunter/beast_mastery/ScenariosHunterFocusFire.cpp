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
#include "entities/player/pets/PlayerPetCache.h"

#include <memory>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterFocusFire.cpp
 * @brief The scenarios of Focus Fire (2842) and of what One with Nature adds to Aspect of the Fox (2843).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kFrenzyTalent = 19623;
        constexpr uint32 kFrenzyEffect = 19615;
        constexpr uint32 kFocusFire = 82692;
        constexpr uint32 kFocusFireReady = 88843;
        constexpr uint32 kBite = 17253;
        constexpr uint32 kOneWithNature = 82684;

        /// The hunter's scenarios' count of the auras put on.
        struct HunterAuras : HunterProofScenario
        {
            using HunterProofScenario::AurasSince;
        };

        /**
         * S2842 `hunter-focus-fire`: a Beast Mastery hunter with Frenzy (19623) and Focus Fire (82692) and a wolf,
         * whose Bites stack Frenzy Effect. Read: whether the button's light (88843) is on him after four Bites and
         * after five; how often it was put on him, two more Bites included; then Focus Fire: its ranged haste, the
         * pet's focus gained from 10, the stacks left, the light; then two fresh stacks and Focus Fire again; then
         * the cast's answer with no stack; then with five stacks again Frenzy Effect taken off: the light; with five
         * stacks again the wolf dismissed: the light, and the cast's answer with no pet. Last a second wolf with five
         * stacks, abandoned: the light before and after.
         * BUG `four=no,five=no,lit=0,haste=3/3,focus=0/0,left=5/2,light=no,bare=ok,alone=ok,ends=no,dismissed=no,
         * abandoned=no/no`;
         * OK `four=no,five=yes,lit=1,haste=15/6,focus=20/8,left=0/0,light=no,bare=not-now,alone=no-pet,ends=no,
         * dismissed=no,abandoned=yes/no`.
         */
        class HunterFocusFire : public BeastScenario
        {
        public:
            HunterFocusFire() : BeastScenario("hunter-focus-fire", 2842, "hunterFocusFire") {}

        protected:
            std::vector<uint32> BeastTalents() const override { return { kFrenzyTalent, kFocusFire }; }

            std::vector<SpellPrint> Prints() const override
            {
                return BeastPrints(FAMILY_WOLF, std::vector<SpellPrint>());
            }

            uint32 StepCount() const override { return 3; }

            void Act(Pet& pet, Creature& camel, uint32 k) override
            {
                Player* him = StagedPlayer();
                if (!him)
                {
                    return;
                }
                if (k == 2)
                {
                    Bite(pet, camel, 5);
                    m_value += std::string(",abandoned=") + Lit(*him);
                    EndSavedPet(*him);                          // `pet` is gone from here on
                    m_value += std::string("/") + Lit(*him);
                    return;
                }
                size_t const from = m_rec.Packets().size();
                Bite(pet, camel, 4);
                m_value = std::string("four=") + Lit(*him);
                Bite(pet, camel, 1);
                m_value += std::string(",five=") + Lit(*him);
                Bite(pet, camel, 2);
                m_value += ",lit=" + std::to_string(HunterAuras::AurasSince(m_rec, from, kFocusFireReady));

                Fired const first = Fire(*him, pet);
                std::string const light = Lit(*him);
                pet.Auras().RemoveAurasDueToSpell(kFrenzyEffect);
                Bite(pet, camel, 2);
                Fired const second = Fire(*him, pet);
                m_value += ",haste=" + first.haste + "/" + second.haste + ",focus=" + first.focus + "/" + second.focus +
                           ",left=" + first.left + "/" + second.left + ",light=" + light;

                pet.Auras().RemoveAurasDueToSpell(kFrenzyEffect);
                std::string const bare = Answer(*him);
                Bite(pet, camel, 5);
                pet.Auras().RemoveAurasDueToSpell(kFrenzyEffect);
                std::string const ends = Lit(*him);
                Bite(pet, camel, 5);
                uint32 const number = pet.GetCharmInfo() ? pet.GetCharmInfo()->GetPetNumber() : 0;
                pet.Unsummon(PET_SAVE_NOT_IN_SLOT, him);        // `pet` is gone from here on
                Pet::DeleteFromDB(number);
                him->GetPetCache().ErasePet(number);
                m_value += ",bare=" + bare + ",alone=" + Answer(*him) + ",ends=" + ends + ",dismissed=" + Lit(*him);

                PetPlan plan;
                plan.family = FAMILY_WOLF;
                BuildHunterPet(*him, plan);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                return Judged(m_value,
                              "four=no,five=yes,lit=1,haste=15/6,focus=20/8,left=0/0,light=no,bare=not-now,"
                              "alone=no-pet,ends=no,dismissed=no,abandoned=yes/no",
                              "Focus Fire takes every stack of Frenzy: 3% ranged haste and 4 focus for the pet each");
            }

        private:
            struct Fired
            {
                std::string haste;
                std::string focus;
                std::string left;
            };

            static void Bite(Pet& pet, Creature& camel, uint32 times)
            {
                for (uint32 n = 0; n < times; ++n)
                {
                    Strike(pet, camel, kBite, false);
                }
            }

            static char const* Lit(Player& him) { return him.Auras().HasAura(kFocusFireReady) ? "yes" : "no"; }

            /// Focus Fire ready and cast with the pet at 10 focus; what it left, read at once.
            static Fired Fire(Player& him, Pet& pet)
            {
                ReadyAgain(him, kFocusFire);
                SetPetFocus(pet, 10);
                him.CastSpell(&him, kFocusFire, false);
                Fired read;
                read.haste = std::to_string(PercentOf(him, kFocusFire));
                read.focus = std::to_string(int32(PetFocus(pet)) - 10);
                read.left = std::to_string(StacksOf(pet, kFrenzyEffect));
                return read;
            }

            /// The cast check of a Focus Fire that is ready, with nothing cast.
            static std::string Answer(Player& him)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(kFocusFire);
                if (!info)
                {
                    return "no-spell";
                }
                ReadyAgain(him, kFocusFire);
                std::unique_ptr<Spell> probe(new Spell(&him, info, false));
                probe->m_targets.setUnitTarget(&him);
                SpellCastResult const result = probe->CheckCast(true);
                switch (result)
                {
                    case SPELL_CAST_OK:
                        return "ok";
                    case SPELL_FAILED_NO_PET:
                        return "no-pet";
                    case SPELL_FAILED_CANT_DO_THAT_RIGHT_NOW:
                        return "not-now";
                    default:
                        return "result" + std::to_string(int32(result));
                }
            }

            std::string m_value;
        };

        /**
         * S2843 `hunter-fox-nature`: a Beast Mastery hunter at 10 focus under Aspect of the Fox whom the Camel hits
         * once, without and then with One with Nature (82684, put on him as its passive): the focus the hit gave him,
         * read at once. `plain=<n>,nature=<n>`.
         * BUG `plain=2,nature=2`; OK `plain=2,nature=5`.
         */
        class HunterFoxNature : public BeastScenario
        {
        public:
            HunterFoxNature() : BeastScenario("hunter-fox-nature", 2843, "hunterFoxNature") {}

        protected:
            bool TakesDamage() const override { return true; }      // the Camel hits him

            std::vector<uint32> BeastTalents() const override { return std::vector<uint32>(); }

            std::vector<SpellPrint> Prints() const override
            {
                return BeastPrints(FAMILY_WOLF, std::vector<SpellPrint>());
            }

            uint32 StepCount() const override { return 2; }

            void Act(Pet& /*pet*/, Creature& camel, uint32 /*k*/) override
            {
                Player* him = StagedPlayer();
                if (!him || !WearAspect(*him, kAspectFox))
                {
                    return;
                }
                std::string const plain = Gained(*him, camel);
                PutAura(him, kOneWithNature);
                m_value = "plain=" + plain + ",nature=" + Gained(*him, camel);
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                return Judged(m_value, "plain=2,nature=5",
                              "One with Nature adds its 3 to the focus a hit under Aspect of the Fox gives");
            }

        private:
            /// The focus one landed white swing of the Camel gives him from 10; "miss" when it did not land.
            static std::string Gained(Player& him, Creature& camel)
            {
                him.SetHealth(him.GetMaxHealth());
                SetFocus(him, 10);
                uint32 const health = him.GetHealth();
                DropForced();
                Force(camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                CamelDamage(camel, 100);
                camel.Combat().AttackerStateUpdate(&him);
                camel.Combat().AttackStop();
                DropForced();
                him.Combat().AttackStop();
                return him.GetHealth() < health ? std::to_string(int32(FocusOf(him)) - 10) : std::string("miss");
            }

            std::string m_value;
        };
    }

    void RegisterHunterFocusFireScenarios(Runner& r)
    {
        r.Register(new HunterFocusFire());
        r.Register(new HunterFoxNature());
    }
}
