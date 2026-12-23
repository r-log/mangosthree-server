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
 * @file ScenariosWarlockShadowAndFlame.cpp
 * @brief Shadow and Flame's scenario: its third rank (17801) on a Destruction warlock whose Incinerate puts the 5
 * percent spell-crit debuff on its target. Order 1361.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1361 `warlock-shadow-and-flame-incinerate`: Shadow and Flame's third rank (17801: a proc chance of 100, its first
         * effect triggers 17800, a 5 percent spell-crit debuff of 30,000 ms) taught as a spell, its aura put on him by call
         * when learning left him without it, on a level 85 Destruction warlock (Bane, Fiery Apocalypse 10 and Cataclysm 25)
         * with Precision and his crit taken to none, so that his Incinerate (29722) is a plain hit: it procs the debuff, and
         * his Searing Pain (5676), which the proc row's mask does not name, does not refresh it. His mana is set to its
         * maximum before each cast, which is the cast handler's (CastAsHandler). Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Camel's holders of 17800 read (none), then Incinerate at the Camel, a cast of 2.5 s and a flight
         *     of 0.3 s; the step lasts 4.0 s;
         *  2. at 4.3 s: the Camel's 17800 read (held, its whole duration, the time left), then Searing Pain at the Camel,
         *     a cast of 1.5 s; the step lasts 3.0 s;
         *  3. at 7.3 s: the Camel's 17800 read again; the step marks the end.
         *
         * `snf`: `snf=debuff=<1 when the Camel holds his 17800>/<its whole duration in ms>,afterSearingPain=<unchanged,
         * refreshed or gone>`. OK at `snf=debuff=1/30000,afterSearingPain=unchanged`: the Incinerate hit is a plain one (no
         * crit) and the Camel holds 17800 for 30000 ms when the Searing Pain is cast (Patch 4.0.6: Shadow and Flame "can now
         * proc from Incinerate"; the world's row, 22.16.028, names Shadow Bolt and Incinerate for any hit), and when the
         * Searing Pain has hit the time left has only run down by the 3.0 s between the two acts, as no refresh leaves it
         * (a refresh at the Searing Pain's hit would leave the debuff nearer its whole duration). The master at the same
         * world reads the same row: the line is a proof of the world's fix, the same on both trees.
         */
        class WarlockShadowAndFlameIncinerate : public WarlockDestructionProcsScenario
        {
        public:
            WarlockShadowAndFlameIncinerate() : WarlockDestructionProcsScenario("warlock-shadow-and-flame-incinerate", 1361, "snf") {}

        protected:
            std::vector<uint32> PassiveTalents() const override { return { kShadowAndFlame }; }
            std::vector<uint32> Spells() const override { return { kIncinerate, kSearingPain, kShadowAndFlame }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kIncinerateMs), Wait(kSearingPainMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kIncinerate, kSearingPain, kShadowAndFlame, kShadowAndFlameDebuff });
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
                ObjectGuid const own = p->GetObjectGuid();
                if (k == kIncinerateStep)
                {
                    ReadHolder(reads, camel, kShadowAndFlameDebuff, own, "before");
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kIncinerate, camel, uint8(k + 1)));
                    m_rec.Note("his 17800 on the Camel before Incinerate: " + std::string(reads["before.held"] ? "held" : "not held") + "; he casts Incinerate at the Camel: cast " +
                               U(uint32(reads["cast"])));
                    return;
                }
                if (k == kSearingPainStep)
                {
                    ReadHolder(reads, camel, kShadowAndFlameDebuff, own, "a");
                    m_rec.Note("his 17800 on the Camel after Incinerate: " + std::string(reads["a.held"] ? "held" : "not held") + ", whole " +
                               std::to_string(reads["a.whole"]) + " ms, " + std::to_string(reads["a.left"]) + " ms left");
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kSearingPain, camel, uint8(k + 1)));
                    m_rec.Note("he casts Searing Pain at the Camel: cast " + U(uint32(reads["cast"])));
                    return;
                }
                ReadHolder(reads, camel, kShadowAndFlameDebuff, own, "b");
                m_rec.Note("his 17800 on the Camel after Searing Pain: " + std::string(reads["b.held"] ? "held" : "not held") + ", " + std::to_string(reads["b.left"]) + " ms left");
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
                ran = ran && Kept(st, kIncinerateStep, "cast") == int64(kIncinerate) && Kept(st, kSearingPainStep, "cast") == int64(kSearingPain);
                std::vector<std::string> const incinerate = HitAmounts(kIncinerateStep, kIncinerate);
                std::vector<std::string> const searing = HitAmounts(kSearingPainStep, kSearingPain);
                bool const plain = incinerate.size() == 1 && incinerate[0].find('c') == std::string::npos;
                bool const landed = searing.size() == 1;
                int64 const held = Kept(st, kSearingPainStep, "a.held");
                int64 const whole = Kept(st, kSearingPainStep, "a.whole");
                int64 const before = Kept(st, kSearingPainStep, "a.left");
                int64 const after = Kept(st, kEndStep, "b.left");
                int64 const gap = before - after;
                bool const none = Kept(st, kIncinerateStep, "before.held") == 0;
                bool const unchanged = Kept(st, kEndStep, "b.held") == 1 && before > 0 && after > 0 && gap >= kSearingPainMs - kSlackMs && gap <= kSearingPainMs + kSlackMs;
                bool const refreshed = Kept(st, kEndStep, "b.held") == 1 && after > 0 && !unchanged;
                bool const ok = ran && plain && landed && none && held == 1 && whole == kDebuffMs && unchanged;
                std::string const value = "snf=debuff=" + std::to_string(held) + "/" + std::to_string(whole) + ",afterSearingPain=" +
                                          (unchanged ? "unchanged" : refreshed ? "refreshed" : "gone");
                std::string const detail =
                    "with Shadow and Flame's third rank (" + U(kShadowAndFlame) + ") and a plain Incinerate (" + U(kIncinerate) + ", no crit) the Camel holds his " + U(kShadowAndFlameDebuff) +
                    " for 30000 ms, and his Searing Pain (" + U(kSearingPain) + "), which the world's proc row does not name, leaves its time left run down by the time between the acts, "
                    "as Patch 4.0.6 has it (Shadow and Flame \"can now proc from Incinerate\"); a proof of the world's row, the same on both trees";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kIncinerateMs = 4000;       ///< a cast of 2.5 s and a flight of 0.3 s, then the margin
            static constexpr uint32 kSearingPainMs = 3000;      ///< a cast of 1.5 s, then the margin; also the gap the debuff's time left is judged over
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kIncinerateStep = 0;
            static constexpr uint32 kSearingPainStep = 1;
            static constexpr uint32 kEndStep = 2;
        };
    }

    void RegisterWarlockShadowAndFlameScenarios(Runner& r)
    {
        r.Register(new WarlockShadowAndFlameIncinerate());
    }
}
