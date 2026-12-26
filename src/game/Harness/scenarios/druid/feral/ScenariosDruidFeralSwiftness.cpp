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

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidFeralSwiftness.cpp
 * @brief Feral Swiftness (2484): Dash and Stampeding Roar take roots and snares off, stuns stay.
 */

namespace Harness
{
    namespace
    {
        std::vector<SpellPrint> const& SwiftnessPrints()
        {
            static std::vector<SpellPrint> const prints = DruidPrints(
            {
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 17002: 49 fields, fnv 3b176d67
{ 17002, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 24866: 49 fields, fnv 9b09bc88
{ 24866, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1850: 26 fields, fnv 017eb7d4
{ 1850, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 70 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 96223: 26 fields, fnv ba87eed9
{ 96223, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77761: 26 fields, fnv 0dacc44d
{ 77761, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 30 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77764: 49 fields, fnv 78075273
{ 77764, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 31 }, { "eff0.EffectBasePoints", 60 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 30 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 13 }, { "eff1.EffectTriggerSpell", 97985 }, { "eff1.ImplicitTarget_0", 22 }, { "eff1.ImplicitTarget_1", 30 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 97985: 49 fields, fnv bb8abbc6
{ 97985, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 45334: 26 fields, fnv 2e31d0d3
{ 45334, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 26 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 7 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1715: 26 fields, fnv 5ca4e43e
{ 1715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 11 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 853: 26 fields, fnv 67da24d9
{ 853, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84840: 26 fields, fnv 2a1aaa36
{ 84840, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 76691: 72 fields, fnv 86c7b8fe
{ 76691, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 31 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 124 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 226 }, { "eff2.EffectAuraPeriod", 2000 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
            });
            return prints;
        }

        /**
         * S2484 `druid-feral-swiftness`: a level 85 night elf druid who knows the second rank of Feral Swiftness
         * (24866) and a mage in his group four yards to his side. Each druid or mage who is to be freed holds a root
         * (45334, a root with no damage), a slow (1715) and a stun (853) that the Camel put on him by call, then:
         *  1. he Dashes in Cat Form (1850);
         *  2. he roars in Bear Form (77761), which reaches him and the mage;
         *  3. he unlearns the second rank, learns the first (17002, a 50% chance), is made to fail the roll, and
         *     Dashes in Cat Form again.
         * After each part Dash and the Roar are taken off, and the run speed marker (96223) goes with them: while one
         * stands, both casts are refused.
         * Each part of the line is `root/slow/stun` left (1 held, 0 gone).
         *
         * OK at `dash=0/0/1,bear=0/0/1,mate=0/0/1,failed=1/1/1`: the client's text of the talent ("your Dash and
         * Stampeding Roar have a chance to remove all movement impairing effects from affected targets"). A tree whose
         * Dash and Roar free nobody reads `dash=1/1/1,bear=1/1/1,mate=1/1/1,failed=1/1/1`.
         */
        class DruidFeralSwiftness : public DruidProofScenario
        {
        public:
            DruidFeralSwiftness()
                : DruidProofScenario("druid-feral-swiftness", 2484, "druidFeralSwiftness") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return DruidTalents({ kRankTwo }); }
            std::vector<SpellPrint> Prints() const override { return SwiftnessPrints(); }
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0 || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                Player* const mate = FriendCaster(CLASS_MAGE);
                if (!mate)
                {
                    return;
                }
                m_staged = p->HasSpell(kRankTwo);

                m_staged = EnterForm(*p, kCat) && m_staged;
                Bind(*p, *camel);
                Dash(*p);
                m_dash = Left(*p);
                Free(*p);

                m_staged = EnterForm(*p, kBear) && m_staged;
                Bind(*p, *camel);
                Bind(*mate, *camel);
                ReadyAgain(*p, kBearRoar);
                p->CastSpell(p, kBearRoar, true);
                m_staged = Holds(p, kBearRoar) == 1 && Holds(mate, kBearRoar) == 1 && m_staged;
                m_bear = Left(*p);
                m_mate = Left(*mate);
                Free(*p);
                Free(*mate);

                p->removeSpell(kRankTwo, false, false);
                p->learnSpell(kRankOne, false);
                m_staged = p->HasSpell(kRankOne) && !p->HasSpell(kRankTwo) && m_staged;
                m_staged = EnterForm(*p, kCat) && m_staged;
                Bind(*p, *camel);
                DropForcedProcs();
                ForceProcs(*p, kRankOne, false);
                Dash(*p);
                m_failed = Left(*p);
                DropForcedProcs();
                Free(*p);

                GroupBreak(*p);
                m_done = true;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1) || !m_done)
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged || !m_bound)
                {
                    return "INVALID(a rank, a form, a root, a slow, a stun, Dash or the Roar did not hold)";
                }
                std::string const value = "dash=" + m_dash + ",bear=" + m_bear + ",mate=" + m_mate + ",failed=" +
                                          m_failed;
                bool const ok = value == "dash=0/0/1,bear=0/0/1,mate=0/0/1,failed=1/1/1";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Dash and Stampeding Roar take roots and snares off at Feral Swiftness's chance, stuns stay)";
            }

        private:
            static constexpr uint32 kRankOne = 17002;
            static constexpr uint32 kRankTwo = 24866;
            static constexpr uint32 kDash = 1850;
            static constexpr uint32 kBearRoar = 77761;
            static constexpr uint32 kRoot = 45334;          ///< Feral Charge Effect: a root alone
            static constexpr uint32 kSlow = 1715;           ///< Hamstring: a snare alone
            static constexpr uint32 kStun = 853;            ///< Hammer of Justice
            static constexpr uint32 kActMs = 1500;

            /// The root, the slow and the stun put on `unit` by call, the Camel their caster.
            void Bind(Unit& unit, Creature& camel)
            {
                for (uint32 spell : { kRoot, kSlow, kStun })
                {
                    PutAura(&unit, spell, &camel);
                    m_bound = Holds(&unit, spell) == 1 && m_bound;
                }
            }

            /// The root, the slow and the stun taken off `unit`, and his Dash and Roar.
            static void Free(Unit& unit)
            {
                for (uint32 spell : { kRoot, kSlow, kStun, kDash, kBearRoar })
                {
                    unit.Auras().RemoveAurasDueToSpell(spell);
                }
            }

            static std::string Left(Unit const& unit)
            {
                return std::to_string(Holds(&unit, kRoot)) + "/" + std::to_string(Holds(&unit, kSlow)) + "/" +
                       std::to_string(Holds(&unit, kStun));
            }

            /// His Dash; the stage fails unless he holds it afterwards.
            void Dash(Player& p)
            {
                ReadyAgain(p, kDash);
                p.CastSpell(&p, kDash, true);
                m_staged = Holds(&p, kDash) == 1 && m_staged;
            }

            std::string m_dash;
            std::string m_bear;
            std::string m_mate;
            std::string m_failed;
            bool m_staged = false;
            bool m_bound = true;
            bool m_done = false;
        };
    }

    void RegisterDruidFeralSwiftnessScenarios(Runner& r)
    {
        r.Register(new DruidFeralSwiftness());
    }
}
