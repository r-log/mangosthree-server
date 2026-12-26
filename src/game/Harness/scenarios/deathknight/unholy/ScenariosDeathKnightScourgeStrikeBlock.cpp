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

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightScourgeStrikeBlock.cpp
 * @brief Whether Scourge Strike's Shadow part can be blocked (2358).
 */

namespace Harness
{
    namespace
    {
        // --- 2358 --------------------------------------------------------------------------------------------------

        /**
         * S2358 `deathknight-scourge-strike-block`: a two-hander, his Blood Plague on the Camel, two Scourge Strikes
         * (55090), each landing. The first has a block armed for the second block roll, the Shadow part's (70890), the
         * second for the first, the weapon hit's.
         *
         * `shadow`, `weapon`: whether that part's block roll was asked and answered with the block. OK at
         * `shadow=no,weapon=yes`: the Shadow part is a share of a hit that was already blocked or not. BUG
         * `shadow=yes,weapon=yes`.
         */
        class DeathKnightScourgeStrikeBlock : public DeathKnightProofScenario
        {
        public:
            DeathKnightScourgeStrikeBlock()
                : DeathKnightProofScenario("deathknight-scourge-strike-block", 2358, "scourgeStrikeBlock") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kStrike }; }

            std::vector<Step> Steps() const override { return { Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 55090: 72 fields, fnv e49e10dc
{ 55090, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 340 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 18 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 70890: 26 fields, fnv 35fff313
{ 70890, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                if (!GiveTwoHander(*p))
                {
                    return;
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                DropForced();
                Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                p->CastSpell(camel, kBloodPlague, true);
                DropForced();
                p->Combat().AttackStop();
                m_staged = camel->Auras().GetSpellAuraHolder(kBloodPlague, p->GetObjectGuid()) != NULL;
                m_shadow = Strike(*p, *camel, 1);
                m_weapon = Strike(*p, *camel, 0);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged || m_weapon.empty() || m_shadow.empty())
                {
                    return "INVALID(the two-hander or Blood Plague did not hold, a strike did not make both lines, or "
                           "the weapon hit asked for no block)";
                }
                std::string const value = "shadow=" + m_shadow + ",weapon=" + m_weapon;
                return value + (value == "shadow=no,weapon=yes" ? "(OK: " : "(BUG: ") +
                       "the weapon hit can be blocked, its Shadow part cannot)";
            }

        private:
            /// One Scourge Strike with a block armed for its `blocked`th block roll (0: the weapon hit's, 1: the Shadow
            /// part's): `yes` when that roll was asked and answered with it, else `no`; empty when a part made no line
            /// or the weapon hit asked for no block.
            std::string Strike(Player& p, Creature& camel, size_t blocked)
            {
                ReadyCast(p, kStrike);
                DropForced();
                for (size_t n = 0; n < 2; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialBlock,
                          n == blocked ? Combat::ForcedOutcome::Block : Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                }
                size_t const asked = ForcedOutcomes::LogSize();
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kStrike, false);
                DropForced();
                p.Combat().AttackStop();
                if (HitLinesSince(m_rec, from, { kStrike }).size() != 1 ||
                    HitLinesSince(m_rec, from, { kShadowPart }).size() != 1)
                {
                    return std::string();
                }
                std::vector<ForcedOutcomes::Asked> blocks;
                for (ForcedOutcomes::Asked const& ask : ForcedOutcomes::LogFrom(asked))
                {
                    if (ask.attacker == p.GetObjectGuid().GetRawValue() &&
                        ask.roll == Combat::ForcedRoll::SpecialBlock)
                    {
                        blocks.push_back(ask);
                    }
                }
                if (blocks.empty())
                {
                    return std::string();
                }
                bool const took = blocks.size() > blocked && blocks[blocked].answered &&
                                  blocks[blocked].outcome == Combat::ForcedOutcome::Block;
                return Word(took);
            }

            static constexpr uint32 kStrike = 55090;
            static constexpr uint32 kShadowPart = 70890;
            static constexpr uint32 kBloodPlague = 55078;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kStepMs = 1500;
            static constexpr uint32 kSteps = 1;

            std::string m_shadow;
            std::string m_weapon;
            bool m_staged = false;
        };
    }

    void RegisterDeathKnightScourgeStrikeBlockScenarios(Runner& r)
    {
        r.Register(new DeathKnightScourgeStrikeBlock());
    }
}
