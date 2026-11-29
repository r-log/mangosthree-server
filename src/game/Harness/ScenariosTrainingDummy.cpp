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

#include "StagedCasterScenario.h"

#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosTrainingDummy.cpp
 * @brief The training dummy's scenario, order 979: a training dummy never leaves the place it stands.
 */

namespace Harness
{
    namespace
    {
        /**
         * S979 `mage-fire-dragons-breath-dummy`: a training dummy holds the effects a player puts on it and never
         * leaves its place. Its template carries an extra flag (0x00080000, CREATURE_FLAG_EXTRA_IMMOBILE, which the
         * world database sets on every training dummy) that roots it for its life, so Dragon's Breath's disorient (31661
         * effect 1, aura 5) lands on it and moves it nowhere, while the same disorient makes a Camel beside it wander.
         * On master nothing reads the flag and the dummy wanders as the Camel does.
         * Staged: a level 85 human mage with Dragon's Breath learned; a Training Dummy (46647) at level 85 kAhead yards
         * in front of him and a Camel at level 85 kAcross yards to its side, both inside the breath's cone; Precision
         * (13843) put on him before the cast, so that it misses neither. Steps:
         *  1. a wait: the template's flag read, the dummy's and the Camel's places kept;
         *  2. Dragon's Breath at the dummy: each one's holder of 31661 read right after the cast acts, and kBreathReadMs
         *     after it (inside the disorient's 5 s, with no damage after the breath's own to break it) each one's
         *     holder, whether it is rooted and how far it stands from its place;
         *  3. a wait: every judgement made.
         * A disoriented unit runs on the harness's seeded random numbers, so its places hold run to run; the scenario
         * judges only whether each one left its place.
         *
         * `dragonsBreath`: `flag=<1 when the dummy's template holds 0x00080000>,dummy=<held at the read>/<rooted>/<hundredths
         * of a yard from its place>,camel=<held>/<rooted>/<hundredths of a yard>`. OK at `flag=1`, the dummy at `1/1/0`
         * and the Camel holding the disorient, not rooted and at least kWandered hundredths of a yard away; BUG
         * otherwise. On master the dummy reads `1/0/<its walk>`; `flag=0` means the world lacks the update that sets
         * the flag.
         */
        class MageFireDragonsBreathDummy : public StagedCasterScenario
        {
        public:
            MageFireDragonsBreathDummy() : StagedCasterScenario("mage-fire-dragons-breath-dummy", 979, "dragonsBreath", CLASS_MAGE) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return std::vector<std::pair<uint32, uint32> >(); }
            std::vector<uint32> Spells() const override { return { kDragonsBreath }; }
            uint32 CasterAura() const override { return kPrecision; }
            uint32 TargetEntry() const override { return kTrainingDummy; }
            float TargetDistance() const override { return kAhead; }
            uint32 CastReadMs() const override { return kBreathReadMs; }

            /// The Camel, to the dummy's side.
            std::vector<std::pair<float, float> > ExtraTargets() const override { return { { 0.0f, kAcross } }; }
            std::pair<uint32, uint32> ExtraTarget(size_t /*camel*/) const override { return std::make_pair(kCamel, TargetLevel()); }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), AuraCast(kDragonsBreath, kBreathMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 31661: 49 fields, fnv 00498b1e
                    { 31661, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 369 }, { "eff0.EffectBonusCoefficient", 1044750795 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 61 }, { "eff0.EffectRadiusIndex_0", 32 }, { "eff0.EffectRealPointsPerLevel", 1069547520 }, { "eff0.ImplicitTarget_0", 104 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 2 }, { "eff1.EffectRadiusIndex_0", 32 }, { "eff1.ImplicitTarget_0", 104 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    // 61574: 26 fields, fnv ba87eed9
                    { 61574, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 13843: 49 fields, fnv c66a1548
                    { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* /*p*/, Creature* /*target*/) override
            {
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == kSetup && !atRead)
                {
                    m_places.clear();
                    for (size_t i = 0; i < st.targets.size(); ++i)
                    {
                        Creature* unit = Get(st.targets[i]);
                        m_places.push_back(unit ? std::make_pair(unit->Where().X(), unit->Where().Y()) : std::make_pair(0.0f, 0.0f));
                    }
                    Creature* dummy = st.targets.empty() ? NULL : Get(st.targets[0]);
                    reads["flag"] = dummy && (dummy->GetCreatureInfo()->ExtraFlags & kImmobileFlag) ? 1 : 0;
                    m_rec.Note("the dummy's (" + U(kTrainingDummy) + ") template flag " + U(kImmobileFlag) + ": " +
                               Shown(reads["flag"]) + "; " + U(uint32(st.targets.size())) + " targets, " + Places(st));
                }
                else if (k == kBreath)
                {
                    for (size_t i = 0; i < st.targets.size() && i < kTargets; ++i)
                    {
                        Creature* unit = Get(st.targets[i]);
                        std::string const n = U(uint32(i));
                        reads["held" + n] = unit && unit->HasAura(kDragonsBreath) ? 1 : 0;
                        if (atRead)
                        {
                            reads["rooted" + n] = unit && unit->IsRooted() ? 1 : 0;
                            reads["moved" + n] = unit && i < m_places.size() ? Hundredths(unit, m_places[i]) : kUnread;
                        }
                    }
                    m_rec.Note(std::string(atRead ? "at the read" : "right after the cast") + ": the dummy's " + U(kDragonsBreath) + " " +
                               HolderOf(st.targets.empty() ? NULL : Get(st.targets[0]), kDragonsBreath) + ", the Camel's " +
                               HolderOf(st.targets.size() < kTargets ? NULL : Get(st.targets[1]), kDragonsBreath) + "; " + Places(st));
                }
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps || st.targets.size() != kTargets)
                {
                    return "BUG(" + U(uint32(st.steps.size())) + " steps and " + U(uint32(st.targets.size())) + " targets, " +
                           U(uint32(kSteps)) + " and " + U(uint32(kTargets)) + " wanted)";
                }
                const int64 flag = Kept(st, kSetup, "flag");
                const std::string dummy = Triple(st, 0);
                const std::string camel = Triple(st, 1);
                const bool ok = flag == 1 && dummy == "1/1/0" && Kept(st, kBreath, "held1") == 1 &&
                                Kept(st, kBreath, "rooted1") == 0 && Kept(st, kBreath, "moved1") >= kWandered;
                const std::string value = "flag=" + Shown(flag) + ",dummy=" + dummy + ",camel=" + camel;
                const std::string detail =
                    "wanted the dummy's template flag " + U(kImmobileFlag) + " set (the world update), the dummy holding " +
                    U(kDragonsBreath) + " " + U(kBreathReadMs) + " ms after the breath, rooted and 0 hundredths of a yard from " +
                    "its place, and the Camel holding it, not rooted and at least " + Shown(kWandered) + " hundredths of a yard away";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDragonsBreath = 31661;
            static constexpr uint32 kPrecision = 13843;
            static constexpr uint32 kTrainingDummy = 46647;
            static constexpr uint32 kImmobileFlag = 0x00080000;   ///< CREATURE_FLAG_EXTRA_IMMOBILE by value: master has no name for it
            static constexpr float kAhead = 5.0f;
            static constexpr float kAcross = 3.0f;
            static constexpr uint32 kSetupMs = 900;
            static constexpr uint32 kBreathReadMs = 3000;
            static constexpr uint32 kBreathMs = 3600;
            static constexpr uint32 kEndMs = 600;
            static constexpr int64 kWandered = 50;
            static constexpr int64 kUnread = -2;

            static constexpr uint32 kSetup = 0;
            static constexpr uint32 kBreath = 1;
            static constexpr uint32 kEnd = 2;
            static constexpr size_t kSteps = kEnd + 1;
            static constexpr size_t kTargets = 2;

            /// Where the dummy and the Camel stood at the setup, in the order of St::targets.
            std::vector<std::pair<float, float> > m_places;

            /// What ReadOwn kept of step k under `name`; kUnread when the step was not read.
            static int64 Kept(St const& st, uint32 k, std::string const& name)
            {
                if (k >= st.seen.size())
                {
                    return kUnread;
                }
                std::map<std::string, int64>::const_iterator i = st.seen[k].reads.find(name);
                return i == st.seen[k].reads.end() ? kUnread : i->second;
            }

            /// `value` as the record shows it: `unread` for kUnread.
            static std::string Shown(int64 value)
            {
                return value == kUnread ? std::string("unread") : std::to_string(value);
            }

            /// Target i's `held/rooted/moved` at the breath's read.
            static std::string Triple(St const& st, uint32 i)
            {
                std::string const n = U(i);
                return Shown(Kept(st, kBreath, "held" + n)) + "/" + Shown(Kept(st, kBreath, "rooted" + n)) + "/" +
                       Shown(Kept(st, kBreath, "moved" + n));
            }

            /// The hundredths of a yard, rounded, from `unit` to `place` on the ground plane.
            static int64 Hundredths(Unit* unit, std::pair<float, float> const& place)
            {
                const float dx = unit->Where().X() - place.first;
                const float dy = unit->Where().Y() - place.second;
                return int64(std::sqrt(dx * dx + dy * dy) * 100.0f + 0.5f);
            }

            /// Each target's hundredths of a yard from its kept place, comma-separated.
            std::string Places(St const& st) const
            {
                std::string out = "hundredths of a yard from each place:";
                for (size_t i = 0; i < st.targets.size(); ++i)
                {
                    Creature* unit = Get(st.targets[i]);
                    out += std::string(i ? "," : " ") +
                           (unit && i < m_places.size() ? std::to_string(Hundredths(unit, m_places[i])) : std::string("none"));
                }
                return out;
            }
        };
    }

    void RegisterTrainingDummyScenarios(Runner& r)
    {
        r.Register(new MageFireDragonsBreathDummy());
    }
}
