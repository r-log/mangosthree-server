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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorHeroicStrike.cpp
 * @brief The scenario of Heroic Strike's attack power share (1830).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprint of Heroic Strike (78), as prints.py writes it from the client data; the base prints (the stances,
        /// Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& HeroicStrikePrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 78: 49 fields, fnv 9ebf1251
{ 78, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056964608 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1830 `warrior-heroic-strike`: a level 85 human warrior in Battle Stance with a Camel three yards ahead. He casts
         * Heroic Strike (78) twice at it, each cast with a plain hit forced (no miss, no block, no crit) and rage set to its
         * maximum, the first at the attack power he is staged with and the second after kAddedAttackPower more is added to
         * it as an item's attack power stat adds it. The spell's cooldown is taken off him before each cast (a cooldown
         * stored on the wall clock never runs out on the stepped clock).
         *
         * The client's text reads "instantly deals ${8+$ap*60/100} physical damage". The armor of the Camel and the
         * caster's done bonuses are the same for both casts, so the ratio of the two logged amounts is the ratio of the
         * two values: (8 + 0.60 x the second attack power) over (8 + 0.60 x the first).
         *
         * `heroicStrike`: `ap=<first>/<second>,amounts=<first>/<second>,ratio=<measured>/<wanted>` (thousandths). OK
         * when the measured ratio is within 1% of the wanted one. The master's Heroic Strike deals its effect's own 5 at
         * any attack power (ratio 1000, BUG); the head's is the text's (OK).
         */
        class WarriorHeroicStrike : public WarriorStrikeScenario
        {
        public:
            WarriorHeroicStrike() : WarriorStrikeScenario("warrior-heroic-strike", 1830, "heroicStrike") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kHeroicStrike }; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(Wait(600));
                for (uint32 cast = 0; cast < 2; ++cast)
                {
                    Step strike = Cast(kHeroicStrike, false);
                    strike.clearCooldown = true;
                    steps.push_back(strike);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return HeroicStrikePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !p)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    if (k > 0)
                    {
                        reads["ap"] = AttackPowerOf(*p);
                    }
                    return;
                }
                if (k == 1)
                {
                    // the second cast is made at more attack power
                    AddAttackPower(*p, kAddedAttackPower);
                    m_rec.Note("his attack power raised by " + U(uint32(kAddedAttackPower)) + " to " + U(uint32(AttackPowerOf(*p))));
                }
                if (k < kSteps - 1)
                {
                    // the next cast: all the rage, a plain hit forced
                    SetRage(*p, 1000);
                    ForceCleanHit(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                int64 const first = st.seen[1].logRead ? int64(st.seen[1].amount) : 0;
                int64 const second = st.seen[2].logRead ? int64(st.seen[2].amount) : 0;
                int64 const apFirst = Kept(st, 1, "ap");
                int64 const apSecond = Kept(st, 2, "ap");
                double const wanted = (8.0 + 0.60 * double(apSecond)) / (8.0 + 0.60 * double(apFirst));
                double const measured = first > 0 ? double(second) / double(first) : 0.0;
                std::string const value = "ap=" + std::to_string(apFirst) + "/" + std::to_string(apSecond) + ",amounts=" +
                                          std::to_string(first) + "/" + std::to_string(second) + ",ratio=" + Thousandths(measured) +
                                          "/" + Thousandths(wanted);
                bool const ok = first > 0 && second > 0 && apSecond > apFirst && NearTo(measured, wanted, 1.0, 0.0);
                std::string const detail =
                    "Heroic Strike (78) deals 8 and 60% of attack power as the client's text reads: the second cast, made at " +
                    std::to_string(kAddedAttackPower) + " more attack power, deals the ratio of the two values of the first";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHeroicStrike = 78;
            static constexpr int32 kAddedAttackPower = 1000;
            static constexpr uint32 kSteps = 3;
        };
    }

    void RegisterWarriorHeroicStrikeScenarios(Runner& r)
    {
        r.Register(new WarriorHeroicStrike());
    }
}
