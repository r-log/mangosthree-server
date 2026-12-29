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
#include "data/dbc/DBCStores.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarriorBloodthirst.cpp
 * @brief The scenario of Bloodthirst's hit: its share of attack power, its rage, its cooldown and its global cooldown
 * (1911).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /**
         * S1911 `warrior-bloodthirst`: a level 85 human warrior in Battle Stance, staged as a Fury warrior (FuryPath():
         * the primary tree is Fury and teaches Bloodthirst 23881) with a one-hander in each hand and a Camel three
         * yards ahead, its armor taken to 0 by call. He casts Bloodthirst twice at it, each cast made by call in the
         * act of a wait (so that nothing runs between the rage set, the hit armed and the cast): his rage set to the
         * cost, 200 tenths (23881's power cost, 20 rage), so that none is left at the hit (master's rage-scaled mastery
         * multiplier reads 1), him and the Camel held in combat, the cooldowns off (ReadyAgain), a plain hit forced.
         * 2000 more attack power is added before the first cast as an item's stat adds it, 3000 more before the
         * second:
         *  - the hit: the logged damage over his attack power, over Battle Stance's 1.05 (21156's first effect: +5%
         *    damage done, aura 79) is the text's 0.80 (the first effect's 80 over a hundred: ${$AP*$m1/100}) at both
         *    attack powers, whatever armor and rating do (the armor is 0, no mastery is taught, no crit is forced);
         *  - the rage: the cast takes the cost, 200 tenths, read right after it;
         *  - the cooldown: the cast stores its own entry and its category's, category 971 (read from the spell) for
         *    3000 ms (the category's recovery; the spell's own is 0), read from the stored entry against the clock read
         *    before and after the cast;
         *  - the global cooldown: 1500 ms, read right after the cast.
         *
         * `bloodthirst`: `share=<first>/<second>,rage=<spent>,cd=<category>/<stored ms>,gcd=<ms>`. OK at
         * `share=0.80/0.80,rage=200,cd=971/3000,gcd=1500` on both trees: the damage rule moves from the engine's
         * school-damage arm to a class row (warrior/fury/Bloodthirst.cpp) and does the same. The shares are judged
         * within 1% of 0.80, the amounts are printed in the notes.
         */
        class WarriorBloodthirst : public WarriorBloodthirstScenario
        {
        public:
            WarriorBloodthirst() : WarriorBloodthirstScenario("warrior-bloodthirst", 1911, "bloodthirst") {}

        protected:
            void AfterStage(Player& p) override
            {
                m_weapons = GiveDualWield(p);
                EnterStance(p, kBattleStance);
                SetRage(p, 0);
            }

            std::vector<Step> Steps() const override
            {
                // the two casts are made by call in the acts of steps 1 and 2, so these are waits of a cast's length
                return { Wait(500), Wait(kCastGapMs), Wait(kCastGapMs) };
            }

            std::vector<SpellPrint> Prints() const override { return BloodthirstPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                camel->SetArmor(0);
                if (k == 0)
                {
                    AddAttackPower(*p, kFirstAttackPower);
                    m_rec.Note("the Camel's armor taken to " + U(camel->GetArmor()) + " by call; his attack power raised by " +
                               U(uint32(kFirstAttackPower)) + " to " + U(uint32(AttackPowerOf(*p))));
                    return;
                }
                if (k == 2)
                {
                    AddAttackPower(*p, kMoreAttackPower);
                }
                // in one act, so that no regeneration or decay tick runs between the set and the spend: held in combat,
                // the cooldowns off, the rage at the cost, a plain hit armed, the clock read around the cast
                HoldInCombat(*p, *camel);
                ReadyAgain(*p, kBloodthirst);
                SetRage(*p, kCostRage);
                ForceCleanHit(*p);
                int64 const before = WorldClock::NowUnixMs();
                reads["cast"] = int64(CastAsHandler(p, kBloodthirst, camel, uint8(k + 1)));
                int64 const after = WorldClock::NowUnixMs();
                p->Combat().AttackStop();
                SpellEntry const* info = sSpellStore.LookupEntry(kBloodthirst);
                reads["rage"] = int64(kCostRage) - int64(p->GetPower(POWER_RAGE));
                reads["category"] = info ? int64(info->GetCategory()) : -1;
                reads["cooldown"] = StoredCooldownMsOf(*p, kBloodthirst, before, after, kCategorySeconds);
                reads["gcd"] = info ? int64(p->GetGlobalCooldownMgr().GetGlobalCooldown(info)) : -1;
                reads["ap"] = AttackPowerOf(*p);
                m_rec.Note("his Bloodthirst at the Camel (armor " + U(camel->GetArmor()) + "): cast " + std::to_string(reads["cast"]) +
                           ", attack power " + std::to_string(reads["ap"]) + ", rage spent " + std::to_string(reads["rage"]) +
                           ", category " + std::to_string(reads["category"]) + " stored " + std::to_string(reads["cooldown"]) +
                           " ms, global cooldown " + std::to_string(reads["gcd"]) + " ms");
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_weapons)
                {
                    return "INVALID(his one-hander did not hold in each hand; the gear notes name what he holds)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::vector<int64> const firstHits = AmountsIn(1, kBloodthirst);
                std::vector<int64> const secondHits = AmountsIn(2, kBloodthirst);
                int64 const first = firstHits.empty() ? 0 : firstHits[0];
                int64 const second = secondHits.empty() ? 0 : secondHits[0];
                int64 const apFirst = Kept(st, 1, "ap");
                int64 const apSecond = Kept(st, 2, "ap");
                double const shareFirst = apFirst > 0 ? double(first) / (double(apFirst) * kStanceMultiplier) : 0.0;
                double const shareSecond = apSecond > 0 ? double(second) / (double(apSecond) * kStanceMultiplier) : 0.0;
                int64 const spent = Kept(st, 1, "rage");
                int64 const category = Kept(st, 1, "category");
                int64 const cooldown = Kept(st, 1, "cooldown");
                int64 const gcd = Kept(st, 1, "gcd");
                std::string const value = "share=" + HundredthsText(shareFirst) + "/" + HundredthsText(shareSecond) + ",rage=" +
                                          std::to_string(spent) + ",cd=" + std::to_string(category) + "/" + std::to_string(cooldown) +
                                          ",gcd=" + std::to_string(gcd);
                bool const ok = first > 0 && second > 0 && apSecond > apFirst && NearTo(shareFirst, kShare, 1.0, 0.0) &&
                                NearTo(shareSecond, kShare, 1.0, 0.0) && spent == kCostRage && Kept(st, 2, "rage") == kCostRage &&
                                category == kCategory && cooldown == kCategorySeconds * 1000 && gcd == kGlobalCooldownMs &&
                                Kept(st, 1, "cast") == int64(kBloodthirst) && Kept(st, 2, "cast") == int64(kBloodthirst);
                std::string const detail =
                    "Bloodthirst (23881) hits for 80% of his attack power as the client's text reads, times Battle Stance's 1.05: " +
                    std::to_string(first) + " at attack power " + std::to_string(apFirst) + " and " + std::to_string(second) + " at " +
                    std::to_string(apSecond) + "; the cast takes 20 rage, stores category 971 for 3 s and starts the 1.5 s global cooldown";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// 23881's power cost in tenths of a rage: 200, 20 rage.
            static constexpr int64 kCostRage = 200;
            /// 23881's category (971) and its category recovery (3000 ms), read from the data and kept in whole
            /// seconds.
            static constexpr int64 kCategory = 971;
            static constexpr int64 kCategorySeconds = 3;
            /// 23881's global cooldown, in milliseconds (its Cooldowns row).
            static constexpr int64 kGlobalCooldownMs = 1500;
            /// The text's share of attack power: the first effect's 80 over a hundred, and Battle Stance's 21156 (first
            /// effect: aura 79, +5 percent damage done).
            static constexpr double kShare = 0.80;
            static constexpr double kStanceMultiplier = 1.05;
            static constexpr int32 kFirstAttackPower = 2000;
            static constexpr int32 kMoreAttackPower = 3000;
            static constexpr uint32 kCastGapMs = 2500;
            static constexpr uint32 kSteps = 3;

            bool m_weapons = false;
        };
    }

    void RegisterWarriorBloodthirstScenarios(Runner& r)
    {
        r.Register(new WarriorBloodthirst());
    }
}
