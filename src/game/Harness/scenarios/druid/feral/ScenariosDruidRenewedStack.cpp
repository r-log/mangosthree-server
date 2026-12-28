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

#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidRenewedStack.cpp
 * @brief A stack renewed at its limit takes the caster's power of that moment: Lacerate (2517) and Lifebloom (2518).
 */

namespace Harness
{
    namespace
    {
        // --- 2517 --------------------------------------------------------------------------------------------------

        /**
         * S2517 `druid-lacerate-renewed`: a level 85 druid of the Feral tree in Bear Form casts Lacerate on a Camel
         * three times with attack power 10000, then a fourth time with 20000. Every cast is triggered, hits and does
         * not crit. The running tick timer is set to 1234 ms before the fourth cast.
         *
         * `third=<amount of effect 0 after the third cast>,fourth=<after the fourth>,stacks=<stacks then>,tick=<kept
         * when the time to the next tick is what it was before the fourth cast, else moved>`. OK at
         * `third=317,fourth=428,stacks=3,tick=kept` (each amount within 1): 3 x 69 + 3 x .00369 of the attack power,
         * the share cut to a whole number once for all the stacks (110 of 110.7, 221 of 221.4).
         * At the base (BUG) `third=317,fourth=317,stacks=3,tick=kept`.
         */
        class DruidLacerateRenewed : public DruidProofScenario
        {
        public:
            DruidLacerateRenewed() : DruidProofScenario("druid-lacerate-renewed", 2517, "druidRenewedStack") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kFeral); }

            std::vector<uint32> KitSpells() const override { return { kBear, kLacerate }; }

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
                for (uint32 n = 0; n < kStacks; ++n)
                {
                    Lacerate(*p, *camel);
                }
                Aura* dot = Dot(*p, *camel);
                if (!dot)
                {
                    return;
                }
                m_third = dot->GetModifier()->m_amount;
                m_staged = StageAttackPower(*p, 2 * kPower) && m_staged;
                dot->CarryTickTimer(kTimer);
                Lacerate(*p, *camel);
                dot = Dot(*p, *camel);
                if (!dot)
                {
                    return;
                }
                m_fourth = dot->GetModifier()->m_amount;
                m_stacks = dot->GetHolder()->GetStackAmount();
                m_kept = dot->GetPeriodicTimer() == kTimer;
                p->Combat().AttackStop();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged || m_third <= 0 || m_fourth <= 0)
                {
                    return "INVALID(Bear Form, the attack power or Lacerate did not hold)";
                }
                std::string const value = "third=" + std::to_string(m_third) + ",fourth=" + std::to_string(m_fourth) +
                                          ",stacks=" + std::to_string(m_stacks) + ",tick=" +
                                          (m_kept ? "kept" : "moved");
                bool const ok = std::abs(m_third - kThird) <= 1 && std::abs(m_fourth - kFourth) <= 1 &&
                                m_stacks == kStacks && m_kept;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Lacerate applied again at its limit ticks with the attack power he has now)";
            }

        private:
            static constexpr uint32 kLacerate = 33745;
            static constexpr uint32 kStacks = 3;
            static constexpr int32 kPower = 10000;
            static constexpr int32 kThird = 317;
            static constexpr int32 kFourth = 428;
            static constexpr uint32 kTimer = 1234;          ///< no whole period, so a restarted tick shows
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kActMs = 1500;

            void Lacerate(Player& p, Creature& camel)
            {
                ReadyCast(p, kLacerate);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, kLacerate, true);
                DropForced();
            }

            static Aura* Dot(Player& p, Creature& camel)
            {
                SpellAuraHolder* holder = camel.Auras().GetSpellAuraHolder(kLacerate, p.GetObjectGuid());
                return holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
            }

            int32 m_third = 0;
            int32 m_fourth = 0;
            uint32 m_stacks = 0;
            bool m_kept = false;
            bool m_staged = false;
        };

        // --- 2518 --------------------------------------------------------------------------------------------------

        /**
         * S2518 `druid-lifebloom-renewed`: a level 85 druid with no talents puts three stacks of Lifebloom on a
         * friend, gets 10000 more spell power and casts it a fourth time.
         *
         * `tick=<a>,bloom=<b>`: what the amounts of effect 0 and effect 1 gained for each stack, in thousandths of the
         * rise of his healing power. OK at `tick=23,bloom=284` (each within 1), the effects' coefficients .0234 and
         * .284. At the base (BUG) `tick=0,bloom=0`.
         */
        class DruidLifebloomRenewed : public DruidProofScenario
        {
        public:
            DruidLifebloomRenewed() : DruidProofScenario("druid-lifebloom-renewed", 2518, "druidRenewedStack") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 33763: 49 fields, fnv 5004a2a1
{ 33763, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1049716851 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33778: 26 fields, fnv 9f4b84ba
{ 33778, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || atRead || !p)
                {
                    return;
                }
                Player* mate = FriendCaster(CLASS_PRIEST);
                if (!mate)
                {
                    return;
                }
                for (uint32 n = 0; n < kStacks; ++n)
                {
                    p->CastSpell(mate, kLifebloom, true);
                }
                m_staged = Stacks(*p, *mate) == kStacks;
                int32 const tick = AmountOf(*mate, kLifebloom, EFFECT_INDEX_0, p->GetObjectGuid());
                int32 const bloom = AmountOf(*mate, kLifebloom, EFFECT_INDEX_1, p->GetObjectGuid());
                int32 const before = p->Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE);
                m_staged = StageSpellPower(*p, p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE) +
                                               kRaise) && m_staged;
                int64 const rise = p->Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE) - before;
                p->CastSpell(mate, kLifebloom, true);
                m_staged = m_staged && Stacks(*p, *mate) == kStacks && tick > 0 && bloom > 0 && rise > 0;
                if (m_staged)
                {
                    m_tick = PerStack(AmountOf(*mate, kLifebloom, EFFECT_INDEX_0, p->GetObjectGuid()) - tick, rise);
                    m_bloom = PerStack(AmountOf(*mate, kLifebloom, EFFECT_INDEX_1, p->GetObjectGuid()) - bloom, rise);
                }
                GroupBreak(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(the friend, the three stacks or the raised spell power did not hold)";
                }
                std::string const value = "tick=" + std::to_string(m_tick) + ",bloom=" + std::to_string(m_bloom);
                bool const ok = std::abs(m_tick - kTick) <= 1 && std::abs(m_bloom - kBloomShare) <= 1;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "Lifebloom renewed at three stacks ticks and blooms with the spell power he has now)";
            }

        private:
            static constexpr uint32 kLifebloom = 33763;
            static constexpr uint32 kStacks = 3;
            static constexpr int32 kRaise = 10000;
            static constexpr long long kTick = 23;
            static constexpr long long kBloomShare = 284;
            static constexpr uint32 kActMs = 1500;

            static uint32 Stacks(Player& p, Unit& mate)
            {
                SpellAuraHolder const* holder = mate.Auras().GetSpellAuraHolder(kLifebloom, p.GetObjectGuid());
                return holder ? holder->GetStackAmount() : 0;
            }

            /// `gain` for each of the stacks, in thousandths of `rise`, rounded.
            static long long PerStack(int64 gain, int64 rise)
            {
                return (long long)((gain * 1000 + rise * kStacks / 2) / (rise * kStacks));
            }

            long long m_tick = 0;
            long long m_bloom = 0;
            bool m_staged = false;
        };
    }

    void RegisterDruidRenewedStackScenarios(Runner& r)
    {
        r.Register(new DruidLacerateRenewed());
        r.Register(new DruidLifebloomRenewed());
    }
}
