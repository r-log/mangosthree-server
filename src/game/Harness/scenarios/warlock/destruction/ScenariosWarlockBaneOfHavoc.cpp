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
#include "entities/player/talents/TalentMgr.h"
#include "Harness/scenarios/warlock/WarlockScenarioHelpers.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockBaneOfHavoc.cpp
 * @brief Bane of Havoc's scenario: Bane of Havoc (80240) on a Destruction warlock, with Camels A and B.
 * Orders 1366, 1388 (the bane after a resurrection) and 3572 (the bane after a specialization switch).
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
                        UnitAuras::TrackedAuraTargetMap const& tracked = p->Auras().GetTrackedAuraTargets(TRACK_AURA_TYPE_SINGLE_TARGET);
                        for (UnitAuras::TrackedAuraTargetMap::const_iterator i = tracked.begin(); i != tracked.end(); ++i)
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

        /**
         * S1388 `warlock-bane-of-havoc-resurrected`: Bane of Havoc's copies after the warlock dies and is resurrected with the
         * bane still on its target. The same warlock as 1366 (Bane of Havoc taught, Incinerate taught), Camel A six yards
         * ahead and Camel B three yards across from it, who puts the bane on B, hits A with Incinerate (the copy B takes is the
         * baseline), is dealt all his health as plain damage by the Camel (UnitCombat::DealDamage, the call a blow makes), is put back
         * to life at full health by call (Player::ResurrectPlayer, as the harness puts a dead caster back) with the bane's 300
         * seconds still running on B, and hits A with Incinerate again. His mana is set to its maximum before each cast, which is
         * the cast handler's (CastAsHandler). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Bane of Havoc at B (an instant cast); the step lasts 2.2 s;
         *  2. at 2.5 s: Incinerate at A, a cast of 2.5 s and a flight of 0.3 s; the step lasts 4.0 s: B takes the copy;
         *  3. at 6.5 s: the Camel deals him all his health; the step lasts 1.0 s;
         *  4. at 7.5 s: he is dead; he is resurrected by call and the tracker (85466) on him and the bane on B read; the step
         *     lasts 1.0 s;
         *  5. at 8.5 s: Incinerate at A again; the step lasts 4.0 s;
         *  6. at 12.5 s: the step marks the end.
         *
         * `havocres`: `havocres=tracker=<1 when he holds 85466 before his death>/<after the resurrection>,bane=<1 when B holds
         * 80240 after it>,copy=<the 85455 log in the first Incinerate's step>/<in the second's>`, `none` for no log. This is a
         * pin of the head's reading, not a claim of retail (the Warlock issue's left item says only "(none here)"): the tracker
         * (85466) the warlock casts at himself with the bane (`BaneOfHavoc.cpp`: a triggered cast at his own apply) is not
         * death-persistent (the client's data: Attr3 0x00030000 lacks 0x00100000, and it is not passive), so a death takes it
         * off him (`UnitAuras.cpp` RemoveAllAurasOnDeath) and nothing casts it again; the bane on B stays, but B takes no copy.
         * What retail does after a death is unknown; the client data's attributes suggest the same. OK at `tracker=1/0,bane=1,
         * copy=<I1 x 15 / 100>/none`: the first Incinerate gives B the share of its hit, the second gives none. The master reads
         * the same code.
         */
        class WarlockBaneOfHavocResurrected : public WarlockHavocWardsScenario
        {
        public:
            WarlockBaneOfHavocResurrected() : WarlockHavocWardsScenario("warlock-bane-of-havoc-resurrected", 1388, "havocres") {}

            /// The plan kills him (the death the bane must outlive), so he takes damage.
            bool TakesDamage() const override { return true; }

        protected:
            std::vector<uint32> Spells() const override { return { kBaneOfHavoc, kIncinerate }; }
            bool Dies() const override { return true; }

            /// Camel B, three yards across from A.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kBesideYards } };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kBaneMs), Wait(kIncinerateMs), Wait(kKillMs), Wait(kRisenMs), Wait(kIncinerateMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kBaneOfHavoc, kHavocTracker, kHavocCopy, kIncinerate });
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
                    if (k == kBaneStep)
                    {
                        ReadHolder(reads, p, kHavocTracker, own, "trk");
                        m_rec.Note("after Bane of Havoc: his tracker " + HolderOf(p, kHavocTracker));
                    }
                    return;
                }
                reads["ran"] = 1;
                if (!a || !b)
                {
                    m_rec.Note("a Camel did not spawn");
                    return;
                }
                if (k == kKillStep)
                {
                    a->Combat().DealDamage(p, p->GetHealth(), NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
                    reads["killed"] = p->IsAlive() ? 0 : 1;
                    m_rec.Note(std::string("the Camel deals him all his health: he is ") + (reads["killed"] ? "dead" : "alive"));
                    return;
                }
                if (k == kRisenStep)
                {
                    reads["wasDead"] = p->IsAlive() ? 0 : 1;
                    if (!p->IsAlive())
                    {
                        p->ResurrectPlayer(1.0f);
                    }
                    reads["alive"] = p->IsAlive() ? 1 : 0;
                    ReadHolder(reads, p, kHavocTracker, own, "trk");
                    ReadHolder(reads, b, kBaneOfHavoc, own, "bane");
                    m_rec.Note(std::string("he is resurrected by call: ") + (reads["alive"] ? "alive" : "dead") + ", health " + U(p->GetHealth()) + "; his tracker " +
                               HolderOf(p, kHavocTracker) + "; B's bane " + HolderOf(b, kBaneOfHavoc));
                    return;
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                if (k == kBaneStep)
                {
                    reads["cast"] = int64(CastAsHandler(p, kBaneOfHavoc, b, uint8(k + 1)));
                    m_rec.Note("he casts Bane of Havoc at B: cast " + U(uint32(reads["cast"])));
                }
                else if (k == kFirstStep || k == kSecondStep)
                {
                    reads["cast"] = int64(CastAsHandler(p, kIncinerate, a, uint8(k + 1)));
                    m_rec.Note("he casts Incinerate at A: cast " + U(uint32(reads["cast"])));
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
                ran = ran && Kept(st, kBaneStep, "cast") == int64(kBaneOfHavoc) && Kept(st, kFirstStep, "cast") == int64(kIncinerate) &&
                      Kept(st, kSecondStep, "cast") == int64(kIncinerate) && Kept(st, kKillStep, "killed") == 1 && Kept(st, kRisenStep, "wasDead") == 1 &&
                      Kept(st, kRisenStep, "alive") == 1;
                std::vector<Log> const hit1 = LogsOf(kFirstStep, kIncinerate);
                std::vector<Log> const copy1 = LogsOf(kFirstStep, kHavocCopy);
                std::vector<Log> const hit2 = LogsOf(kSecondStep, kIncinerate);
                std::vector<Log> const copy2 = LogsOf(kSecondStep, kHavocCopy);
                bool const first = hit1.size() == 1 && copy1.size() == 1 && int64(copy1[0].damage) == Share(hit1[0].damage);
                                int64 const before = Kept(st, kBaneStep, "trk.held");
                int64 const after = Kept(st, kRisenStep, "trk.held");
                int64 const bane = Kept(st, kRisenStep, "bane.held");
                bool const ok = ran && before == 1 && after == 0 && bane == 1 && first && hit2.size() == 1 && copy2.empty();
                std::string const value = "havocres=tracker=" + std::to_string(before) + "/" + std::to_string(after) + ",bane=" + std::to_string(bane) + ",copy=" +
                                          (copy1.size() == 1 ? U(copy1[0].damage) : std::string("none")) + "/" + (copy2.size() == 1 ? U(copy2[0].damage) : std::string("none"));
                std::string const detail =
                    "with Bane of Havoc (" + U(kBaneOfHavoc) + ") still on Camel B after the warlock has died and been resurrected, his next Incinerate (" + U(kIncinerate) +
                    ") gives B the copy (" + U(kHavocCopy) + ") of 15 percent of its hit as the one before his death did only if the tracker (" + U(kHavocTracker) +
                    ") stood: the head holds it on him as an aura that is not death-persistent, so his death takes it off and B takes no copy after the resurrection (a pin of the head's reading; retail unknown)";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBaneMs = 2200;             ///< an instant cast and its global cooldown of 1.5 s, then the margin
            static constexpr uint32 kIncinerateMs = 4000;       ///< a cast of 2.5 s and a flight of 0.3 s, then the margin
            static constexpr uint32 kKillMs = 1000;
            static constexpr uint32 kRisenMs = 1000;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 6;
            static constexpr uint32 kBaneStep = 0;
            static constexpr uint32 kFirstStep = 1;
            static constexpr uint32 kKillStep = 2;
            static constexpr uint32 kRisenStep = 3;
            static constexpr uint32 kSecondStep = 4;
            static constexpr uint32 kCamelA = 0;
            static constexpr uint32 kCamelB = 1;
        };

        /**
         * S3572 `warlock-bane-of-havoc-spec`: the same warlock as 1366, who learns the Destruction talents down to Bane of
         * Havoc's (10962), puts the bane on Camel B and switches to a second, empty specialization, all in one act.
         *
         * `havocspec`: `havocspec=before=<1 when B holds 80240>,after=<1 when B holds it after the switch>/<1 when he holds
         * the tracker 85466>`. OK `before=1,after=0/0`; BUG `before=1,after=1/1` (the bane outlived its talent).
         */
        class WarlockBaneOfHavocSpec : public WarlockHavocWardsScenario
        {
        public:
            WarlockBaneOfHavocSpec() : WarlockHavocWardsScenario("warlock-bane-of-havoc-spec", 3572, "havocspec") {}

        protected:
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kBesideYards } };
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs), Wait(kEndMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kBaneOfHavoc, kHavocTracker, kHavocCopy });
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
                Creature* const b = Get(st.targets[kCamelB]);
                if (k != 0 || !b)
                {
                    return;
                }
                // (talent id, rank index): five points a tier down to the talent's own, the sixth
                static constexpr uint32 kChain[][2] =
                {
                    { 10938, 2 }, { 10936, 2 }, { 10960, 1 }, { 11197, 1 }, { 11181, 1 }, { 11196, 1 }, { 10940, 1 },
                    { 10978, 2 }, { 10948, 0 }, { 11182, 1 }, { 10970, 1 }, { 10980, 0 }, { 10962, 0 }
                };
                bool learnt = true;
                for (uint32 const (&talent)[2] : kChain)
                {
                    learnt = p->LearnTalent(talent[0], talent[1]) && learnt;
                }
                reads["learnt"] = p->HasSpell(kBaneOfHavoc) ? 1 : 0;
                m_rec.Note(std::string("the talents down to Bane of Havoc learnt: ") + (reads["learnt"] ? "yes" : "no") +
                           (learnt ? "" : " (one refused, as a rank he already has)"));
                ObjectGuid const own = p->GetObjectGuid();
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                CastAsHandler(p, kBaneOfHavoc, b, 1);
                ReadHolder(reads, b, kBaneOfHavoc, own, "before");
                p->UpdateSpecCount(2);
                p->ActivateSpec(1);
                ReadHolder(reads, b, kBaneOfHavoc, own, "bane");
                ReadHolder(reads, p, kHavocTracker, own, "trk");
                m_rec.Note("after the switch to specialization " + U(p->GetTalentMgr().ActiveSpec()) + ": B's bane " +
                           HolderOf(b, kBaneOfHavoc) + ", his tracker " + HolderOf(p, kHavocTracker));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps || Kept(st, 0, "ran") != 1 || Kept(st, 0, "learnt") != 1)
                {
                    return "BUG(a step did not run or the talent was not learnt)";
                }
                int64 const before = Kept(st, 0, "before.held");
                int64 const bane = Kept(st, 0, "bane.held");
                int64 const tracker = Kept(st, 0, "trk.held");
                bool const ok = before == 1 && bane == 0 && tracker == 0;
                std::string const value = "havocspec=before=" + std::to_string(before) + ",after=" + std::to_string(bane) +
                                          "/" + std::to_string(tracker);
                std::string const detail =
                    "Bane of Havoc (" + U(kBaneOfHavoc) + ") leaves its target when he switches to a specialization "
                    "without its talent, and the tracker (" + U(kHavocTracker) + ") with it";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kActMs = 1000;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kCamelB = 1;
        };
    }

    void RegisterWarlockBaneOfHavocScenarios(Runner& r)
    {
        r.Register(new WarlockBaneOfHavoc());
        r.Register(new WarlockBaneOfHavocResurrected());
        r.Register(new WarlockBaneOfHavocSpec());
    }
}
