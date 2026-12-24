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
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightRunicReturn.cpp
 * @brief The scenario of Runic Return (2252): a death knight who holds the passive of the Gladiator's Desecration
 * four-piece bonus is snared and gains the runic power over time.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2252 `deathknight-runic-return`: one step. He is taught the passive 61257, which in play comes from the set
         * bonus alone. The Camel, hostile for the cast alone, casts Chains of Ice (45524) at him, its hit forced;
         * whether he holds Runic Return (61258) after it, and its amount a tick (tenths of runic power) and length.
         *
         * `runicReturn`: `held=<yes or no>,return=<yes or no>,amount=<tenths>,ms=<length>`. A guard, OK on both trees at
         * `held=yes,return=yes,amount=30,ms=5000`: the script keeps the engine arm's rule.
         */
        class DeathKnightRunicReturn : public DeathKnightProofScenario
        {
        public:
            DeathKnightRunicReturn()
                : DeathKnightProofScenario("deathknight-runic-return", 2252, "runicReturn") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<uint32> KitSpells() const override { return { kPassive }; }

            std::vector<Step> Steps() const override { return { Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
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
                m_held = Holds(p, kPassive) == 1;
                ChainHim(*camel, *p);
                m_chained = Holds(p, kChainsOfIce) == 1;
                m_return = Holds(p, kRunicReturn) == 1;
                m_amount = AmountOf(*p, kRunicReturn, EFFECT_INDEX_0);
                SpellAuraHolder const* power = p->Auras().GetSpellAuraHolder(kRunicReturn);
                m_length = power ? power->GetAuraMaxDuration() : -1;
                p->Auras().RemoveAurasDueToSpell(kChainsOfIce);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_chained)
                {
                    return "INVALID(Chains of Ice did not land on him)";
                }
                std::string const value = std::string("held=") + Word(m_held) + ",return=" + Word(m_return) +
                                          ",amount=" + std::to_string(m_amount) + ",ms=" + std::to_string(m_length);
                bool const ok = value == "held=yes,return=yes,amount=30,ms=5000";
                std::string const detail = "a snare gives the holder of the passive 3 runic power a second for 5 "
                                           "seconds";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// The Camel's Chains of Ice at him: hostile for the cast alone, its spell hit raised by 100, its magic hit
            /// forced.
            static void ChainHim(Creature& camel, Player& victim)
            {
                float const owned = camel.Combat().m_modSpellHitChance;
                uint32 const native = camel.getFaction();
                camel.Combat().m_modSpellHitChance = owned + 100.0f;
                camel.setFaction(kHostileCasterFaction);
                ForcedOutcomes::DropArmedOf(camel.GetObjectGuid());
                Force(camel, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                camel.CastSpell(&victim, kChainsOfIce, true);
                ForcedOutcomes::DropArmedOf(camel.GetObjectGuid());
                camel.setFaction(native);
                camel.Combat().m_modSpellHitChance = owned;
            }

            static constexpr uint32 kPassive = 61257;
            static constexpr uint32 kRunicReturn = 61258;
            static constexpr uint32 kChainsOfIce = 45524;
            static constexpr uint32 kStepMs = 1500;
            static constexpr size_t kSteps = 1;

            bool m_held = false;
            bool m_chained = false;
            bool m_return = false;
            int32 m_amount = -1;
            int32 m_length = -1;
        };
    }

    void RegisterDeathKnightRunicReturnScenarios(Runner& r)
    {
        r.Register(new DeathKnightRunicReturn());
    }
}
