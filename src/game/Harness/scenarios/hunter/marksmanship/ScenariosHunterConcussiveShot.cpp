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


#include "Harness/scenarios/hunter/marksmanship/HunterHostilePlayer.h"

#include <cmath>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterConcussiveShot.cpp
 * @brief The scenario of Concussive Shot's speed cap with and without its glyph (2617).
 */

namespace Harness
{
    namespace
    {
        std::vector<SpellPrint> const& ConcussiveShotPrints()
        {
            static std::vector<SpellPrint> const prints = HunterPrints(
            {
// 5116: 49 fields, fnv 739527f9
{ 5116, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 191 }, { "eff1.EffectBasePoints", 7 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 56851: 26 fields, fnv c1963383
{ 56851, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 512 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5118: 49 fields, fnv 0400fa4d
{ 5118, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 15571 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 15571: 26 fields, fnv 06493f9f
{ 15571, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S2617 `hunter-glyph-of-concussive-shot`: a level 85 orc hunter and a hostile player who wears Aspect of the
         * Cheetah (5118, run speed 130%). Two steps, each a triggered Concussive Shot (5116) of the hunter at him with
         * a plain hit armed and Cheetah's daze refused; his run speed rate is read in percent:
         *  1. without the glyph: 1.3 x 0.5 = 65;
         *  2. with Glyph of Concussive Shot (56851) on the hunter: held to normal speed first, 1.0 x 0.5 = 50.
         *
         * `hunterGlyphOfConcussiveShot`: `bare=<percent>,glyph=<percent>`. OK at `bare=65,glyph=50`. A server that
         * gives every Concussive Shot the cap reads `bare=50,glyph=50`.
         */
        class HunterConcussiveShot : public HunterHostilePlayerScenario
        {
        public:
            HunterConcussiveShot()
                : HunterHostilePlayerScenario("hunter-glyph-of-concussive-shot", 2617, "hunterGlyphOfConcussiveShot") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kConcussiveShot }; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(kStepMs, kReadMs), WaitRead(kStepMs, kReadMs) };
            }

            std::vector<SpellPrint> Prints() const override { return ConcussiveShotPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                Player* other = Other();
                if (k >= kSteps || !p || !other)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["speed"] = Percent(*other);
                    reads["holds"] = Holds(other, kConcussiveShot);
                    return;
                }
                if (k == 0)
                {
                    other->CastSpell(other, kAspectCheetah, true);
                }
                else
                {
                    other->Auras().RemoveAurasDueToSpell(kConcussiveShot);
                    PutAura(p, kGlyph);
                    ReadyAgain(*p, kConcussiveShot);
                }
                reads["before"] = Percent(*other);
                DropForcedProcs();
                ForceProcs(*other, kAspectCheetah, false);
                ArmShot(*p, Combat::ForcedOutcome::Hit);
                p->CastSpell(other, kConcussiveShot, true);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!m_otherStaged)
                {
                    return "INVALID(the second player did not stage)";
                }
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                int64 const bare = Kept(st, 0, "speed");
                int64 const glyph = Kept(st, 1, "speed");
                std::string const value = "bare=" + std::to_string(bare) + ",glyph=" + std::to_string(glyph);
                bool const ok = Kept(st, 0, "before") == 130 && Kept(st, 1, "before") == 130 &&
                                Kept(st, 0, "holds") == 1 && Kept(st, 1, "holds") == 1 && bare == 65 && glyph == 50;
                std::string const detail =
                    "from 130%, Concussive Shot halves the speed (65) and only with Glyph of Concussive Shot holds the "
                    "target to normal speed first (50); before the casts " +
                    std::to_string(Kept(st, 0, "before")) + "/" +
                    std::to_string(Kept(st, 1, "before"));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kConcussiveShot = 5116;
            static constexpr uint32 kGlyph = 56851;
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kStepMs = 3000;
            static constexpr uint32 kReadMs = 1500;

            static int64 Percent(Unit const& unit)
            {
                return int64(std::lround(unit.GetSpeedRate(MOVE_RUN) * 100.0f));
            }
        };
    }

    void RegisterHunterConcussiveShotScenarios(Runner& r)
    {
        r.Register(new HunterConcussiveShot());
    }
}
