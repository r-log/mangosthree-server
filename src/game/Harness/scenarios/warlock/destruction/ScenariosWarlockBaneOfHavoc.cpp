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

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockBaneOfHavoc.cpp
 * @brief Bane of Havoc's scenario: Bane of Havoc (80240) on a Destruction warlock, with Camels A and B. Order 1366.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1366 `warlock-bane-of-havoc`: Bane of Havoc (80240, taught as a spell: Destruction's fifth tier) on a level 85
         * Destruction warlock (Bane, Fiery Apocalypse 10, Cataclysm 25, 3000 spell power, Precision, no crit); Camel A six
         * yards ahead and Camel B three yards across from it. His mana is set to its maximum before each cast, which is the
         * cast handler's (CastAsHandler). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Bane of Havoc at B (an instant cast); the step's read, 0.3 s later, finds the tracker (85466) on him,
         *     the bane on B and B in his tracked single-target list; the step lasts 2.2 s;
         *  2. at 2.5 s: Incinerate (29722) at A, a cast of 2.5 s and a flight of 0.3 s (the hit I at about 5.6 s); the step lasts
         *     4.0 s: B takes the copy, 85455;
         *  3. at 6.5 s: Immolate (348) at A, a cast of 1.9 s, its direct hit D at about 8.7 s and its ticks T at about 11.7 s
         *     and 14.7 s; the step lasts 9.0 s: B takes a copy of D and a copy of each tick;
         *  4. at 15.5 s: Bane of Agony (980) at B, an instant cast: it replaces the bane (the banes of one warlock do not stand
         *     together on a unit), so that 80240 and the tracker are gone at the step's read; the step lasts 2.2 s;
         *  5. at 17.7 s: the step marks the end.
         *
         * `havoc`: `havoc=tracker=<1 when he holds 85466>/<its whole duration in ms; -1 for none>,copy=<the damage of the 85455
         * log in the Incinerate step, `none` for no log>,ticks=<ticks of Immolate whose share B took as a copy>/<ticks of
         * Immolate>,afterAgony=<1 when B holds 80240>/<1 when he holds 85466>`. OK at `havoc=tracker=1/300000,copy=<I x 15 /
         * 100, the fraction cut>,ticks=2/2,afterAgony=0/0`: the bane puts the tracker on him for 300,000 ms; each damage event
         * of his to a unit other than B, a direct hit and each tick, gives B a copy of 15 percent of its final damage (the
         * client's text: "causing 15% of all damage done by the Warlock to other targets to also be dealt to the baned
         * target"; the copy is no crit, 85455 cannot crit, and takes no done bonus again); another bane on B takes both. The
         * master puts no tracker and casts no copy: `havoc=tracker=0/-1,copy=none,ticks=0/2,afterAgony=0/0` (BUG).
         */
        class WarlockBaneOfHavoc : public WarlockHavocWardsScenario
        {
        public:
            WarlockBaneOfHavoc() : WarlockHavocWardsScenario("warlock-bane-of-havoc", 1366, "havoc") {}

        protected:
            std::vector<uint32> Spells() const override { return { kBaneOfHavoc, kIncinerate, kImmolate, kBaneOfAgony }; }

            /// Camel B, three yards across from A.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kBesideYards } };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kBaneMs), Wait(kIncinerateMs), Wait(kImmolateMs), Wait(kAgonyMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kBaneOfHavoc, kHavocTracker, kHavocCopy, kIncinerate, kImmolate, kBaneOfAgony });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                Creature* const a = Get(st.targets[kCamelA]);
                Creature* const b = Get(st.targets[kCamelB]);
                ObjectGuid const own = p->GetObjectGuid();
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k == kBaneStep && b)
                    {
                        ReadHolder(reads, p, kHavocTracker, own, "trk");
                        ReadHolder(reads, b, kBaneOfHavoc, own, "bane");
                        reads["tracked"] = 0;
                        Unit::TrackedAuraTargetMap const& tracked = p->GetTrackedAuraTargets(TRACK_AURA_TYPE_SINGLE_TARGET);
                        for (Unit::TrackedAuraTargetMap::const_iterator i = tracked.begin(); i != tracked.end(); ++i)
                        {
                            if (i->first && i->first->ID == kBaneOfHavoc && i->second == b->GetObjectGuid())
                            {
                                reads["tracked"] = 1;
                            }
                        }
                        m_rec.Note("after Bane of Havoc: his tracker " + HolderOf(p, kHavocTracker) + ", whole " + std::to_string(reads["trk.whole"]) +
                                   " ms; B's bane " + HolderOf(b, kBaneOfHavoc) + "; B in his tracked single-target list: " + (reads["tracked"] ? "yes" : "no"));
                    }
                    if (k == kAgonyStep && b)
                    {
                        ReadHolder(reads, p, kHavocTracker, own, "agTrk");
                        ReadHolder(reads, b, kBaneOfHavoc, own, "agBane");
                        ReadHolder(reads, b, kBaneOfAgony, own, "agony");
                        m_rec.Note("after Bane of Agony at B: his tracker " + HolderOf(p, kHavocTracker) + "; B's bane " + HolderOf(b, kBaneOfHavoc) +
                                   "; B's Agony " + HolderOf(b, kBaneOfAgony));
                    }
                    return;
                }
                reads["ran"] = 1;
                if (!a || !b)
                {
                    m_rec.Note("a Camel did not spawn");
                    return;
                }
                if (k == kEndStep)
                {
                    return;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                switch (k)
                {
                    case kBaneStep:
                        reads["cast"] = int64(CastAsHandler(p, kBaneOfHavoc, b, uint8(k + 1)));
                        m_rec.Note("he casts Bane of Havoc at B: cast " + U(uint32(reads["cast"])));
                        break;
                    case kIncinerateStep:
                        reads["cast"] = int64(CastAsHandler(p, kIncinerate, a, uint8(k + 1)));
                        m_rec.Note("he casts Incinerate at A: cast " + U(uint32(reads["cast"])));
                        break;
                    case kImmolateStep:
                        reads["cast"] = int64(CastAsHandler(p, kImmolate, a, uint8(k + 1)));
                        m_rec.Note("he casts Immolate at A: cast " + U(uint32(reads["cast"])));
                        break;
                    case kAgonyStep:
                        reads["cast"] = int64(CastAsHandler(p, kBaneOfAgony, b, uint8(k + 1)));
                        m_rec.Note("he casts Bane of Agony at B: cast " + U(uint32(reads["cast"])));
                        break;
                    default:
                        break;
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
                    ran = ran && Kept(st, k, "ran") == 1 && Kept(st, k, "read") == 1;
                }
                ran = ran && Kept(st, kBaneStep, "cast") == int64(kBaneOfHavoc) && Kept(st, kIncinerateStep, "cast") == int64(kIncinerate) &&
                      Kept(st, kImmolateStep, "cast") == int64(kImmolate) && Kept(st, kAgonyStep, "cast") == int64(kBaneOfAgony);

                // the bane is on B and his own list names B; the tracker is the warlock's and whole
                int64 const trackerHeld = Kept(st, kBaneStep, "trk.held");
                int64 const trackerWhole = Kept(st, kBaneStep, "trk.whole");
                bool const baned = Kept(st, kBaneStep, "bane.held") == 1 && Kept(st, kBaneStep, "tracked") == 1;

                // Incinerate's hit at A, and the copy B takes: 15 percent of it, cut, no crit
                std::vector<Log> const hit = LogsOf(kIncinerateStep, kIncinerate);
                std::vector<Log> const copied = LogsOf(kIncinerateStep, kHavocCopy);
                bool const hitLogged = hit.size() == 1 && !hit[0].crit;
                bool const copyLogged = copied.size() == 1 && !copied[0].crit;
                bool const copyRight = hitLogged && copyLogged && int64(copied[0].damage) == Share(hit[0].damage);

                // Immolate's direct hit and its ticks at A, and the copies B takes: one of the hit, one of each tick
                std::vector<Log> const direct = LogsOf(kImmolateStep, kImmolate);
                std::vector<uint32> const ticks = TickAmounts(kImmolateStep, kImmolate);
                std::vector<Log> const copies = LogsOf(kImmolateStep, kHavocCopy);
                std::vector<int64> taken;
                for (Log const& log : copies)
                {
                    taken.push_back(int64(log.damage));
                }
                bool directCopied = false;
                if (direct.size() == 1)
                {
                    std::vector<int64>::iterator found = std::find(taken.begin(), taken.end(), Share(direct[0].damage));
                    if (found != taken.end())
                    {
                        taken.erase(found);
                        directCopied = true;
                    }
                }
                uint32 tickCopies = 0;
                for (uint32 tick : ticks)
                {
                    std::vector<int64>::iterator found = std::find(taken.begin(), taken.end(), Share(tick));
                    if (found != taken.end())
                    {
                        taken.erase(found);
                        ++tickCopies;
                    }
                }
                bool const ticksRight = ticks.size() == 2 && tickCopies == 2 && directCopied && copies.size() == 3;

                // another bane on B takes the bane and the tracker
                int64 const agBane = Kept(st, kAgonyStep, "agBane.held");
                int64 const agTrk = Kept(st, kAgonyStep, "agTrk.held");
                bool const replaced = agBane == 0 && agTrk == 0 && Kept(st, kAgonyStep, "agony.held") == 1;

                bool const ok = ran && baned && trackerHeld == 1 && trackerWhole == kTrackerMs && copyRight && ticksRight && replaced;
                std::string const value = std::string("havoc=tracker=") + std::to_string(trackerHeld) + "/" + std::to_string(trackerWhole) +
                                          ",copy=" + (copyLogged ? std::to_string(copied[0].damage) : std::string("none")) +
                                          ",ticks=" + std::to_string(tickCopies) + "/" + std::to_string(ticks.size()) +
                                          ",afterAgony=" + std::to_string(agBane) + "/" + std::to_string(agTrk);
                std::string const detail =
                    "with Bane of Havoc (" + U(kBaneOfHavoc) + ") on Camel B the warlock holds the tracker (" + U(kHavocTracker) + ") for 300000 ms, and each damage event of his at Camel A, "
                    "Incinerate's hit (" + U(kIncinerate) + ") and Immolate's hit and ticks (" + U(kImmolate) + "), gives B the copy (" + U(kHavocCopy) + ") of 15 percent of its final damage, "
                    "the fraction cut, no crit; Bane of Agony (" + U(kBaneOfAgony) + ") on B takes the bane and the tracker; the master casts no tracker and no copy";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBaneMs = 2200;             ///< an instant cast and its global cooldown of 1.5 s, then the margin
            static constexpr uint32 kIncinerateMs = 4000;       ///< a cast of 2.5 s and a flight of 0.3 s, then the margin
            static constexpr uint32 kImmolateMs = 9000;         ///< a cast of 1.9 s, the ticks at about 5.2 s and 8.2 s after it starts
            static constexpr uint32 kAgonyMs = 2200;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kBaneStep = 0;
            static constexpr uint32 kIncinerateStep = 1;
            static constexpr uint32 kImmolateStep = 2;
            static constexpr uint32 kAgonyStep = 3;
            static constexpr uint32 kEndStep = 4;
            static constexpr uint32 kCamelA = 0;
            static constexpr uint32 kCamelB = 1;
        };
    }

    void RegisterWarlockBaneOfHavocScenarios(Runner& r)
    {
        r.Register(new WarlockBaneOfHavoc());
    }
}
