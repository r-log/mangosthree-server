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

#include "Harness/Harness.h"
#include "Harness/RecordedScenario.h"
#include "Harness/StagedCasterScenario.h"
#include "Harness/scenarios/mage/MageScenarioHelpers.h"
#include "entities/creature/Pet.h"
#include "entities/motion/MotionMaster.h"
#include "entities/unit/CharmInfo.h"
#include "session/WorldSession.h"
#include "session/handlers/entities/PetHandlers.h"
#include "Opcodes.h"
#include "WorldPacket.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosEnginePetBar.cpp
 * @brief Pet and guardian behaviour shared by every class, driven with a mage's Water Elemental: EnginePetBar (3350).
 */

namespace Harness
{
    using namespace MageScenarios;

    namespace
    {
        /**
         * S3350 `engine-pet-bar`: a staged Frost mage with his Water Elemental on Defensive.
         *  1. A Camel puts Corruption on him, which deals nothing for three seconds: the pet's victim is read.
         *  2. The Passive button, then the bar's Move To at a point eight yards from the pet: how far from the point
         *     the pet stands is read.
         *  3. He is made to summon Feral Spirit's wolves and an Earth Elemental: a wolf's stance, the elemental's stance
         *     whether the elemental holds its creature's addon aura (7941) and whether a damage aura (31884) raises its
         *     damage are read, and they are sent away.
         * The verdict is `victim=A,moved=1,wolf=assist,elemental=aggressive,addon=1,damage=1`.
         */
        class EnginePetBar : public MageFrostPetScenario
        {
        public:
            EnginePetBar() : MageFrostPetScenario("engine-pet-bar", 3350, "bar") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<std::pair<float, float> > ExtraTargets() const override { return { { -2.0f, 8.0f } }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(600), Wait(800), WaitRead(4000, 3500), Wait(600) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = FrostPetPrints();
                prints.push_back({ 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } });
                prints.push_back({ 31884, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 136 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 11 }, { "eff2.EffectSpellClassMask.Flags", 549755813888 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } });
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                Pet* pet = p->GetPet();
                if (k == kDefensiveStep && !atRead)
                {
                    PetAction(p, kDefensiveButton);
                }
                else if (k == kCurseStep)
                {
                    if (atRead)
                    {
                        m_victim = VictimOf(st, pet);
                        m_rec.Note("the pet's victim " + m_victim);
                    }
                    else if (Creature* camel = Get(st.targets[0]))
                    {
                        camel->CastSpell(p, kCorruption, true);
                        // he stays in combat only while something has him on its threat list, as a caster that fights him does
                        camel->Combat().AddThreat(p, 1.0f);
                        camel->Combat().SetInCombatWith(p);
                        m_rec.Note("the Camel casts Corruption at him by call");
                    }
                }
                else if (k == kMoveStep && pet)
                {
                    if (atRead)
                    {
                        float const off = pet->Where().DistanceTo(Geometry::Vector3(m_x, m_y, m_z), false);
                        m_moved = off < 2.0f ? 1 : 0;
                        m_rec.Note("the pet stands " + U(uint32(off)) + " yards from the point");
                    }
                    else
                    {
                        PetAction(p, kPassiveButton);
                        m_x = pet->Where().X() + kMoveYards;
                        m_y = pet->Where().Y();
                        m_z = pet->Where().Z();
                        MoveTo(p, *pet);
                    }
                }
                else if (k == kSummonStep && !atRead)
                {
                    EndPet(p);                      // Feral Spirit is refused to who has a pet
                    ReadGuardians(p);
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(the steps did not run)";
                }
                std::string const value = "victim=" + m_victim + ",moved=" + U(m_moved) + ",wolf=" + m_wolf +
                                          ",elemental=" + m_elemental + ",addon=" + U(m_addon) + ",damage=" + U(m_damageUp);
                std::string const detail = "wanted the Defensive pet on the Camel whose Corruption is on him, the pet at "
                                           "the point of the bar's Move To, the wolves on Assist, the Earth Elemental "
                                           "on Aggressive, holding its addon aura and hitting harder under a damage aura)";
                return value == "victim=A,moved=1,wolf=assist,elemental=aggressive,addon=1,damage=1"
                           ? value + "(OK: " + detail
                           : "BUG(" + value + ": " + detail;
            }

        private:
            /// The bar's Move To as the 4.3.4 client sends it (CGPetInfo::HandleTerrainClick): the pet's guid, the
            /// command word, an empty target guid and the clicked point.
            void MoveTo(Player* p, Pet& pet)
            {
                WorldPacket packet(CMSG_PET_ACTION, 8 + 4 + 8 + 4 * 3);
                packet << pet.GetObjectGuid();
                packet << uint32(kMoveToButton);
                packet << ObjectGuid();
                packet << float(m_x) << float(m_y) << float(m_z);
                PetHandlers::HandlePetAction(*SessionOf(*p), packet);
                m_rec.Note("the client's Move To handed to the pet action handler");
            }

            /// Summons the two kinds of guardian, keeps what a wolf and the elemental start as and sends them away.
            void ReadGuardians(Player* p)
            {
                p->CastSpell(p, kFeralSpirit, true);
                p->CastSpell(p, kEarthElemental, true);
                Pet* wolf = p->FindGuardianWithEntry(kWolfEntry);
                Pet* elemental = p->FindGuardianWithEntry(kElementalEntry);
                m_wolf = StanceOf(wolf);
                m_elemental = StanceOf(elemental);
                m_addon = elemental && elemental->Auras().HasAura(kNatureImmunity) ? 1 : 0;
                if (elemental)
                {
                    float const before = elemental->GetFloatValue(UNIT_FIELD_MINDAMAGE);
                    elemental->CastSpell(elemental, kAvengingWrath, true);
                    m_damageUp = elemental->GetFloatValue(UNIT_FIELD_MINDAMAGE) > before * 1.1f ? 1 : 0;
                    m_rec.Note("the elemental's damage raised by its own damage aura " + U(m_damageUp));
                }
                m_rec.Note("a wolf's stance " + m_wolf + ", the elemental's " + m_elemental + ", its addon aura " +
                           U(m_addon));
                while (Pet* guardian = p->FindGuardianWithEntry(kWolfEntry))
                {
                    guardian->Unsummon(PET_SAVE_AS_DELETED, p);
                }
                if (elemental)
                {
                    elemental->Unsummon(PET_SAVE_AS_DELETED, p);
                }
            }

            static constexpr uint32 kCorruption = 172;
            static constexpr uint32 kFeralSpirit = 51533;
            static constexpr uint32 kEarthElemental = 33663;
            static constexpr uint32 kNatureImmunity = 7941;
            static constexpr uint32 kAvengingWrath = 31884;
            static constexpr uint32 kWolfEntry = 29264;
            static constexpr uint32 kElementalEntry = 15352;
            static constexpr uint32 kDefensiveButton = 0x06000001;
            static constexpr uint32 kPassiveButton = 0x06000000;
            static constexpr uint32 kMoveToButton = 0x07000004;
            static constexpr float kMoveYards = 8.0f;
            static constexpr uint32 kSteps = 4;
            static constexpr uint32 kDefensiveStep = 0;
            static constexpr uint32 kCurseStep = 1;
            static constexpr uint32 kMoveStep = 2;
            static constexpr uint32 kSummonStep = 3;

            std::string m_victim = "unread";
            std::string m_wolf = "unread";
            std::string m_elemental = "unread";
            uint32 m_moved = 0;
            uint32 m_addon = 0;
            uint32 m_damageUp = 0;
            float m_x = 0.0f;
            float m_y = 0.0f;
            float m_z = 0.0f;
        };
    }

    void RegisterEnginePetBarScenarios(Runner& r)
    {
        r.Register(new EnginePetBar());
    }
}
