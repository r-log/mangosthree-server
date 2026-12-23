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
#include "spells/pipeline/Spell.h"

#include <algorithm>
#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosWarlockAftermath.cpp
 * @brief Aftermath's scenario: its second rank (85114) on a Destruction warlock, the daze and the stun it rolls at
 * two Camels. Orders 1362 and 1384 (the daze and the stun together).
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1362 `warlock-aftermath`: Aftermath's second rank (85114: the daze at the talent's own 100 percent, the stun at the
         * second effect's 12 percent) taught as a spell, its aura put on him by call when learning left him without it, on
         * the same warlock; Camel A six yards ahead and Camel B three yards across from it. His mana is set to its maximum
         * before each cast, which is the cast handler's (CastAsHandler). Steps, each a wait whose act is named:
         *  1. at 0.3 s: Immolate (348) at A, a cast of 1.9 s (Bane rank 1); the step lasts 4.5 s;
         *  2. at 4.8 s: A's Immolate read, then Conflagrate (17962) at A, an instant cast, whose hit procs the daze; the
         *     step's read, 0.3 s later, finds A's 18118 (held, its whole duration); the step lasts 6.2 s, so that the
         *     daze runs out (5 s) before the next;
         *  3. at 11.0 s: A's and B's 18118 read (gone), then Rain of Fire (5740) at A's place, a channel of 8 s with a tick of
         *     42223 every 2 s at each Camel in its area (a channel is cast at the next update, so its ticks are read at the
         *     next step); the step lasts 4.8 s, so that two ticks fall in it;
         *  4. at 15.8 s: A's and B's 18118 and 85387 read, then the channel ended by call (UnitCasting::InterruptSpell), so that no
         *     third tick falls; the step lasts 0.7 s;
         *  5. at 16.5 s: the step marks the end.
         * Each Camel is in the fire's 8 yards, so each tick hits both: four hits of 42223 in the third step's windows.
         *
         * `aftermath`: `aftermath=conflagrateDaze=<1 when A holds the daze>/<its whole duration in ms>,rainDaze=<1 when either
         * Camel holds 18118 after the ticks>,stuns=<the SPELL_GO of 85387 in the third step's windows>/<the hits of 42223>`.
         * OK at `aftermath=conflagrateDaze=1/5000,rainDaze=0,stuns=<n>/4`: Conflagrate's hit gives A the 5,000 ms daze (the
         * talent's chance is 100), and no tick of Rain of Fire dazes (Patch 4.0.1: Aftermath "gives the warlock's Rain of Fire
         * a 6/12% chance to stun targets for 2 seconds"; the stun is rolled for each target of each tick, n of the four, a
         * count printed and not judged). The master, at world 22.16.028, reads the world's row, which names Rain of Fire's
         * tick and rolls at 100, so that the engine's own trigger of 18118 dazes each Camel at each tick, and nothing casts
         * the stun: `aftermath=conflagrateDaze=1/5000,rainDaze=1,stuns=0/4` (BUG).
         */
        class WarlockAftermath : public WarlockDestructionProcsScenario
        {
        public:
            WarlockAftermath() : WarlockDestructionProcsScenario("warlock-aftermath", 1362, "aftermath") {}

        protected:
            std::vector<uint32> PassiveTalents() const override { return { kAftermath }; }
            std::vector<uint32> Spells() const override { return { kImmolate, kConflagrate, kRainOfFire, kAftermath }; }

            /// Camel B, three yards across from A.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kBesideYards } };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kImmolateMs), Wait(kConflagrateMs), Wait(kRainMs), Wait(kReadMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kImmolate, kConflagrate, kRainOfFire, kRainOfFireHit, kAftermath, kDaze, kStun });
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
                    if (k == kConflagrateStep)
                    {
                        ReadHolder(reads, a, kDaze, own, "d");
                        m_rec.Note("the daze on A after Conflagrate: " + std::string(reads["d.held"] ? "held" : "not held") + ", whole " + std::to_string(reads["d.whole"]) + " ms");
                    }
                    return;
                }
                reads["ran"] = 1;
                if (!a || !b)
                {
                    m_rec.Note("a Camel did not spawn");
                    return;
                }
                if (k == kImmolateStep)
                {
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kImmolate, a, uint8(k + 1)));
                    m_rec.Note("he casts Immolate at A: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kConflagrateStep)
                {
                    ReadHolder(reads, a, kImmolate, own, "imm");
                    m_rec.Note("his Immolate on A before Conflagrate: " + std::string(reads["imm.held"] ? "held" : "not held"));
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    reads["cast"] = int64(CastAsHandler(p, kConflagrate, a, uint8(k + 1)));
                    m_rec.Note("he casts Conflagrate at A: cast " + U(uint32(reads["cast"])));
                    return;
                }
                if (k == kRainStep)
                {
                    ReadHolder(reads, a, kDaze, own, "ga");
                    ReadHolder(reads, b, kDaze, own, "gb");
                    m_rec.Note("the daze on A and on B before Rain of Fire: " + std::string(reads["ga.held"] ? "held" : "gone") + ", " + (reads["gb.held"] ? "held" : "gone"));
                    p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                    CastAtPoint(p, kRainOfFire, a->Where().X(), a->Where().Y(), a->Where().Z(), uint8(k + 1));
                    return;
                }
                if (k == kReadStep)
                {
                    ReadHolder(reads, a, kDaze, own, "ra");
                    ReadHolder(reads, b, kDaze, own, "rb");
                    ReadHolder(reads, a, kStun, own, "sa");
                    ReadHolder(reads, b, kStun, own, "sb");
                    m_rec.Note("after the ticks the daze on A and on B: " + std::string(reads["ra.held"] ? "held" : "not held") + ", " + (reads["rb.held"] ? "held" : "not held") +
                               "; the stun on A and on B: " + (reads["sa.held"] ? "held" : "not held") + ", " + (reads["sb.held"] ? "held" : "not held"));
                    p->Casting().InterruptSpell(CURRENT_CHANNELED_SPELL);
                    m_rec.Note("his Rain of Fire ended by call");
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
                ran = ran && Kept(st, kImmolateStep, "cast") == int64(kImmolate) && Kept(st, kConflagrateStep, "cast") == int64(kConflagrate);
                bool const prepared = Kept(st, kConflagrateStep, "imm.held") == 1 && Kept(st, kRainStep, "ga.held") == 0 && Kept(st, kRainStep, "gb.held") == 0;
                std::vector<std::string> const hit = HitAmounts(kConflagrateStep, kConflagrate);
                bool const landed = hit.size() == 1;
                int64 const dazeHeld = Kept(st, kConflagrateStep, "d.held");
                int64 const dazeWhole = Kept(st, kConflagrateStep, "d.whole");
                std::vector<std::string> const ticks = HitAmounts(kRainStep, kRainOfFireHit);
                int64 const rainDaze = Kept(st, kReadStep, "ra.held") == 1 || Kept(st, kReadStep, "rb.held") == 1 ? 1 : 0;
                int64 const stuns = std::count(st.seen[kRainStep].triggered.begin(), st.seen[kRainStep].triggered.end(), kStun);
                bool const rained = ticks.size() >= 2;
                bool const ok = ran && prepared && landed && dazeHeld == 1 && dazeWhole == kDazeMs && rained && rainDaze == 0;
                std::string const value = "aftermath=conflagrateDaze=" + std::to_string(dazeHeld) + "/" + std::to_string(dazeWhole) + ",rainDaze=" + std::to_string(rainDaze) +
                                          ",stuns=" + std::to_string(stuns) + "/" + std::to_string(ticks.size());
                std::string const detail =
                    "with Aftermath's second rank (" + U(kAftermath) + ") Conflagrate's hit (" + U(kConflagrate) + ") dazes the Camel (" + U(kDaze) + ", 5000 ms, at the talent's own "
                    "100 percent) and no tick of Rain of Fire (" + U(kRainOfFireHit) + ") dazes it: a tick rolls the stun (" + U(kStun) + ", 12 percent, 2000 ms, for each Camel it "
                    "hits; counted, not judged); the 3.3.5 code leaves the stun uncast, and the world's row, which names the tick, has the engine's own trigger of the daze "
                    "answer each tick";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr float kBesideYards = 3.0f;
            static constexpr uint32 kImmolateMs = 4500;         ///< a cast of 1.9 s, on the Camel at about 2.2 s
            static constexpr uint32 kConflagrateMs = 6200;      ///< the daze of 5 s runs out before the next step
            static constexpr uint32 kRainMs = 4800;             ///< the ticks at about 2.1 s and 4.1 s after the channel's cast at the next update
            static constexpr uint32 kReadMs = 700;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kImmolateStep = 0;
            static constexpr uint32 kConflagrateStep = 1;
            static constexpr uint32 kRainStep = 2;
            static constexpr uint32 kReadStep = 3;
            static constexpr uint32 kCamelA = 0;
            static constexpr uint32 kCamelB = 1;

            /// His cast of `spellId` at the point (x, y, z) as the cast handler starts a ground cast: the spellbook check,
            /// then a spell whose targets hold the point alone, started (Spell::SpellStart).
            void CastAtPoint(Player* p, uint32 spellId, float x, float y, float z, uint8 castCount)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spellId);
                if (!info || !p->HasActiveSpell(spellId))
                {
                    m_rec.Note("his spellbook refuses " + U(spellId));
                    return;
                }
                SpellCastTargets targets;
                targets.setDestination(x, y, z);
                Spell* spell = new Spell(p, info, false, p->GetObjectGuid(), NULL);
                spell->m_cast_count = castCount;
                spell->m_glyphIndex = 0;
                spell->SpellStart(&targets, NULL);
                char buf[160];
                snprintf(buf, sizeof(buf), "he casts %u at (%.2f, %.2f, %.2f), %.2f yards from him", spellId, x, y, z,
                         p->Where().DistanceTo(Geometry::Vector3(x, y, z)));
                m_rec.Note(buf);
            }
        };

        /**
         * S1384 `warlock-aftermath-daze-and-stun`: Aftermath's daze (18118, 5,000 ms) and stun (85387, 2,000 ms) on one target
         * together, each with its own time. A level 85 Destruction warlock with Aftermath's second rank (85114, as 1362 puts
         * it) casts Immolate and Conflagrate at the Camel six yards ahead, whose hit dazes it; the Camel takes him as its
         * victim (so that the stun's end sends it after him and not home, where it would evade and lose its auras), and the
         * stun is cast at it by call as the talent's proc casts it (`Aftermath.cpp`: a triggered cast of 85387 at the unit the
         * Rain of Fire tick hit; the proc rolls 12 percent a tick and a target, which a scenario cannot wait for). His mana is
         * set to its maximum before each cast, which is the cast handler's (CastAsHandler). Steps, each a wait whose act is
         * named:
         *  1. at 0.3 s: Immolate at the Camel, a cast of 1.9 s; the step lasts 4.5 s;
         *  2. at 4.8 s: Conflagrate, an instant cast, whose hit procs the daze; the step's read, 0.3 s later, finds the daze;
         *     the step lasts 1.0 s;
         *  3. at 5.8 s: the Camel takes him as its victim, then the stun is cast at it; the step's read finds both held; 3.0 s;
         *  4. at 8.8 s: the daze and the stun read again (the stun's 2 s have run out, the daze's 5 s have not); 2.0 s;
         *  5. at 10.8 s: the step marks the end.
         *
         * `aftermath2`: `aftermath2=daze=<1 when held>/<its whole duration ms>,stun=<1 when held>/<its whole duration ms>,
         * together=<1 when both stood at step 3's read>,later=daze:<held>,stun:<held>`. OK at `daze=1/5000,stun=1/2000,
         * together=1,later=daze:1,stun:0`: each holder keeps its own whole time (the data's 5,000 and 2,000 ms), neither takes
         * the other off when it lands (the equal-icon no-stack rule's keyed exception for Aftermath's two auras, `SpellMgr.cpp`,
         * W7 #942) and the stun's end leaves the daze. The master reads the same rule: the line is the same on both trees.
         */
        class WarlockAftermathTogether : public WarlockProofScenario
        {
        public:
            WarlockAftermathTogether() : WarlockProofScenario("warlock-aftermath-daze-and-stun", 1384, "aftermath2") {}

        protected:
            std::vector<uint32> PassiveTalents() const override { return { kAftermath }; }
            std::vector<uint32> Spells() const override { return { kImmolate, kConflagrate, kAftermath }; }
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kImmolateMs), Wait(kConflagrateMs), Wait(kStunMs), Wait(kLaterMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kImmolate, kConflagrate, kAftermath, kDaze, kStun });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                ObjectGuid const own = p->GetObjectGuid();
                if (atRead)
                {
                    reads["read"] = 1;
                    if (k == 1 || k == 2)
                    {
                        ReadHolder(reads, camel, kDaze, own, "d");
                        ReadHolder(reads, camel, kStun, own, "s");
                        m_rec.Note("the Camel's daze: " + std::string(reads["d.held"] ? "held" : "not held") + ", whole " + std::to_string(reads["d.whole"]) +
                                   " ms; its stun: " + (reads["s.held"] ? "held" : "not held") + ", whole " + std::to_string(reads["s.whole"]) + " ms");
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == 0)
                {
                    reads["cast"] = Cast(p, kImmolate, camel, k);
                }
                else if (k == 1)
                {
                    reads["cast"] = Cast(p, kConflagrate, camel, k);
                }
                else if (k == 2)
                {
                    reads["victim"] = camel->Combat().Attack(p, false) ? 1 : 0;
                    m_rec.Note(std::string("the Camel takes him as its victim: ") + (reads["victim"] ? "it does" : "refused"));
                    p->CastSpell(camel, kStun, true);
                    m_rec.Note("the stun (" + U(kStun) + ") cast at the Camel by call");
                }
                else if (k == 3)
                {
                    ReadHolder(reads, camel, kDaze, own, "ld");
                    ReadHolder(reads, camel, kStun, own, "ls");
                    m_rec.Note("later the Camel's daze: " + std::string(reads["ld.held"] ? "held" : "not held") + ", " + std::to_string(reads["ld.left"]) +
                               " ms left; its stun: " + (reads["ls.held"] ? "held" : "not held"));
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
                ran = ran && Kept(st, 0, "cast") == int64(kImmolate) && Kept(st, 1, "cast") == int64(kConflagrate) && Kept(st, 2, "victim") == 1;
                int64 const dazeHeld = Kept(st, 2, "d.held"), dazeWhole = Kept(st, 2, "d.whole");
                int64 const stunHeld = Kept(st, 2, "s.held"), stunWhole = Kept(st, 2, "s.whole");
                int64 const together = dazeHeld == 1 && stunHeld == 1 ? 1 : 0;
                int64 const laterDaze = Kept(st, 3, "ld.held"), laterStun = Kept(st, 3, "ls.held");
                bool const ok = ran && Kept(st, 1, "d.held") == 1 && together == 1 && dazeWhole == kDazeMs && stunWhole == kStunWholeMs && laterDaze == 1 && laterStun == 0;
                std::string const value = "aftermath2=daze=" + std::to_string(dazeHeld) + "/" + std::to_string(dazeWhole) + ",stun=" + std::to_string(stunHeld) + "/" +
                                          std::to_string(stunWhole) + ",together=" + std::to_string(together) + ",later=daze:" + std::to_string(laterDaze) + ",stun:" +
                                          std::to_string(laterStun);
                std::string const detail =
                    "the daze (" + U(kDaze) + ", 5000 ms) Conflagrate's hit gives and the stun (" + U(kStun) + ", 2000 ms) cast beside it both stand on the Camel, each with its "
                    "own whole time, and when the stun has run out the daze is still there";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr int64 kStunWholeMs = 2000;         ///< 85387's duration
            static constexpr uint32 kImmolateMs = 4500;         ///< a cast of 1.9 s, on the Camel at about 2.2 s
            static constexpr uint32 kConflagrateMs = 1000;
            static constexpr uint32 kStunMs = 3000;
            static constexpr uint32 kLaterMs = 2000;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 5;
        };
    }

    void RegisterWarlockAftermathScenarios(Runner& r)
    {
        r.Register(new WarlockAftermath());
        r.Register(new WarlockAftermathTogether());
    }
}
