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

#include <algorithm>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosHunterSniperTraining.cpp
 * @brief The scenario of Sniper Training (2780): when its buff comes, and how it is renewed.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2780 `hunter-sniper-training`: a Survival hunter gets Sniper Training, rank 3, at second 0 and stands. His
         * buff is read once a second, half a second past the talent's tick. From second 12 to 13 his client says he is
         * rooted, from second 23 to 24 that he turns, from second 26.5 to 27.5 that he runs.
         *
         * `first=<second>,again=<gifts>,lowest=<seconds>,turned=<on|off>,after=<second>`: the second the buff is first
         * there; how often it is given anew up to second 21; the least time it has left from then to second 26, in
         * whole seconds; whether at second 26 it has 10 s or more left, so that the turn did not set the count back;
         * and the second it is next given after the run.
         *
         * OK at `first=6,again=3,lowest=10,turned=on,after=33`: the buff comes after 6 s, is given anew every 5 s, and
         * a run sets the count back; a root that did it too would leave `again=2`.
         */
        class HunterSniperTrainingStands : public HunterProofScenario
        {
        public:
            HunterSniperTrainingStands()
                : HunterProofScenario("hunter-sniper-training", 2780, "hunterSniperTraining") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kSurvival); }

            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
// 84729: 26 fields, fnv 437ec8f7
{ 84729, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 9 }, { "eff0.EffectMiscValue_1", 2 }, { "eff0.EffectSpellClassMask.Flags", 4294975488 }, { "eff0.EffectSpellClassMask.Flags2", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76658: 72 fields, fnv 68f3a3ee
{ 76658, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags2", 16384 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 19464: 49 fields, fnv 3d7bf0c6
{ 19464, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 1099511644160 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 16384 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 53304: 49 fields, fnv 6dca8a25
{ 53304, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 23 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 2322168557863134 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 7 }, { "eff1.EffectSpellClassMask.Flags", 36028797018963968 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 64420: 26 fields, fnv 59d61f0b
{ 64420, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 4294967296 }, { "eff0.EffectSpellClassMask.Flags2", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kSecondMs, kReadMs));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || !p)
                {
                    return;
                }
                if (!atRead)
                {
                    if (k == 0)
                    {
                        p->CastSpell(p, kSniperTraining, true);
                        m_talent = p->Auras().HasAura(kSniperTraining);
                    }
                    else if (k == kRootStep || k == kRootStep + 1)
                    {
                        Flag(*p, MOVEFLAG_ROOT, k == kRootStep);
                    }
                    else if (k == kTurnStep || k == kTurnStep + 1)
                    {
                        Flag(*p, MOVEFLAG_TURN_LEFT, k == kTurnStep);
                    }
                    return;
                }

                SpellAuraHolder const* const buff = p->Auras().GetSpellAuraHolder(kBuff);
                int32 const left = buff ? buff->GetAuraDuration() : 0;
                // Time left only falls unless the buff is given.
                if (left > m_left)
                {
                    Given(k);
                }
                m_left = left;
                if (m_first >= 0 && k <= kHeldStep)
                {
                    m_lowest = m_lowest < 0 ? left : std::min(m_lowest, left);
                }
                if (k == kHeldStep)
                {
                    m_turned = left >= kRecentMs ? "on" : "off";
                    Flag(*p, MOVEFLAG_FORWARD, true);
                }
                else if (k == kHeldStep + 1)
                {
                    Flag(*p, MOVEFLAG_FORWARD, false);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (!m_talent)
                {
                    return "INVALID(Sniper Training was not put on him)";
                }
                std::string const value = "first=" + std::to_string(m_first) + ",again=" + std::to_string(m_again) +
                                          ",lowest=" + std::to_string(m_lowest < 0 ? -1 : m_lowest / 1000) +
                                          ",turned=" + m_turned + ",after=" + std::to_string(m_after);
                bool const ok = value == "first=6,again=3,lowest=10,turned=on,after=33";
                return value + (ok ? "(OK: " : "(BUG: ") + "the buff comes after 6 s of standing and is given anew "
                       "every 5 s; a root or a turn does not count as moving, a run sets the count back)";
            }

        private:
            static constexpr uint32 kSniperTraining = 53304;
            static constexpr uint32 kBuff = 64420;
            static constexpr uint32 kSecondMs = 1000;
            static constexpr uint32 kReadMs = 500;          ///< between two ticks of the talent
            static constexpr uint32 kRootStep = 12;
            static constexpr uint32 kTurnStep = 23;
            static constexpr uint32 kAgainUpToStep = 21;
            static constexpr uint32 kHeldStep = 26;         ///< read, then he starts to run
            static constexpr size_t kSteps = 41;
            static constexpr int32 kRecentMs = 10000;

            bool m_talent = false;
            int32 m_first = -1, m_again = 0, m_after = -1;
            int32 m_left = 0, m_lowest = -1;
            std::string m_turned = "-";

            void Given(uint32 k)
            {
                if (m_first < 0)
                {
                    m_first = int32(k);
                }
                else if (k <= kAgainUpToStep)
                {
                    ++m_again;
                }
                if (k > kHeldStep + 1 && m_after < 0)
                {
                    m_after = int32(k);
                }
            }

            /// His client's movement word with `flag` set or cleared.
            static void Flag(Player& p, MovementFlags flag, bool on)
            {
                MovementInfo status = p.ClientStatus();
                uint32 const word = uint32(status.GetMovementFlags());
                status.SetMovementFlags(MovementFlags(on ? word | uint32(flag) : word & ~uint32(flag)));
                p.AcceptClientStatus(status);
            }
        };
    }

    void RegisterHunterSniperTrainingScenarios(Runner& r)
    {
        r.Register(new HunterSniperTrainingStands());
    }
}
