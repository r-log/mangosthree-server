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
#include "combat/ThreatManager.h"

#include <string>
#include <vector>

/**
 * @file ScenariosHunterIntimidation.cpp
 * @brief The scenario of Intimidation (2836).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kIntimidation = 19577;
        constexpr uint32 kIntimidationStun = 24394;
        constexpr uint32 kStrikeBite = 17253;

        /**
         * S2836 `hunter-intimidation`: a Beast Mastery hunter with Intimidation (19577) and a wolf on the Camel. Each
         * read is `<the Camel stunned>:<19577 on the wolf>`. `near`: the wolf 4 yd from the Camel, he casts it.
         * `held`: he casts it there while the wolf itself is stunned.
         * `far`: the wolf 20 yd further off, he casts it, then the wolf is back and a Bite hits. `twice`: the stun
         * taken off and the diminishing returns cleared, a second Bite: stunned. `threat`: the wolf casts the stun
         * (24394) itself, the change of its threat on the Camel. Rows: the world's `spell_threat` row of 24394
         * (threat alone).
         * BUG `near=0:1,held=0:1,far=0:1/1:0,twice=0,threat=2105`;
         * OK `near=1:0,held=0:1,far=0:1/1:0,twice=0,threat=1525`.
         */
        class HunterIntimidation : public BeastScenario
        {
        public:
            HunterIntimidation() : BeastScenario("hunter-intimidation", 2836, "hunterIntimidation") {}

        protected:
            /// None: Intimidation comes with the tree itself.
            std::vector<uint32> BeastTalents() const override { return std::vector<uint32>(); }

            std::vector<SpellPrint> Prints() const override
            {
                return BeastPrints(FAMILY_WOLF, std::vector<SpellPrint>());
            }

            uint32 StepCount() const override { return 4; }

            void Act(Pet& pet, Creature& camel, uint32 k) override
            {
                Player* him = StagedPlayer();
                if (!him)
                {
                    return;
                }
                SetVictim(pet, &camel);
                camel.SetHealth(camel.GetMaxHealth());
                Clear(pet, camel);
                if (k == 1)
                {
                    Intimidate(*him, pet);
                    m_value = "near=" + Held(pet, camel);
                    Clear(pet, camel);
                    bool const stunned = StunPet(pet, camel);
                    Intimidate(*him, pet);
                    m_value += ",held=" + (stunned ? Held(pet, camel) : std::string("unstaged"));
                    pet.Auras().RemoveAurasDueToSpell(kHammerOfJustice);
                    return;
                }
                if (k == 2)
                {
                    float const x = pet.Where().X();
                    float const y = pet.Where().Y();
                    float const z = pet.Where().Z();
                    float const facing = pet.Where().Facing();
                    pet.NearTeleportTo(x, y - 20.0f, Ground(x, y - 20.0f, z), facing);
                    Intimidate(*him, pet);
                    m_value += ",far=" + Held(pet, camel);
                    pet.NearTeleportTo(x, y, z, facing);
                    Bite(pet, camel);
                    m_value += "/" + Held(pet, camel);

                    Clear(pet, camel);
                    Bite(pet, camel);
                    m_value += std::string(",twice=") + (camel.Auras().HasAura(kIntimidationStun) ? "1" : "0");
                    return;
                }
                float const before = camel.Combat().GetThreatManager().getThreat(&pet);
                DropForced();
                ArmStun(pet);
                pet.CastSpell(&camel, kIntimidationStun, true);
                DropForced();
                float const added = camel.Combat().GetThreatManager().getThreat(&pet) - before;
                m_value += ",threat=" + std::to_string(int32(added + 0.5f));
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                return Judged(m_value, "near=1:0,held=0:1,far=0:1/1:0,twice=0,threat=1525",
                              "a pet on its target stuns at once, once a cast and not while it is stunned itself, and "
                              "the stun's threat counts once");
            }

        private:
            static void Clear(Pet& pet, Creature& camel)
            {
                pet.Auras().RemoveAurasDueToSpell(kIntimidation);
                camel.Auras().RemoveAurasDueToSpell(kIntimidationStun);
                camel.Auras().ClearDiminishings();
            }

            static std::string Held(Pet const& pet, Creature const& camel)
            {
                return std::string(camel.Auras().HasAura(kIntimidationStun) ? "1" : "0") + ":" +
                       (pet.Auras().HasAura(kIntimidation) ? "1" : "0");
            }

            /// The wolf's next stun armed to hit: the client's 24394 is of the magic class, so it rolls as a spell does.
            static void ArmStun(Pet& pet)
            {
                Force(pet, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(pet, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
            }

            /// He casts Intimidation, the wolf's stun armed to hit.
            static void Intimidate(Player& him, Pet& pet)
            {
                ReadyAgain(him, kIntimidation);
                SetFocus(him, 100);
                DropForced();
                ArmStun(pet);
                him.CastSpell(&him, kIntimidation, false);
                DropForced();
            }

            /// A Bite that hits, and the stun it may bring armed to hit too.
            static void Bite(Pet& pet, Creature& camel)
            {
                DropForced();
                Force(pet, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                Force(pet, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                Force(pet, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                ArmStun(pet);
                pet.CastSpell(&camel, kStrikeBite, true);
                DropForced();
            }

            std::string m_value;
        };
    }

    void RegisterHunterIntimidationScenarios(Runner& r)
    {
        r.Register(new HunterIntimidation());
    }
}
