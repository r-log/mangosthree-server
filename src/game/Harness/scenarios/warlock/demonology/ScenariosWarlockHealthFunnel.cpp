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

#include "Harness/StagedWarlockScenario.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"
#include "entities/creature/Pet.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockHealthFunnel.cpp
 * @brief Health Funnel's scenario: Health Funnel (755) cast at the Voidwalker by a warlock who holds Improved Health
 * Funnel's second rank. Order 1349.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1349 `warlock-health-funnel-talent`: Health Funnel (755) cast at his Voidwalker (a third of its health, by call)
         * by a level 85 human warlock whose first talent is Demonic Embrace, with Improved Health Funnel's second rank
         * (18704, put on him by call as a passive aura), Precision (13843, by call) and his spell crit taken to none by
         * Increased Critical Spell (23434, at -100, by call), so that no tick crits. His mana is set to its maximum before
         * the cast, which is the cast handler's (CastAsHandler). A channel is cast at the next update, so its ticks are
         * judged at their reads. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Voidwalker's health set to a third of its maximum and his own to his maximum, Health Funnel
         *     cast at the Voidwalker, a channel of 3 s with a tick every second; the step lasts 1.5 s;
         *  2. at 1.8 s, after the first tick and before the second: the health he lost, which damage cut the Voidwalker
         *     holds (60955 and 60956), which funnel auras stand; the step lasts 1.0 s;
         *  3. at 2.8 s, after the second tick and before the third: the same reads; the step lasts 2.0 s;
         *  4. at 4.8 s, after the channel has ended: the same reads; the step lasts 1.0 s.
         *
         * `funnel`: `funnel=ticks=<the funnel's heal ticks on the Voidwalker, over the four steps>,paid=<the health he had lost
         * at the first read>/<at the second>/<the cost of one tick the data gives, below>,perTick=<the thousandths of his
         * maximum health the first tick cost>/<the second>,cut=<1 when the Voidwalker held 60956 at the first read>/<at the
         * second>/<1 when he held 60955 or 60956 himself at the first>/<1 when the Voidwalker held 60955 or 60956 after the
         * channel>,gone=<1 when the Voidwalker still held the funnel after the channel>/<1 when he did>,heal=<each tick's
         * amount joined by +>/<the Voidwalker's maximum health>,logged=<the damage logs of 755 he dealt, over the four
         * steps: a funnel tick logs none, its cost takes no damage log>`. The cost of a tick is the third effect's 1 percent of his
         * maximum health (the client's text, "Sacrifices $s3% of your total health") cut by the talent's second effect, -20
         * (op 14, "reduces the health cost by $s2%"): maximum health x 1 x 80 / 10000, the fraction cut off. OK when the
         * funnel ticked twice or more (the cut did not end it: the damage cut and the funnel share an icon), he had lost one
         * cost at the first read and two at the second, the Voidwalker held 60956 at both reads (the text: "your summoned
         * demon takes $60956s1% less damage while under the effect of your Health Funnel", -30), he held neither cut, and
         * after the channel the Voidwalker held neither cut nor the funnel and he held no funnel. The heal per tick is the
         * engine's and is no judged number (the talent's first effect raises it). The master pays 1 percent a tick, with
         * no talent cut, and casts no damage cut: BUG.
         */
        class WarlockHealthFunnelTalent : public WarlockKeeperScenario
        {
        public:
            WarlockHealthFunnelTalent() : WarlockKeeperScenario("warlock-health-funnel-talent", 1349, "funnel") {}

        protected:
            std::vector<uint32> Spells() const override { return { kHealthFunnel }; }
            uint32 PetEntry() const override { return kVoidwalkerEntry; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kCastMs), Wait(kFirstMs), Wait(kSecondMs), Wait(kAfterMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = StagingPrints();
                std::vector<SpellPrint> const more = Pick({ kCritAura, kHealthFunnel, kImprovedHealthFunnel2, kFunnelCut2 });
                prints.insert(prints.end(), more.begin(), more.end());
                AppendDemonPrints(prints, DEMON_VOIDWALKER);
                return prints;
            }

            void AfterStage(Player& p) override
            {
                WarlockKeeperScenario::AfterStage(p);
                int32 points = -kCritAuraPoints;
                p.CastCustomSpell(&p, kCritAura, &points, NULL, NULL, true);
                PutAura(&p, kImprovedHealthFunnel2);
                m_rec.Note("his spell crit taken to none by " + U(kCritAura) + " at -100: " + (p.Auras().HasAura(kCritAura) ? "held" : "not held") +
                           "; Improved Health Funnel (" + U(kImprovedHealthFunnel2) + ") put on him by call: " +
                           (p.Auras().HasAura(kImprovedHealthFunnel2) ? "held" : "not held"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                Pet* demon = p->GetPet();
                if (k == kCast)
                {
                    reads["demon"] = demon ? 1 : 0;
                    reads["talent"] = Holds(p, kImprovedHealthFunnel2);
                    if (!demon)
                    {
                        m_rec.Note("he has no Voidwalker; nothing is cast");
                        return;
                    }
                    demon->SetHealth(demon->GetMaxHealth() / 3);
                    p->SetHealth(p->GetMaxHealth());
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["full"] = int64(p->GetMaxHealth());
                    reads["demonMax"] = int64(demon->GetMaxHealth());
                    reads["cast"] = int64(CastAsHandler(p, kHealthFunnel, demon, uint8(k + 1)));
                    m_rec.Note("the Voidwalker's health set to a third of " + std::to_string(reads["demonMax"]) + ", his own to " +
                               std::to_string(reads["full"]) + "; his Health Funnel at the Voidwalker: cast " + U(uint32(reads["cast"])));
                    return;
                }
                int64 const full = Kept(st, kCast, "full");
                reads["lost"] = full > 0 ? full - int64(p->GetHealth()) : -1;
                reads["cut2"] = Holds(demon, kFunnelCut2);
                reads["cutAny"] = Holds(demon, kFunnelCut1) + Holds(demon, kFunnelCut2);
                reads["cutOnHim"] = Holds(p, kFunnelCut1) + Holds(p, kFunnelCut2);
                reads["funnelOnDemon"] = Holds(demon, kHealthFunnel);
                reads["funnelOnHim"] = Holds(p, kHealthFunnel);
                m_rec.Note("the health he has lost " + std::to_string(reads["lost"]) + " of " + std::to_string(full) + "; the Voidwalker holds the funnel " +
                           std::to_string(reads["funnelOnDemon"]) + ", 60955 and 60956 " + std::to_string(reads["cutAny"]) + " of them, he holds the funnel " +
                           std::to_string(reads["funnelOnHim"]) + " and the cuts " + std::to_string(reads["cutOnHim"]));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ran = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ran = ran && Kept(st, k, "ran") == 1;
                }
                ran = ran && Kept(st, kCast, "demon") == 1 && Kept(st, kCast, "talent") == 1 && Kept(st, kCast, "cast") == int64(kHealthFunnel);
                int64 const full = Kept(st, kCast, "full");
                int64 const demonMax = Kept(st, kCast, "demonMax");
                int64 const cost = full > 0 ? full * kCostPercent * (100 + kCostModifier) / 10000 : 0;
                std::vector<uint32> ticks;
                size_t logged = 0;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    std::vector<uint32> const part = TickAmounts(k, kHealthFunnel);
                    ticks.insert(ticks.end(), part.begin(), part.end());
                    logged += HitAmounts(k, kHealthFunnel).size();
                }
                int64 const first = Kept(st, kFirst, "lost");
                int64 const second = Kept(st, kSecond, "lost");
                int64 const cutFirst = Kept(st, kFirst, "cut2");
                int64 const cutSecond = Kept(st, kSecond, "cut2");
                int64 const onHim = Kept(st, kFirst, "cutOnHim");
                int64 const cutAfter = Kept(st, kAfter, "cutAny");
                int64 const funnelAfter = Kept(st, kAfter, "funnelOnDemon");
                int64 const funnelOnHimAfter = Kept(st, kAfter, "funnelOnHim");
                std::string const value = "funnel=ticks=" + U(uint32(ticks.size())) + ",paid=" + std::to_string(first) + "/" + std::to_string(second) + "/" +
                                          std::to_string(cost) + ",perTick=" + std::to_string(Permille(first, full)) + "/" +
                                          std::to_string(Permille(second - first, full)) + ",cut=" + std::to_string(cutFirst) + "/" +
                                          std::to_string(cutSecond) + "/" + std::to_string(onHim) + "/" + std::to_string(cutAfter) + ",gone=" +
                                          std::to_string(funnelAfter) + "/" + std::to_string(funnelOnHimAfter) + ",heal=" + Joined(ticks) + "/" +
                                          std::to_string(demonMax) + ",logged=" + U(uint32(logged));
                bool const ok = ran && ticks.size() >= 2 && cost > 0 && first == cost && second == 2 * cost && cutFirst == 1 && cutSecond == 1 &&
                                onHim == 0 && cutAfter == 0 && funnelAfter == 0 && funnelOnHimAfter == 0 && logged == 0;
                std::string const detail =
                    "each tick of Health Funnel (" + U(kHealthFunnel) + ") costs him the third effect's 1 percent of his maximum health cut by Improved "
                    "Health Funnel's second rank (" + U(kImprovedHealthFunnel2) + ", -20 percent of the cost), and while the funnel runs his Voidwalker "
                    "holds the damage cut " + U(kFunnelCut2) + " (-30 percent damage taken), which leaves with the funnel; the master pays 1 percent a "
                    "tick and casts no damage cut";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHealthFunnel = 755;
            static constexpr uint32 kImprovedHealthFunnel2 = 18704; ///< Improved Health Funnel, rank 2: effect 1 is the cost modifier, -20 percent
            static constexpr uint32 kFunnelCut1 = 60955;            ///< the damage cut of rank 1 (-15 percent), none of this scenario's
            static constexpr uint32 kFunnelCut2 = 60956;            ///< the damage cut of rank 2: -30 percent damage taken, no duration
            static constexpr int64 kCostPercent = 1;                ///< the funnel's third effect: the share of his maximum health a tick costs him
            static constexpr int64 kCostModifier = -20;             ///< the talent's second effect, rank 2: the percent the cost is changed by
            static constexpr uint32 kCastMs = 1500;
            static constexpr uint32 kFirstMs = 1000;
            static constexpr uint32 kSecondMs = 2000;
            static constexpr uint32 kAfterMs = 1000;
            static constexpr uint32 kCast = 0;
            static constexpr uint32 kFirst = 1;
            static constexpr uint32 kSecond = 2;
            static constexpr uint32 kAfter = 3;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterWarlockHealthFunnelScenarios(Runner& r)
    {
        r.Register(new WarlockHealthFunnelTalent());
    }
}
