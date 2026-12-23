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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosWarriorWhiteRage.cpp
 * @brief The scenario of the rage a warrior's white swings pay (1804).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of what the scenario stages, as prints.py writes them from the client data: Anger Management
        /// (12296), Disarm (676), the Battle stance (2457), Defensive State (5301, whose 5302 is absent), Victorious
        /// State (32215) and Victorious (32216), Power Word: Shield (17) and Divine Shield (642), the auras put on the Camel.
        std::vector<SpellPrint> const& WhiteRagePrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
            // 12296: 49 fields, fnv 619c298e
            { 12296, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 85 }, { "eff0.EffectBasePoints", 17 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 213 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            // 676: 72 fields, fnv 73594f3d
            { 676, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 67 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 278 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
            // 17: 26 fields, fnv bff13de9
            { 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            // 642: 72 fields, fnv 4b59fac0
            { 642, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 39 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 39 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /**
         * S1804 `warrior-white-rage`: a level 85 human warrior and a Camel three yards ahead of him. His white swing is made
         * by call at the engine's own function (UnitCombat::AttackerStateUpdate: the roll of the swing's outcome armed through the
         * seam, the swing, its damage and its rage), his rage set to 0 before each swing and read right after it, with the
         * Camel's health made whole before each. Per weapon, once without and once with Anger Management (12296 put on him by
         * call, him the caster):
         *  - the two-hander (70224, 3.6 s): a hit, a crit, a dodge, a parry, a block, a swing the Camel absorbs whole (Power
         *    Word: Shield 17 put on it by call, its amount raised past any swing), a swing the Camel is immune to (Divine
         *    Shield 642 put on it by call) and a miss;
         *  - the one-hander (70229, 2.6 s) with the shield (73446) in the off hand, the same eight, then dual wield (70229
         *    and 63799, 2.6 s each): a hit with the main hand and one with the off hand, then disarmed (Disarm 676 put on
         *    him by call, the two weapons in his hands): a hit with the main hand; and unarmed (nothing in his hands): a
         *    hit.
         *
         * The rule (the retail 4.3.4 sniff, build 15595: 296 swings of one warrior, patch 4.0.1 for the off hand), each in
         * the engine's tenths of a point: a swing pays 6.5 rage a second of the main hand's base attack time (a disarmed or
         * unarmed hand 2.0 s), 25 percent more with Anger Management, half for the off hand, and the same on a crit, a
         * dodge, a parry, a block, a full absorb and an immune swing; a miss pays nothing.
         *
         * `rage`: `2h=<hit>/<crit>/<dodge>/<parry>/<block>/<absorb>/<immune>/<miss>|<the same with 12296>,1h=<the same
         * eight>,dw=<main>/<off>|<the same with 12296>,disarmed=<hit>|<with 12296>,unarmed=<hit>|<with 12296>`. OK at
         * 2h=234 x7/0|292 x7/0, 1h=169 x7/0|211 x7/0, dw=169/84|211/105, disarmed=130|162, unarmed=130|162 (a value with
         * Anger Management may read one above: the half unit of the sniff's fit). On the master the swing pays by its
         * damage and the level, a crit double, and nothing on a dodge, a parry, a full absorb or an immune swing (BUG).
         */
        class WarriorWhiteRage : public WarriorProofScenario
        {
        public:
            WarriorWhiteRage() : WarriorProofScenario("warrior-white-rage", 1804, "whiterage") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return WhiteRagePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                switch (k)
                {
                    case kUnarmedStep:
                        m_unarmedOk = GiveUnarmed(*p);
                        m_unarmed = Pair(p, camel, BASE_ATTACK, kHit);
                        m_unarmedTime = p->GetAttackTime(BASE_ATTACK);
                        break;
                    case kTwoHandStep:
                        m_twoHandOk = GiveTwoHander(*p) != NULL;
                        m_twoHand = Eight(p, camel);
                        m_twoHandTime = p->GetAttackTime(BASE_ATTACK);
                        break;
                    case kOneHandStep:
                        m_oneHandOk = GiveOneHandAndShield(*p);
                        m_oneHand = Eight(p, camel);
                        m_oneHandTime = p->GetAttackTime(BASE_ATTACK);
                        break;
                    case kDualStep:
                        m_dualOk = GiveDualWield(*p);
                        m_dualMain = Pair(p, camel, BASE_ATTACK, kHit);
                        m_dualOff = Pair(p, camel, OFF_ATTACK, kHit);
                        m_offTime = p->GetAttackTime(OFF_ATTACK);
                        break;
                    case kDisarmedStep:
                        PutAura(p, kDisarm, p);
                        m_disarmOk = p->Auras().HasAura(kDisarm) && m_dualOk && HandsHold(*p, kOneHander, kOffHander);
                        m_disarmed = Pair(p, camel, BASE_ATTACK, kHit);
                        m_disarmedTime = p->GetAttackTime(BASE_ATTACK);
                        p->Auras().RemoveAurasDueToSpell(kDisarm);
                        break;
                    default:
                        break;
                }
                m_rec.Note("step " + std::to_string(k) + ": his main hand base attack time " + std::to_string(p->GetAttackTime(BASE_ATTACK)) +
                           " ms, the off hand's " + std::to_string(p->GetAttackTime(OFF_ATTACK)) + " ms");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool const timesOk = m_unarmedTime == 2000 && m_twoHandTime == 3600 && m_oneHandTime == 2600 && m_offTime == 2600 &&
                                     m_disarmedTime == 2000;
                bool const gearOk = m_unarmedOk && m_twoHandOk && m_oneHandOk && m_dualOk && m_disarmOk;
                if (!gearOk)
                {
                    return "INVALID(a gear set or the disarm did not hold on him (unarmed " + U(m_unarmedOk ? 1u : 0u) + ", two-hander " +
                           U(m_twoHandOk ? 1u : 0u) + ", one-hander and shield " + U(m_oneHandOk ? 1u : 0u) + ", dual wield " +
                           U(m_dualOk ? 1u : 0u) + ", disarm " + U(m_disarmOk ? 1u : 0u) + "); the gear notes name what he holds)";
                }
                std::string const value = "2h=" + Join(m_twoHand) + ",1h=" + Join(m_oneHand) + ",dw=" + std::to_string(m_dualMain.without) + "/" +
                                          std::to_string(m_dualOff.without) + "|" + std::to_string(m_dualMain.with) + "/" +
                                          std::to_string(m_dualOff.with) + ",disarmed=" + Join(m_disarmed) + ",unarmed=" + Join(m_unarmed);
                bool ok = timesOk && m_swingsHeld;
                ok = ok && EightIs(m_twoHand, 234, 292) && EightIs(m_oneHand, 169, 211);
                ok = ok && PairIs(m_dualMain, 169, 211) && PairIs(m_dualOff, 84, 105);
                ok = ok && PairIs(m_disarmed, 130, 162) && PairIs(m_unarmed, 130, 162);
                std::string const detail =
                    "each swing's rage is read right after the swing: 6.5 a second of the main hand's base attack time (two-hander " +
                    std::to_string(m_twoHandTime) + " ms, one-hander " + std::to_string(m_oneHandTime) + " ms, off hand " +
                    std::to_string(m_offTime) + " ms, disarmed " + std::to_string(m_disarmedTime) + " ms, unarmed " +
                    std::to_string(m_unarmedTime) + " ms), 25 percent more with Anger Management, half for the off hand, the same on a crit, "
                    "a dodge, a parry, a block, a full absorb and an immune swing, none on a miss; the absorbed swing used the shield's "
                    "amount and the immune swing met a Camel immune to physical damage at every one of them: " + (m_swingsHeld ? "yes" : "no");
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The two readings of one swing: without and with Anger Management.
            struct Reading
            {
                uint32 without = 0;
                uint32 with = 0;
            };

            /// What the swing is: an outcome armed, or the Camel's state.
            enum Kind { kHit, kCrit, kDodge, kParry, kBlock, kAbsorb, kImmune, kMiss };

            /// The rage `p` holds right after one white swing of `hand` at `camel`, his rage 0 before it and the Camel whole.
            uint32 Swing(Player* p, Creature* camel, WeaponAttackType hand, Kind kind)
            {
                DropForced();
                camel->SetHealth(camel->GetMaxHealth());
                SetRage(*p, 0);
                if (kind == kAbsorb)
                {
                    PutAura(camel, kAbsorbShield, camel);
                    if (Aura* shield = camel->Auras().GetAura(kAbsorbShield, EFFECT_INDEX_0))
                    {
                        shield->GetModifier()->m_amount = kAbsorbShieldAmount;
                    }
                }
                else if (kind == kImmune)
                {
                    PutAura(camel, kDivineShield, camel);
                }
                Combat::ForcedOutcome forced = Combat::ForcedOutcome::Hit;
                switch (kind)
                {
                    case kCrit:     forced = Combat::ForcedOutcome::Crit;   break;
                    case kDodge:    forced = Combat::ForcedOutcome::Dodge;  break;
                    case kParry:    forced = Combat::ForcedOutcome::Parry;  break;
                    case kBlock:    forced = Combat::ForcedOutcome::Block;  break;
                    case kMiss:     forced = Combat::ForcedOutcome::Miss;   break;
                    default:        break;
                }
                if (kind != kImmune)
                {
                    Force(*p, Combat::ForcedRoll::WhiteSwing, forced);
                }
                // the Camel must be in the state the column names, or the swing proves nothing of it
                if (kind == kImmune && !camel->Auras().IsImmunedToDamage(SPELL_SCHOOL_MASK_NORMAL))
                {
                    m_swingsHeld = false;
                }
                StrikeAt(*p, camel, hand);
                if (kind == kAbsorb)
                {
                    Aura* shield = camel->Auras().GetAura(kAbsorbShield, EFFECT_INDEX_0);
                    if (!shield || shield->GetModifier()->m_amount >= kAbsorbShieldAmount)
                    {
                        m_swingsHeld = false;
                    }
                }
                uint32 const rage = p->GetPower(POWER_RAGE);
                DropForced();
                camel->Auras().RemoveAurasDueToSpell(kAbsorbShield);
                camel->Auras().RemoveAurasDueToSpell(kDivineShield);
                return rage;
            }

            /// One swing of `kind`, without and with Anger Management (12296 put on him by call, him the caster).
            Reading Pair(Player* p, Creature* camel, WeaponAttackType hand, Kind kind)
            {
                Reading reading;
                reading.without = Swing(p, camel, hand, kind);
                PutAura(p, kAngerManagement, p);
                reading.with = Swing(p, camel, hand, kind);
                p->Auras().RemoveAurasDueToSpell(kAngerManagement);
                return reading;
            }

            /// The eight swings of the main hand: a hit, a crit, a dodge, a parry, a block, a full absorb, an immune swing
            /// and a miss.
            std::vector<Reading> Eight(Player* p, Creature* camel)
            {
                std::vector<Reading> eight;
                for (uint32 kind = kHit; kind <= kMiss; ++kind)
                {
                    eight.push_back(Pair(p, camel, BASE_ATTACK, Kind(kind)));
                }
                return eight;
            }

            static std::string Join(Reading const& reading)
            {
                return std::to_string(reading.without) + "|" + std::to_string(reading.with);
            }

            static std::string Join(std::vector<Reading> const& eight)
            {
                std::string without;
                std::string with;
                for (size_t i = 0; i < eight.size(); ++i)
                {
                    without += (i ? "/" : "") + std::to_string(eight[i].without);
                    with += (i ? "/" : "") + std::to_string(eight[i].with);
                }
                return without + "|" + with;
            }

            /// Whether `value` is `want`, or one above it when `half` (a percent of the half unit).
            static bool Is(uint32 value, uint32 want, bool half) { return value == want || (half && value == want + 1); }

            /// Whether `reading` is `without` and, with Anger Management, `with` (or one above it).
            static bool PairIs(Reading const& reading, uint32 without, uint32 with)
            {
                return Is(reading.without, without, false) && Is(reading.with, with, true);
            }

            /// Whether the eight swings pay `without` and `with` but for the last (the miss), which pays 0 both ways.
            static bool EightIs(std::vector<Reading> const& eight, uint32 without, uint32 with)
            {
                if (eight.size() != 8)
                {
                    return false;
                }
                for (size_t i = 0; i < 7; ++i)
                {
                    if (!PairIs(eight[i], without, with))
                    {
                        return false;
                    }
                }
                return eight[7].without == 0 && eight[7].with == 0;
            }

            static constexpr uint32 kAngerManagement = 12296;
            static constexpr uint32 kDisarm = 676;
            static constexpr uint32 kAbsorbShield = 17;
            static constexpr uint32 kDivineShield = 642;
            static constexpr int32 kAbsorbShieldAmount = 100000000;

            static constexpr uint32 kStepMs = 1000;
            static constexpr uint32 kUnarmedStep = 0;
            static constexpr uint32 kTwoHandStep = 1;
            static constexpr uint32 kOneHandStep = 2;
            static constexpr uint32 kDualStep = 3;
            static constexpr uint32 kDisarmedStep = 4;
            static constexpr uint32 kSteps = 6;

            bool m_swingsHeld = true;
            bool m_unarmedOk = false;
            bool m_disarmOk = false;
            bool m_twoHandOk = false;
            bool m_oneHandOk = false;
            bool m_dualOk = false;
            uint32 m_unarmedTime = 0;
            uint32 m_twoHandTime = 0;
            uint32 m_oneHandTime = 0;
            uint32 m_offTime = 0;
            uint32 m_disarmedTime = 0;
            Reading m_unarmed;
            std::vector<Reading> m_twoHand;
            std::vector<Reading> m_oneHand;
            Reading m_dualMain;
            Reading m_dualOff;
            Reading m_disarmed;
        };
    }

    void RegisterWarriorWhiteRageScenarios(Runner& r)
    {
        r.Register(new WarriorWhiteRage());
    }
}
