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

#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockMoltenCore.cpp
 * @brief Molten Core's scenario: its third rank (47247) and its buff (71165) with three charges, spent by three
 * Incinerates. Order 1346.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1346 `warlock-molten-core-charges`: Molten Core's third rank (47247, put on him by call as a passive aura: its
         * proc row is the world's of 22.16.027, the Immolate's mask) and its buff (71165, put on him by call with the
         * three charges the data gives it); Incinerate (29722) and Immolate (348) known. Steps, each a wait whose act is
         * named:
         *  1. at 0.3 s: the buff's charges read (3), Incinerate cast at the Camel; the step lasts 3.0 s;
         *  2. at 3.3 s: the charges read (2), Incinerate; 3.0 s;
         *  3. at 6.3 s: the charges read (1), Incinerate; 3.0 s;
         *  4. at 9.3 s: the buff read (gone after the third Incinerate's cast end), Immolate cast at the Camel (2 s) and
         *     0.6 s; the step lasts 2.6 s;
         *  5. to 9. at 11.9 s and every 3.0 s: the buff read 0.6 s after the Immolate's hit and each of its first four
         *     ticks (every 3 s);
         *  10. at 26.9 s: the buff read 0.6 s after its fifth tick, the second Immolate cast (it has ended); 2.6 s;
         *  11. to 15. at 29.5 s and every 3.0 s: the buff read as in 5. to 9.;
         *  16. at 44.5 s: the buff read after the second Immolate's fifth tick; the step lasts 0.6 s.
         *
         * `molten-core`: `molten-core=charges=<read before each Incinerate>/<after the third's cast end>,cast=<the cast
         * time SMSG_SPELL_START told for each, joined by />,procs=<the buff's appearances>/<the 12 events that rolled>`. OK
         * at `charges=3/2/1/0` (one charge goes at the cast end of each Incinerate, the three casts and no more, and the
         * buff is gone after the third) and each cast time 1750 (Incinerate's 2500 at the buff's -30%, rank 3, effect 2:
         * the buff's modifiers apply to a cast before its charge goes), the world's rows making the master and the head
         * agree: a proof line of the world's rows and of the engine's charge drop for a modifier aura (the proc loop's
         * cast-end event, the Backlash and Brain Freeze rows' shape). The proc itself, 6% at each hit and tick of the
         * two Immolates (2 hits and 10 ticks), is a roll: its appearances are recorded, not judged.
         */
        class WarlockMoltenCoreCharges : public WarlockProcScenario
        {
        public:
            WarlockMoltenCoreCharges() : WarlockProcScenario("warlock-molten-core-charges", 1346, "molten-core") {}

        protected:
            std::vector<uint32> Spells() const override { return { kIncinerate, kImmolate }; }

            void AfterStage(Player& p) override
            {
                WarlockProcScenario::AfterStage(p);
                PutAura(&p, kMoltenCoreRank3);
                PutAura(&p, kBuffRank3);
                m_rec.Note("his Molten Core rank 3 (" + U(kMoltenCoreRank3) + ") put on him by call: " + (p.Auras().HasAura(kMoltenCoreRank3) ? "held" : "not held") +
                           "; its buff (" + U(kBuffRank3) + ") with " + std::to_string(ChargesOf(&p, kBuffRank3)) + " charges");
            }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kIncinerates; ++k)
                {
                    steps.push_back(Wait(kIncinerateMs));
                }
                steps.push_back(Wait(kCastMs));                 // the first Immolate's step
                for (uint32 k = 0; k < kReads; ++k)
                {
                    steps.push_back(Wait(kTickMs));
                }
                steps.push_back(Wait(kCastMs));                 // the second Immolate's step
                for (uint32 k = 0; k < kReads; ++k)
                {
                    steps.push_back(Wait(kTickMs));
                }
                steps.push_back(Wait(kEndMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = TreePrints();
                std::vector<SpellPrint> const more = {
                    // 47247: 26 fields, fnv 4ec78c84
                    { 47247, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71165 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71165: 49 fields, fnv efd5153b
                    { 71165, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 274877906944 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", -30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.EffectSpellClassMask.Flags", 274877906944 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                    // 29722: 26 fields, fnv f51bca66
                    { 29722, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057618919 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 348: 72 fields, fnv 2c9c775e
                    { 348, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1046562734 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 3 }, { "eff2.EffectAuraPeriod", 3000 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectBonusCoefficient", 1043609944 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                };
                prints.insert(prints.end(), more.begin(), more.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                reads["ran"] = 1;
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                reads["held"] = Holds(p, kBuffRank3);
                reads["charges"] = ChargesOf(p, kBuffRank3);
                reads["left"] = LeftOf(p, kBuffRank3);
                reads["talent"] = Holds(p, kMoltenCoreRank3);
                if (k < kIncinerates)
                {
                    reads["cast"] = int64(CastAsHandler(p, kIncinerate, camel, uint8(k + 1)));
                    m_rec.Note("before Incinerate " + U(k + 1) + ": the buff " + (reads["held"] ? "held" : "not held") + " with " + std::to_string(reads["charges"]) +
                               " charges; cast " + U(uint32(reads["cast"])));
                    return;
                }
                bool const immolate = k == kFirstImmolate || k == kSecondImmolate;
                m_rec.Note(std::string("the buff ") + (reads["held"] ? "held" : "not held") + " with " + std::to_string(reads["charges"]) + " charges");
                if (immolate)
                {
                    reads["cast"] = int64(CastAsHandler(p, kImmolate, camel, uint8(k + 1)));
                    m_rec.Note("he casts Immolate at the Camel: cast " + U(uint32(reads["cast"])));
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
                ran = ran && Kept(st, 0, "talent") == 1 && Kept(st, kFirstImmolate, "cast") == int64(kImmolate) &&
                      Kept(st, kSecondImmolate, "cast") == int64(kImmolate);

                std::string charges;
                bool chargesWanted = true;
                for (uint32 k = 0; k < kIncinerates; ++k)
                {
                    int64 const have = Kept(st, k, "charges");
                    chargesWanted = chargesWanted && have == int64(kBuffCharges - k) && Kept(st, k, "held") == 1 && Kept(st, k, "cast") == int64(kIncinerate);
                    charges += std::to_string(have) + "/";
                }
                int64 const gone = Kept(st, kFirstImmolate, "charges");
                chargesWanted = chargesWanted && gone == 0 && Kept(st, kFirstImmolate, "held") == 0;
                charges += std::to_string(gone);

                std::string casts;
                bool castsWanted = true;
                for (uint32 k = 0; k < kIncinerates; ++k)
                {
                    CastPath const path = CastPathOf(k);
                    castsWanted = castsWanted && path.start == kIncinerate && path.castTime + kCastSlack >= kBuffedCastMs && path.castTime <= kBuffedCastMs + kCastSlack;
                    casts += (k ? "/" : "") + std::to_string(path.castTime);
                }

                // The buff's appearances over the two Immolates' reads: held now and not before, or its time left risen
                // (a proc while it stood puts it back to its whole time).
                uint32 appearances = 0;
                for (uint32 k = kFirstImmolate + 1; k < kSteps; ++k)
                {
                    bool const held = Kept(st, k, "held") == 1;
                    bool const before = Kept(st, k - 1, "held") == 1;
                    if (held && (!before || Kept(st, k, "left") > Kept(st, k - 1, "left") - kRisenMs))
                    {
                        ++appearances;
                    }
                }

                std::string const value = "molten-core=charges=" + charges + ",cast=" + casts + ",procs=" + U(appearances) + "/" + U(kEvents);
                bool const ok = ran && chargesWanted && castsWanted;
                std::string const detail =
                    "Molten Core's buff (" + U(kBuffRank3) + ") with its three charges loses one at the cast end of each Incinerate (" + U(kIncinerate) +
                    "), so that it stands with 3, 2 and 1 before the three casts and is gone after the third, and each of the three casts takes the buff's -30% "
                    "of the cast time (2,500 ms to 1,750) whatever charge it is, the charge going after the modifier has applied; the proc of the talent (" +
                    U(kMoltenCoreRank3) + ") on the two Immolates' hits and ticks is a roll, counted and not judged";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kIncinerate = 29722;
            static constexpr uint32 kImmolate = 348;
            static constexpr uint32 kMoltenCoreRank3 = 47247;    ///< 6% to proc the buff on Immolate's hit and tick (the world's row)
            static constexpr uint32 kBuffRank3 = 71165;          ///< +18% damage and -30% cast time of Incinerate, 3 charges, 15 s
            static constexpr uint32 kBuffCharges = 3;
            static constexpr uint32 kBaseCastMs = 2500;          ///< Incinerate's cast time at every level (the client's scaling row holds 2500 for it)
            static constexpr uint32 kBuffedCastMs = kBaseCastMs * 70 / 100;   ///< the buff's -30%
            static constexpr uint32 kCastSlack = 1;              ///< the percent of a float is read within a millisecond
            static constexpr int64 kRisenMs = 1000;              ///< a read whose time left is not 1 s or more below the one before saw the buff put back
            static constexpr uint32 kEvents = 12;                ///< two Immolates: 2 hits and 5 ticks each (15 s at 3 s)
            static constexpr uint32 kIncinerates = 3;
            static constexpr uint32 kReads = 5;
            static constexpr uint32 kIncinerateMs = 3000;
            static constexpr uint32 kCastMs = 2600;              ///< Immolate's 2 s cast and 0.6 s
            static constexpr uint32 kTickMs = 3000;
            static constexpr uint32 kEndMs = 600;
            static constexpr uint32 kFirstImmolate = kIncinerates;
            static constexpr uint32 kSecondImmolate = kIncinerates + 1 + kReads;
            static constexpr size_t kSteps = kIncinerates + 1 + kReads + 1 + kReads + 1;
        };
    }

    void RegisterWarlockMoltenCoreScenarios(Runner& r)
    {
        r.Register(new WarlockMoltenCoreCharges());
    }
}
