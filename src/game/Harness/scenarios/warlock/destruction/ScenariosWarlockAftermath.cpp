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
 * @file ScenariosWarlockAftermath.cpp
 * @brief Aftermath's scenario: its second rank (85114) on a Destruction warlock, the daze and the stun it rolls at
 * two Camels. Order 1362.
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
         *  4. at 15.8 s: A's and B's 18118 and 85387 read, then the channel ended by call (Unit::InterruptSpell), so that no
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
                    p->InterruptSpell(CURRENT_CHANNELED_SPELL);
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
    }

    void RegisterWarlockAftermathScenarios(Runner& r)
    {
        r.Register(new WarlockAftermath());
    }
}
