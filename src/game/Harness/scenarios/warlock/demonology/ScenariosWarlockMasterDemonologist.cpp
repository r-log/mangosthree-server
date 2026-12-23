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
 * @file ScenariosWarlockMasterDemonologist.cpp
 * @brief Master Demonologist's scenario: a Demonology warlock's Felguard and his mastery, which changes while the
 * Felguard stands. Order 1340.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1340 `warlock-mastery-follows`: a Demonology warlock's Felguard (Summon Felguard 30146, a 6 s cast) and his
         * mastery, which changes while the Felguard stands. The Felguard's Tamed Pet Passive (30147) holds one aura for the
         * physical school and one for the magic schools, both at 0 base points and the class mask Master Demonologist's
         * modifier reads, so each holds the warlock's mastery times 2.3; no other aura of the fixture's Felguard (its two
         * other family passives, the two passives every demon shares, the aura of 91702 and the six scaling passives) is of
         * MOD_DAMAGE_PERCENT_DONE, so the reads are that passive's alone. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Summon Felguard cast as the cast handler casts it (mana full); the step lasts 7.0 s;
         *  2. at 7.3 s, a second after the Felguard stood: the reads, then 1793 mastery rating added by call
         *     (Player::ApplyRatingMod, which reckons his mastery again); the step lasts 1.2 s, a pet update;
         *  3. at 8.5 s: the reads again, then the rating taken off by call; the step lasts 1.2 s;
         *  4. at 9.7 s: the reads again, then the Felguard ended (EndSummonedDemon); the step lasts 0.5 s.
         * Each read is his mastery in hundredths of a point, the done percent it gives (2.3 a point, whole), and the
         * Felguard's done percent for the physical school (the sum of its MOD_DAMAGE_PERCENT_DONE auras that name it) and
         * for the fire school (those of the magic schools).
         *
         * `mastery-follows`: `mastery-follows=points=<hundredths at the three reads>,want=<the percent at the three
         * reads>,physical=<the Felguard's at the three reads>,fire=<the same for fire>`. OK when the Felguard stood and the
         * three reads hold the wanted percent: 8 points at the first (18), 18 at the second (41, 18.0 times 2.3 cut) and 8
         * again at the third. The master keeps the amount the Felguard was summoned with, 18 at all three (BUG).
         */
        class WarlockMasteryFollows : public WarlockMasteryScenario
        {
        public:
            WarlockMasteryFollows() : WarlockMasteryScenario("warlock-mastery-follows", 1340, "mastery-follows") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kSummonMs), Wait(kReadMs), Wait(kReadMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = TreePrints();
                AppendDemonPrints(prints, DEMON_FELGUARD);
                return prints;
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
                if (k == kSummonStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kSummonFelguard, p, uint8(k + 1)));
                    m_rec.Note("his mastery " + U(uint32(MasteryHundredths(*p))) + " hundredths of a point; he casts Summon Felguard: spell " +
                               U(uint32(reads["cast"])));
                    return;
                }

                Pet* felguard = p->GetPet();
                reads["stands"] = felguard && felguard->GetEntry() == kFelguardEntry ? 1 : 0;
                reads["points"] = MasteryHundredths(*p);
                reads["want"] = WantedPercent(*p);
                reads["physical"] = DonePercent(felguard, SPELL_SCHOOL_MASK_NORMAL);
                reads["fire"] = DonePercent(felguard, SPELL_SCHOOL_MASK_FIRE);
                m_rec.Note(std::string("the Felguard ") + (reads["stands"] ? "stands" : "is not his demon") + "; his mastery " + std::to_string(reads["points"]) +
                           " hundredths of a point wants " + std::to_string(reads["want"]) + "%; its done percent: physical " + std::to_string(reads["physical"]) +
                           ", fire " + std::to_string(reads["fire"]));
                if (k == kFirstReadStep)
                {
                    p->ApplyRatingMod(CR_MASTERY, kMasteryRating, true);
                    m_rec.Note(U(uint32(kMasteryRating)) + " mastery rating added by call: his mastery " + U(uint32(MasteryHundredths(*p))) + " hundredths of a point");
                }
                else if (k == kRaisedReadStep)
                {
                    p->ApplyRatingMod(CR_MASTERY, kMasteryRating, false);
                    m_rec.Note(U(uint32(kMasteryRating)) + " mastery rating taken off by call: his mastery " + U(uint32(MasteryHundredths(*p))) + " hundredths of a point");
                }
                else
                {
                    EndSummonedDemon(p);
                    m_rec.Note("the Felguard ended");
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                bool ok = true;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    ok = ok && Kept(st, k, "ran") == 1;
                }
                ok = ok && Kept(st, kSummonStep, "cast") == int64(kSummonFelguard);

                std::vector<int64> points, want, physical, fire;
                for (uint32 k = kFirstReadStep; k <= kLoweredReadStep; ++k)
                {
                    points.push_back(Kept(st, k, "points"));
                    want.push_back(Kept(st, k, "want"));
                    physical.push_back(Kept(st, k, "physical"));
                    fire.push_back(Kept(st, k, "fire"));
                    ok = ok && Kept(st, k, "stands") == 1 && physical.back() == want.back() && fire.back() == want.back();
                }
                // the first read is the Mastery passive's 8 points; the rating changes what the demon should hold, and taking
                // it off gives the first amount back
                ok = ok && points[0] == kClassMasteryPoints * 100 && want[1] > want[0] && want[2] == want[0];

                std::string const value = "mastery-follows=points=" + Slashed(points) + ",want=" + Slashed(want) + ",physical=" + Slashed(physical) +
                                          ",fire=" + Slashed(fire);
                std::string const detail =
                    "the Felguard's Tamed Pet Passive (30147) holds the warlock's mastery times Master Demonologist's 2.3 for the physical school and the "
                    "magic schools and follows it as the rating comes and goes, at the Felguard's next update; the master keeps the amount it was summoned with";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSummonMs = 7000;
            static constexpr uint32 kReadMs = 1200;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kSummonStep = 0;
            static constexpr uint32 kFirstReadStep = 1;
            static constexpr uint32 kRaisedReadStep = 2;
            static constexpr uint32 kLoweredReadStep = 3;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterWarlockMasterDemonologistScenarios(Runner& r)
    {
        r.Register(new WarlockMasteryFollows());
    }
}
