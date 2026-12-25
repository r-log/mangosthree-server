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

#include <cstdio>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightTierSeven.cpp
 * @brief The tier 7 four piece bonus 60132 (2304).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenario stages (Spell.dbc).
        constexpr uint32 kSetBonus = 60132;
        constexpr uint32 kSetGain = 61040;
        constexpr uint32 kObliterate = 49020;
        constexpr uint32 kScourgeStrike = 55090;
        constexpr uint32 kDeathStrike = 49998;

        // --- 2304 --------------------------------------------------------------------------------------------------

        /**
         * S2304 `deathknight-tier-seven-four`: a two-hander, the set bonus 60132 put on him by a triggered cast. One
         * Obliterate 49020, one Scourge Strike 55090 and one Death Strike 49998, each landing; `gain` is the runic
         * power 61040 gave after each, in tenths.
         */
        class DeathKnightTierSevenFour : public DeathKnightProofScenario
        {
        public:
            DeathKnightTierSevenFour()
                : DeathKnightProofScenario("deathknight-tier-seven-four", 2304, "tierSevenFour") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kObliterate, kScourgeStrike, kDeathStrike }; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override { return { Wait(kEveryMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 60132: 26 fields, fnv 58da5ddc
{ 60132, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectTriggerSpell", 61040 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 61040: 26 fields, fnv 71b2988f
{ 61040, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49020: 72 fields, fnv 50e56a9c
{ 49020, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 55090: 72 fields, fnv e49e10dc
{ 55090, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 340 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 18 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 70890: 26 fields, fnv 35fff313
{ 70890, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49998: 72 fields, fnv 7d397963
{ 49998, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 112 }, { "eff0.EffectChainAmplitude", 1101004800 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 7 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 45470: 26 fields, fnv a24523ad
{ 45470, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 630 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }

                m_armed = GiveTwoHander(*p) != NULL;
                p->CastSpell(p, kSetBonus, true);
                m_holds = p->Auras().HasAura(kSetBonus);
                for (uint32 spell : { kObliterate, kScourgeStrike, kDeathStrike })
                {
                    m_gain.push_back(Strike(*p, *camel, spell));
                }
                p->Combat().AttackStop();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_armed || !m_holds)
                {
                    return "INVALID(the two-hander or the set bonus did not hold)";
                }
                std::string const value = "gain=" + Slashed(m_gain);
                return value + (value == "gain=50/50/50" ? "(OK: " : "(BUG: ") +
                       "Obliterate, Scourge Strike and Death Strike each give the set's runic power)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 1500;

            /// One `spell` at the Camel that hits; the runic power 61040 gave him by it, -1 when it was refused.
            int64 Strike(Player& p, Creature& camel, uint32 spell)
            {
                ReadyCast(p, spell);
                SetRunicPower(p, 0);
                camel.SetHealth(camel.GetMaxHealth());
                p.SetHealth(p.GetMaxHealth() / 2);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, false);
                if (!CastsSince(m_rec, from, p, spell))
                {
                    return -1;
                }

                int64 gained = 0;
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = from; i < packets.size(); ++i)
                {
                    std::string line;
                    uint32 logged = 0, power = 0, amount = 0;
                    if (packets[i].opcode == SMSG_SPELLENERGIZELOG && !packets[i].payload.empty() &&
                        Trace::DecodeSpellEnergizeLog(&packets[i].payload[0], packets[i].payload.size(),
                                                      m_rec.Roles(), line) &&
                        line.find(" spell=") != std::string::npos &&
                        sscanf(line.c_str() + line.find(" spell="), " spell=%u power=%u amount=%u",
                               &logged, &power, &amount) == 3 &&
                        logged == kSetGain)
                    {
                        gained += amount;
                    }
                }
                return gained;
            }

            std::vector<int64> m_gain;
            bool m_armed = false;
            bool m_holds = false;
        };
    }

    void RegisterDeathKnightTierSevenScenarios(Runner& r)
    {
        r.Register(new DeathKnightTierSevenFour());
    }
}
