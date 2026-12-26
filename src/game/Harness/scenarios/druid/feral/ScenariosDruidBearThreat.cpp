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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"
#include "combat/ThreatManager.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidBearThreat.cpp
 * @brief The threat of Lacerate's and Swipe's hit in Bear Form (2519).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2519 `druid-bear-threat`: a level 85 druid of the Feral tree in Bear Form, attack power 10000, casts
         * Lacerate and then Swipe on a Camel without armor. Each cast is triggered, hits and does not crit.
         *
         * `lacerate=<a>,swipe=<b>`: the threat each hit adds on the Camel over the health it takes, in tenths. OK at
         * `lacerate=50,swipe=50`, Bear Form's five times the damage and nothing of the spell's own. At the base (BUG)
         * `lacerate=27,swipe=75`. It depends on the world database's `spell_threat` rows alone.
         */
        class DruidBearThreat : public DruidProofScenario
        {
        public:
            DruidBearThreat() : DruidProofScenario("druid-bear-threat", 2519, "druidBearThreat") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kFeral); }

            std::vector<uint32> KitSpells() const override { return { kBear, kLacerate, kSwipe }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84840: 26 fields, fnv 2a1aaa36
{ 84840, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33745: 49 fields, fnv e0eb6603
{ 33745, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 31 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 31 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 779: 26 fields, fnv ba290a88
{ 779, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                m_staged = EnterForm(*p, kBear) && StageAttackPower(*p, kPower);
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                NoArmor(*camel);
                // Lacerate first: his damage makes the Camel hostile, which Swipe's area asks for
                m_lacerate = ThreatTenths(*p, *camel, kLacerate);
                m_swipe = ThreatTenths(*p, *camel, kSwipe);
                p->Combat().AttackStop();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged || m_lacerate < 0 || m_swipe < 0)
                {
                    return "INVALID(Bear Form or the attack power did not hold, or a cast did no damage)";
                }
                std::string const value = "lacerate=" + std::to_string(m_lacerate) + ",swipe=" +
                                          std::to_string(m_swipe);
                bool const ok = value == "lacerate=50,swipe=50";
                return value + (ok ? "(OK: " : "(BUG: ") + "Lacerate and Swipe have no threat of their own)";
            }

        private:
            static constexpr uint32 kLacerate = 33745;
            static constexpr uint32 kSwipe = 779;
            static constexpr int32 kPower = 10000;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kActMs = 1500;

            /// One cast of `spell` at the Camel: the threat it added over the health it took, in tenths, rounded; -1
            /// when it took none.
            long long ThreatTenths(Player& p, Creature& camel, uint32 spell)
            {
                float const before = camel.Combat().GetThreatManager().getThreat(&p);
                uint32 const health = camel.GetHealth();
                ReadyCast(p, spell);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, spell, true);
                DropForced();
                int64 const lost = int64(health) - int64(camel.GetHealth());
                float const added = camel.Combat().GetThreatManager().getThreat(&p) - before;
                m_rec.Note("spell " + U(spell) + " took " + std::to_string(lost) + ", threat " +
                           std::to_string(int64(added)));
                return lost > 0 ? (long long)(added * 10.0f / float(lost) + 0.5f) : -1;
            }

            long long m_lacerate = -1;
            long long m_swipe = -1;
            bool m_staged = false;
        };
    }

    void RegisterDruidBearThreatScenarios(Runner& r)
    {
        r.Register(new DruidBearThreat());
    }
}
