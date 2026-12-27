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

#include "Harness/scenarios/rogue/RogueScenarioHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosRogueRecuperate.cpp
 * @brief The scenario of Recuperate's heal (2882).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kRecuperate = 73651;
        constexpr uint32 kImprovedOne = 79007;
        constexpr uint32 kImprovedTwo = 79008;

        /**
         * S2882 `rogue-recuperate`: Recuperate with 5 combo points at a maximum health of 100000, the maximum raised to
         * 200000 after its second tick; then under Improved Recuperate rank 1 and rank 2, each at 100000.
         *
         * `ms=<duration>,ticks=<count>:<amount>,ranks=<rank 1>/<rank 2>`, the amounts a tick. BUG on the base:
         * `ms=30000,ticks=10:3,ranks=3/3`. OK: `ms=30000,ticks=10:3000,ranks=3500/4000`.
         */
        class RogueRecuperate : public RogueProofScenario
        {
        public:
            RogueRecuperate() : RogueProofScenario("rogue-recuperate", 2882, "rogueRecuperate") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kRecuperate }; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(kRaiseMs, kReadMs), WaitRead(kRestMs, kReadMs), WaitRead(kCastMs, kReadMs),
                         WaitRead(kCastMs, kReadMs), Wait(kReadMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(0, {
// 73651: 72 fields, fnv 393ac22a
{ 73651, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 24 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 79007: 49 fields, fnv 225011b0
{ 79007, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 500 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 23 }, { "eff1.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 79008: 49 fields, fnv 35da86fd
{ 79008, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 23 }, { "eff1.EffectSpellClassMask.Flags", 576460752303423488 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead))
                {
                    return;
                }
                if (atRead)
                {
                    if (k == 0)
                    {
                        SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kRecuperate);
                        m_ms = holder ? holder->GetAuraMaxDuration() : 0;
                    }
                    return;
                }
                if (k == 0)
                {
                    Cast(*p, *camel);
                }
                else if (k == 1)
                {
                    p->SetMaxHealth(2 * kHealth);
                }
                else if (k == 2)
                {
                    m_plain = TicksSince(m_rec, m_from, *p, kRecuperate);
                    PutAura(p, kImprovedOne);
                    Cast(*p, *camel);
                }
                else if (k == 3)
                {
                    m_one = TicksSince(m_rec, m_from, *p, kRecuperate);
                    p->Auras().RemoveAurasDueToSpell(kImprovedOne);
                    PutAura(p, kImprovedTwo);
                    Cast(*p, *camel);
                }
                else
                {
                    m_two = TicksSince(m_rec, m_from, *p, kRecuperate);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "ms=" + std::to_string(m_ms) + ",ticks=" + std::to_string(m_plain.size()) +
                                          ":" + Amounts(m_plain) + ",ranks=" + Amounts(m_one) + "/" + Amounts(m_two);
                bool const ok = value == "ms=30000,ticks=10:3000,ranks=3500/4000";
                std::string const detail = "a tick heals the percent of the maximum health held at the cast, 3 and "
                                           "3.5 and 4 with Improved Recuperate";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            /// A cast of Recuperate with 5 combo points, his maximum health set, his health at a tenth of it.
            void Cast(Player& p, Creature& camel)
            {
                p.SetMaxHealth(kHealth);
                p.SetHealth(kHealth / 10);
                SetCombo(p, camel, 5);
                ReadyAgain(p, kRecuperate);
                m_from = m_rec.Packets().size();
                SpellCastResult const result = Strike(p, p, kRecuperate);
                m_rec.Note("Recuperate: " + RefusalName(int32(result)));
            }

            /// The one amount every tick carried, else the amounts in order; `none` with no tick.
            static std::string Amounts(std::vector<int64> const& ticks)
            {
                if (ticks.empty())
                {
                    return "none";
                }
                for (int64 amount : ticks)
                {
                    if (amount != ticks.front())
                    {
                        return Slashed(ticks);
                    }
                }
                return std::to_string(ticks.front());
            }

            static constexpr uint32 kHealth = 100000;
            static constexpr uint32 kReadMs = 500;
            static constexpr uint32 kRaiseMs = 6500;        ///< after the second tick
            static constexpr uint32 kRestMs = 25000;        ///< past the tenth tick
            static constexpr uint32 kCastMs = 31500;
            static constexpr size_t kSteps = 5;

            std::vector<int64> m_plain, m_one, m_two;
            size_t m_from = 0;
            int32 m_ms = 0;
        };
    }

    void RegisterRogueRecuperateScenarios(Runner& r)
    {
        r.Register(new RogueRecuperate());
    }
}
