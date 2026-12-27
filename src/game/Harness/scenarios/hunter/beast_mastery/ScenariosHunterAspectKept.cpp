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


#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterAspectKept.cpp
 * @brief The scenario of the aspect a hunter keeps through Deterrence (2619).
 */

namespace Harness
{
    namespace
    {
        std::vector<SpellPrint> const& AspectKeptPrints()
        {
            static std::vector<SpellPrint> const prints = HunterPrints(
            {
// 13165: 49 fields, fnv 01b55312
{ 13165, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 124 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 9 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 5118: 49 fields, fnv 0400fa4d
{ 5118, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 42 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 15571 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 15571: 26 fields, fnv 06493f9f
{ 15571, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19263: 72 fields, fnv 376ed5b6
{ 19263, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 184 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 287 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 264 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 67801: 72 fields, fnv 20740c78
{ 67801, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 288 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 185 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAmplitude", 1065353216 }, { "eff2.EffectAura", 28 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /**
         * S2619 `hunter-deterrence-keeps-aspect`: a level 85 orc hunter and the Camel. Two steps:
         *  1. he wears Aspect of the Hawk (13165) and casts Deterrence (19263, which brings 67801); both are read;
         *  2. a triggered Aspect of the Cheetah (5118): the aspects he then holds are read.
         *
         * `hunterDeterrenceKeepsAspect`: `hawk=<yes|no>,deterrence=<yes|no>,swap=<aspects>`. OK at
         * `hawk=yes,deterrence=yes,swap=cheetah`. A server that takes 67801 for an aspect reads
         * `hawk=no,deterrence=yes,swap=cheetah`.
         */
        class HunterAspectKept : public HunterProofScenario
        {
        public:
            HunterAspectKept()
                : HunterProofScenario("hunter-deterrence-keeps-aspect", 2619, "hunterDeterrenceKeepsAspect") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kAspectHawk, kAspectCheetah, kDeterrence }; }

            std::vector<Step> Steps() const override { return { Wait(kStepMs), Wait(kStepMs) }; }

            std::vector<SpellPrint> Prints() const override { return AspectKeptPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !p)
                {
                    return;
                }
                Mark(st, k, atRead);
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    if (k == 0)
                    {
                        reads["worn"] = WearAspect(*p, kAspectHawk) ? 1 : 0;
                        ReadyCast(*p, kDeterrence);
                        p->CastSpell(p, kDeterrence, false);
                    }
                    else
                    {
                        ReadyAgain(*p, kAspectCheetah);
                        p->CastSpell(p, kAspectCheetah, true);
                    }
                    return;
                }
                reads["hawk"] = Holds(p, kAspectHawk);
                reads["cheetah"] = Holds(p, kAspectCheetah);
                reads["deterrence"] = Holds(p, kDeterrenceAura);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                bool const hawk = Kept(st, 1, "hawk") == 1;
                bool const cheetah = Kept(st, 1, "cheetah") == 1;
                std::string const swap = cheetah ? (hawk ? "both" : "cheetah") : (hawk ? "hawk" : "none");
                std::string const value = std::string("hawk=") + Word(Kept(st, 0, "hawk") == 1) +
                                          ",deterrence=" + Word(Kept(st, 0, "deterrence") == 1) + ",swap=" + swap;
                bool const ok = Kept(st, 0, "worn") == 1 && value == "hawk=yes,deterrence=yes,swap=cheetah";
                std::string const detail = "Deterrence leaves the aspect on, and another aspect still replaces it";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDeterrence = 19263;
            static constexpr uint32 kDeterrenceAura = 67801;
            static constexpr uint32 kStepMs = 1500;
            static constexpr size_t kSteps = 2;
        };
    }

    void RegisterHunterAspectKeptScenarios(Runner& r)
    {
        r.Register(new HunterAspectKept());
    }
}
