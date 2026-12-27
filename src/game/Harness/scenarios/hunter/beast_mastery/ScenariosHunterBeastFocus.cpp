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
#include "persistence/characters/pets/PetRepository.h"

#include <memory>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterBeastFocus.cpp
 * @brief The scenarios of Fervor (2830) and of Glyph of Lesser Proportion (2831).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kFervor = 82726;
        constexpr uint32 kLesserProportionGlyph = 57870;

        /**
         * S2830 `hunter-fervor`: a Beast Mastery hunter with Fervor (82726) and a wolf, both at 10 focus. He casts
         * Fervor and both focus are read at once; with both at 10 again and Fervor's own cooldown cleared he casts it
         * again; then the wolf is dead and he casts it a third time. `both=<his>/<pet's>,again=<his>/<pet's>,
         * dead=<the cast's answer>:<his>`.
         * BUG `both=60/10,again=60/10,dead=ok:60`; OK `both=60/60,again=60/60,dead=ok:60`.
         */
        class HunterFervor : public BeastScenario
        {
        public:
            HunterFervor() : BeastScenario("hunter-fervor", 2830, "hunterFervor") {}

        protected:
            std::vector<uint32> BeastTalents() const override { return { kFervor }; }

            std::vector<SpellPrint> Prints() const override
            {
                return BeastPrints(FAMILY_WOLF, std::vector<SpellPrint>());
            }

            uint32 StepCount() const override { return 2; }

            void Act(Pet& pet, Creature& /*camel*/, uint32 /*k*/) override
            {
                Player* him = StagedPlayer();
                if (!him)
                {
                    return;
                }
                std::string const first = Fervor(*him, pet);
                m_value = "both=" + first + ",again=" + Fervor(*him, pet);

                pet.SetHealth(0);
                pet.SetDeathState(JUST_DIED);
                ReadyAgain(*him, kFervor);
                SetFocus(*him, 10);
                SpellEntry const* info = sSpellStore.LookupEntry(kFervor);
                std::string answer = "no-spell";
                if (info)
                {
                    std::unique_ptr<Spell> probe(new Spell(him, info, false));
                    probe->m_targets.setUnitTarget(him);
                    SpellCastResult const result = probe->CheckCast(true);
                    answer = result == SPELL_CAST_OK ? "ok" : "result" + std::to_string(int32(result));
                    him->CastSpell(him, kFervor, false);
                }
                m_value += ",dead=" + answer + ":" + std::to_string(FocusOf(*him));
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                return Judged(m_value, "both=60/60,again=60/60,dead=ok:60",
                              "Fervor gives his pet its 50 focus as well, every time, and a dead pet none");
            }

        private:
            /// Both at 10 focus, Fervor ready and cast; `<his>/<pet's>` read at once.
            static std::string Fervor(Player& him, Pet& pet)
            {
                ReadyAgain(him, kFervor);
                SetFocus(him, 10);
                SetPetFocus(pet, 10);
                him.CastSpell(&him, kFervor, false);
                return std::to_string(FocusOf(him)) + "/" + std::to_string(PetFocus(pet));
            }

            std::string m_value;
        };

        /**
         * S2831 `hunter-lesser-proportion`: the wolf's object scale in percent of its scale without Glyph of Lesser
         * Proportion (57870): that of a first wolf, built without the glyph and ended. Then the glyph is put on him
         * and a wolf is built, its pet auras cast as a loaded pet's are; the glyph is taken off him; it is put on
         * again, and the wolf's auras are saved: whether Lesser Proportion (57894) is one of the saved rows, with which
         * a wolf called without the glyph would stay small.
         * `built=<p>,off=<p>,on=<p>,saved=<yes|no>`. Rows: the world's `spell_pet_auras` row of 57870.
         * BUG `built=100,off=100,on=100,saved=no`; OK `built=90,off=100,on=90,saved=no`.
         */
        class HunterLesserProportion : public BeastScenario
        {
        public:
            HunterLesserProportion()
                : BeastScenario("hunter-lesser-proportion", 2831, "hunterLesserProportion") {}

        protected:
            std::vector<uint32> BeastTalents() const override { return std::vector<uint32>(); }

            std::vector<SpellPrint> Prints() const override
            {
                return BeastPrints(FAMILY_WOLF, std::vector<SpellPrint>());
            }

            uint32 StepCount() const override { return 4; }

            void Act(Pet& pet, Creature& /*camel*/, uint32 k) override
            {
                Player* him = StagedPlayer();
                if (!him)
                {
                    return;
                }
                if (k == 1)
                {
                    m_bare = Scale(pet);
                    EndPet(*him);                               // `pet` is gone from here on
                    PutAura(him, kLesserProportionGlyph);
                    PetPlan plan;
                    plan.family = FAMILY_WOLF;
                    if (Pet* built = BuildHunterPet(*him, plan))
                    {
                        built->CastPetAuras(true);
                        m_value = "built=" + Percent(*built);
                    }
                    return;
                }
                if (k == 2)
                {
                    him->Auras().RemoveAurasDueToSpell(kLesserProportionGlyph);
                    m_value += ",off=" + Percent(pet);
                    return;
                }
                PutAura(him, kLesserProportionGlyph);
                m_value += ",on=" + Percent(pet) + ",saved=" + (Saves(*him, pet, kLesserProportion) ? "yes" : "no");
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                return Judged(m_value, "built=90,off=100,on=90,saved=no",
                              "his pet is a tenth smaller for as long as he has the glyph");
            }

        private:
            static constexpr uint32 kLesserProportion = 57894;

            static float Scale(Pet const& pet) { return pet.GetFloatValue(OBJECT_FIELD_SCALE_X); }

            /// Whether a save of the pet's auras writes a row of `spell`; the rows are deleted again.
            static bool Saves(Player& him, Pet& pet, uint32 spell)
            {
                uint32 const number = pet.GetCharmInfo()->GetPetNumber();
                pet._SaveAuras(him.GetPetCache());
                bool found = false;
                for (PetCacheAura const& row : him.GetPetCache().Auras(number))
                {
                    found = found || row.spell == spell;
                }
                PetRepository::DeleteAuras(number);
                him.GetPetCache().ErasePet(number);
                return found;
            }

            std::string Percent(Pet const& pet) const
            {
                return std::to_string(m_bare > 0.0f ? uint32(100.0f * Scale(pet) / m_bare + 0.5f) : 0u);
            }

            float m_bare = 0.0f;
            std::string m_value;
        };
    }

    void RegisterHunterBeastFocusScenarios(Runner& r)
    {
        r.Register(new HunterFervor());
        r.Register(new HunterLesserProportion());
    }
}
