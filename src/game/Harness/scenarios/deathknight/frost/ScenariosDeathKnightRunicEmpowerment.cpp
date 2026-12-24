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
 * @file ScenariosDeathKnightRunicEmpowerment.cpp
 * @brief Runic Empowerment 81229 readying a rune (2230).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenario stages (Spell.dbc).
        constexpr uint32 kDeathCoil = 47541;
        constexpr uint32 kFrostStrike = 49143;
        constexpr uint32 kRunicEmpowerment = 81229;

        // --- 2230 --------------------------------------------------------------------------------------------------

        /**
         * S2230 `deathknight-runic-empowerment`: a two-hander. Three Frost Strikes in one act, the proc forced to land
         * each time: both frost runes spent and a hit, both spent and a miss, only slot 4 spent and a hit. The runes
         * are read after each. Last a Death Coil 47541 with both spent: its damage 47632 is a missile, so the runes
         * are read at the step's read (`coil`).
         */
        class DeathKnightRunicEmpowerment : public DeathKnightProofScenario
        {
        public:
            DeathKnightRunicEmpowerment()
                : DeathKnightProofScenario("deathknight-runic-empowerment", 2230, "runicEmpowerment") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kDeathCoil, kFrostStrike, kRunicEmpowerment }; }

            std::vector<Step> Steps() const override { return { WaitRead(kEveryMs, kReadMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 49143: 49 fields, fnv f6964980
{ 49143, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 87 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 130 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 47541: 26 fields, fnv 00dd029a
{ 47541, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 167 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 47632: 26 fields, fnv 111117a2
{ 47632, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 600 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }

                if (atRead)
                {
                    m_coil = RuneText(ReadRunes(*p));
                    return;
                }

                m_armed = GiveTwoHander(*p) != NULL;
                m_holds = p->Auras().HasAura(kRunicEmpowerment);
                m_hit = Strike(*p, *camel, Combat::ForcedOutcome::Hit, true);
                m_miss = Strike(*p, *camel, Combat::ForcedOutcome::Miss, true);
                m_none = Strike(*p, *camel, Combat::ForcedOutcome::Hit, false);
                Coil(*p, *camel);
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
                    return "INVALID(the two-hander or Runic Empowerment did not hold)";
                }
                std::string const value = "hit=" + m_hit + ",miss=" + m_miss + ",none=" + m_none + ",coil=" + m_coil;
                return value + (value == "hit=BBUUfF,miss=BBUUff,none=BBUUfF,coil=BBUUfF" ? "(OK: " : "(BUG: ") +
                       "a landed Frost Strike or Death Coil readies a waiting rune, a miss and a lone one do not)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 3000;
            static constexpr uint32 kReadMs = 2500;     ///< past the flight of the Death Coil

            /// Slot 4 spent, and slot 5 too when `both`, then one Frost Strike with `hit`; the runes after it.
            std::string Strike(Player& p, Creature& camel, Combat::ForcedOutcome hit, bool both)
            {
                ReadyAgain(p, kFrostStrike);
                ReadyRunes(p);
                SetRune(p, 4, RUNE_FROST, kRuneMs);
                SetRune(p, 5, RUNE_FROST, both ? kRuneMs : 0);
                SetRunicPower(p, 1000);
                ArmStrike(p, hit);
                DropForcedProcs();
                ForceProcs(p, kRunicEmpowerment, true);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kFrostStrike, false);
                return CastsSince(m_rec, from, p, kFrostStrike) ? RuneText(ReadRunes(p)) : "refused";
            }

            /// Both frost runes spent, then one Death Coil that hits, the proc forced.
            void Coil(Player& p, Creature& camel)
            {
                ReadyAgain(p, kDeathCoil);
                ReadyRunes(p);
                SetRune(p, 4, RUNE_FROST, kRuneMs);
                SetRune(p, 5, RUNE_FROST, kRuneMs);
                SetRunicPower(p, 1000);
                DropForced();
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                DropForcedProcs();
                ForceProcs(p, kRunicEmpowerment, true);
                p.CastSpell(&camel, kDeathCoil, false);
            }

            std::string m_coil;
            std::string m_hit;
            std::string m_miss;
            std::string m_none;
            bool m_armed = false;
            bool m_holds = false;
        };
    }

    void RegisterDeathKnightRunicEmpowermentScenarios(Runner& r)
    {
        r.Register(new DeathKnightRunicEmpowerment());
    }
}
