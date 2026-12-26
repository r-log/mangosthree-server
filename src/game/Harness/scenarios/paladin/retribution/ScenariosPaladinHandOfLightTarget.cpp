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

#include "Harness/scenarios/paladin/PaladinScenarioHelpers.h"

#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPaladinHandOfLightTarget.cpp
 * @brief What Hand of Light's hit takes from its target a second time (2357).
 */

namespace Harness
{
    using namespace PaladinScenarios;

    namespace
    {
        // --- 2357 --------------------------------------------------------------------------------------------------

        /**
         * S2357 `paladin-hand-of-light-target`: a paladin of the Retribution path with the Mastery passive (8 mastery
         * points, 16.8 percent) and a two-hander held to one damage. Three Templar's Verdicts at 3 Holy Power, each
         * landing with no crit: at the Camel as it is; at the Camel under Curse of the Fallen Magram (18159, 15 percent
         * more damage taken of every school); and at the Camel as it is with a block armed for the second block roll,
         * the one of Hand of Light's hit (96172).
         *
         * `share`: Hand of Light in thousandths of its parent without and with the curse; `block`: whether that block
         * roll was asked and answered with the block. OK at `share=168/168,block=no`: the hit is the mastery's share of
         * its parent, which has met the target already. BUG `share=168/193,block=yes`.
         */
        class PaladinHandOfLightTarget : public PaladinSealScenario
        {
        public:
            PaladinHandOfLightTarget()
                : PaladinSealScenario("paladin-hand-of-light-target", 2357, "handOfLightTarget") {}

        protected:
            std::vector<uint32> KitSpells() const override { return RetMasteryKit(); }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return PaladinTalents(RetPath()); }

            void AfterStage(Player& p) override { m_hands = GiveTwoHander(p) != NULL; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kStepMs), Wait(kStepMs), Wait(kStepMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PaladinPrints({
// 85256: 26 fields, fnv a7931d17
{ 85256, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76672: 49 fields, fnv 553e62a0
{ 76672, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1074161254 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.EffectSpellClassMask.Flags", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 210 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96172: 26 fields, fnv 35fff313
{ 96172, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86474: 26 fields, fnv d7de8265
{ 86474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 318 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53503: 72 fields, fnv eb4c5ec7
{ 53503, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 237 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 238 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 55 }, { "eff2.EffectBasePoints", 8 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 20113: 26 fields, fnv 4beee85b
{ 20113, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89901: 26 fields, fnv 54f2d9cc
{ 89901, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 89906: 26 fields, fnv 72e26b0b
{ 89906, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 31868: 72 fields, fnv dc3f4837
{ 31868, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1548112374005760 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1548112374005760 }, { "eff1.EffectSpellClassMask.Flags2", 532480 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 231 }, { "eff2.EffectBasePoints", 300 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 94686 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 94686: 26 fields, fnv 14bec0ba
{ 94686, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2147483648 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87175: 26 fields, fnv d89d18bb
{ 87175, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20175: 49 fields, fnv 84097c7e
{ 20175, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -120000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11 }, { "eff0.EffectSpellClassMask.Flags", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 4000 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 16 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 87461: 26 fields, fnv fe60eb15
{ 87461, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 1266637395197952 }, { "eff0.EffectSpellClassMask.Flags2", 540672 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 18159: 26 fields, fnv c6cfff2b
{ 18159, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                camel->SetHealth(camel->GetMaxHealth());
                NoArmor(*camel);
                HoldInCombat(*p, *camel);
                HoldWeaponDamage(*p);
                ReadyCast(*p, kTemplarsVerdict);
                SetHolyPower(*p, kMaxHolyPower);
                if (k == kCursedStep)
                {
                    PutAura(camel, kCurse, p);
                    m_cursed = Holds(camel, kCurse) == 1;
                }
                if (k == kBlockStep)
                {
                    ForceCleanHit(*p);
                    Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Block);
                    Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                else
                {
                    ArmSealRolls(*p);
                }
                size_t const asked = ForcedOutcomes::LogSize();
                CastAsHandler(p, kTemplarsVerdict, camel, uint8(k + 1));
                DropForced();
                p->Combat().AttackStop();
                camel->Auras().RemoveAurasDueToSpell(kCurse);
                if (k == kBlockStep)
                {
                    std::vector<ForcedOutcomes::Asked> blocks;
                    for (ForcedOutcomes::Asked const& ask : ForcedOutcomes::LogFrom(asked))
                    {
                        if (ask.attacker == p->GetObjectGuid().GetRawValue() &&
                            ask.roll == Combat::ForcedRoll::SpecialBlock)
                        {
                            blocks.push_back(ask);
                        }
                    }
                    if (!blocks.empty())
                    {
                        m_block = Word(blocks.size() > 1 && blocks[1].answered &&
                                       blocks[1].outcome == Combat::ForcedOutcome::Block);
                    }
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                int64 const plain = Share(kPlainStep);
                int64 const cursed = Share(kCursedStep);
                if (!m_hands || !m_cursed || plain <= 0 || cursed <= 0 || m_block.empty())
                {
                    return "INVALID(the two-hander or the curse did not hold, a Verdict did not make one hit of each, "
                           "or the parent asked for no block)";
                }
                std::string const value = "share=" + std::to_string(plain) + "/" + std::to_string(cursed) +
                                          ",block=" + m_block;
                return value + (value == "share=168/168,block=no" ? "(OK: " : "(BUG: ") +
                       "Hand of Light is the mastery's share of its parent on every target, and is not blocked)";
            }

        private:
            /// Hand of Light in thousandths of its parent at step k, each the damage and absorbed part of its one log;
            /// a value one point from 168 or 193 reads as that number; -1 without one log of each.
            int64 Share(uint32 k) const
            {
                std::vector<HitLog> const parents = HitLogs(k, kTemplarsVerdict);
                std::vector<HitLog> const hands = HitLogs(k, kHandOfLightHit);
                if (parents.size() != 1 || hands.size() != 1)
                {
                    return -1;
                }
                int64 const parent = int64(parents[0].damage) + int64(parents[0].absorb);
                int64 const hand = int64(hands[0].damage) + int64(hands[0].absorb);
                if (parent <= 0)
                {
                    return -1;
                }
                int64 const share = (hand * 1000 + parent / 2) / parent;
                for (int64 expected : { int64(168), int64(193) })
                {
                    if (std::llabs(share - expected) <= 1)
                    {
                        return expected;
                    }
                }
                return share;
            }

            static constexpr uint32 kTemplarsVerdict = 85256;
            static constexpr uint32 kHandOfLightHit = 96172;
            static constexpr uint32 kCurse = 18159;
            static constexpr uint32 kPlainStep = 0;
            static constexpr uint32 kCursedStep = 1;
            static constexpr uint32 kBlockStep = 2;
            static constexpr uint32 kSteps = 3;
            static constexpr uint32 kStepMs = 2500;

            std::string m_block;
            bool m_cursed = false;
            bool m_hands = false;
        };
    }

    void RegisterPaladinHandOfLightTargetScenarios(Runner& r)
    {
        r.Register(new PaladinHandOfLightTarget());
    }
}
