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
 * @file ScenariosDeathKnightBloodRites.cpp
 * @brief The death runes of Blood Rites (2233).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenario stages (Spell.dbc).
        constexpr uint32 kBloodStrike = 45902;
        constexpr uint32 kObliterate = 49020;
        constexpr uint32 kBloodRites = 50034;

        // --- 2233 --------------------------------------------------------------------------------------------------

        /**
         * S2233 `deathknight-blood-rites`: a two-hander, Blood Rites 50034. In one act: three Obliterates that hit, the
         * spent runes readied between them with their types kept, then all runes reset to their base types and a Blood
         * Strike. The second Obliterate pays with the runes of its own types (slots 3 and 5), the third, with four
         * death runes, with slots 2 and 3.
         */
        class DeathKnightBloodRites : public DeathKnightProofScenario
        {
        public:
            DeathKnightBloodRites() : DeathKnightProofScenario("deathknight-blood-rites", 2233, "bloodRites") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kBloodStrike, kObliterate, kBloodRites }; }

            std::vector<Step> Steps() const override { return { Wait(kEveryMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 50034: 26 fields, fnv ccbb8075
{ 50034, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 30000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49020: 72 fields, fnv 50e56a9c
{ 49020, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 45902: 72 fields, fnv e4565b32
{ 45902, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 260 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 125 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 25 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }

                m_armed = GiveTwoHander(*p) != NULL;
                m_holds = p->Auras().HasAura(kBloodRites);
                ReadyRunes(*p);
                m_first = Strike(*p, *camel, kObliterate);
                ReadyKeeping(*p);
                m_again = Strike(*p, *camel, kObliterate);
                ReadyKeeping(*p);
                m_third = Strike(*p, *camel, kObliterate);
                ReadyRunes(*p);
                m_blood = Strike(*p, *camel, kBloodStrike);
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
                    return "INVALID(the two-hander or Blood Rites did not hold)";
                }
                std::string const value = "first=" + m_first + ",again=" + m_again + ",third=" + m_third +
                                          ",blood=" + m_blood;
                return value + (value == "first=BBdUdF,again=BBDdDd,third=BBddDD,blood=bBUUFF" ? "(OK: " : "(BUG: ") +
                       "Blood Rites leaves death runes for the frost and unholy runes of a landed Obliterate)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 1500;

            /// Every rune readied as the type it is.
            static void ReadyKeeping(Player& p)
            {
                for (uint8 i = 0; i < MAX_RUNES; ++i)
                {
                    SetRune(p, i, p.GetRuneMgr().GetCurrentRune(i), 0);
                }
            }

            /// One strike of `spell` that hits, and the runes after it.
            std::string Strike(Player& p, Creature& camel, uint32 spell)
            {
                ReadyAgain(p, spell);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, false);
                return CastsSince(m_rec, from, p, spell) ? RuneText(ReadRunes(p)) : "refused";
            }

            std::string m_first;
            std::string m_again;
            std::string m_third;
            std::string m_blood;
            bool m_armed = false;
            bool m_holds = false;
        };
    }

    void RegisterDeathKnightBloodRitesScenarios(Runner& r)
    {
        r.Register(new DeathKnightBloodRites());
    }
}
