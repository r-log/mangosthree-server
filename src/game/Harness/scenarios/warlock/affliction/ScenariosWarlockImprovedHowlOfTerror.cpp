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
 * @file ScenariosWarlockImprovedHowlOfTerror.cpp
 * @brief Improved Howl of Terror's scenario, order 1428: its two ranks on Howl of Terror's casting time and an instant cast.
 */

namespace Harness
{
    using namespace WarlockScenarios;

    namespace
    {
        /**
         * S1428 `warlock-improved-howl-of-terror`: Improved Howl of Terror (30054 rank 1, 30057 rank 2: ADD_FLAT_MODIFIER of
         * -800 and -1500 on the casting time, misc 10, class mask [0, 8, 0], which names Howl of Terror (5484: a base of
         * 1500 ms, a cooldown); `spell_info.py 30054 30057 5484`), put on a level 85 human warlock by call with him as
         * the aura's caster (lesson 22; not taught), the casting time his modifiers make of 1500 ms read through
         * SpellModMgr::ApplySpellMod, and then Howl of Terror cast at the Camel five yards ahead with rank 2, the cast time his
         * client was sent in its SMSG_SPELL_START read. His mana is set to its maximum before the cast. Steps, each a wait whose
         * act is named:
         *  1. at 0.3 s: the casting time read with no talent;
         *  2. at 0.8 s: rank 1 put on him, the casting time read;
         *  3. at 1.3 s: rank 1 taken off, rank 2 put on him, the casting time read, then Howl of Terror at the Camel; the step
         *     lasts 3 s;
         *  4. at 4.3 s: whether the Camel holds the fear (5484) read; the step marks the end.
         *
         * `improvedhowl`: `improvedhowl=time=<ms with no talent>/<rank 1>/<rank 2>,cast=<ms the cast took>,feared=<1 when the
         * Camel holds Howl of Terror's aura>`. OK at `time=1500/700/0,cast=0,feared=1` with the cast answered as Howl of Terror
         * (issue #925: "Improved Howl of Terror (six instant Howls)"): the two ranks take 0.8 s and 1.5 s off the 1.5 s, which
         * makes rank 2 instant. Units: milliseconds. The master reads the same modifier: the line is the same on both trees.
         */
        class WarlockImprovedHowlOfTerror : public WarlockSpecProofScenario
        {
        public:
            WarlockImprovedHowlOfTerror() : WarlockSpecProofScenario("warlock-improved-howl-of-terror", 1428, "improvedhowl") {}

        protected:
            std::vector<uint32> Spells() const override { return { kHowl }; }
            float TargetDistance() const override { return kNearYards; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kQuickMs), Wait(kQuickMs), Wait(kCastMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return StagePrints({
                    // 5484: 49 fields, fnv a5eb681f
                    { 5484, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 7 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 31 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 15 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 30054: 26 fields, fnv 725f3850
                    { 30054, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -800 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 34359738368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 30057: 26 fields, fnv 061b80f4
                    { 30057, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -1500 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 34359738368 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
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
                if (k == kEnd)
                {
                    reads["feared"] = Holds(camel, kHowl);
                    m_rec.Note(std::string("the Camel holds Howl of Terror's aura: ") + (reads["feared"] ? "yes" : "no"));
                    return;
                }
                if (k == 1)
                {
                    PutAura(p, kRank1, p);
                }
                else if (k == 2)
                {
                    p->Auras().RemoveAurasDueToSpell(kRank1);
                    PutAura(p, kRank2, p);
                }
                reads["time"] = ModifiedBy(p, kHowl, SPELLMOD_CASTING_TIME, 1500.0f);
                m_rec.Note("the casting time of Howl of Terror his modifiers make of 1500 ms: " + std::to_string(reads["time"]));
                if (k == 2)
                {
                    camel->SetHealth(camel->GetMaxHealth());
                    reads["cast"] = Cast(p, kHowl, camel, k);
                    m_rec.Note("he casts Howl of Terror: cast " + U(uint32(reads["cast"])));
                }
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::string const times = std::to_string(Kept(st, 0, "time")) + "/" + std::to_string(Kept(st, 1, "time")) + "/" + std::to_string(Kept(st, 2, "time"));
                uint32 const cast = CastTime(2);
                bool const ok = times == "1500/700/0" && Kept(st, 2, "cast") == int64(kHowl) && cast == 0 && Kept(st, kEnd, "feared") == 1;
                std::string const value = "improvedhowl=time=" + times + ",cast=" + U(cast) + ",feared=" + std::to_string(Kept(st, kEnd, "feared"));
                std::string const detail =
                    "Improved Howl of Terror (" + U(kRank1) + ", " + U(kRank2) + ") takes 800 ms and 1500 ms off Howl of Terror's (" + U(kHowl) + ") 1500 ms, so rank 2 casts at once and the Camel is feared";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHowl = 5484;
            static constexpr uint32 kRank1 = 30054;
            static constexpr uint32 kRank2 = 30057;
            static constexpr float kNearYards = 5.0f;
            static constexpr uint32 kQuickMs = 500;
            static constexpr uint32 kCastMs = 3000;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kEnd = 3;
            static constexpr size_t kSteps = 4;
        };
    }

    void RegisterWarlockImprovedHowlOfTerrorScenarios(Runner& r)
    {
        r.Register(new WarlockImprovedHowlOfTerror());
    }
}
