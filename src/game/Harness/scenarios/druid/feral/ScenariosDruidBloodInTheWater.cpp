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

#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidBloodInTheWater.cpp
 * @brief Blood in the Water (2474).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2474 `druid-blood-in-the-water`: a level 85 Feral druid in Cat Form with Blood in the Water (80319) and
         * Glyph of Bloodletting (54815). He rips the Camel at 5 combo points and 10000 attack power and strikes one
         * Shred. 6 s later, at 20000 attack power, a Ferocious Bite lands on the Camel at 26% health; 3 s later one at
         * 25%, and a Shred. 6 s later he holds tier 13's two pieces (105725) and bites at 60%.
         *
         * `at26`, `at25`, `set60`: the seconds his Rip has left after that bite; `max60`: its whole duration after the
         * last; `shred`: the seconds the Shred adds; `tick`: the first tick after the 25% bite; `gap`: the milliseconds
         * from the tick before that bite to the tick after it.
         *
         * OK at `at26=12,at25=17,shred=+2,tick=1892,gap=2000,set60=17,max60=17` (`at25`, `set60` and `max60` are the
         * 16 s and what was left to the due tick, 16 to 18): the Rip gets its whole time again, without what the glyph
         * had added, and keeps its strength and its running tick.
         * BUG `at26=12,at25=9,shred=+2,tick=1892,gap=2000,set60=5,max60=20`.
         */
        class DruidBloodInTheWater : public DruidProofScenario
        {
        public:
            DruidBloodInTheWater()
                : DruidProofScenario("druid-blood-in-the-water", 2474, "druidBloodInTheWater") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kFeral, { kBloodInTheWater });
            }

            std::vector<uint32> KitSpells() const override { return { kCat, kRip, kShred, kBite }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(6000), Wait(3000), WaitRead(6000, 2500), Wait(1500) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 80319: 49 fields, fnv fe91ace2
{ 80319, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.EffectTriggerSpell", 80863 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 33554432 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 80863: 26 fields, fnv c8898861
{ 80863, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 105725: 49 fields, fnv bc4cbd9a
{ 105725, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 2097168 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 54815: 49 fields, fnv 99a1926e
{ 54815, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 4672924418048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectBonusCoefficient", 1065353216 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1079: 72 fields, fnv b2ae7100
{ 1079, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1082130432 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 2 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 5221: 72 fields, fnv 199fab74
{ 5221, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 425 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1079542546 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 22568: 49 fields, fnv dab2c7d0
{ 22568, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1060320051 }, { "eff0.EffectDieSides", 17 }, { "eff0.EffectPointsPerResource", 1108344832 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84840: 26 fields, fnv 2a1aaa36
{ 84840, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    if (k == 2)
                    {
                        std::vector<int64> const ticks = TicksSince(m_rec, m_from, *p, kRip);
                        m_tick = ticks.empty() ? -1 : ticks.front();
                    }
                    return;
                }
                if (k == 0)
                {
                    PutAura(p, kGlyph, p);
                    camel->SetMaxHealth(kCamelHealth);
                    camel->SetHealth(kCamelHealth);
                    NoArmor(*camel);
                    m_staged = EnterForm(*p, kCat) && StageAttackPower(*p, 10000) && p->Auras().HasAura(kGlyph) &&
                               p->Auras().HasAura(kBloodInTheWater);
                    Strike(*p, *camel, kRip);
                    Strike(*p, *camel, kShred);
                }
                else if (k == 1)
                {
                    m_staged = StageAttackPower(*p, 20000) && m_staged;
                    m_at26 = Bite(*p, *camel, 26);
                }
                else if (k == 2)
                {
                    int32 const due = Due(*p, *camel);
                    m_at25 = Bite(*p, *camel, 25);
                    int32 const dueAfter = Due(*p, *camel);
                    m_gap = due < 0 || dueAfter < 0 ? -1 : kPeriodMs - due + dueAfter;
                    m_from = m_rec.Packets().size();
                    int64 const before = Left(*p, *camel);
                    Strike(*p, *camel, kShred);
                    m_shred = Left(*p, *camel) - before;
                }
                else
                {
                    PutAura(p, kSet, p);
                    m_staged = p->Auras().HasAura(kSet) && m_staged;
                    m_at60 = Bite(*p, *camel, 60);
                    SpellAuraHolder const* rip = RipOf(*p, *camel);
                    m_max60 = rip ? int64((rip->GetAuraMaxDuration() + 500) / int32(IN_MILLISECONDS)) : -1;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 4))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged || !m_landed)
                {
                    return "INVALID(Cat Form, the talent, the glyph, the set, the attack power or a cast did not hold)";
                }
                std::string const value = "at26=" + std::to_string(m_at26) + ",at25=" + std::to_string(m_at25) +
                                          ",shred=+" + std::to_string(m_shred) + ",tick=" + std::to_string(m_tick) +
                                          ",gap=" + std::to_string(m_gap) + ",set60=" + std::to_string(m_at60) +
                                          ",max60=" + std::to_string(m_max60);
                bool const ok = m_at26 == 12 && m_at25 >= 16 && m_at25 <= 18 && m_shred == 2 && m_tick == 1892 &&
                                m_gap == kPeriodMs && m_at60 >= 16 && m_at60 <= 18 && m_max60 == m_at60;
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a bite at 25% health, 60% with the set, renews his Rip's time and keeps its strength)";
            }

        private:
            static constexpr uint32 kRip = 1079;
            static constexpr uint32 kShred = 5221;
            static constexpr uint32 kBite = 22568;
            static constexpr uint32 kBloodInTheWater = 80319;
            static constexpr uint32 kGlyph = 54815;
            static constexpr uint32 kSet = 105725;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr int32 kPeriodMs = 2000;
            static constexpr uint32 kTickRolls = 16;

            /// His Rip on the Camel; NULL when there is none.
            static SpellAuraHolder* RipOf(Player const& p, Creature& camel)
            {
                return camel.Auras().GetSpellAuraHolder(kRip, p.GetObjectGuid());
            }

            /// The seconds his Rip has left, rounded; -1 when there is none.
            static int64 Left(Player const& p, Creature& camel)
            {
                SpellAuraHolder const* rip = RipOf(p, camel);
                return rip ? int64((rip->GetAuraDuration() + 500) / int32(IN_MILLISECONDS)) : -1;
            }

            /// The milliseconds to his Rip's next tick; -1 when there is none.
            static int32 Due(Player const& p, Creature& camel)
            {
                SpellAuraHolder* rip = RipOf(p, camel);
                Aura const* aura = rip ? rip->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                return aura ? aura->GetPeriodicTimer() : -1;
            }

            /// One cast of `spell` (Rip at 5 combo points, a Shred at the Camel's back), a plain hit armed, then no
            /// crit for the ticks that follow (one roll a tick is armed). A Rip or Shred that does not hold fails the
            /// scenario.
            void Strike(Player& p, Creature& camel, uint32 spell)
            {
                ReadyCast(p, spell);
                if (spell != kShred)
                {
                    SetCombo(p, camel, 5);
                }
                p.setRegenTimer(REGEN_TIME_FULL);
                p.SetInFront(&camel);
                camel.Place().Face(p.Where().BearingTo(camel.Where()));
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, false);
                DropForced();
                p.Combat().AttackStop();
                for (uint32 n = 0; n < kTickRolls; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                bool const landed = spell == kRip ? RipOf(p, camel) != NULL : HitsSince(m_rec, from, spell) == 1;
                m_landed = m_landed && landed;
            }

            /// A Ferocious Bite at 5 combo points on the Camel at `percent` of its health; the seconds his Rip has
            /// left after it.
            int64 Bite(Player& p, Creature& camel, uint32 percent)
            {
                camel.SetHealth(kCamelHealth / 100 * percent);
                Strike(p, camel, kBite);
                return Left(p, camel);
            }

            size_t m_from = 0;
            int64 m_at26 = -1;
            int64 m_at25 = -1;
            int64 m_shred = -1;
            int64 m_tick = -1;
            int64 m_at60 = -1;
            int64 m_max60 = -1;
            int32 m_gap = -1;
            bool m_staged = false;
            bool m_landed = true;
        };
    }

    void RegisterDruidBloodInTheWaterScenarios(Runner& r)
    {
        r.Register(new DruidBloodInTheWater());
    }
}
