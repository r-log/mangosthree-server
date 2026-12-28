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
#include "ai/CreatureAI.h"
#include "entities/unit/UnitCombat.h"
#include "data/records/CreatureRecords.h"

#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosTrainingDummy.cpp
 * @brief Creatures that keep their AI: the training dummy's scenario (979), which never leaves the place it stands,
 * and Gamon's (3764), who shouts and charges.
 */

namespace Harness
{
    namespace
    {
        /**
         * S979 `mage-fire-dragons-breath-dummy`: a training dummy holds the effects a player puts on it and never
         * leaves its place. Its template carries an extra flag (0x00080000, CREATURE_FLAG_EXTRA_IMMOBILE, which the
         * world database sets on every training dummy) that roots it for its life, so Dragon's Breath's disorient (31661
         * effect 1, aura 5) lands on it and moves it nowhere, while the same disorient makes a Camel behind it wander.
         * On master nothing reads the flag and the dummy wanders as the Camel does.
         * Staged: a level 85 human mage with Dragon's Breath learned; a Training Dummy (46647) at level 85 kAhead yards
         * in front of him, keeping its EventAI (which turns off its swing and its combat movement), and a Camel at level
         * 85 kBeyond yards further on the same line, both inside the breath's cone (target 104: 30 degrees wide, 12
         * yards); Precision (13843) put on him before the cast, so that it misses neither. Steps:
         *  1. a wait: the template's flag read, the dummy's and the Camel's places kept;
         *  2. Dragon's Breath at the dummy: each one's holder of 31661 read right after the cast acts, and kBreathReadMs
         *     after it (inside the disorient's 5 s, with no damage after the breath's own to break it) each one's
         *     holder, whether it is rooted and how far it stands from its place;
         *  3. a wait at whose act the dummy is sent into evade by call (its AI's EnterEvadeMode, as when its last
         *     attacker leaves): every aura off it, its Home run requested;
         *  4. a wait kEvadeMs later: whether it is still in evade, and whether it holds its addon aura (61574) again,
         *     which only the Home run's arrival puts back; every judgement made.
         * A disoriented unit runs on the harness's seeded random numbers, so its places hold run to run; the scenario
         * judges only whether each one left its place. A root that never lifts must not hold the Home run of an evade:
         * a dummy stuck in evade would take every later hit as EVADE.
         *
         * `dragonsBreath`: `flag=<1 when the dummy's template holds 0x00080000>,dummy=<held at the read>/<rooted>/<hundredths
         * of a yard from its place>,camel=<held>/<rooted>/<hundredths of a yard>,evade=<1 while still evading>/<1 when 61574 is
         * back>`. OK at `flag=1`, the dummy at `1/1/0`, `evade=0/1`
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
            bool TargetKeepsItsAI() const override { return true; }
            float TargetDistance() const override { return kAhead; }
            uint32 CastReadMs() const override { return kBreathReadMs; }

            /// The Camel, behind the dummy on his line of sight.
            std::vector<std::pair<float, float> > ExtraTargets() const override { return { { kBeyond, 0.0f } }; }
            std::pair<uint32, uint32> ExtraTarget(size_t /*camel*/) const override { return std::make_pair(kCamel, TargetLevel()); }

            std::vector<Step> Steps() const override
            {
                return { Wait(kSetupMs), AuraCast(kDragonsBreath, kBreathMs), Wait(kEvadeMs), Wait(kEndMs) };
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
                    // the passives every mage holds: Offensive State and Deep Freeze Immunity State, and what they cast
                    // 79684: 26 fields, fnv 8068d7f8
                    { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79683: 26 fields, fnv 0d0f7f9c
                    { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71761: 26 fields, fnv 6b2bec1a
                    { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71757: 26 fields, fnv 73f2d232
                    { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                        reads["held" + n] = unit && unit->Auras().HasAura(kDragonsBreath) ? 1 : 0;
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
                else if (k == kEvade && !atRead)
                {
                    Creature* dummy = st.targets.empty() ? NULL : Get(st.targets[0]);
                    if (dummy && dummy->AI())
                    {
                        dummy->AI()->EnterEvadeMode();
                    }
                    m_rec.Note("the dummy sent into evade by call: evading " + std::string(dummy && dummy->IsInEvadeMode() ? "yes" : "no") +
                               ", its " + U(kAddonAura) + " " + HolderOf(dummy, kAddonAura));
                }
                else if (k == kEnd && !atRead)
                {
                    Creature* dummy = st.targets.empty() ? NULL : Get(st.targets[0]);
                    reads["evading"] = dummy && dummy->IsInEvadeMode() ? 1 : 0;
                    reads["addon"] = dummy && dummy->Auras().HasAura(kAddonAura) ? 1 : 0;
                    m_rec.Note(U(kEvadeMs) + " ms after the evade: evading " + Shown(reads["evading"]) + ", its " + U(kAddonAura) + " " +
                               HolderOf(dummy, kAddonAura) + "; " + Places(st));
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
                const std::string evade = Shown(Kept(st, kEnd, "evading")) + "/" + Shown(Kept(st, kEnd, "addon"));
                const bool ok = flag == 1 && dummy == "1/1/0" && Kept(st, kBreath, "held1") == 1 &&
                                Kept(st, kBreath, "rooted1") == 0 && Kept(st, kBreath, "moved1") >= kWandered && evade == "0/1";
                const std::string value = "flag=" + Shown(flag) + ",dummy=" + dummy + ",camel=" + camel + ",evade=" + evade;
                const std::string detail =
                    "wanted the dummy's template flag " + U(kImmobileFlag) + " set (the world update), the dummy holding " +
                    U(kDragonsBreath) + " " + U(kBreathReadMs) + " ms after the breath, rooted and 0 hundredths of a yard from " +
                    "its place, the Camel holding it, not rooted and at least " + Shown(kWandered) + " hundredths of a yard away, " +
                    "and the dummy out of evade " + U(kEvadeMs) + " ms after it was sent into it, holding " + U(kAddonAura) + " again";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kDragonsBreath = 31661;
            static constexpr uint32 kPrecision = 13843;
            static constexpr uint32 kTrainingDummy = 46647;
            static constexpr uint32 kImmobileFlag = 0x00080000;   ///< CREATURE_FLAG_EXTRA_IMMOBILE by value: master has no name for it
            static constexpr float kAhead = 5.0f;
            static constexpr float kBeyond = 3.0f;
            static constexpr uint32 kSetupMs = 900;
            static constexpr uint32 kBreathReadMs = 3000;
            static constexpr uint32 kBreathMs = 3600;
            static constexpr uint32 kAddonAura = 61574;
            static constexpr uint32 kEvadeMs = 1500;
            static constexpr uint32 kEndMs = 600;
            /// A confused unit walks short legs around its place: at the read the Camel stands about a third of a yard
            /// off after three spline moves; a tenth of a yard is above any rounding of a unit that stands still.
            static constexpr int64 kWandered = 10;
            static constexpr int64 kUnread = -2;

            static constexpr uint32 kSetup = 0;
            static constexpr uint32 kBreath = 1;
            static constexpr uint32 kEvade = 2;
            static constexpr uint32 kEnd = 3;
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

        /**
         * S3764 `engine-gamon-combat`: a level 85 mage kAhead yards from Gamon (6466), who keeps his AI, hurts him by
         * one point, and the step waits kFightMs. `combat`: `shout=<1 when his SPELL_GO of Battle Shout (81219) came>,
         * charge=<1 when that of Charge (81574) came>`. OK at `shout=1,charge=1`; a Gamon with no script reads
         * `shout=0,charge=0`.
         */
        class GamonCombat : public StagedCasterScenario
        {
        public:
            GamonCombat() : StagedCasterScenario("engine-gamon-combat", 3764, "combat", CLASS_MAGE) {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return std::vector<std::pair<uint32, uint32> >(); }
            uint32 TargetEntry() const override { return kGamon; }
            bool TargetKeepsItsAI() const override { return true; }
            float TargetDistance() const override { return kAhead; }
            bool TakesDamage() const override { return true; }
            std::vector<Step> Steps() const override { return { Wait(kFightMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // the passives every mage holds: Offensive State and Deep Freeze Immunity State, and what they cast
                    // 79684: 26 fields, fnv 8068d7f8
                    { 79684, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 79683 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 79683: 26 fields, fnv 0d0f7f9c
                    { 79683, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71761: 26 fields, fnv 6b2bec1a
                    { 71761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 71757 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 71757: 26 fields, fnv 73f2d232
                    { 71757, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1468 }, { "eff0.EffectBonusCoefficient", 1073985094 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 273 }, { "eff0.EffectRealPointsPerLevel", 1110704128 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
            }

            void ReadOwn(St& /*st*/, uint32 /*k*/, bool atRead, Player* p, Creature* gamon) override
            {
                if (atRead || !p || !gamon)
                {
                    return;
                }
                gamon->AIM_Initialize();        // a staged target's own AI is taken off it at the spawn
                // he must outlive the elite's swings for the run
                p->SetMaxHealth(kHealth);
                p->SetHealth(kHealth);
                p->Combat().DealDamage(gamon, 1, NULL, DIRECT_DAMAGE, SPELL_SCHOOL_MASK_NORMAL, NULL, false);
            }

            std::string Own(St const& st) const override
            {
                if (st.seen.empty())
                {
                    return "BUG(no step ran)";
                }
                std::vector<uint32> const& cast = st.seen[0].triggered;
                bool const shout = std::find(cast.begin(), cast.end(), kShout) != cast.end();
                bool const charge = std::find(cast.begin(), cast.end(), kCharge) != cast.end();
                std::string const value = std::string("shout=") + (shout ? "1" : "0") + ",charge=" + (charge ? "1" : "0");
                return value + (shout && charge ? "(OK: " : "(BUG: ") + "he fights with Battle Shout and Charge)";
            }

        private:
            static constexpr uint32 kGamon = 6466;
            static constexpr uint32 kShout = 81219;
            static constexpr uint32 kCharge = 81574;
            static constexpr uint32 kHealth = 2000000;
            static constexpr uint32 kFightMs = 2000;
            static constexpr float kAhead = 25.0f;
        };
    }

    void RegisterTrainingDummyScenarios(Runner& r)
    {
        r.Register(new MageFireDragonsBreathDummy());
        r.Register(new GamonCombat());
    }
}
