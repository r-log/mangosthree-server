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

#include "StagedWarlockScenario.h"
#include "scenarios/warlock/WarlockScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockEverlastingAffliction.cpp
 * @brief Everlasting Affliction's scenario: its third rank (47203) refreshing a Corruption at the Camel. Order 1328.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1328 `warlock-everlasting-refresh`: Everlasting Affliction rank 3 (47203, a chance of 100 and a proc at the
         * cast's hit of Drain Life, Drain Soul's out of the world's row since 22.16.026), Corruption (172) at the Camel
         * ten yards ahead by a level 85 human warlock with no haste (18 s whole, a tick every 3 s) and no spell power;
         * his mana is set to its maximum before each cast and his health to half before Drain Life (so that no heal is
         * cut by his full health), which makes it a scenario that heals. A channel is cast at the next update, so each
         * step is long enough for its ticks. Steps, each a wait whose act is named; Corruption ticks at about 3.3 s and
         * every 3 s after it:
         *  1. at 0.3 s: Corruption at the Camel;                                       the step lasts 4 s;
         *  2. at 4.3 s: Corruption read (about 2 s to its next tick), his health to half, then Drain Life at the Camel,
         *     a channel of 3 s with a tick every second whose hit procs Everlasting Affliction; read 0.3 s after;
         *                                                                              the step lasts 4 s;
         *  3. at 8.3 s: Corruption read (4 s old), then Shadow Bolt at the Camel (1.7 s and its flight);
         *                                                                              the step lasts 4.4 s;
         *  4. at 12.7 s: Corruption read, then Drain Soul at the Camel, a channel of 15 s with a tick every 3 s; read 0.3
         *     s after, at its hit;                                                    the step lasts 3.6 s;
         *  5. at 16.3 s: Corruption read, after the first tick of Drain Soul;         the step lasts 3 s;
         *  6. at 19.3 s: Corruption read, after its second tick;                      the step lasts 1 s;
         *  7. at 20.3 s: the channel ended by call.
         *
         * `everlasting`: `everlasting=life=<whole>/<carry>/<due>/<left of it>,shadowbolt=<what its age gained>,
         * soul=<what the age gained at the hit>/<age after the first tick>:<carry>/<age after the second tick>:<carry>`,
         * the times to the nearest 100 ms. OK when a Drain Life cast at a Corruption 2 s from its next tick makes the
         * Corruption last its 18 s again after that tick (the whole duration 18 s plus the time to the tick, which the
         * read before the cast names: within 300 ms, the cast and its hit being within 300 ms of each other), with a
         * time left within 300 ms of it, and no second refresh at its ticks; a Shadow Bolt at the Corruption 4 s after
         * that refresh leaves its age growing by the 4.4 s that passed (nothing refreshed it); a Drain Soul does not
         * refresh it at its hit (the age grows by the 0.3 s) and refreshes it after each of its first two ticks (the age
         * under a second, the whole duration 18 s plus the time to the next tick the refresh found, which the time to that
         * tick at the read names within 900 ms). The master's script refreshed by the holder's maximum and carried no
         * tick (the whole duration stays 18 s: BUG), and at world 22.16.026 neither Shadow Bolt nor Drain Soul's hit
         * procs the talent, and nothing refreshes at Drain Soul's ticks (BUG): the Shadow Bolt line is unchanged.
         */
        class WarlockEverlastingRefresh : public WarlockRefreshScenario
        {
        public:
            WarlockEverlastingRefresh() : WarlockRefreshScenario("warlock-everlasting-refresh", 1328, "everlasting") {}

        protected:
            std::vector<uint32> Spells() const override { return { kCorruption, kDrainLife, kDrainSoul, kShadowBolt, kEverlasting }; }
            uint32 PassiveTalent() const override { return kEverlasting; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kCorruptionMs), Wait(kLifeMs), Wait(kBoltMs), Wait(kSoulMs), Wait(kFirstTickMs), Wait(kSecondTickMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return RefreshPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == kCorruption0 || k == kLife || k == kSoul)
                    {
                        KeepDot(st, k, "post", camel, kCorruption);
                    }
                    return;
                }
                reads["ran"] = 1;
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kCorruption0)
                {
                    reads["passive"] = p->HasAura(kEverlasting) ? 1 : 0;
                    reads["cast"] = int64(CastAsHandler(p, kCorruption, camel, uint8(k + 1)));
                    m_rec.Note("he casts Corruption: cast " + U(uint32(reads["cast"])) + "; his " + U(kEverlasting) + " " + HolderOf(p, kEverlasting));
                }
                else if (k == kLife)
                {
                    KeepDot(st, k, "pre", camel, kCorruption);
                    p->SetHealth(p->GetMaxHealth() / 2);
                    reads["cast"] = int64(CastAsHandler(p, kDrainLife, camel, uint8(k + 1)));
                    m_rec.Note("his health " + U(p->GetHealth()) + " of " + U(p->GetMaxHealth()) + " set to half by call; he casts Drain Life: cast " +
                               U(uint32(reads["cast"])));
                }
                else if (k == kBolt)
                {
                    KeepDot(st, k, "pre", camel, kCorruption);
                    reads["cast"] = int64(CastAsHandler(p, kShadowBolt, camel, uint8(k + 1)));
                    m_rec.Note("he casts Shadow Bolt: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kSoul)
                {
                    KeepDot(st, k, "pre", camel, kCorruption);
                    reads["cast"] = int64(CastAsHandler(p, kDrainSoul, camel, uint8(k + 1)));
                    m_rec.Note("he casts Drain Soul: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kFirstTick || k == kSecondTick)
                {
                    KeepDot(st, k, "tick", camel, kCorruption);
                }
                else if (k == kEnd)
                {
                    p->InterruptNonMeleeSpells(false);
                    reads["ended"] = camel->HasAura(kDrainSoul) ? 0 : 1;
                    m_rec.Note(std::string("his channel ended by call: ") + (reads["ended"] ? "the Camel no longer holds Drain Soul" : "the Camel still holds Drain Soul"));
                }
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
                Dot const first = KeptDot(st, kCorruption0, "post");
                ran = ran && Kept(st, kCorruption0, "cast") == int64(kCorruption) && Kept(st, kCorruption0, "passive") == 1 &&
                      Kept(st, kLife, "cast") == int64(kDrainLife) && Kept(st, kBolt, "cast") == int64(kShadowBolt) &&
                      Kept(st, kSoul, "cast") == int64(kDrainSoul) && first.held && first.whole == 6 * kCorruptionPeriod &&
                      first.period == kCorruptionPeriod;

                // Drain Life at a Corruption about 2 s from its next tick: the whole duration again after that tick.
                Dot const before = KeptDot(st, kLife, "pre");
                Dot const after = KeptDot(st, kLife, "post");
                Dot const later = KeptDot(st, kBolt, "pre");
                int64 const lifeCarry = later.whole - first.whole;
                bool const life = before.held && after.held && later.held && before.whole == first.whole && lifeCarry >= before.timer - 600 &&
                                  lifeCarry <= before.timer && later.Age() > after.Age();

                // Shadow Bolt 4 s on: nothing refreshes the Corruption, whose age grows by what passed.
                Dot const boltBefore = KeptDot(st, kBolt, "pre");
                Dot const boltAfter = KeptDot(st, kSoul, "pre");
                int64 const boltGain = boltAfter.Age() - boltBefore.Age();
                bool const bolt = boltBefore.held && boltAfter.held && boltGain >= int64(kBoltMs) - 400;

                // Drain Soul: none at its hit, one after each of its first two ticks.
                Dot const hitBefore = KeptDot(st, kSoul, "pre");
                Dot const hitAfter = KeptDot(st, kSoul, "post");
                Dot const tick1 = KeptDot(st, kFirstTick, "tick");
                Dot const tick2 = KeptDot(st, kSecondTick, "tick");
                int64 const hitGain = hitAfter.Age() - hitBefore.Age();
                bool const atHit = hitBefore.held && hitAfter.held && hitGain >= 200;
                bool const soul = atHit && Refreshed(tick1, first.whole) && Refreshed(tick2, first.whole);

                bool const ok = ran && life && bolt && soul;
                std::string const value = "everlasting=life=" + std::to_string(Round(after.whole)) + "/" + std::to_string(Round(lifeCarry)) + "/" +
                                          std::to_string(Round(before.timer)) + "/" + std::to_string(Round(after.left)) + ",shadowbolt=" +
                                          std::to_string(Round(boltGain)) + ",soul=" + std::to_string(Round(hitGain)) + "/" +
                                          std::to_string(Round(tick1.Age())) + ":" + std::to_string(Round(tick1.whole - first.whole)) + "/" +
                                          std::to_string(Round(tick2.Age())) + ":" + std::to_string(Round(tick2.whole - first.whole));
                std::string const detail =
                    "a Drain Life (" + U(kDrainLife) + ") at the Camel's Corruption (" + U(kCorruption) + ") two seconds from its next tick makes it last its " +
                    "18 s again after that tick (the whole duration 18 s plus the time to the tick, within 600 ms of the read before the cast), with no "
                    "second refresh at the channel's ticks; a Shadow Bolt (" + U(kShadowBolt) + ") four seconds on refreshes nothing; a Drain Soul (" + U(kDrainSoul) +
                    ") refreshes it after each damaging tick and not at its hit, the whole duration being 18 s plus the time to the next tick the refresh " +
                    "found; the 3.3.5 code refreshed by the holder's maximum and carried no tick, and nothing refreshes at Drain Soul's ticks";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr int32 kCorruptionPeriod = 3000;    ///< Corruption's period, the client's: its 18 s are six of them
            static constexpr uint32 kCorruptionMs = 4000;       ///< the first step: Corruption cast, its tick at about 3.3 s passed by the next step's act
            static constexpr uint32 kLifeMs = 4000;             ///< Drain Life's channel of 3 s and the Corruption's tick at about 6.3 s
            static constexpr uint32 kBoltMs = 4400;             ///< Shadow Bolt's 1.7 s and flight, and the ticks at about 9.3 s and 12.3 s
            static constexpr uint32 kSoulMs = 3600;             ///< to 16.3 s, 0.5 s after the first tick of Drain Soul
            static constexpr uint32 kFirstTickMs = 3000;        ///< to 19.3 s, 0.5 s after its second tick
            static constexpr uint32 kSecondTickMs = 1000;
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 7;
            static constexpr uint32 kCorruption0 = 0;
            static constexpr uint32 kLife = 1;
            static constexpr uint32 kBolt = 2;
            static constexpr uint32 kSoul = 3;
            static constexpr uint32 kFirstTick = 4;
            static constexpr uint32 kSecondTick = 5;
            static constexpr uint32 kEnd = 6;
        };
    }

    void RegisterWarlockEverlastingAfflictionScenarios(Runner& r)
    {
        r.Register(new WarlockEverlastingRefresh());
    }
}
