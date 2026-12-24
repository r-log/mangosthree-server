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
 * @file ScenariosDeathKnightEmpowerRuneWeapon.cpp
 * @brief Empower Rune Weapon (2227).
 */

namespace Harness
{
    namespace
    {
        /// The spell the scenario stages (Spell.dbc).
        constexpr uint32 kEmpowerRuneWeapon = 47568;

        // --- 2227 --------------------------------------------------------------------------------------------------

        /**
         * S2227 `deathknight-empower-rune-weapon`: all six runes spent, slot 5 as a death rune, no runic power;
         * Empower Rune Weapon 47568, which casts 89831 for the unholy and death runes. The runic power in
         * tenths right after the cast, and the runes at the step's read (its effects run at the next update).
         */
        class DeathKnightEmpowerRuneWeapon : public DeathKnightProofScenario
        {
        public:
            DeathKnightEmpowerRuneWeapon()
                : DeathKnightProofScenario("deathknight-empower-rune-weapon", 2227, "empowerRuneWeapon") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kEmpowerRuneWeapon }; }

            std::vector<Step> Steps() const override { return { WaitRead(kEveryMs, kReadMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 47568: 72 fields, fnv 82fb2280
{ 47568, { { "eff0.present", 1 }, { "eff0.Effect", 146 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 146 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectBasePoints", 2 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 89831 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 89831: 49 fields, fnv 97e642bb
{ 89831, { { "eff0.present", 1 }, { "eff0.Effect", 146 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 146 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p)
                {
                    return;
                }
                if (atRead)
                {
                    m_runes = RuneText(ReadRunes(*p));
                    return;
                }

                ReadyCast(*p, kEmpowerRuneWeapon);
                SpendRunes(*p);
                SetRune(*p, 5, RUNE_DEATH, kRuneMs);
                SetRunicPower(*p, 0);
                size_t const from = m_rec.Packets().size();
                p->CastSpell(p, kEmpowerRuneWeapon, false);
                m_went = CastsSince(m_rec, from, *p, kEmpowerRuneWeapon) == 1;
                m_power = RunicPower(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_went)
                {
                    return "INVALID(Empower Rune Weapon did not go)";
                }
                std::string const value = "runes=" + m_runes + ",power=" + std::to_string(m_power);
                return value + (value == "runes=BBUUFD,power=250" ? "(OK: " : "(BUG: ") +
                       "Empower Rune Weapon readies every rune and gives 25 runic power)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 1500;
            static constexpr uint32 kReadMs = 500;

            std::string m_runes;
            uint32 m_power = 0;
            bool m_went = false;
        };
    }

    void RegisterDeathKnightEmpowerRuneWeaponScenarios(Runner& r)
    {
        r.Register(new DeathKnightEmpowerRuneWeapon());
    }
}
