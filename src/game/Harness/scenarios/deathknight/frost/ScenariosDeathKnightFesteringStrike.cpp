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
 * @file ScenariosDeathKnightFesteringStrike.cpp
 * @brief The scenario of Festering Strike (2263): how much longer his diseases and Chains of Ice last.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2263 `deathknight-festering-strike`: Blood Plague and Frost Fever on the Camel at the start, Chains of Ice
         * 5 s later (3 s left when struck), the strike 10 s after the start; then all three put on again and struck
         * at once.
         * Each value is the change of the time left, in seconds.
         *
         * OK at `plague=6,fever=6,chains=5,fresh=3/3/0`: 6 s, up to the whole duration (8 s for Chains of Ice, so 5 of
         * the 6) plus, for a disease, the time to the next tick.
         */
        class DeathKnightFesteringStrike : public DeathKnightProofScenario
        {
        public:
            DeathKnightFesteringStrike()
                : DeathKnightProofScenario("deathknight-festering-strike", 2263, "deathknightFesteringStrike") {}

        protected:
            void AfterStage(Player& p) override
            {
                m_hands = GiveTwoHander(p) != NULL;
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kHalfMs), Wait(kHalfMs), Wait(kRestMs), Wait(kRestMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 85948: 72 fields, fnv eab1b184
{ 85948, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 77 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 45524: 72 fields, fnv de508580
{ 45524, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 11 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 2 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                });
            }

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
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                if (k == 0)
                {
                    PutForced(*p, *camel);
                }
                else if (k == 1)
                {
                    Chains(*p, *camel);
                }
                else if (k == 2)
                {
                    Struck(*p, *camel, m_change);
                }
                else
                {
                    for (uint32 spell : kSpells)
                    {
                        camel->Auras().RemoveAurasDueToSpell(spell);
                    }
                    PutForced(*p, *camel);
                    Chains(*p, *camel);
                    Struck(*p, *camel, m_fresh);
                    m_done = true;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_done)
                {
                    return "BUG(the steps did not run)";
                }
                if (!m_hands)
                {
                    return "INVALID(his two-hander did not hold)";
                }
                std::string const value = "plague=" + std::to_string(m_change[0]) + ",fever=" +
                                          std::to_string(m_change[1]) + ",chains=" + std::to_string(m_change[2]) +
                                          ",fresh=" + Slashed({ m_fresh[0], m_fresh[1], m_fresh[2] });
                bool const ok = m_change[0] == 6 && m_change[1] == 6 && m_change[2] == 5 && m_fresh[0] == 3 &&
                                m_fresh[1] == 3 && m_fresh[2] == 0;
                std::string const detail = "Festering Strike lengthens his three by up to 6 s";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kFesteringStrike = 85948;
            static constexpr uint32 kChainsOfIce = 45524;
            static constexpr uint32 kSpells[] = { 55078, 55095, 45524 };
            static constexpr uint32 kHalfMs = 5000;
            static constexpr uint32 kRestMs = 2000;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr size_t kSteps = 4;

            static void PutForced(Player& p, Unit& camel)
            {
                DropForced();
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                PutDiseases(p, camel);
                DropForced();
            }

            static void Chains(Player& p, Creature& camel)
            {
                ReadyCast(p, kChainsOfIce);
                DropForced();
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, kChainsOfIce, true);
                DropForced();
            }

            /// The time left of spell `index` of kSpells that is his; -1000 when he holds none there.
            static int32 Left(Player const& p, Unit const& camel, uint32 index)
            {
                SpellAuraHolder const* holder = camel.Auras().GetSpellAuraHolder(kSpells[index], p.GetObjectGuid());
                return holder ? holder->GetAuraDuration() : -1000;
            }

            /// Festering Strike cast at the Camel, and the seconds each of the three changed by, in `change`.
            static void Struck(Player& p, Creature& camel, int64 (&change)[3])
            {
                int32 before[3];
                for (uint32 i = 0; i < 3; ++i)
                {
                    before[i] = Left(p, camel, i);
                }
                ReadyCast(p, kFesteringStrike);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, kFesteringStrike, true);
                DropForced();
                p.Combat().AttackStop();
                for (uint32 i = 0; i < 3; ++i)
                {
                    int32 const now = Left(p, camel, i);
                    change[i] = before[i] >= 0 && now >= 0 ? (int64(now - before[i]) + 500) / 1000 : -1;
                }
            }

            int64 m_change[3] = { -1, -1, -1 };
            int64 m_fresh[3] = { -1, -1, -1 };
            bool m_hands = false;
            bool m_done = false;
        };
    }

    void RegisterDeathKnightFesteringStrikeScenarios(Runner& r)
    {
        r.Register(new DeathKnightFesteringStrike());
    }
}
