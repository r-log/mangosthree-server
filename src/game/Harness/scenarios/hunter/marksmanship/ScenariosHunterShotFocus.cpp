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

#include <cstdio>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterShotFocus.cpp
 * @brief The focus of Steady Shot and Cobra Shot (2576): the amounts, on a hit, on a miss and with Termination, and
 * that the first comes before the arrow lands.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2576 `hunter-shot-focus`: a Marksmanship hunter with the second rank of Termination (83490) and a Camel 25
         * yards ahead. He casts Steady Shot (hit), Steady Shot (miss), Cobra Shot (hit), then Steady Shot at a Camel
         * on 20% and on 60% of its health. Each value is the focus the energize lines of 77443 or 91954 name for that
         * cast, read from focus 0. `early` is yes when the first energize is seen in an earlier 100 ms step than the
         * first damage line of the shot (40 yards a second, 25 yards).
         *
         * OK at `steady=9,miss=9,cobra=9,low=15,high=9,early=yes`; BUG with no focus from the shots:
         * `steady=0,miss=0,cobra=0,low=0,high=0,early=no`.
         */
        class HunterShotFocus : public HunterProofScenario
        {
        public:
            HunterShotFocus() : HunterProofScenario("hunter-shot-focus", 2576, "hunterShotFocus") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kMarksmanship, { kTermination });
            }

            std::vector<uint32> KitSpells() const override { return { kSteadyShot, kCobraShot }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kFineSteps, WaitRead(kFineMs, kFineReadMs));
                steps.insert(steps.end(), kCasts, WaitRead(kCastMs, kCastReadAtMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
// 56641: 72 fields, fnv 88fc46be
{ 56641, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 62 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRealPointsPerLevel", 1056763281 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 77767: 49 fields, fnv 3e6249e6
{ 77767, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 77 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 77443: 26 fields, fnv af1a61d7
{ 77443, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 91954: 26 fields, fnv af1a61d7
{ 91954, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 83490: 49 fields, fnv 17dec74a
{ 83490, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4096 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || k >= kSteps || !p || !camel)
                {
                    return;
                }
                if (k == 0 && !atRead)
                {
                    m_energizeAt = -1;
                    m_damageAt = -1;
                    Shoot(*p, *camel, kSteadyShot, Combat::ForcedOutcome::Hit, 100);
                    return;
                }
                if (k < kFineSteps)
                {
                    if (!atRead)
                    {
                        return;
                    }
                    if (m_energizeAt < 0 && Focused(kSteadyEnergize) > 0)
                    {
                        m_energizeAt = int32(k);
                    }
                    if (m_damageAt < 0 && HitsSince(m_rec, m_from, kSteadyShot) > 0)
                    {
                        m_damageAt = int32(k);
                    }
                    if (k + 1 == kFineSteps)
                    {
                        Keep(st, 0, kSteadyEnergize, kSteadyShot);
                    }
                    return;
                }
                uint32 const n = k - kFineSteps + 1;
                uint32 const spell = n == 2 ? kCobraShot : kSteadyShot;
                uint32 const energize = n == 2 ? kCobraEnergize : kSteadyEnergize;
                if (atRead)
                {
                    Keep(st, n, energize, spell);
                    return;
                }
                uint32 const pct = n == 3 ? kLowPct : n == 4 ? kHighPct : 100;
                Shoot(*p, *camel, spell, n == 1 ? Combat::ForcedOutcome::Miss : Combat::ForcedOutcome::Hit, pct);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::vector<int64> focus;
                for (uint32 n = 0; n <= kCasts; ++n)
                {
                    uint32 const k = n == 0 ? 0 : kFineSteps + n - 1;
                    int64 const hits = Kept(st, k, "hits");
                    if (hits != (n == 1 ? 0 : 1))
                    {
                        return "INVALID(a shot did not hit or miss as armed)";
                    }
                    focus.push_back(Kept(st, k, "focus"));
                }
                bool const early = m_energizeAt >= 0 && m_damageAt >= 0 && m_energizeAt < m_damageAt;
                std::string const value = "steady=" + std::to_string(focus[0]) + ",miss=" + std::to_string(focus[1]) +
                                          ",cobra=" + std::to_string(focus[2]) + ",low=" + std::to_string(focus[3]) +
                                          ",high=" + std::to_string(focus[4]) + ",early=" + Word(early);
                bool const ok = value == "steady=9,miss=9,cobra=9,low=15,high=9,early=yes";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the focus comes when the cast ends, hit or miss, 15 with Termination at low health)";
            }

        private:
            static constexpr uint32 kTermination = 83490;
            static constexpr uint32 kSteadyShot = 56641;
            static constexpr uint32 kCobraShot = 77767;
            static constexpr uint32 kSteadyEnergize = 77443;
            static constexpr uint32 kCobraEnergize = 91954;
            static constexpr uint32 kWildQuiver = 76659;        ///< forced off, so that no extra arrow flies
            static constexpr uint32 kLowPct = 20;
            static constexpr uint32 kHighPct = 60;
            static constexpr uint32 kFineSteps = 36;            ///< 3.6 s: the cast, at most 2.5 s, and the flight
            static constexpr uint32 kFineMs = 100;
            static constexpr uint32 kFineReadMs = 50;
            static constexpr uint32 kCasts = 4;                 ///< miss, Cobra, low, high
            static constexpr uint32 kCastMs = 4500;
            static constexpr uint32 kCastReadAtMs = 4000;
            static constexpr size_t kSteps = kFineSteps + kCasts;

            /// The cast of `spell` at the Camel on `pct` percent of its health, from focus 0, its hit roll armed.
            void Shoot(Player& p, Creature& camel, uint32 spell, Combat::ForcedOutcome hit, uint32 pct)
            {
                StopAutoShot(p);
                HoldInCombat(p, camel);
                camel.SetHealth(uint32(uint64(camel.GetMaxHealth()) * pct / 100));
                ArmShot(p, hit);
                DropForcedProcs();
                ForceProcs(p, kWildQuiver, false);
                ReadyAgain(p, spell);
                SetFocus(p, 0);
                m_from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, false);
            }

            /// The focus the energize lines of `energize` name since the cast.
            int64 Focused(uint32 energize) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                int64 focus = 0;
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    std::string log;
                    uint32 spell = 0, power = 0, amount = 0;
                    if (packets[i].opcode == SMSG_SPELLENERGIZELOG && !packets[i].payload.empty() &&
                        Trace::DecodeSpellEnergizeLog(&packets[i].payload[0], packets[i].payload.size(),
                                                      m_rec.Roles(), log) &&
                        log.find(" spell=") != std::string::npos &&
                        sscanf(log.c_str() + log.find(" spell="), " spell=%u power=%u amount=%u", &spell, &power,
                               &amount) == 3 &&
                        spell == energize)
                    {
                        focus += amount;
                    }
                }
                return focus;
            }

            /// Keeps the focus and the damage lines of cast `n` at the step that reads it.
            void Keep(St& st, uint32 n, uint32 energize, uint32 spell)
            {
                uint32 const k = n == 0 ? 0 : kFineSteps + n - 1;
                st.seen[k].reads["focus"] = Focused(energize);
                st.seen[k].reads["hits"] = HitsSince(m_rec, m_from, spell);
                m_rec.Note("cast " + std::to_string(n) + ": spell " + std::to_string(spell) + ", focus " +
                           std::to_string(st.seen[k].reads["focus"]) + ", damage lines " +
                           std::to_string(st.seen[k].reads["hits"]));
            }

            size_t m_from = 0;                                  ///< packets before the current cast
            int32 m_energizeAt = -1;                            ///< the first fine step that saw the energize
            int32 m_damageAt = -1;                              ///< the first fine step that saw the damage
        };
    }

    void RegisterHunterShotFocusScenarios(Runner& r)
    {
        r.Register(new HunterShotFocus());
    }
}
