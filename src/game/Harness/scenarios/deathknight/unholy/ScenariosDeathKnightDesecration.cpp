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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"

#include "entities/unit/DynamicObject.h"
#include "entities/unit/UnitCasting.h"

#include <cmath>
#include <cstdlib>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightDesecration.cpp
 * @brief The scenario of Desecration (2347).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2347 `deathknight-desecration`: a level 85 human death knight with a two-hander and a Camel three yards
         * ahead. The talent is put on him by a triggered self cast, rank 1 (55666) first, then rank 2 (55667) alone.
         * Every strike is forced to hit and not to crit; the grounds and the slow are taken off before each step but
         * the second of `moved`.
         *  - `one`, `two`: at rank 1 and at rank 2 the Camel's slow after Plague Strike, Scourge Strike, Necrotic
         *    Strike and Festering Strike;
         *  - `grounds`: the grounds of his that stand after two Plague Strikes;
         *  - `immune`: a ground after a Plague Strike on the Camel while it holds Hand of Freedom (1044), which
         *    makes it immune to slows;
         *  - `moved`: at rank 2 the Camel's slow after a Plague Strike, a move of him and the Camel 15 yards on, out of
         *    that ground, and a second Plague Strike.
         *
         * OK at `one=25/25/25/0,two=50/50/50/0,grounds=2,immune=no,moved=50`.
         */
        class DeathKnightDesecration : public DeathKnightProofScenario
        {
        public:
            DeathKnightDesecration()
                : DeathKnightProofScenario("deathknight-desecration", 2347, "deathknightDesecration") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kActMs, kReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 55666: 26 fields, fnv c8ce6e97
{ 55666, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 55741 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55667: 26 fields, fnv c44a66c8
{ 55667, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 68766 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55741: 26 fields, fnv 615444dd
{ 55741, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectRadiusIndex_0", 37 }, { "eff0.ImplicitTarget_0", 28 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 68766: 26 fields, fnv 853875f1
{ 68766, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.EffectRadiusIndex_0", 37 }, { "eff0.ImplicitTarget_0", 28 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 45462: 72 fields, fnv abc4dd2e
{ 45462, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 125 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 55078 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 55090: 72 fields, fnv e49e10dc
{ 55090, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 340 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 18 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 73975: 72 fields, fnv 5378e48b
{ 73975, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 301 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 216 }, { "eff2.EffectBasePoints", -30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 70890: 26 fields, fnv 35fff313
{ 70890, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85948: 72 fields, fnv eab1b184
{ 85948, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 77 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 1044: 49 fields, fnv 77cb6288
{ 1044, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    Read(k, *p, *camel);
                }
                else
                {
                    Act(k, *p, *camel);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                if (!m_held)
                {
                    return "INVALID(a weapon, talent, immunity or move did not hold, or a strike did not land)";
                }
                std::string const value = "one=" + Slashed(m_one) + ",two=" + Slashed(m_two) + ",grounds=" +
                                          std::to_string(m_grounds) + ",immune=" + Word(m_immune) + ",moved=" +
                                          std::to_string(m_moved);
                bool const ok = value == "one=25/25/25/0,two=50/50/50/0,grounds=2,immune=no,moved=50";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Plague, Scourge and Necrotic Strike defile the ground, and not under a target immune to slows)";
            }

        private:
            static constexpr uint32 kRankOne = 55666;
            static constexpr uint32 kRankTwo = 55667;
            static constexpr uint32 kGroundOne = 55741;
            static constexpr uint32 kGroundTwo = 68766;
            static constexpr uint32 kPlagueStrike = 45462;
            static constexpr uint32 kScourgeStrike = 55090;
            static constexpr uint32 kNecroticStrike = 73975;
            static constexpr uint32 kFesteringStrike = 85948;
            static constexpr uint32 kHandOfFreedom = 1044;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kActMs = 2500;
            static constexpr uint32 kReadAtMs = 1500;
            static constexpr uint32 kStrikes = 4;
            static constexpr size_t kTwoStrikes = 2 * kStrikes;
            static constexpr size_t kImmune = kTwoStrikes + 1;
            static constexpr size_t kBeforeMove = kImmune + 1;
            static constexpr size_t kAfterMove = kBeforeMove + 1;
            static constexpr size_t kSteps = kAfterMove + 1;
            static constexpr float kMoveYards = 15.0f;

            void Act(uint32 k, Player& p, Creature& camel)
            {
                DropForced();
                if (k == kAfterMove)
                {
                    MoveOn(p, camel);
                    Strike(p, camel, kPlagueStrike);
                    return;
                }
                Grounds(p, kGroundOne);
                Grounds(p, kGroundTwo);
                camel.Auras().RemoveAurasDueToSpell(kGroundOne);
                camel.Auras().RemoveAurasDueToSpell(kGroundTwo);
                if (k == 0)
                {
                    camel.SetMaxHealth(kCamelHealth);
                    camel.SetHealth(kCamelHealth);
                    m_held = GiveTwoHander(p) != NULL;
                    Talent(p, kRankOne);
                }
                if (k == kStrikes)
                {
                    p.Auras().RemoveAurasDueToSpell(kRankOne);
                    Talent(p, kRankTwo);
                }
                if (k == kImmune)
                {
                    camel.CastSpell(&camel, kHandOfFreedom, true);
                    m_held = m_held && camel.Auras().HasAura(kHandOfFreedom);
                }
                if (k < kTwoStrikes)
                {
                    uint32 const strikes[kStrikes] =
                    {
                        kPlagueStrike, kScourgeStrike, kNecroticStrike, kFesteringStrike
                    };
                    Strike(p, camel, strikes[k % kStrikes]);
                    return;
                }
                Strike(p, camel, kPlagueStrike);
                if (k == kTwoStrikes)
                {
                    Strike(p, camel, kPlagueStrike);
                }
            }

            /// The Camel and the knight both kMoveYards further along the line from him to it, so that it stays in
            /// melee reach and leaves the ground that stands.
            void MoveOn(Player& p, Creature& camel)
            {
                float const dx = camel.Where().X() - p.Where().X();
                float const dy = camel.Where().Y() - p.Where().Y();
                float const length = std::sqrt(dx * dx + dy * dy);
                float const stepX = length > 0.0f ? dx / length * kMoveYards : kMoveYards;
                float const stepY = length > 0.0f ? dy / length * kMoveYards : 0.0f;
                float const camelX = camel.Where().X() + stepX;
                float const camelY = camel.Where().Y() + stepY;
                float const knightX = p.Where().X() + stepX;
                float const knightY = p.Where().Y() + stepY;
                Load(camelX, camelY);
                camel.GetMap()->CreatureRelocation(&camel, camelX, camelY, Ground(camelX, camelY, P0.z),
                                                   camel.Where().Facing());
                p.GetMap()->PlayerRelocation(&p, knightX, knightY, Ground(knightX, knightY, P0.z), PlayerFacing());
                DynamicObject* first = p.Casting().GetDynObject(kGroundTwo);
                m_held = m_held && first && !InReach(camel, *first, first->GetRadius());
            }

            void Talent(Player& p, uint32 rank)
            {
                p.CastSpell(&p, rank, true);
                m_held = m_held && p.Auras().HasAura(rank);
            }

            void Strike(Player& p, Creature& camel, uint32 spell)
            {
                ReadyCast(p, spell);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, true);
                p.Combat().AttackStop();
                DropForced();
                m_held = m_held && HitsSince(m_rec, from, spell) > 0;
            }

            /// The grounds of `spell` that stand, each taken away.
            static uint32 Grounds(Player& p, uint32 spell)
            {
                uint32 found = 0;
                while (DynamicObject* ground = p.Casting().GetDynObject(spell))
                {
                    ++found;
                    p.Casting().RemoveDynObjectWithGUID(ground->GetObjectGuid());
                    ground->Delete();
                }
                return found;
            }

            void Read(uint32 k, Player& p, Creature& camel)
            {
                if (k < kTwoStrikes)
                {
                    uint32 const ground = k < kStrikes ? kGroundOne : kGroundTwo;
                    SpellAuraHolder const* holder = camel.Auras().GetSpellAuraHolder(ground);
                    Aura const* slow = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                    (k < kStrikes ? m_one : m_two).push_back(slow ? std::abs(slow->GetModifier()->m_amount) : 0);
                    return;
                }
                if (k == kTwoStrikes)
                {
                    m_grounds = Grounds(p, kGroundTwo);
                    return;
                }
                SpellAuraHolder const* holder = camel.Auras().GetSpellAuraHolder(kGroundTwo);
                Aura const* slow = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                if (k == kImmune)
                {
                    m_immune = p.Casting().GetDynObject(kGroundTwo) != NULL;
                    Grounds(p, kGroundTwo);
                    camel.Auras().RemoveAurasDueToSpell(kHandOfFreedom);
                }
                else if (k == kBeforeMove)
                {
                    m_held = m_held && slow != NULL;
                }
                else
                {
                    m_moved = slow ? std::abs(slow->GetModifier()->m_amount) : 0;
                }
            }

            std::vector<int64> m_one;
            std::vector<int64> m_two;
            uint32 m_grounds = 0;
            int32 m_moved = 0;
            bool m_immune = false;
            bool m_held = false;
        };
    }

    void RegisterDeathKnightDesecrationScenarios(Runner& r)
    {
        r.Register(new DeathKnightDesecration());
    }
}
