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
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterReadiness.cpp
 * @brief Readiness (2751): the cooldowns it ends and those it leaves.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2751 `hunter-readiness`: a Marksmanship hunter with Readiness (23989) casts Rapid Fire and Deterrence, holds
         * a cooldown of Bestial Wrath (19574) set by hand, and casts Readiness. Each value is `ready` when he holds no
         * cooldown of the spell afterwards, else `kept`.
         *
         * OK at `rapid=ready,deterrence=ready,readiness=kept,wrath=kept`; BUG where Readiness ends Bestial Wrath's:
         * `rapid=ready,deterrence=ready,readiness=kept,wrath=ready`.
         */
        class HunterReadiness : public HunterProofScenario
        {
        public:
            HunterReadiness() : HunterProofScenario("hunter-readiness", 2751, "hunterReadiness") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kMarksmanship, { kReadiness });
            }

            std::vector<uint32> KitSpells() const override { return { kRapidFire, kDeterrence }; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kStepMs, kReadMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
// 23989: 26 fields, fnv dfc5dbec
{ 23989, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 3045: 26 fields, fnv c9d22e32
{ 3045, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 140 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19263: 72 fields, fnv 376ed5b6
{ 19263, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 184 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 287 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 264 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 67801: 72 fields, fnv 20740c78
{ 67801, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 288 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 185 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAmplitude", 1065353216 }, { "eff2.EffectAura", 28 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 114406: 26 fields, fnv 5f7c107c
{ 114406, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 19574: 72 fields, fnv 10e66984
{ 19574, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 61 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 5 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 79 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 5 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 12 }, { "eff2.ImplicitTarget_0", 5 }, { "eff2.EffectIndex", 2 } } },
// 34948: 26 fields, fnv 34fadcc8
{ 34948, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2048 }, { "eff0.EffectTriggerSpell", 35098 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 35098: 26 fields, fnv 1c0e8ee6
{ 35098, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4295098368 }, { "eff0.EffectSpellClassMask.Flags2", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87326: 26 fields, fnv dd16271c
{ 87326, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.EffectSpellClassMask.Flags2", 33554432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76659: 49 fields, fnv 571b9cb8
{ 76659, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1074161254 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 210 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 76663: 72 fields, fnv e0230b8a
{ 76663, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 19506: 49 fields, fnv e160f255
{ 19506, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 167 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.EffectRadiusIndex_1", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 166 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.EffectRadiusIndex_1", 12 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || k >= kSteps || !p)
                {
                    return;
                }
                if (k == 0)
                {
                    if (atRead)
                    {
                        st.seen[k].reads["started"] =
                            p->HasSpellCooldown(kRapidFire) && p->HasSpellCooldown(kDeterrence) ? 1 : 0;
                        return;
                    }
                    ReadyAgain(*p, kRapidFire);
                    p->CastSpell(p, kRapidFire, false);
                    ReadyAgain(*p, kDeterrence);
                    p->CastSpell(p, kDeterrence, false);
                    return;
                }
                if (atRead)
                {
                    uint32 const spells[] = { kRapidFire, kDeterrence, kReadiness, kBestialWrath };
                    char const* const names[] = { "rapid", "deterrence", "readiness", "wrath" };
                    for (uint32 n = 0; n < 4; ++n)
                    {
                        st.seen[k].reads[names[n]] = p->HasSpellCooldown(spells[n]) ? 1 : 0;
                    }
                    return;
                }
                ReadyAgain(*p, kReadiness);
                p->Casting().GetSpellCooldownMgr().AddSpellCooldown(kBestialWrath, 0, WorldClock::NowUnixMs() + 120 * 1000);
                p->CastSpell(p, kReadiness, false);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (Kept(st, 0, "started") != 1)
                {
                    return "INVALID(Rapid Fire or Deterrence started no cooldown)";
                }
                std::string value;
                for (char const* name : { "rapid", "deterrence", "readiness", "wrath" })
                {
                    value += (value.empty() ? "" : ",") + std::string(name) + "=" +
                             (Kept(st, 1, name) == 0 ? "ready" : "kept");
                }
                bool const ok = value == "rapid=ready,deterrence=ready,readiness=kept,wrath=kept";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Readiness ends the hunter's cooldowns, but its own and Bestial Wrath's)";
            }

        private:
            static constexpr uint32 kReadiness = 23989;
            static constexpr uint32 kRapidFire = 3045;
            static constexpr uint32 kDeterrence = 19263;
            static constexpr uint32 kBestialWrath = 19574;
            static constexpr uint32 kSteps = 2;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kReadMs = 1800;
        };
    }

    void RegisterHunterReadinessScenarios(Runner& r)
    {
        r.Register(new HunterReadiness());
    }
}
