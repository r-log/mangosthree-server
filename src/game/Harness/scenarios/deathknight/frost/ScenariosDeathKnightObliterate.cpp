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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightObliterate.cpp
 * @brief The scenario of Obliterate and the diseases on its target (2270).
 */

namespace Harness
{
    namespace
    {
        /// The fingerprints beyond the base prints, as prints.py writes them from the client data.
        std::vector<SpellPrint> const& ObliteratePrints()
        {
            static std::vector<SpellPrint> const prints = DeathKnightPrints(
            {
// 49020: 72 fields, fnv 50e56a9c
{ 49020, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2270 `deathknight-obliterate-keeps`: a level 85 human death knight with a two-hander and a Camel three yards
         * ahead with his Blood Plague and Frost Fever, then one Obliterate (49020) that hits.
         *
         * `left`: his diseases on the Camel after it. OK at `left=2`: the client's Obliterate consumes none. At the base
         * (BUG) `left=0`.
         */
        class DeathKnightObliterateKeeps : public DeathKnightProofScenario
        {
        public:
            DeathKnightObliterateKeeps()
                : DeathKnightProofScenario("deathknight-obliterate-keeps", 2270, "deathknightObliterateKeeps") {}

        protected:
            std::vector<SpellPrint> Prints() const override { return ObliteratePrints(); }
            std::vector<uint32> KitSpells() const override { return { kObliterate }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= 1)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["armed"] = GiveTwoHander(*p) != NULL ? 1 : 0;
                ReadyCast(*p, kObliterate);
                reads["put"] = PutDiseases(*p, *camel);
                ArmStrike(*p, Combat::ForcedOutcome::Hit);      // after the diseases, which drop what was armed
                size_t const from = m_rec.Packets().size();
                p->CastSpell(camel, kObliterate, false);
                reads["went"] = CastsSince(m_rec, from, *p, kObliterate);
                int64 left = 0;
                for (uint32 disease : { 55078u, 55095u })
                {
                    left += camel->Auras().GetSpellAuraHolder(disease, p->GetObjectGuid()) ? 1 : 0;
                }
                reads["left"] = left;
                m_rec.Note("Obliterate leaves " + std::to_string(left) + " of his diseases");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "armed") != 1 || Kept(st, 0, "put") != 2 || Kept(st, 0, "went") != 1)
                {
                    return "INVALID(his weapon, the diseases or the Obliterate did not hold)";
                }
                std::string const value = "left=" + std::to_string(Kept(st, 0, "left"));
                return value + (value == "left=2" ? "(OK: " : "(BUG: ") + "Obliterate consumes no disease)";
            }

        private:
            static constexpr uint32 kObliterate = 49020;
            static constexpr uint32 kActMs = 1500;
        };
    }

    void RegisterDeathKnightObliterateScenarios(Runner& r)
    {
        r.Register(new DeathKnightObliterateKeeps());
    }
}
