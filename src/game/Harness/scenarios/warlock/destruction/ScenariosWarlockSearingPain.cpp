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

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockSearingPain.cpp
 * @brief Searing Pain's scenario: Improved Searing Pain's second rank (17929) and a Searing Pain (5676) after a
 * Soulburn. Order 1359.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1359 `warlock-searing-pain-soulburn`: Improved Searing Pain's second rank (17929, taught as a spell, its aura put
         * on him by call) and a Destruction warlock with three Soul Shards cast Soulburn (74434) at himself, then Searing
         * Pain (5676, a cast of 1.5 s) at the Camel six yards ahead, at full health, then again; then ten Searing Pains at
         * the Camel with its health set to 20 percent by call before each. His mana is set to its maximum before each cast,
         * and his fire crit chance set to exactly 0 by call before each Searing Pain: the staged aura at -100 leaves his
         * chance at the intellect's share less 100 (about -90), which Soulburn's 100 would bring to 10, not to a sure crit,
         * and `UnitCombat::IsSpellCrit` adds the hook's 100 to the field before the spell modifiers and rolls against what is left.
         * Steps, each a wait whose act is named; the state after a cast is read at the next step's act:
         *  1. at 0.3 s: Soulburn at himself; the step lasts 2 s;
         *  2. at 2.3 s: his Soulburn, its dummy (93312) and his crit chance read, then Searing Pain at the Camel under Soulburn
         *     (the hit at about 3.8 s); the step lasts 2.5 s;
         *  3. at 4.8 s: Soulburn, its dummy and the buff (79440: held, whole duration, time left) read, then Searing Pain;
         *     the step lasts 2 s;
         *  4. at 6.8 s: the buff read again, then the first of ten Searing Pains, each at the Camel's 20 percent; the steps
         *     last 2 s each;
         *  5. at 26.8 s: the buff read; the step marks the end.
         *
         * `searingPain`: `searingPain=soulburnCrit=<1 when the first hit is a crit>,consumed=<1 when 74434 and 93312 are gone
         * after it>,buff=<1 when 79440 is on him>/<its whole duration in ms; -1 for none>,crits=<the ten hits' crits>/<the ten
         * hits logged>`. OK when the first hit is a crit (the chance is 0 + 100 under Soulburn, a sure crit), Soulburn and its
         * dummy are gone after it, the buff is on him for 6000 ms and still there after the second Searing Pain (no charge: it
         * is not used up), and the ten hits are logged; the count of crits among the ten is printed and not judged (0 + 40 at
         * the Camel's 20 percent, 50 more while the buff holds: rolls). The client's text: "Soulburn: Increases the critical
         * effect chance of your next Searing Pain by 100%, and your subsequent Searing Pain casts by 50% for 6 sec"; the
         * hotfix of 2010-12-13: used up when it lands. The master reads none of it: no crit, Soulburn kept, no buff (BUG).
         */
        class WarlockSearingPainSoulburn : public WarlockFireTalentsScenario
        {
        public:
            WarlockSearingPainSoulburn() : WarlockFireTalentsScenario("warlock-searing-pain-soulburn", 1359, "searingpain") {}

        protected:
            uint32 PassiveTalent() const override { return kImprovedSearingPain; }
            std::vector<uint32> Spells() const override { return { kSearingPain, kSoulburn, kImprovedSearingPain }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps = { WaitMs(kSoulburnMs), WaitMs(kFirstMs) };
                for (uint32 k = kSecondStep; k <= kLastTenStep; ++k)
                {
                    steps.push_back(WaitMs(kCastMs));
                }
                steps.push_back(WaitMs(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kImprovedSearingPain, kSearingPain, kSoulburn, kSoulburnDummy, kSoulburnSearingPain });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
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

                // what the casts before this step left on him
                reads["soulburn"] = Holds(p, kSoulburn);
                reads["dummy"] = Holds(p, kSoulburnDummy);
                SpellAuraHolder* buff = p->Auras().GetSpellAuraHolder(kSoulburnSearingPain);
                reads["buff"] = buff ? 1 : 0;
                reads["buffWhole"] = buff ? int64(buff->GetAuraMaxDuration()) : -1;
                m_rec.Note("his Soulburn (" + U(kSoulburn) + ") " + HolderOf(p, kSoulburn) + ", its dummy (" + U(kSoulburnDummy) + ") " + HolderOf(p, kSoulburnDummy) +
                           ", his buff (" + U(kSoulburnSearingPain) + ") " + HolderOf(p, kSoulburnSearingPain) + ", its whole duration " + std::to_string(reads["buffWhole"]) + " ms");

                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kSoulburnStep)
                {
                    StageShards(*p, 3);
                    reads["cast"] = int64(CastAsHandler(p, kSoulburn, p, uint8(k + 1)));
                    reads["shards"] = int64(Shards(*p));
                    m_rec.Note("he casts Soulburn: spell " + U(uint32(reads["cast"])) + ", his shards " + U(Shards(*p)));
                    return;
                }
                if (k == kEndStep)
                {
                    return;
                }

                // a Searing Pain: his fire crit chance set to exactly 0 first; the Camel put at 20 percent for the ten
                float const sheet = p->GetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FIRE);
                p->SetFloatValue(PLAYER_SPELL_CRIT_PERCENTAGE1 + SPELL_SCHOOL_FIRE, 0.0f);
                reads["sheet"] = int64(sheet * 1000.0f);
                if (k >= kThirdStep)
                {
                    camel->SetHealth(camel->GetMaxHealth() * kLowPercent / 100);
                }
                m_rec.Note("his fire crit chance " + std::to_string(reads["sheet"]) + " thousandths of a percent, set to 0 by call; the Camel's health " +
                           U(camel->GetHealth()) + " of " + U(camel->GetMaxHealth()));
                reads["cast"] = int64(CastAsHandler(p, kSearingPain, camel, uint8(k + 1)));
                m_rec.Note("he casts Searing Pain at the Camel: cast " + U(uint32(reads["cast"])));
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
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                ran = ran && Kept(st, kSoulburnStep, "cast") == int64(kSoulburn);
                for (uint32 k = kFirstStep; k <= kLastTenStep; ++k)
                {
                    ran = ran && Kept(st, k, "cast") == int64(kSearingPain);
                }
                bool const burned = Kept(st, kFirstStep, "soulburn") == 1 && Kept(st, kFirstStep, "dummy") == 1;
                std::vector<std::string> const first = HitAmounts(kFirstStep, kSearingPain);
                bool const logged = first.size() == 1;
                bool const crit = logged && first[0].find('c') != std::string::npos;
                bool const consumed = Kept(st, kSecondStep, "soulburn") == 0 && Kept(st, kSecondStep, "dummy") == 0;
                bool const buff = Kept(st, kSecondStep, "buff") == 1;
                int64 const whole = buff ? Kept(st, kSecondStep, "buffWhole") : -1;
                bool const stays = Kept(st, kThirdStep, "buff") == 1;
                uint32 crits = 0, hits = 0;
                for (uint32 k = kThirdStep; k <= kLastTenStep; ++k)
                {
                    for (std::string const& hit : HitAmounts(k, kSearingPain))
                    {
                        ++hits;
                        crits += hit.find('c') != std::string::npos ? 1 : 0;
                    }
                }
                bool const ok = ran && burned && logged && crit && consumed && buff && whole == kBuffMs && stays && hits == kTen;
                std::string const value = std::string("searingPain=soulburnCrit=") + (crit ? "1" : "0") + ",consumed=" + (consumed ? "1" : "0") + ",buff=" +
                                          (buff ? "1" : "0") + "/" + std::to_string(whole) + ",crits=" + U(crits) + "/" + U(hits);
                std::string const detail =
                    "with his chance at 0, Searing Pain (" + U(kSearingPain) + ") cast under Soulburn (" + U(kSoulburn) + ") crits for sure (0 + 100), uses Soulburn and its dummy (" +
                    U(kSoulburnDummy) + ") up once it has landed and leaves " + U(kSoulburnSearingPain) + " (+50 percent crit chance, 6000 ms, no charge) on him through the next Searing Pain; with "
                    "Improved Searing Pain's second rank (" + U(kImprovedSearingPain) + ") the ten at the Camel's 20 percent add 40 to the chance, and 50 while the buff holds, counted and "
                    "not judged; the 3.3.5 code reads none of it: no crit, Soulburn kept, no buff";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSoulburnMs = 2000;
            static constexpr uint32 kFirstMs = 2500;            ///< a cast of 1.5 s, the hit at once, then the margin
            static constexpr uint32 kCastMs = 2000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kSoulburnStep = 0;
            static constexpr uint32 kFirstStep = 1;
            static constexpr uint32 kSecondStep = 2;
            static constexpr uint32 kThirdStep = 3;             ///< the first of the ten at the Camel's 20 percent
            static constexpr uint32 kTen = 10;
            static constexpr uint32 kLastTenStep = kThirdStep + kTen - 1;
            static constexpr uint32 kEndStep = kLastTenStep + 1;
            static constexpr size_t kSteps = kEndStep + 1;
            static constexpr int64 kBuffMs = 6000;              ///< 79440's duration
            static constexpr uint32 kLowPercent = 20;           ///< the Camel's health for the ten: at or below Improved Searing Pain's 25 percent
        };
    }

    void RegisterWarlockSearingPainScenarios(Runner& r)
    {
        r.Register(new WarlockSearingPainSoulburn());
    }
}
