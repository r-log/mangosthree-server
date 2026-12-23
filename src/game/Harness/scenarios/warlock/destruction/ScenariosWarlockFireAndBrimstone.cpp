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

#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockFireAndBrimstone.cpp
 * @brief Fire and Brimstone's scenario: its third rank (47268) on a Destruction warlock. Order 1358.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1358 `warlock-fire-and-brimstone`: Fire and Brimstone's third rank (47268, taught as a spell, its aura put on him
         * by call) and a Destruction warlock with 3000 spell power (Bane, Fiery Apocalypse 10 and Cataclysm 25, so that
         * every fire hit takes x 1.10 x 1.25) cast Incinerate (29722) at the Camel six yards ahead, then Immolate (348),
         * then Incinerate again and Chaos Bolt (50796, taught as a spell) at the Camel that holds his Immolate. His mana is
         * set to its maximum before each cast. Steps, each a wait whose act is named:
         *  1. at 0.3 s: the Camel's multiplier and the spell-power part read for Incinerate, then Incinerate at the Camel,
         *     which holds no Immolate (a cast of 2.5 s and a flight of 0.3 s); the step lasts 4 s;
         *  2. at 4.3 s: Immolate at the Camel (a cast of about 2 s, on the Camel at about 6.3 s); the step lasts 4 s;
         *  3. at 8.3 s: the multiplier and the part read again, the Camel holding his Immolate, then Incinerate; the step
         *     lasts 4 s;
         *  4. at 12.3 s: the same for Chaos Bolt (2.5 s and 0.3 s); the step lasts 4 s;
         *  5. at 16.3 s: the step marks the end.
         * A hit's multiplier is read where the engine reckons it (UnitCombat::SpellDamageBonusDone at a probe of 1,000,000 less its
         * value at 0: the millionths of the done multiplier, the rank's dummy-aura row among them), and the hit, less the
         * spell-power part read at its act, is judged in the band of the base's roll (the scaling row's variance, as 1313
         * does, within a point), times that multiplier, with Incinerate's sixth added to both ends at the Immolated Camel.
         * A roll cannot tell a 15 percent step from a variance on one hit, so the multiplier decides.
         *
         * `fireBrimstone`: `fireBrimstone=incinerate=<the hit at the clean Camel>/<the hit at the Immolated one>,chaosBolt=<its
         * hit>,factors=<the three multipliers, in thousandths>`. OK when the clean Camel's multiplier holds at least
         * Cataclysm's 25 (x 1.25: the stage teaches no Mastery passive, 86478, so Fiery Apocalypse holds 0 points and the
         * box reads x 1.25; with mastery it is more) and the Immolated Camel's is the clean one x 1.15, each hit lies in its
         * band at its multiplier, and the Camel held his Immolate at steps 3 and 4 and none at step 1 (the client's text:
         * "Increases the damage done by your Incinerate and Chaos Bolt spells to targets afflicted by your Immolate by
         * $s1%"; Patch 4.3.0: 5, 10 and 15). The master reads the talent's dummy aura and raises neither spell, so its
         * multiplier at the Immolated Camel is the clean one (BUG; the master run read 1250/1250/1250).
         */
        class WarlockFireAndBrimstone : public WarlockFireTalentsScenario
        {
        public:
            WarlockFireAndBrimstone() : WarlockFireTalentsScenario("warlock-fire-and-brimstone", 1358, "firebrimstone") {}

        protected:
            uint32 PassiveTalent() const override { return kFireAndBrimstone; }
            std::vector<uint32> Spells() const override { return { kImmolate, kIncinerate, kChaosBolt, kFireAndBrimstone }; }

            std::vector<Step> Steps() const override
            {
                return { WaitMs(kBoltMs), WaitMs(kImmolateMs), WaitMs(kBoltMs), WaitMs(kBoltMs), WaitMs(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsWith({ kFireAndBrimstone, kIncinerate, kImmolate, kChaosBolt });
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
                uint32 spell = 0;
                switch (k)
                {
                    case kCleanStep:
                    case kImmolatedStep:    spell = kIncinerate; break;
                    case kImmolateStep:     spell = kImmolate; break;
                    case kBoltStep:         spell = kChaosBolt; break;
                    default:                break;
                }
                if (!spell)
                {
                    return;
                }
                if (spell != kImmolate)
                {
                    ReadDone(reads, p, camel, spell);
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                reads["cast"] = int64(CastAsHandler(p, spell, camel, uint8(k + 1)));
                m_rec.Note("he casts " + U(spell) + " at the Camel: cast " + U(uint32(reads["cast"])));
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
                ran = ran && Kept(st, kCleanStep, "cast") == int64(kIncinerate) && Kept(st, kImmolateStep, "cast") == int64(kImmolate) &&
                      Kept(st, kImmolatedStep, "cast") == int64(kIncinerate) && Kept(st, kBoltStep, "cast") == int64(kChaosBolt);
                std::vector<std::string> const clean = HitAmounts(kCleanStep, kIncinerate);
                std::vector<std::string> const immolated = HitAmounts(kImmolatedStep, kIncinerate);
                std::vector<std::string> const bolt = HitAmounts(kBoltStep, kChaosBolt);
                bool const logged = clean.size() == 1 && immolated.size() == 1 && bolt.size() == 1 && clean[0].find('c') == std::string::npos &&
                                    immolated[0].find('c') == std::string::npos && bolt[0].find('c') == std::string::npos;
                int64 const hit0 = logged ? std::atoll(clean[0].c_str()) : 0;
                int64 const hit1 = logged ? std::atoll(immolated[0].c_str()) : 0;
                int64 const hitC = logged ? std::atoll(bolt[0].c_str()) : 0;
                int64 const f0 = Kept(st, kCleanStep, "factor");
                int64 const f1 = Kept(st, kImmolatedStep, "factor");
                int64 const fC = Kept(st, kBoltStep, "factor");
                // the clean multiplier holds Cataclysm at least (and whatever mastery the stage gives: none, as staged); the
                // talent's step is judged against it
                int64 const leastClean = kCataclysmPercent * 10000;
                int64 const wantBrimstone = f0 * kBrimstonePercent / 100;
                bool const factors = f0 + kFactorSlack >= leastClean && Within(f1, wantBrimstone, kFactorSlack) &&
                                     Within(fC, wantBrimstone, kFactorSlack);
                bool const held = Kept(st, kCleanStep, "immolated") == 0 && Kept(st, kImmolatedStep, "immolated") == 1 && Kept(st, kBoltStep, "immolated") == 1;
                bool const banded = Kept(st, kCleanStep, "banded") == 1 && Kept(st, kBoltStep, "banded") == 1 && logged;
                int64 const lowI = Kept(st, kCleanStep, "bandLow");
                int64 const highI = Kept(st, kCleanStep, "bandHigh");
                int64 const lowB = Kept(st, kBoltStep, "bandLow");
                int64 const highB = Kept(st, kBoltStep, "bandHigh");
                // the base's band at the multiplier read, each end a point either side (the float product, then the cut)
                auto inBand = [](int64 plain, int64 low, int64 high, int64 factor)
                {
                    return plain + 3 >= low * factor / 1000000 && plain <= high * factor / 1000000 + 3;
                };
                bool const bands = banded && factors &&
                                   inBand(hit0 - Kept(st, kCleanStep, "part"), lowI, highI, f0) &&
                                   inBand(hit1 - Kept(st, kImmolatedStep, "part"), lowI + lowI / kSixthDivisor, highI + highI / kSixthDivisor, f1) &&
                                   inBand(hitC - Kept(st, kBoltStep, "part"), lowB, highB, fC);
                bool const ok = ran && logged && held && factors && bands;
                std::string const value = std::string("fireBrimstone=incinerate=") + (logged ? std::to_string(hit0) + "/" + std::to_string(hit1) : std::string("none")) +
                                          ",chaosBolt=" + (logged ? std::to_string(hitC) : std::string("none")) + ",factors=" + std::to_string(f0 / 1000) + "/" +
                                          std::to_string(f1 / 1000) + "/" + std::to_string(fC / 1000);
                std::string const detail =
                    "with Fire and Brimstone's third rank (" + U(kFireAndBrimstone) + ") the done multiplier of Incinerate (" + U(kIncinerate) + ") and Chaos Bolt (" + U(kChaosBolt) +
                    ") is 1.10 x 1.25 x 1.15 at a Camel that holds his Immolate (" + U(kImmolate) + ") and 1.10 x 1.25 at one that does not, each hit in the band of its base's roll at "
                    "that multiplier, Incinerate's sixth added at the Immolated Camel; the 3.3.5 code leaves the talent's damage half unread, so the multiplier is 1.375 at the "
                    "Immolated Camel too";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBoltMs = 4000;            ///< a cast of 2.5 s and a flight of 0.3 s, then the margin
            static constexpr uint32 kImmolateMs = 4000;         ///< a cast of about 2 s, on the Camel at about 6.3 s
            static constexpr uint32 kEndMs = 1000;
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kCleanStep = 0;
            static constexpr uint32 kImmolateStep = 1;
            static constexpr uint32 kImmolatedStep = 2;
            static constexpr uint32 kBoltStep = 3;
            static constexpr int64 kFactorSlack = 2000;         ///< millionths: the multiplier is read to a fifth of a thousandth
            static constexpr int32 kSixthDivisor = 6;           ///< Incinerate's "$/6;s1"

            /// What the engine holds for `spell` against the Camel at the act of its cast, kept in `reads` under `part` (the
            /// spell-power part with the done multiplier, as UnitCombat::SpellDamageBonusDone gives it for a base of 0), `factor`
            /// (the done multiplier in millionths: the answer for a base of kProbe less `part`), `bandLow` and `bandHigh` (the
            /// roll of the base, 0 when the data gives none: `banded`) and `immolated` (1 when the Camel holds his Immolate), and
            /// noted.
            void ReadDone(std::map<std::string, int64>& reads, Player* p, Creature* camel, uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                int32 low = 0, high = 0;
                std::string refusal = "no spell row";
                if (info)
                {
                    refusal.clear();
                    BaseBand(info, p->getLevel(), low, high, refusal);
                }
                int64 const part = info ? int64(p->Combat().SpellDamageBonusDone(camel, info, 0, SPELL_DIRECT_DAMAGE)) : -1;
                int64 const probe = info ? int64(p->Combat().SpellDamageBonusDone(camel, info, kProbe, SPELL_DIRECT_DAMAGE)) : -1;
                reads["part"] = part;
                reads["factor"] = info ? probe - part : -1;
                reads["bandLow"] = low;
                reads["bandHigh"] = high;
                reads["banded"] = refusal.empty() ? 1 : 0;
                reads["immolated"] = camel->Auras().GetSpellAuraHolder(kImmolate, p->GetObjectGuid()) ? 1 : 0;
                m_rec.Note("his " + U(spell) + " against the Camel, which " + (reads["immolated"] ? "holds" : "holds no") + " Immolate of his: the spell-power part " +
                           std::to_string(part) + ", the done multiplier " + std::to_string(reads["factor"]) + " millionths (1.10 x 1.25 is 1375000), the base rolls in " +
                           (refusal.empty() ? std::to_string(low) + ".." + std::to_string(high) : "no band (" + refusal + ")"));
            }
        };
    }

    void RegisterWarlockFireAndBrimstoneScenarios(Runner& r)
    {
        r.Register(new WarlockFireAndBrimstone());
    }
}
