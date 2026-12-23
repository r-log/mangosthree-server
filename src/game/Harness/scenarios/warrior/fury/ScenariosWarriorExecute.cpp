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
 * @file ScenariosWarriorExecute.cpp
 * @brief The scenario of Execute's value and the extra rage it takes (1832).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprint of Execute (5308), as prints.py writes it from the client data; the base prints (the stances,
        /// Defensive State, Victorious State and Victorious) come from WarriorPrints.
        std::vector<SpellPrint> const& ExecutePrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 5308: 49 fields, fnv 83719c47
{ 5308, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 57 }, { "eff0.EffectChainAmplitude", 1050253722 }, { "eff0.EffectRealPointsPerLevel", 1059850289 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S1832 `warrior-execute`: a level 85 human warrior in Battle Stance with kAddedAttackPower more attack power added
         * as an item's stat adds it, and a Camel three yards ahead whose health is set to 15% of its maximum before each
         * cast (Execute asks for a target under 20%). He casts Execute (5308) three times, each with a plain hit forced, at
         * 300, 150 and 100 of rage (in tenths: 30, 15 and 10 rage). The spell costs 100 (10 rage), so 200, 50 and 0 are left
         * for the extra, which takes up to 200 (the second effect's 20 rage).
         *
         * The client's text reads "causing ${10+$AP*0.437*$m1/100} physical damage and consumes up to $m2 additional Rage
         * to deal up to ${$ap*0.874*$m1/100-1} additional damage", $m1 100 at level 80 and above. The armor and the done
         * bonuses are the same on every cast, so the third cast (no extra) gives their factor `k` from its amount over
         * (10 + 0.437 x attack power), and the extra damage of each other cast is its amount over `k`, less that base, over
         * (0.874 x attack power - 1): its share of the extra.
         *
         * `execute`: `ap=<attack power>,amounts=<first>/<second>/<third>,extra=<first>/<second>/<third>,after=<rage left after
         * each cast, tenths>`, the extra in thousandths of the full extra. OK at extra `1000/250/0` (within 2%) and rage
         * `0/0/0` left. The master's Execute deals its effect's own 101 and takes no extra rage (amounts equal, extra
         * `0/0/0` read as a share of nothing, rage `200/50/0` left, BUG); the head's is the text's (OK).
         */
        class WarriorExecute : public WarriorStrikeScenario
        {
        public:
            WarriorExecute() : WarriorStrikeScenario("warrior-execute", 1832, "execute") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kExecute }; }

            void AfterStage(Player& p) override
            {
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
                AddAttackPower(p, kAddedAttackPower);
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                steps.push_back(TargetHealth(15, 1000));
                for (uint32 cast = 0; cast < kCasts; ++cast)
                {
                    Step execute = Cast(kExecute, false);
                    execute.clearCooldown = true;
                    steps.push_back(execute);
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return ExecutePrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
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
                        reads["level"] = int64(p->getLevel());
                    }
                    return;
                }
                if (k > 0)
                {
                    // the rage left once the cast and its effect are over
                    reads["after"] = int64(p->GetPower(POWER_RAGE));
                    m_rec.Note("his rage after the cast " + U(k) + ": " + U(uint32(reads["after"])));
                }
                if (k < kSteps - 1)
                {
                    // the next cast: both held in combat first (out of combat a decay tick could take rage before the
                    // cast: 25 tenths every 2 s), then its rage, the Camel wounded, a plain hit forced
                    camel->Combat().AddThreat(p, 100.0f);
                    p->Combat().SetInCombatWith(camel);
                    camel->Combat().SetInCombatWith(p);
                    SetRage(*p, kRageBefore[k]);
                    camel->SetHealth(camel->GetMaxHealth() * 15 / 100);
                    ForceCleanHit(*p);
                    m_rec.Note("his rage before the next cast: " + U(p->GetPower(POWER_RAGE)) + ", the Camel at " +
                               U(uint32(uint64(camel->GetHealth()) * 100 / camel->GetMaxHealth())) + "% of its health");
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                int64 amount[kCasts];
                int64 after[kCasts];
                for (uint32 cast = 0; cast < kCasts; ++cast)
                {
                    amount[cast] = st.seen[cast + 1].logRead ? int64(st.seen[cast + 1].amount) : 0;
                    after[cast] = Kept(st, cast + 1, "after");
                }
                int64 const ap = Kept(st, 1, "ap");
                // $m1 at level 80 and above is 100; the third cast takes no extra
                double const base = 10.0 + 0.437 * double(ap);
                double const extra = 0.874 * double(ap) - 1.0;
                double const k = amount[2] > 0 ? double(amount[2]) / base : 0.0;
                double share[kCasts] = { 0.0, 0.0, 0.0 };
                for (uint32 cast = 0; cast < kCasts; ++cast)
                {
                    share[cast] = k > 0.0 && extra > 0.0 ? (double(amount[cast]) / k - base) / extra : 0.0;
                }
                std::string const value = "ap=" + std::to_string(ap) + ",amounts=" + std::to_string(amount[0]) + "/" +
                                          std::to_string(amount[1]) + "/" + std::to_string(amount[2]) + ",extra=" +
                                          Thousandths(share[0]) + "/" + Thousandths(share[1]) + "/" + Thousandths(share[2]) +
                                          ",after=" + std::to_string(after[0]) + "/" + std::to_string(after[1]) + "/" +
                                          std::to_string(after[2]);
                bool const ok = amount[0] > 0 && amount[1] > 0 && amount[2] > 0 && Kept(st, 1, "level") == 85 &&
                                NearTo(share[0], 1.0, 0.0, 0.02) && NearTo(share[1], 0.25, 0.0, 0.02) &&
                                NearTo(share[2], 0.0, 0.0, 0.02) && after[0] == 0 && after[1] == 0 && after[2] == 0;
                std::string const detail =
                    "Execute (5308) deals 10 and 43.7% of attack power times $m1 (100 at level 85) and spends what rage is left after "
                    "its cost, up to 20, for its share of up to 87.4% more, as the client's text reads: all the extra at 300 rage, a "
                    "quarter of it at 150, none at 100, and no rage left";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kExecute = 5308;
            static constexpr int32 kAddedAttackPower = 1000;
            static constexpr uint32 kCasts = 3;
            static constexpr uint32 kSteps = kCasts + 1;

            /// His rage before the cast after step k's read, in tenths: 30, 15 and 10 rage.
            static constexpr uint32 kRageBefore[kSteps] = { 300, 150, 100, 0 };
        };
    }

    void RegisterWarriorExecuteScenarios(Runner& r)
    {
        r.Register(new WarriorExecute());
    }
}
