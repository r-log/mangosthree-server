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
#include "Harness/scenarios/warlock/WarlockSpecProofHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosWarlockAncientGrimoire.cpp
 * @brief Ancient Grimoire's scenario, order 1435: its two ranks on the duration of the Infernal and Doomguard summons.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1435 `warlock-ancient-grimoire`: Ancient Grimoire (85109 rank 1, 85110 rank 2: ADD_FLAT_MODIFIER of 10000 and 20000 on
         * the duration, misc 1, class mask [0, 0, 6291456], which names Summon Infernal Guardian (1122, mask [0, 0, 4194304]) and
         * the Doomguard's summon (60478, the spell whose 45 s the guardian takes: 18540 has no duration; both carry the mask
         * word 2 bit 0x200000); `spell_info.py 85109 85110 1122 60478`), put on a level 85
         * human warlock by call with him as the aura's caster (lesson 22; not taught), what his spell modifiers make of a
         * duration of 45,000 ms for the two summons read through SpellModMgr::ApplySpellMod. No cast. Steps, each a wait whose act
         * is named:
         *  1. at 0.3 s: the modifiers read with no talent;
         *  2. at 0.8 s: rank 1 put on him, the modifiers read;
         *  3. at 1.3 s: rank 1 taken off, rank 2 put on him, the modifiers read.
         *
         * `grimoire`: `grimoire=infernal=<ms with no talent>/<rank 1>/<rank 2>,doomguard=<the same three>`. OK at
         * `infernal=45000/55000/65000,doomguard=45000/55000/65000`: the two ranks add 10 s and 20 s to both (issue #932 lists
         * Ancient Grimoire; the client's text: "Increases the duration of your Infernal and Doomguard summons by 10 sec" for
         * rank 1). Unit: milliseconds. The master reads the same modifier rows: the line is the same on both trees.
         */
        class WarlockAncientGrimoire : public WarlockSpecProofScenario
        {
        public:
            WarlockAncientGrimoire() : WarlockSpecProofScenario("warlock-ancient-grimoire", 1435, "grimoire") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kWaitMs), Wait(kWaitMs), Wait(kWaitMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
                    // 85109: 26 fields, fnv 83c5cda2
                    { 85109, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 10000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags2", 6291456 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 60478: 26 fields, fnv c963618d
                    { 60478, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 11859 }, { "eff0.EffectMiscValue_1", 61 }, { "eff0.ImplicitTarget_0", 18 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 85110: 26 fields, fnv f61bb549
                    { 85110, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 20000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags2", 6291456 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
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
                if (k == 1)
                {
                    PutAura(p, kRank1, p);
                }
                else if (k == 2)
                {
                    p->Auras().RemoveAurasDueToSpell(kRank1);
                    PutAura(p, kRank2, p);
                }
                reads["infernal"] = ModifiedBy(p, kInfernal, SPELLMOD_DURATION, 45000.0f);
                reads["doomguard"] = ModifiedBy(p, kDoomguard, SPELLMOD_DURATION, 45000.0f);
                m_rec.Note("the duration his modifiers make of 45000 ms: Infernal " + std::to_string(reads["infernal"]) + ", Doomguard " + std::to_string(reads["doomguard"]));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::string const infernal = std::to_string(Kept(st, 0, "infernal")) + "/" + std::to_string(Kept(st, 1, "infernal")) + "/" + std::to_string(Kept(st, 2, "infernal"));
                std::string const doomguard = std::to_string(Kept(st, 0, "doomguard")) + "/" + std::to_string(Kept(st, 1, "doomguard")) + "/" + std::to_string(Kept(st, 2, "doomguard"));
                bool const ok = infernal == "45000/55000/65000" && doomguard == "45000/55000/65000";
                std::string const value = "grimoire=infernal=" + infernal + ",doomguard=" + doomguard;
                std::string const detail =
                    "Ancient Grimoire (" + U(kRank1) + ", " + U(kRank2) + ") adds 10 s and 20 s to the Infernal's (" + U(kInfernal) + ") and the Doomguard's (" + U(kDoomguard) + ", the spell whose 45 s the guardian takes) duration";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kRank1 = 85109;
            static constexpr uint32 kRank2 = 85110;
            static constexpr uint32 kInfernal = 1122;
            static constexpr uint32 kDoomguard = 60478;         ///< the summon whose 45 s the Doomguard takes (18540, the spell he casts, has none)
            static constexpr uint32 kWaitMs = 500;
            static constexpr size_t kSteps = 3;
        };
    }

    void RegisterWarlockAncientGrimoireScenarios(Runner& r)
    {
        r.Register(new WarlockAncientGrimoire());
    }
}
