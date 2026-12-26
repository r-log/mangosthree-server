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
#include <vector>

/**
 * @file ScenariosDruidFeralSets.cpp
 * @brief The Feral set bonuses: tier 11's four pieces (2487), tier 12's burn (2488) and its Berserk (2489), and
 * Smokescreen with tier 8's Clearcasting (2490).
 */

namespace Harness
{
    namespace
    {
        /// What the four share: a druid who holds a set's passive spell and strikes a Camel that outlasts him.
        class DruidFeralSetScenario : public DruidProofScenario
        {
        public:
            DruidFeralSetScenario(char const* name, int order, char const* ownCategory)
                : DruidProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kMangleCat = 33876;

            /// The Camel with health for every hit of the scenario and no armor.
            static void Sturdy(Creature& camel)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                NoArmor(camel);
            }

            /// The set's passive spell on him, as wearing the pieces puts it; true when he holds it.
            static bool Wear(Player& p, uint32 set)
            {
                PutAura(&p, set, &p);
                return p.Auras().HasAura(set);
            }

            /// One cast of `spell` at the Camel's back with `hit` armed, his energy and rage full.
            static void CastAt(Player& p, Creature& camel, uint32 spell, Combat::ForcedOutcome hit)
            {
                NoArmor(camel);
                ReadyCast(p, spell);
                p.setRegenTimer(REGEN_TIME_FULL);
                camel.Place().Face(p.Where().BearingTo(camel.Where()));
                p.SetInFront(&camel);
                ArmStrike(p, hit);
                p.CastSpell(&camel, spell, false);
                DropForced();
                p.Combat().AttackStop();
            }

            /// The damage of one strike of `spell` that lands; -1 when it dealt no one damage line.
            int64 Strike(Player& p, Creature& camel, uint32 spell)
            {
                size_t const from = m_rec.Packets().size();
                CastAt(p, camel, spell, Combat::ForcedOutcome::Hit);
                std::vector<int64> const hits = DamagesSince(m_rec, from, p, spell);
                return hits.size() == 1 ? hits.front() : -1;
            }

            /// The stacks of `spell` on `unit`; 0 when he holds none.
            static int64 Stacks(Unit const& unit, uint32 spell)
            {
                SpellAuraHolder const* holder = unit.Auras().GetSpellAuraHolder(spell);
                return holder ? int64(holder->GetStackAmount()) : 0;
            }
        };

        /**
         * S2487 `druid-strength-of-the-panther`: a druid in Cat Form with tier 11's four pieces (90165): a Mangle the
         * Camel dodges, four that land, then Roar of Courage (93435, the same icon) on him, then a Mangle in Bear Form.
         *
         * OK at `dodged=0,stacks=3,beside=yes,bear=0`: each landed Mangle (Cat) gives Strength of the Panther (90166),
         * three times at most, and it stands beside the pet's buff. BUG `dodged=0,stacks=0,beside=no,bear=0`.
         */
        class DruidStrengthOfThePanther : public DruidFeralSetScenario
        {
        public:
            DruidStrengthOfThePanther()
                : DruidFeralSetScenario("druid-strength-of-the-panther", 2487, "druidStrengthOfThePanther") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(1500) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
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
// 33876: 72 fields, fnv 1ec77a41
{ 33876, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 255 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 285 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1080633065 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 33878: 72 fields, fnv 86178738
{ 33878, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 75 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 255 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1073741824 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 90165: 26 fields, fnv dbdfd731
{ 90165, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags2", 128 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90166: 26 fields, fnv 50a7d9a1
{ 90166, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 166 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 93435: 49 fields, fnv b2d9fdf6
{ 93435, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 29 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0 || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                Sturdy(*camel);
                if (!EnterForm(*p, kCat) || !Wear(*p, kSet))
                {
                    return;
                }
                CastAt(*p, *camel, kMangleCat, Combat::ForcedOutcome::Dodge);
                m_dodged = Stacks(*p, kPanther);
                m_landed = true;
                for (uint32 n = 0; n < 4; ++n)
                {
                    m_landed = Strike(*p, *camel, kMangleCat) > 0 && m_landed;
                }
                m_stacks = Stacks(*p, kPanther);
                PutReadyAura(p, kRoar, kRoarMs, camel);
                m_roar = p->Auras().HasAura(kRoar);
                m_beside = m_roar && p->Auras().HasAura(kPanther);
                p->Auras().RemoveAurasDueToSpell(kRoar);
                p->Auras().RemoveAurasDueToSpell(kPanther);
                m_bear = EnterForm(*p, kBear);
                m_landed = Strike(*p, *camel, kMangleBear) > 0 && m_landed;
                m_bearStacks = Stacks(*p, kPanther);
                m_done = true;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1) || !m_done)
                {
                    return "BUG(the step did not run, or Cat Form or the set did not hold)";
                }
                if (!m_landed || !m_bear)
                {
                    return "INVALID(a Mangle or Bear Form did not hold)";
                }
                std::string const value = "dodged=" + std::to_string(m_dodged) + ",stacks=" +
                                          std::to_string(m_stacks) + ",beside=" + Word(m_beside) + ",bear=" +
                                          std::to_string(m_bearStacks);
                bool const ok = value == "dodged=0,stacks=3,beside=yes,bear=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a landed Mangle (Cat) gives Strength of the Panther, three times at most)";
            }

        private:
            static constexpr uint32 kSet = 90165;
            static constexpr uint32 kPanther = 90166;
            static constexpr uint32 kRoar = 93435;
            static constexpr uint32 kMangleBear = 33878;
            static constexpr int32 kRoarMs = 60000;

            int64 m_dodged = -1;
            int64 m_stacks = -1;
            int64 m_bearStacks = -1;
            bool m_landed = false;
            bool m_roar = false;
            bool m_beside = false;
            bool m_bear = false;
            bool m_done = false;
        };

        /**
         * S2488 `druid-fiery-claws`: a druid with tier 12's two pieces (99001) and 20000 attack power on a Camel
         * without armor: a Mangle and all its burn's ticks; a Mangle and, after the first tick, a Shred, and all the
         * ticks; a Maul; a Swipe. Each read is the ticks of 99002 in thousandths of the strikes' damage (100 when they
         * are within 2 damage a tick of a tenth: each tick is a whole number).
         *
         * OK at `one=100,two=100,maul=100,swipe=0`: a tenth of what Mangle, Maul and Shred dealt burns, and what a
         * running burn has left is added to the next. BUG `one=0,two=0,maul=0,swipe=0`.
         */
        class DruidFieryClaws : public DruidFeralSetScenario
        {
        public:
            DruidFieryClaws() : DruidFeralSetScenario("druid-fiery-claws", 2488, "druidFieryClaws") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(5000), Wait(2500), Wait(6000), Wait(5000), Wait(5000), Wait(1000) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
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
// 33876: 72 fields, fnv 1ec77a41
{ 33876, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 255 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 285 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1080633065 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 5221: 72 fields, fnv 199fab74
{ 5221, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 425 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1079542546 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 6807: 49 fields, fnv 97c1bb95
{ 6807, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 18 }, { "eff0.EffectChainAmplitude", 1056964608 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 779: 26 fields, fnv ba290a88
{ 779, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 9 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 14 }, { "eff0.ImplicitTarget_0", 22 }, { "eff0.ImplicitTarget_1", 15 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99001: 26 fields, fnv d4a9f659
{ 99001, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1073741824 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99002: 26 fields, fnv ec5a2be1
{ 99002, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    Sturdy(*camel);
                    m_staged = EnterForm(*p, kCat) && Wear(*p, kSet) && StageAttackPower(*p, kAttackPower);
                    Open(*p, *camel, kMangleCat);
                }
                else if (k == 1)
                {
                    m_one = Share(*p, m_dealt);
                    camel->Auras().RemoveAurasDueToSpell(kBurn);
                    Open(*p, *camel, kMangleCat);
                }
                else if (k == 2)
                {
                    m_early = int64(TicksSince(m_rec, m_from, *p, kBurn).size());
                    int64 const shred = Strike(*p, *camel, kShred);
                    m_hit = shred > 0 && m_hit;
                    m_dealt += shred;
                }
                else if (k == 3)
                {
                    m_two = Share(*p, m_dealt);
                    camel->Auras().RemoveAurasDueToSpell(kBurn);
                    m_staged = EnterForm(*p, kBear) && StageAttackPower(*p, kAttackPower) && m_staged;
                    Open(*p, *camel, kMaul);
                }
                else if (k == 4)
                {
                    m_maul = Share(*p, m_dealt);
                    camel->Auras().RemoveAurasDueToSpell(kBurn);
                    m_from = m_rec.Packets().size();
                    CastAt(*p, *camel, kSwipe, Combat::ForcedOutcome::Hit);
                    std::vector<int64> const hits = DamagesSince(m_rec, m_from, *p, kSwipe);
                    m_dealt = hits.empty() ? -1 : hits.front();
                    m_hit = m_dealt > 0 && m_hit;
                }
                else if (k == 5)
                {
                    m_swipe = Share(*p, m_dealt);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 6))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged || !m_hit)
                {
                    return "INVALID(a form, the set, the attack power or a strike did not hold)";
                }
                std::string const value = "one=" + std::to_string(m_one) + ",two=" + std::to_string(m_two) +
                                          ",maul=" + std::to_string(m_maul) + ",swipe=" + std::to_string(m_swipe);
                bool const ok = value == "one=100,two=100,maul=100,swipe=0" && m_early == 1;
                return value + (ok ? "(OK: " : "(BUG: ") + "ticks before the Shred " + std::to_string(m_early) +
                       "; a tenth of the strike burns and a running burn is added)";
            }

        private:
            static constexpr uint32 kSet = 99001;
            static constexpr uint32 kBurn = 99002;
            static constexpr uint32 kShred = 5221;
            static constexpr uint32 kMaul = 6807;
            static constexpr uint32 kSwipe = 779;
            static constexpr int32 kAttackPower = 20000;

            /// A strike that opens a read: the ticks and the damage counted from here.
            void Open(Player& p, Creature& camel, uint32 spell)
            {
                m_from = m_rec.Packets().size();
                m_dealt = Strike(p, camel, spell);
                m_hit = m_dealt > 0 && m_hit;
            }

            /// The burn's ticks since the read was opened in thousandths of `dealt`, rounded; 100 when they are within
            /// 2 damage a tick of a tenth of it.
            int64 Share(Player const& p, int64 dealt)
            {
                std::vector<int64> const ticks = TicksSince(m_rec, m_from, p, kBurn);
                int64 sum = 0;
                for (int64 tick : ticks)
                {
                    sum += tick;
                }
                m_rec.Note("burned " + std::to_string(sum) + " in " + U(uint32(ticks.size())) + " ticks of " +
                           std::to_string(dealt) + " dealt");
                if (dealt <= 0 || ticks.empty())
                {
                    return 0;
                }
                int64 const off = sum * 10 - dealt;
                int64 const allowed = int64(ticks.size()) * 20;
                return off <= allowed && off >= -allowed ? 100 : (sum * 1000 + dealt / 2) / dealt;
            }

            size_t m_from = 0;
            int64 m_dealt = -1;
            int64 m_early = -1;
            int64 m_one = -1;
            int64 m_two = -1;
            int64 m_maul = -1;
            int64 m_swipe = -1;
            bool m_staged = false;
            bool m_hit = true;
        };

        /**
         * S2489 `druid-berserk-longer`: a druid in Cat Form with tier 12's four pieces (99009) uses Berserk, then Rip,
         * Ferocious Bite, Maim and Savage Roar at five combo points, a Ferocious Bite the Camel dodges, a Mangle and a
         * Ferocious Bite that kills a second, weak creature; then, without Berserk, a Rip. The seconds are what is left
         * of Berserk (50334); `second` says whether 58923 holds the same at every read.
         *
         * OK at `berserk=15,after=23,dodged=23,mangle=23,kill=25,second=same,bare=off`: five points make the 20% a
         * point sure, each finisher adds 2 s, the one that kills too, a dodged one and a Mangle add none. BUG
         * `berserk=15,after=15,dodged=15,mangle=15,kill=15,second=same,bare=off`.
         */
        class DruidBerserkLonger : public DruidFeralSetScenario
        {
        public:
            DruidBerserkLonger() : DruidFeralSetScenario("druid-berserk-longer", 2489, "druidBerserkLonger") {}

        protected:
            /// The one step plans the kill of the weak creature, which is of the Camel's entry.
            std::vector<Step> Steps() const override
            {
                Step act = Wait(1500);
                act.killing = true;
                return { act };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99009: 26 fields, fnv 35d20996
{ 99009, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectPointsPerResource", 1101004800 }, { "eff0.EffectSpellClassMask.Flags", 1152922054371049472 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50334: 49 fields, fnv 1b1c19f1
{ 50334, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 3458769461631488000 }, { "eff0.EffectSpellClassMask.Flags2", 277087264 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 274877906944 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58923: 26 fields, fnv 4dfffbab
{ 58923, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 17 }, { "eff0.EffectSpellClassMask.Flags", 274877906944 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1079: 72 fields, fnv b2ae7100
{ 1079, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1082130432 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 22568: 49 fields, fnv dab2c7d0
{ 22568, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1060320051 }, { "eff0.EffectDieSides", 17 }, { "eff0.EffectPointsPerResource", 1108344832 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 22570: 72 fields, fnv b0b5d25a
{ 22570, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectPointsPerResource", 1118306304 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 12 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 155 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 52610: 49 fields, fnv 2225fcf2
{ 52610, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 62071: 26 fields, fnv 9a670387
{ 62071, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 344 }, { "eff0.EffectBasePoints", 80 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 31 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33876: 72 fields, fnv 1ec77a41
{ 33876, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 99 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 255 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 285 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1080633065 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0 || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                Sturdy(*camel);
                if (!EnterForm(*p, kCat) || !Wear(*p, kSet))
                {
                    return;
                }
                p->CastSpell(p, kBerserk, true);
                m_berserk = Left(*p);
                m_finished = Finish(*p, *camel, kRip);
                m_finished = Finish(*p, *camel, kBite) && m_finished;
                m_finished = Finish(*p, *camel, kMaim) && m_finished;
                m_finished = Finish(*p, *camel, kRoar) && m_finished;
                m_after = Left(*p);
                SetCombo(*p, *camel, 5);
                CastAt(*p, *camel, kBite, Combat::ForcedOutcome::Dodge);
                m_kept = p->GetComboPoints() == 5;
                m_dodged = Left(*p);
                m_finished = Strike(*p, *camel, kMangleCat) > 0 && m_finished;
                m_mangle = Left(*p);
                float const x = camel->Where().X();
                float const y = camel->Where().Y() + 1.5f;
                Creature* prey = SpawnTarget(kCamel, 85, x, y, Ground(x, y, P0.z), PlayerFacing());
                if (!prey)
                {
                    return;
                }
                prey->SetMaxHealth(kPreyHealth);
                prey->SetHealth(kPreyHealth);
                SetCombo(*p, *prey, 5);
                CastAt(*p, *prey, kBite, Combat::ForcedOutcome::Hit);
                m_killed = !prey->IsAlive();
                m_kill = Left(*p);
                p->Auras().RemoveAurasDueToSpell(kBerserk);
                p->Auras().RemoveAurasDueToSpell(kSecond);
                m_finished = Finish(*p, *camel, kRip) && m_finished;
                m_bare = !p->Auras().HasAura(kBerserk) && !p->Auras().HasAura(kSecond);
                m_done = true;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1) || !m_done)
                {
                    return "BUG(the step did not run, or Cat Form or the set did not hold)";
                }
                if (m_berserk < 0 || !m_finished || !m_kept || !m_killed)
                {
                    return "INVALID(Berserk, a finisher, the dodged bite or the kill did not hold)";
                }
                std::string const value = "berserk=" + std::to_string(m_berserk) + ",after=" +
                                          std::to_string(m_after) + ",dodged=" + std::to_string(m_dodged) +
                                          ",mangle=" + std::to_string(m_mangle) + ",kill=" +
                                          std::to_string(m_kill) + ",second=" +
                                          (m_same ? "same" : "other") + ",bare=" + (m_bare ? "off" : "on");
                bool const ok = value == "berserk=15,after=23,dodged=23,mangle=23,kill=25,second=same,bare=off";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a finisher that lands may lengthen Berserk by 2 s, 20% a combo point)";
            }

        private:
            static constexpr uint32 kSet = 99009;
            static constexpr uint32 kBerserk = 50334;
            static constexpr uint32 kSecond = 58923;
            static constexpr uint32 kRip = 1079;
            static constexpr uint32 kBite = 22568;
            static constexpr uint32 kMaim = 22570;
            static constexpr uint32 kRoar = 52610;
            static constexpr uint32 kPreyHealth = 10;

            /// The seconds left of Berserk, -1 when he holds none; notes whether 58923 holds the same.
            int64 Left(Player const& p)
            {
                SpellAuraHolder const* first = p.Auras().GetSpellAuraHolder(kBerserk);
                SpellAuraHolder const* second = p.Auras().GetSpellAuraHolder(kSecond);
                int64 const left = first ? int64(first->GetAuraDuration() / int32(IN_MILLISECONDS)) : -1;
                int64 const other = second ? int64(second->GetAuraDuration() / int32(IN_MILLISECONDS)) : -1;
                m_same = m_same && left == other;
                return left;
            }

            /// `spell` cast with five combo points and a hit armed, Savage Roar on himself; true when the cast took
            /// the points.
            bool Finish(Player& p, Creature& camel, uint32 spell)
            {
                SetCombo(p, camel, 5);
                if (spell == kRoar)
                {
                    ReadyCast(p, spell);
                    p.setRegenTimer(REGEN_TIME_FULL);
                    p.CastSpell(&p, spell, false);
                }
                else
                {
                    CastAt(p, camel, spell, Combat::ForcedOutcome::Hit);
                }
                return p.GetComboPoints() == 0;
            }

            int64 m_berserk = -1;
            int64 m_after = -1;
            int64 m_dodged = -1;
            int64 m_mangle = -1;
            int64 m_kill = -1;
            bool m_same = true;
            bool m_finished = false;
            bool m_kept = false;
            bool m_killed = false;
            bool m_bare = false;
            bool m_done = false;
        };

        /**
         * S2490 `druid-smokescreen-and-omen`: with tier 12's four pieces (99009) a Barkskin runs out and another is
         * taken off by a click; then with tier 8's two pieces (64752) its roll is forced for the ticks of a Rake and of
         * a Pounce's bleed (9007). `out` and `cancel` are the dodge of Smokescreen (99011) after each Barkskin.
         *
         * OK at `out=10,cancel=0,rake=1,pounce=0`: Smokescreen comes when Barkskin runs out, and only Rake, Rip and
         * Lacerate give Clearcasting. BUG `out=0,cancel=0,rake=0,pounce=0` (64752's own class mask fits no bleed).
         */
        class DruidSmokescreenAndOmen : public DruidFeralSetScenario
        {
        public:
            DruidSmokescreenAndOmen()
                : DruidFeralSetScenario("druid-smokescreen-and-omen", 2490, "druidSmokescreenAndOmen") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(2000), Wait(4000), Wait(4000), Wait(1000) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 22812: 72 fields, fnv 21b270e9
{ 22812, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 149 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectMiscValue_1", 15 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 87 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 127 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 42 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 16777829 }, { "eff2.EffectTriggerSpell", 50411 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 50411: 26 fields, fnv 921fc7c0
{ 50411, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 33 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99009: 26 fields, fnv 35d20996
{ 99009, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectPointsPerResource", 1101004800 }, { "eff0.EffectSpellClassMask.Flags", 1152922054371049472 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99011: 26 fields, fnv 43455629
{ 99011, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 49 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 6 }, { "eff0.EffectRadiusIndex_0", 11 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 64752: 26 fields, fnv 4bd9f2f9
{ 64752, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 17179869184 }, { "eff0.EffectSpellClassMask.Flags2", 1 }, { "eff0.EffectTriggerSpell", 16870 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 16870: 26 fields, fnv 0f08cd48
{ 16870, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 4512125146085997 }, { "eff0.EffectSpellClassMask.Flags2", 465830912 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1822: 72 fields, fnv 9b1da763
{ 1822, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 80 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 9007: 26 fields, fnv a751ae9f
{ 9007, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    m_staged = Wear(*p, kSet) && Barkskin(*p);
                    if (SpellAuraHolder* held = p->Auras().GetSpellAuraHolder(kBarkskin))
                    {
                        held->SetAuraDuration(kLastMs);
                    }
                }
                else if (k == 1)
                {
                    m_ran = !p->Auras().HasAura(kBarkskin);
                    m_out = Dodge(*p);
                    p->Auras().RemoveAurasDueToSpell(kSmokescreen);
                    m_staged = Barkskin(*p) && m_staged;
                    p->Auras().RemoveAurasDueToSpellByCancel(kBarkskin);
                    m_cancel = Dodge(*p);

                    Sturdy(*camel);
                    m_staged = EnterForm(*p, kCat) && Wear(*p, kOmen) && m_staged;
                    ForceOmen(*p);
                    m_from = m_rec.Packets().size();
                    CastAt(*p, *camel, kRake, Combat::ForcedOutcome::Hit);
                }
                else if (k == 2)
                {
                    m_rake = Holds(p, kClearcasting);
                    m_rakeTicked = !TicksSince(m_rec, m_from, *p, kRake).empty();
                    camel->Auras().RemoveAurasDueToSpell(kRake);
                    p->Auras().RemoveAurasDueToSpell(kClearcasting);
                    ForceOmen(*p);
                    m_from = m_rec.Packets().size();
                    ArmStrike(*p, Combat::ForcedOutcome::Hit);
                    p->CastSpell(camel, kPounceBleed, true);
                    DropForced();
                    p->Combat().AttackStop();
                }
                else if (k == 3)
                {
                    m_pounce = Holds(p, kClearcasting);
                    m_pounceTicked = !TicksSince(m_rec, m_from, *p, kPounceBleed).empty();
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 4))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged || !m_ran || !m_rakeTicked || !m_pounceTicked)
                {
                    return "INVALID(a set, Barkskin, Cat Form, a bleed's tick or Barkskin's end did not hold)";
                }
                std::string const value = "out=" + std::to_string(m_out) + ",cancel=" + std::to_string(m_cancel) +
                                          ",rake=" + std::to_string(m_rake) + ",pounce=" + std::to_string(m_pounce);
                bool const ok = value == "out=10,cancel=0,rake=1,pounce=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Smokescreen when Barkskin runs out; Clearcasting from Rake, Rip and Lacerate ticks)";
            }

        private:
            static constexpr uint32 kSet = 99009;
            static constexpr uint32 kOmen = 64752;
            static constexpr uint32 kBarkskin = 22812;
            static constexpr uint32 kSmokescreen = 99011;
            static constexpr uint32 kClearcasting = 16870;
            static constexpr uint32 kRake = 1822;
            static constexpr uint32 kPounceBleed = 9007;
            static constexpr int32 kLastMs = 500;

            static bool Barkskin(Player& p)
            {
                ReadyAgain(p, kBarkskin);
                p.CastSpell(&p, kBarkskin, true);
                return p.Auras().HasAura(kBarkskin);
            }

            /// The dodge Smokescreen gives him; 0 when he does not hold it.
            static int64 Dodge(Player const& p)
            {
                return p.Auras().HasAura(kSmokescreen) ? int64(AmountOf(p, kSmokescreen, EFFECT_INDEX_0)) : 0;
            }

            /// The set's next rolls land.
            static void ForceOmen(Player& p)
            {
                DropForcedProcs();
                ForceProcs(p, kOmen, true);
            }

            size_t m_from = 0;
            int64 m_out = -1;
            int64 m_cancel = -1;
            int64 m_rake = -1;
            int64 m_pounce = -1;
            bool m_staged = false;
            bool m_ran = false;
            bool m_rakeTicked = false;
            bool m_pounceTicked = false;
        };
    }

    void RegisterDruidFeralSetsScenarios(Runner& r)
    {
        r.Register(new DruidStrengthOfThePanther());
        r.Register(new DruidFieryClaws());
        r.Register(new DruidBerserkLonger());
        r.Register(new DruidSmokescreenAndOmen());
    }
}
