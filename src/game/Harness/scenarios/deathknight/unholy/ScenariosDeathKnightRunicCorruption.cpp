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
 * @file ScenariosDeathKnightRunicCorruption.cpp
 * @brief Runic Corruption's haste in place of Runic Empowerment's rune (2231).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenario stages (Spell.dbc).
        constexpr uint32 kFrostStrike = 49143;
        constexpr uint32 kRunicEmpowerment = 81229;
        constexpr uint32 kRunicCorruption = 51462;
        constexpr uint32 kRunicCorruptionOne = 51459;
        constexpr uint32 kCorruptionBuff = 51460;

        // --- 2231 --------------------------------------------------------------------------------------------------

        /**
         * S2231 `deathknight-runic-corruption`: a two-hander, Runic Corruption 51462 taught. Two Frost Strikes with the
         * proc forced in one act: the buff, and its whole duration in seconds, are read at the act; the frost rune's
         * regeneration field and the swing delay over the one before at the read. A second step takes the buff and the
         * rank off, casts rank 1 (51459) and forces one proc: `one` is the rate field at its read.
         */
        class DeathKnightRunicCorruption : public DeathKnightProofScenario
        {
        public:
            DeathKnightRunicCorruption()
                : DeathKnightProofScenario("deathknight-runic-corruption", 2231, "runicCorruption") {}

        protected:
            std::vector<uint32> KitSpells() const override
            {
                return { kFrostStrike, kRunicEmpowerment, kRunicCorruption };
            }

            std::vector<Step> Steps() const override { return { Wait(kEveryMs), Wait(kEveryMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 49143: 49 fields, fnv f6964980
{ 49143, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 87 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 130 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 51462: 49 fields, fnv bb87cbe0
{ 51462, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 51459: 49 fields, fnv d09b4528
{ 51459, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 51460: 49 fields, fnv 7864d324
{ 51460, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 138 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 319 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 5 }, { "eff1.EffectMiscValue_1", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }

                if (k == 1)
                {
                    if (atRead)
                    {
                        m_one = Fixed(p->GetFloatValue(PLAYER_RUNE_REGEN_1 + RUNE_FROST), 3);
                        return;
                    }
                    p->Auras().RemoveAurasDueToSpell(kCorruptionBuff);
                    p->Auras().RemoveAurasDueToSpell(kRunicCorruption);
                    p->CastSpell(p, kRunicCorruptionOne, true);
                    DropForcedProcs();
                    ForceProcs(*p, kRunicEmpowerment, true);
                    m_struck = Strike(*p, *camel) && m_struck;
                    return;
                }

                if (atRead)
                {
                    m_rate = Fixed(p->GetFloatValue(PLAYER_RUNE_REGEN_1 + RUNE_FROST), 3);
                    float const delay = p->GetFloatValue(UNIT_FIELD_BASEATTACKTIME);
                    m_swing = Fixed(m_delay > 0.0f ? delay / m_delay : 0.0f, 2);
                    return;
                }

                m_armed = GiveTwoHander(*p) != NULL;
                m_holds = p->Auras().HasAura(kRunicEmpowerment) && p->Auras().HasAura(kRunicCorruption);
                m_delay = p->GetFloatValue(UNIT_FIELD_BASEATTACKTIME);
                DropForcedProcs();
                ForceProcs(*p, kRunicEmpowerment, true);
                m_struck = Strike(*p, *camel) && Strike(*p, *camel);
                m_buff = p->Auras().HasAura(kCorruptionBuff);
                SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kCorruptionBuff);
                m_left = holder ? holder->GetAuraMaxDuration() / 1000 : 0;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_armed || !m_holds || !m_struck)
                {
                    return "INVALID(the two-hander or a talent did not hold, or a Frost Strike was refused)";
                }
                std::string const value = std::string("buff=") + Word(m_buff) + ",rate=" + m_rate + ",swing=" +
                                          m_swing + ",left=" + std::to_string(m_left) + ",one=" + m_one;
                return value + (value == "buff=yes,rate=0.200,swing=1.00,left=6,one=0.150" ? "(OK: " : "(BUG: ") +
                       "Runic Corruption doubles the rune speed, not the swing, and a second proc adds 3 s)";
            }

        private:
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kEveryMs = 2500;

            static std::string Fixed(float value, int decimals)
            {
                char text[32];
                std::snprintf(text, sizeof(text), "%.*f", decimals, double(value));
                return text;
            }

            /// One Frost Strike that hits; whether it went.
            bool Strike(Player& p, Creature& camel)
            {
                ReadyAgain(p, kFrostStrike);
                SetRunicPower(p, 1000);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kFrostStrike, false);
                return CastsSince(m_rec, from, p, kFrostStrike) != 0;
            }

            std::string m_rate;
            std::string m_swing;
            std::string m_one;
            float m_delay = 0.0f;
            int32 m_left = 0;
            bool m_buff = false;
            bool m_armed = false;
            bool m_holds = false;
            bool m_struck = false;
        };
    }

    void RegisterDeathKnightRunicCorruptionScenarios(Runner& r)
    {
        r.Register(new DeathKnightRunicCorruption());
    }
}
