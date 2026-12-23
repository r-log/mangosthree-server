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
 * @file ScenariosWarlockBane.cpp
 * @brief Bane's scenario (the Destruction talent, 17790 at its third rank): the cast times of Immolate, Shadow Bolt and
 * Chaos Bolt with it. Order 1391.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1391 `warlock-bane-cast-times`: Bane's third rank (the talent 10938 at rank index 2, whose aura 17790 is "Reduces the
         * casting time of your Shadow Bolt, Chaos Bolt and Immolate spells by 0.5 sec": the client's data, `spell_info.py 17790`,
         * one ADD_FLAT_MODIFIER of the casting time (misc 10) of -500 ms whose class mask [5, 131072, 0] names Immolate and
         * Shadow Bolt in its first word and Chaos Bolt in its second) staged on a level 85 Destruction warlock, who is taught
         * Immolate (348, a base of 2000 ms), Shadow Bolt (686, 3000 ms at level 85: 1390 prints the baseline 2900 with rank 1's
         * 100 ms off) and Chaos Bolt (50796, 2500 ms) and casts each at the Camel six yards ahead, and the cast time his client
         * is sent in each SMSG_SPELL_START read. His mana is set to its maximum before each cast, which is the cast handler's
         * (CastAsHandler), and the Camel's health to its maximum. Steps, each a wait whose act is named:
         *  1. at 0.3 s: Immolate; the step lasts 4.0 s;
         *  2. at 4.3 s: Shadow Bolt; 4.0 s;
         *  3. at 8.3 s: Chaos Bolt; 4.0 s;
         *  4. at 12.3 s: the step marks the end.
         *
         * `bane`: `bane=immolate=<ms>,shadowbolt=<ms>,chaosbolt=<ms>`. OK at `immolate=1500,shadowbolt=2500,chaosbolt=2000`: each
         * base minus the talent's 500 (Immolate 2000 - 500 from the client data, matching the retail sniffs of packets 54135 and
         * 72902; Shadow Bolt 3000 - 500, #960; Chaos Bolt 2500 - 500). The master reads the same rows: the line is the same on
         * both trees.
         */
        class WarlockBaneCastTimes : public WarlockProofScenario
        {
        public:
            WarlockBaneCastTimes() : WarlockProofScenario("warlock-bane-cast-times", 1391, "bane") {}

        protected:
            /// Bane at its third rank (rank index 2).
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return { { kBane, 2 } };
            }

            std::vector<uint32> Spells() const override { return { kImmolate, kShadowBolt, kChaosBolt }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kCastMs), Wait(kCastMs), Wait(kCastMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return PrintsAnd(PrintsWith({ kImmolate }), Extra());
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
                if (k == 0)
                {
                    m_rec.Note("his Bane (" + U(kBaneRank3) + "): " + HolderOf(p, kBaneRank3));
                    reads["bane"] = Holds(p, kBaneRank3);
                }
                if (k == kSteps - 1 || !camel)
                {
                    return;
                }
                uint32 const spell = k == 0 ? kImmolate : (k == 1 ? kShadowBolt : kChaosBolt);
                camel->SetHealth(camel->GetMaxHealth());
                reads["cast"] = Cast(p, spell, camel, k);
                m_rec.Note("he casts spell " + U(spell) + " at the Camel: cast " + U(uint32(reads["cast"])));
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
                ran = ran && Kept(st, 0, "bane") == 1 && Kept(st, 0, "cast") == int64(kImmolate) && Kept(st, 1, "cast") == int64(kShadowBolt) &&
                      Kept(st, 2, "cast") == int64(kChaosBolt);
                uint32 const immolate = CastTime(0), shadowBolt = CastTime(1), chaosBolt = CastTime(2);
                bool const ok = ran && immolate == 1500 && shadowBolt == 2500 && chaosBolt == 2000;
                std::string const value = "bane=immolate=" + U(immolate) + ",shadowbolt=" + U(shadowBolt) + ",chaosbolt=" + U(chaosBolt);
                std::string const detail =
                    "Bane's third rank (" + U(kBaneRank3) + ", -500 ms on the casting time of Immolate (" + U(kImmolate) + "), Shadow Bolt (" + U(kShadowBolt) +
                    ") and Chaos Bolt (" + U(kChaosBolt) + ")) makes them 1500, 2500 and 2000 ms";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kShadowBolt = 686;
            static constexpr uint32 kChaosBolt = 50796;
            static constexpr uint32 kBaneRank3 = 17790;         ///< Bane's third rank: -500 ms on Shadow Bolt, Chaos Bolt and Immolate
            static constexpr uint32 kCastMs = 4000;             ///< a cast of 2.5 s at most and a flight of 0.3 s, then the margin
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 4;

            static std::vector<SpellPrint> Extra()
            {
                return {
                    // 17790: 26 fields, fnv c4f4bbb6
                    { 17790, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -500 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 562949953421317 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 686: 26 fields, fnv 6ec63164
                    { 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 50796: 26 fields, fnv d1954466
                    { 50796, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 836 }, { "eff0.EffectBonusCoefficient", 1059112092 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 225 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }
        };
    }

    void RegisterWarlockBaneScenarios(Runner& r)
    {
        r.Register(new WarlockBaneCastTimes());
    }
}
