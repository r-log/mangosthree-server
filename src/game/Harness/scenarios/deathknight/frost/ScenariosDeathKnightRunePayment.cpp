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
 * @file ScenariosDeathKnightRunePayment.cpp
 * @brief What a death knight's ability costs him when its target avoids it (2225).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenario stages (Spell.dbc).
        constexpr uint32 kObliterate = 49020;
        constexpr uint32 kDeathStrike = 49998;
        constexpr uint32 kFrostStrike = 49143;

        // --- 2225 --------------------------------------------------------------------------------------------------

        /**
         * S2225 `deathknight-failed-ability-pays`: a two-hander. Obliterate 49020, Death Strike 49998 and Frost Strike
         * 49143, each against a Camel that is hit, misses, dodges and parries, all in one act so that nothing
         * recharges or decays in between. For the rune strikes each cast starts with six ready runes and no runic
         * power and is read as runes spent and runic power held, in tenths; for Frost Strike (cost 400) it starts with
         * 1000 and is read as the tenths spent. `goMasks` is the ready mask before and after that SMSG_SPELL_GO
         * carries for each Obliterate.
         */
        class DeathKnightFailedAbilityPays : public DeathKnightProofScenario
        {
        public:
            DeathKnightFailedAbilityPays()
                : DeathKnightProofScenario("deathknight-failed-ability-pays", 2225, "failedAbilityPays") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kObliterate, kDeathStrike, kFrostStrike }; }

            bool Heals() const override { return true; }            // Death Strike
            bool TakesDamage() const override { return true; }      // an avoided strike still draws the Camel

            std::vector<Step> Steps() const override { return { Wait(kEveryMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 49020: 72 fields, fnv 50e56a9c
{ 49020, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 49998: 72 fields, fnv 7d397963
{ 49998, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 112 }, { "eff0.EffectChainAmplitude", 1101004800 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 7 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 49143: 49 fields, fnv f6964980
{ 49143, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 87 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 130 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                m_obliterate = Strikes(*p, *camel, kObliterate);
                m_deathStrike = Strikes(*p, *camel, kDeathStrike);
                m_frostStrike = Strikes(*p, *camel, kFrostStrike);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_armed || !m_outcomes)
                {
                    return "INVALID(the two-hander did not hold, or a strike did not take its forced outcome)";
                }
                std::string const value = "obliterate=" + m_obliterate + ",deathStrike=" + m_deathStrike +
                                          ",frostStrike=" + m_frostStrike + ",goMasks=" + m_masks;
                bool const ok = value == "obliterate=2:200/0:0/0:0/0:0,deathStrike=2:200/2:200/2:200/2:200,"
                                         "frostStrike=400/80/80/80,goMasks=63>43/63>63/63>63/63>63";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "an avoided ability with the discount costs no rune and a fifth of its runic power)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 1500;

            /// The four casts of `spell`, hit, miss, dodge and parry, each as its cost.
            std::string Strikes(Player& p, Creature& camel, uint32 spell)
            {
                static Combat::ForcedOutcome const outcomes[] = {
                    Combat::ForcedOutcome::Hit, Combat::ForcedOutcome::Miss,
                    Combat::ForcedOutcome::Dodge, Combat::ForcedOutcome::Parry };
                std::string text;
                for (Combat::ForcedOutcome outcome : outcomes)
                {
                    ReadyCast(p, spell);
                    uint32 const power = SetRunicPower(p, spell == kFrostStrike ? 1000 : 0);
                    ArmStrike(p, outcome);
                    size_t const from = m_rec.Packets().size();
                    p.CastSpell(&camel, spell, false);
                    m_outcomes = m_outcomes && CastsSince(m_rec, from, p, spell) == 1 &&
                                 (HitsSince(m_rec, from, spell) > 0) == (outcome == Combat::ForcedOutcome::Hit);

                    uint32 spent = 0;
                    uint8 const ready = ReadRunes(p).ready;
                    for (uint8 i = 0; i < MAX_RUNES; ++i)
                    {
                        spent += (ready & (1u << i)) ? 0u : 1u;
                    }
                    if (spell == kObliterate)
                    {
                        GoRunes const go = GoRunesSince(m_rec, from, p, spell);
                        m_masks += m_masks.empty() ? "" : "/";
                        m_masks += go.carried ? std::to_string(go.before) + ">" + std::to_string(go.after) : "none";
                    }

                    text += text.empty() ? "" : "/";
                    text += spell == kFrostStrike ? std::to_string(int32(power) - int32(RunicPower(p)))
                                                  : std::to_string(spent) + ":" + std::to_string(RunicPower(p));
                }
                return text;
            }

            std::string m_obliterate;
            std::string m_deathStrike;
            std::string m_frostStrike;
            std::string m_masks;
            bool m_outcomes = true;
            bool m_armed = false;
        };
    }

    void RegisterDeathKnightRunePaymentScenarios(Runner& r)
    {
        r.Register(new DeathKnightFailedAbilityPays());
    }
}
