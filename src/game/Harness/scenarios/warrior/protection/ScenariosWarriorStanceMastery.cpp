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

#include "scenarios/warrior/WarriorScenarioHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosWarriorStanceMastery.cpp
 * @brief The scenario of the rage a warrior keeps through a stance change (1810).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of the three stances (2457, 71, 2458) and their passives (21156, 7376, 7381), of Stance
        /// Mastery (12678) and Tactical Mastery's two ranks (12295, 12676), and of the spells a level 85 warrior holds at the
        /// stage: Defensive State (5301, 5302 is absent), Victorious State (32215) and Victorious (32216), as prints.py
        /// writes them from the client data.
        std::vector<SpellPrint> const& StanceMasteryPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
// 2457: 26 fields, fnv 3a66c6fa
{ 2457, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 71: 26 fields, fnv 2f549369
{ 71, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 18 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2458: 26 fields, fnv aeb2da00
{ 2458, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 19 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 21156: 49 fields, fnv 545afa07
{ 21156, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", -5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 7376: 49 fields, fnv c382d6bf
{ 7376, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 10 }, { "eff2.EffectBasePoints", 400 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 7381: 26 fields, fnv 806468e6
{ 7381, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12678: 26 fields, fnv 70ec9969
{ 12678, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12295: 26 fields, fnv bec7db34
{ 12295, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2199023255552 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 12676: 26 fields, fnv 02488358
{ 12676, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2199023255552 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5301: 49 fields, fnv de636d32
{ 5301, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 5302 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 32215: 26 fields, fnv 661fa801
{ 32215, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 32216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32216: 26 fields, fnv ba87eed9
{ 32216, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5302: absent from the spell store
{ 5302, { { "absent", 1 } } },
            };
            return prints;
        }

        /**
         * S1810 `warrior-stance-rage`: a level 85 human warrior, taught Stance Mastery (12678). He enters Battle Stance with
         * 100 rage (1000 in the engine's tenths), then switches to Berserker Stance and his rage is read at once; then Tactical
         * Mastery's first rank (12295, the tier-1 talent's spell) is taught, he has 100 rage again in Berserker Stance, switches to
         * Battle Stance and his rage is read; then the second rank (12676) is taught, the same from Battle to Berserker. Each stance
         * is entered by its spell as a triggered self-cast (Unit::CastSpell), the read made in the same call, so that no rage
         * decays between the switch and the read.
         *
         * `stance`: `rage=<after Stance Mastery>/<after the first rank>/<after the second rank>` in tenths of a point. OK at
         * `rage=250/500/750` (the data's 25 rage of 12678 and 25 and 50 of the ranks, the second replacing the first: 25, 50 and
         * 75 rage); the tree before the change answers 260/520/770 (BUG): its sum of the spells' values reckoned with one more
         * point each (Unit::CalculateSpellDamage without points answers one more at die 0).
         */
        class WarriorStanceMastery : public WarriorProofScenario
        {
        public:
            WarriorStanceMastery() : WarriorProofScenario("warrior-stance-rage", 1810, "stance") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kStanceMastery }; }

            std::vector<uint32> SpellsLearnedLater() const override { return { kTacticalMasteryRank1, kTacticalMasteryRank2 }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    steps.push_back(Wait(kStepMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return StanceMasteryPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !p)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == 0)
                {
                    // Battle Stance with 100 rage, Stance Mastery only
                    reads["entered"] = EnterStance(*p, kBattleStance) ? 1 : 0;
                    SetRage(*p, kRage);
                    return;
                }
                if (k == 2)
                {
                    p->learnSpell(kTacticalMasteryRank1, false);
                }
                else if (k == 3)
                {
                    p->learnSpell(kTacticalMasteryRank2, false);
                }
                // each switch changes the stance, with 100 rage in the stance he leaves
                uint32 const to = p->GetShapeshiftForm() == FORM_BERSERKERSTANCE ? kBattleStance : kBerserkerStance;
                SetRage(*p, kRage);
                reads["rageBefore"] = p->GetPower(POWER_RAGE);
                reads["entered"] = EnterStance(*p, to) ? 1 : 0;
                reads["rage"] = p->GetPower(POWER_RAGE);
                reads["stanceMastery"] = p->HasSpell(kStanceMastery) ? 1 : 0;
                reads["rank1"] = p->HasSpell(kTacticalMasteryRank1) ? 1 : 0;
                reads["rank2"] = p->HasSpell(kTacticalMasteryRank2) ? 1 : 0;
                m_rec.Note("stance " + StanceName(p->GetShapeshiftForm()) + ": rage " + U(uint32(reads["rageBefore"])) + " before, " +
                           U(uint32(reads["rage"])) + " after; knows Stance Mastery " + U(uint32(reads["stanceMastery"])) +
                           ", Tactical Mastery ranks " + U(uint32(reads["rank1"])) + U(uint32(reads["rank2"])));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(kSteps) + ")";
                }
                int64 const first = Kept(st, 1, "rage");
                int64 const second = Kept(st, 2, "rage");
                int64 const third = Kept(st, 3, "rage");
                bool entered = Kept(st, 0, "entered") == 1;
                bool known = Kept(st, 1, "stanceMastery") == 1 && Kept(st, 1, "rank1") == 0 && Kept(st, 1, "rank2") == 0;
                known = known && Kept(st, 2, "rank1") == 1 && Kept(st, 3, "rank2") == 1;
                bool full = true;
                for (uint32 k = 1; k < kSteps; ++k)
                {
                    entered = entered && Kept(st, k, "entered") == 1;
                    full = full && Kept(st, k, "rageBefore") == int64(kRage);
                }
                std::string const value = "rage=" + std::to_string(first) + "/" + std::to_string(second) + "/" + std::to_string(third);
                bool const ok = entered && known && full && first == 250 && second == 500 && third == 750;
                std::string const detail =
                    "a stance change keeps 25 rage with Stance Mastery, 50 with the first rank of Tactical Mastery and 75 with the "
                    "second (12678's 25, 12295's 25 and 12676's 50, the second rank replacing the first), from 100 rage; every "
                    "switch made: " + std::string(entered ? "yes" : "no") + "; the spells known as taught: " + (known ? "yes" : "no") +
                    "; 100 rage before each switch: " + (full ? "yes" : "no");
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kStanceMastery = 12678;
            static constexpr uint32 kTacticalMasteryRank1 = 12295;
            static constexpr uint32 kTacticalMasteryRank2 = 12676;
            static constexpr uint32 kSteps = 4;
            static constexpr uint32 kStepMs = 500;
            static constexpr uint32 kRage = 1000;       ///< 100 rage, in the engine's tenths
        };
    }

    void RegisterWarriorStanceMasteryScenarios(Runner& r)
    {
        r.Register(new WarriorStanceMastery());
    }
}
