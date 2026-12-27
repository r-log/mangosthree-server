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

#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"
#include "data/dbc/SharedDefines.h"
#include "entities/creature/Pet.h"

#include <string>
#include <vector>

/**
 * @file ScenariosHunterMastersCall.cpp
 * @brief Master's Call, Scatter Shot's cancel and a pet's debuff beside Faerie Fire (2622).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2622 `hunter-masters-call-and-scatter`: a level 85 orc hunter with a pet, a friend and a Camel. Four steps:
         *  - the friend rooted: Master's Call on him;
         *  - the friend and the pet rooted: Master's Call again (a rooted pet cannot charge, so this one reads the pet);
         *  - Auto Shot and the melee attack running at the Camel ten yards off: Scatter Shot;
         *  - Faerie Fire on the Camel, then the pet's Demoralizing Roar put on it and taken off: the Faerie Fire state.
         *
         * `friend=<free|rooted>:<ms of 54216>,pet=<free|rooted>:<ms of 62305>,auto=<running|stopped>,
         * melee=<running|stopped>,faerie=<kept|lost>`. OK at
         * `friend=free:4000,pet=free:4000,auto=stopped,melee=stopped,faerie=kept`.
         */
        class HunterMastersCall : public HunterProofScenario
        {
        public:
            HunterMastersCall()
                : HunterProofScenario("hunter-masters-call-and-scatter", 2622, "hunterMastersCallAndScatter") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kMastersCall, kScatterShot }; }

            uint32 PetEntry() const override { return kPetEntry; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kActMs), Wait(kActMs), Wait(kActMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
// 53271: 49 fields, fnv 75bb19c4
{ 53271, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 54216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 268435456 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 77 }, { "eff1.EffectBasePoints", 56651 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 5 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54216: 72 fields, fnv c2d71cb3
{ 54216, { { "eff0.present", 1 }, { "eff0.Effect", 96 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 7 }, { "eff2.ImplicitTarget_0", 21 }, { "eff2.EffectIndex", 2 } } },
// 62305: 49 fields, fnv f57588d2
{ 62305, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 19503: 72 fields, fnv 2af1b3fd
{ 19503, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 5 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 2 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 37506 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 37506: 26 fields, fnv 486cb2c3
{ 37506, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 75: 26 fields, fnv 7bac6bf5
{ 75, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91565: 49 fields, fnv f0db3011
{ 91565, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", -4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 25 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50256: 26 fields, fnv 6d1a5bc0
{ 50256, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 339: 26 fields, fnv 73d36d68
{ 339, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 26 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Pet* pet = p->GetPet();
                if (!pet)
                {
                    return;
                }
                if (!atRead)
                {
                    Act(st, k, *p, *pet, *camel);
                    return;
                }
                Mark(st, k, true);
                if (k == 0 && m_friend)
                {
                    m_friendRead = Freed(*m_friend, kMastersCallImmunity);
                }
                else if (k == 1)
                {
                    m_petRead = Freed(*pet, kPetImmunity);
                }
                else if (k == 2)
                {
                    m_autoRead = AutoShotOn(*p) ? "running" : "stopped";
                    m_meleeRead = p->getVictim() ? "running" : "stopped";
                }
                else if (k == 3)
                {
                    m_value = "friend=" + m_friendRead + ",pet=" + m_petRead + ",auto=" + m_autoRead +
                              ",melee=" + m_meleeRead + ",faerie=" + m_faerieRead;
                    m_rec.Note(m_value);
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged)
                {
                    return m_value + "(BUG: a root, the running attacks or the Faerie Fire state were not staged)";
                }
                bool const ok = m_value == "friend=free:4000,pet=free:4000,auto=stopped,melee=stopped,faerie=kept";
                std::string const detail = "Master's Call frees the friend and the pet for 4 s, Scatter Shot stops "
                                           "both attacks and Faerie Fire's state stays";
                return m_value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kMastersCall = 53271;
            static constexpr uint32 kMastersCallImmunity = 54216;
            static constexpr uint32 kPetImmunity = 62305;
            static constexpr uint32 kScatterShot = 19503;
            static constexpr uint32 kFaerieFire = 91565;
            static constexpr uint32 kDemoralizingRoar = 50256;
            static constexpr uint32 kRoots = 339;           ///< Entangling Roots
            static constexpr uint32 kPetEntry = 510;        ///< a creature with pet level stats
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 4;
            static constexpr float kScatterRange = 10.0f;

            /// `rooted` or `free`, and the longest time of the immunity `spell` on `unit`; -1 without it.
            static std::string Freed(Unit const& unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit.Auras().GetSpellAuraHolder(spell);
                return std::string(Holds(&unit, kRoots) ? "rooted" : "free") + ":" +
                       std::to_string(holder ? holder->GetAuraMaxDuration() : -1);
            }

            void Act(St& st, uint32 k, Player& p, Pet& pet, Creature& camel)
            {
                Mark(st, k, false);
                if (k == 0)
                {
                    // the pet on his other side, clear of the friend's place
                    float const x = p.Where().X();
                    float const y = p.Where().Y() - kFriendSide;
                    pet.NearTeleportTo(x, y, Ground(x, y, p.Where().Z()), p.Where().Facing());
                    m_friend = FriendCaster(CLASS_WARRIOR);
                    if (!m_friend)
                    {
                        m_staged = false;
                        return;
                    }
                    PutAura(m_friend, kRoots, &camel);
                    m_staged = m_staged && Holds(m_friend, kRoots);
                    ReadyCast(p, kMastersCall);
                    p.CastSpell(m_friend, kMastersCall, false);
                }
                else if (k == 1 && m_friend)
                {
                    pet.Auras().RemoveAurasDueToSpell(kPetImmunity);
                    m_friend->Auras().RemoveAurasDueToSpell(kMastersCallImmunity);
                    PutAura(m_friend, kRoots, &camel);
                    PutAura(&pet, kRoots, &camel);
                    m_staged = m_staged && Holds(&pet, kRoots) && Holds(m_friend, kRoots);
                    ReadyCast(p, kMastersCall);
                    p.CastSpell(m_friend, kMastersCall, false);
                }
                else if (k == 2)
                {
                    PlaceTarget(p, camel, kScatterRange);
                    bool const shooting = StartAutoShot(p, camel);
                    p.Combat().Attack(&camel, true);
                    m_staged = m_staged && shooting && p.getVictim() == &camel;
                    ReadyCast(p, kScatterShot);
                    ArmShot(p, Combat::ForcedOutcome::Hit);
                    p.CastSpell(&camel, kScatterShot, false);
                    m_staged = m_staged && Holds(&camel, kScatterShot);
                }
                else if (k == 3 && m_friend)
                {
                    PutAura(&camel, kFaerieFire, m_friend);
                    m_staged = m_staged && camel.Auras().HasAuraState(AURA_STATE_FAERIE_FIRE);
                    PutAura(&camel, kDemoralizingRoar, &pet);
                    m_staged = m_staged && Holds(&camel, kDemoralizingRoar);
                    camel.Auras().RemoveAurasDueToSpell(kDemoralizingRoar);
                    m_faerieRead = camel.Auras().HasAuraState(AURA_STATE_FAERIE_FIRE) ? "kept" : "lost";
                }
            }

            Player* m_friend = NULL;
            bool m_staged = true;
            std::string m_friendRead = "unread";
            std::string m_petRead = "unread";
            std::string m_autoRead = "unread";
            std::string m_meleeRead = "unread";
            std::string m_faerieRead = "unread";
            std::string m_value;
        };
    }

    void RegisterHunterMastersCallScenarios(Runner& r)
    {
        r.Register(new HunterMastersCall());
    }
}
