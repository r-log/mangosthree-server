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

#include "Harness/StagedCasterScenario.h"
#include "Harness/scenarios/priest/PriestScenarioHelpers.h"
#include "data/dbc/DBCStores.h"
#include "spells/data/SpellMgr.h"

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosPriestMindSear.cpp
 * @brief The Shadow priest's Mind Sear scenario, order 1246: Mind Sear's tick on the unit it is channelled at.
 */

namespace Harness
{
    using namespace PriestScenarios;

    namespace
    {
        /**
         * S1246 `priest-mind-sear`: Mind Sear "causes an explosion of shadow magic around the target, causing damage
         * every second to all enemies within 10 yards around the target": the target is one of them. Its channel (48045)
         * triggers the explosion (49821) each second, an area spell centred on the channel's target. On master the
         * area fill leaves the target out through a class-mask check, so only the units around it take the damage.
         * Staged: a level 85 human priest with Darkness 1 (talent 9032) as his first talent, which makes Shadow his
         * primary tree and teaches its mastery; Mind Sear learned; a Camel ten yards ahead and a second Camel
         * kSecondCamelAcross yards beside it. Precision is put on him before the cast.
         * Steps:
         *  1. a wait: the Camels' distance and the client's data read (the explosion's effect, its radius);
         *  2. Mind Sear at the first Camel, a 5 s channel whose ticks come about a second apart: the step lasts
         *     kSearMs, which holds them all (a channel is cast at the next update, so nothing is read at its cast);
         *  3. a wait: the explosion's damage logs in the Mind Sear step's windows counted for each Camel, now that the
         *     channel has ended.
         *
         * `mindSear`: `sear=<damage logs of 49821 on the first Camel>/<on the second>,within=<1 when the Camels stand
         * within the explosion's radius of each other>`. OK when both Camels took at least one tick and stood within
         * that radius. On master the first Camel takes none, which is BUG.
         */
        class PriestMindSear : public PriestShadowSpellsScenario
        {
        public:
            PriestMindSear() : PriestShadowSpellsScenario("priest-mind-sear", 1246, "mindSear") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return { { kDarkness, 0 } }; }
            std::vector<uint32> Spells() const override { return { kMindSear }; }

            /// The second Camel beside the first, within Mind Sear's radius of it.
            std::vector<std::pair<float, float> > ExtraTargets() const override
            {
                return { { 0.0f, kSecondCamelAcross } };
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), AuraCast(kMindSear, kSearMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = CommonPrints();
                std::vector<SpellPrint> own = {
                    // 48045: 26 fields, fnv 751f58a2
                    { 48045, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 49821 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 49821: 26 fields, fnv db4a5343
                    { 49821, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 182 }, { "eff0.EffectBonusCoefficient", 1048985364 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 76 }, { "eff0.ImplicitTarget_1", 16 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*target*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead && k == kSetup)
                {
                    reads["radius"] = RadiusOf(kMindSearTick);
                    Unit* first = st.targets.size() >= 1 ? Get(st.targets[0]) : NULL;
                    Unit* second = st.targets.size() >= 2 ? Get(st.targets[1]) : NULL;
                    const float apart = first && second ? first->Where().DistanceTo(second->Where()) : -1.0f;
                    reads["within"] = apart >= 0.0f && apart <= float(reads["radius"]) ? 1 : 0;
                    m_rec.Note(U(uint32(st.targets.size())) + " Camels, the second " + Shown(Yards(first, second)) + " whole yards from " +
                               "the first; the explosion's radius in the client's data " + Shown(reads["radius"]) + " yards");
                }
                else if (atRead && k == kEnd)
                {
                    const uint64 self = p->GetObjectGuid().GetRawValue();
                    std::vector<HitLog> const hits = HitLogsOf(kSear, kMindSearTick, self);
                    int64 onFirst = 0;
                    int64 onSecond = 0;
                    for (size_t i = 0; i < hits.size(); ++i)
                    {
                        onFirst += st.targets.size() >= 1 && hits[i].target == st.targets[0].GetRawValue() ? 1 : 0;
                        onSecond += st.targets.size() >= 2 && hits[i].target == st.targets[1].GetRawValue() ? 1 : 0;
                    }
                    reads["first"] = onFirst;
                    reads["second"] = onSecond;
                    reads["all"] = int64(hits.size());
                    m_rec.Note("Mind Sear's explosion: " + U(uint64(hits.size())) + " damage logs, " + Shown(onFirst) +
                               " on the first Camel and " + Shown(onSecond) + " on the second");
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const int64 first = Kept(st, kEnd, "first");
                const int64 second = Kept(st, kEnd, "second");
                const int64 all = Kept(st, kEnd, "all");
                const int64 within = Kept(st, kSetup, "within");
                const int64 radius = Kept(st, kSetup, "radius");
                const bool ok = st.targets.size() == 2 && first >= 1 && second >= 1 && all == first + second && within == 1 &&
                                radius > 0;
                const std::string value = "sear=" + Shown(first) + "/" + Shown(second) + ",within=" + Shown(within);
                const std::string detail =
                    "wanted both Camels to take at least one tick of " + U(kMindSearTick) + ", the first being the channel's target, " +
                    "and to stand within the explosion's " + Shown(radius) + " yards of each other; " + Shown(all) + " damage logs in all";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kMindSear = 48045;
            static constexpr uint32 kMindSearTick = 49821;
            static constexpr float kSecondCamelAcross = 5.0f;
            static constexpr uint32 kSetupMs = 900;
            static constexpr uint32 kSearMs = 6500;
            static constexpr uint32 kEndMs = 600;

            static constexpr uint32 kSetup = 0;
            static constexpr uint32 kSear = 1;
            static constexpr uint32 kEnd = 2;
            static constexpr size_t kSteps = kEnd + 1;

            /// The radius, in whole yards, of `spell`'s first effect in the client's data; 0 when the store lacks it.
            static int64 RadiusOf(uint32 spell)
            {
                SpellEntry const* info = sSpellStore.LookupEntry(spell);
                SpellEffectEntry const* effect = info ? info->GetSpellEffect(EFFECT_INDEX_0) : NULL;
                SpellRadiusEntry const* radius = effect ? sSpellRadiusStore.LookupEntry(effect->GetRadiusIndex()) : NULL;
                return int64(GetSpellRadius(radius));
            }
        };
    }

    void RegisterPriestMindSearScenarios(Runner& r)
    {
        r.Register(new PriestMindSear());
    }
}
