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

#include <algorithm>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidFerociousBite.cpp
 * @brief Ferocious Bite (2410) and Glyph of Ferocious Bite (2411).
 */

namespace Harness
{
    namespace
    {
        /// What both scenarios share: a druid in Cat Form and one bite at the Camel with a chosen energy and combo
        /// points.
        class DruidBiteScenario : public DruidProofScenario
        {
        public:
            DruidBiteScenario(char const* name, int order, char const* ownCategory)
                : DruidProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kBite = 22568;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kActMs = 1500;

            void AfterStage(Player& p) override
            {
                StagedDruidScenario::AfterStage(p);
                m_cat = EnterForm(p, kCat);
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            /// One bite cast as his own, a plain hit armed: its damage, -1 when it dealt no one damage line. The energy
            /// he holds after it is written to `left`. The regeneration timer is held so that the cast's own power
            /// check adds no energy.
            int64 Bite(Player& p, Creature& camel, uint32 energy, uint8 combo, int64* left = NULL)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                NoArmor(camel);
                ReadyAgain(p, kBite);
                SetEnergy(p, energy);
                SetCombo(p, camel, combo);
                p.setRegenTimer(REGEN_TIME_FULL);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kBite, false);
                DropForced();
                p.Combat().AttackStop();
                if (left)
                {
                    *left = int64(p.GetPower(POWER_ENERGY));
                }
                std::vector<int64> const hits = DamagesSince(m_rec, from, p, kBite);
                return hits.size() == 1 ? hits.front() : -1;
            }

            bool m_cat = false;
        };

        /**
         * S2410 `druid-ferocious-bite`: a level 85 druid in Cat Form with 10000 attack power bites a Camel without
         * armor: with 5 combo points at 25, 35 and 50 energy and with 1 at 25. Each read is the middle of 64 bites'
         * damage rolls.
         *
         * OK at `bite=8707/12190/17414,one=2043,left=0/0/0` (within 2%): 377 plus 576 a combo point (the client's
         * scaled values) and 0.109 of the attack power a point (the text), times 1.4 with 10 extra energy and 2 with
         * 25 (effect 1). BUG at 7% of the attack power a point and the old extra energy formula:
         * `bite=6757/7007/7384,one=1653,left=0/0/0`.
         */
        class DruidFerociousBite : public DruidBiteScenario
        {
        public:
            DruidFerociousBite()
                : DruidBiteScenario("druid-ferocious-bite", 2410, "druidFerociousBite") {}

        protected:
            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 22568: 49 fields, fnv dab2c7d0
{ 22568, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1060320051 }, { "eff0.EffectDieSides", 17 }, { "eff0.EffectPointsPerResource", 1108344832 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0 || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                m_power = StageAttackPower(*p, kAttackPower);
                uint32 const energy[] = { 25, 35, 50, 25 };
                uint8 const combo[] = { 5, 5, 5, 1 };
                for (uint32 i = 0; i < 4; ++i)
                {
                    int64 low = -1;
                    int64 high = -1;
                    for (uint32 n = 0; n < kBites; ++n)
                    {
                        int64 left = -1;
                        int64 const damage = Bite(*p, *camel, energy[i], combo[i], &left);
                        if (damage < 0)
                        {
                            return;
                        }
                        low = low < 0 ? damage : std::min(low, damage);
                        high = std::max(high, damage);
                        m_left[i] = std::max(m_left[i], left);
                    }
                    m_bite[i] = (low + high + 1) / 2;
                    m_rec.Note("bite at " + U(energy[i]) + " energy and " + U(uint32(combo[i])) + " points: " +
                               std::to_string(low) + " to " + std::to_string(high));
                }
                m_done = true;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1) || !m_done)
                {
                    return "BUG(the step did not run, or a bite dealt no damage)";
                }
                if (!m_cat || !m_power)
                {
                    return "INVALID(he is not in Cat Form, or his attack power did not take the staged value)";
                }
                int64 const bite[] = { Snap(m_bite[0], 8707, 6757), Snap(m_bite[1], 12190, 7007),
                                       Snap(m_bite[2], 17414, 7384) };
                int64 const one = Snap(m_bite[3], 2043, 1653);
                std::string const value = "bite=" + Slashed({ bite[0], bite[1], bite[2] }) + ",one=" +
                                          std::to_string(one) + ",left=" + Slashed({ m_left[0], m_left[1], m_left[2] });
                bool const ok = value == "bite=8707/12190/17414,one=2043,left=0/0/0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "0.109 of attack power a point, up to double damage for 25 extra energy)";
            }

        private:
            static constexpr uint32 kBites = 64;
            static constexpr int32 kAttackPower = 10000;

            /// `value` as `expected` or `old` when it is within 2% of one of them, else itself.
            static int64 Snap(int64 value, int64 expected, int64 old)
            {
                for (int64 line : { expected, old })
                {
                    int64 const off = value > line ? value - line : line - value;
                    if (off * 50 <= line)
                    {
                        return line;
                    }
                }
                return value;
            }

            int64 m_bite[4] = { -1, -1, -1, -1 };
            int64 m_left[4] = { -1, -1, -1, -1 };
            bool m_power = false;
            bool m_done = false;
        };

        /**
         * S2411 `druid-glyph-of-ferocious-bite`: a level 85 druid in Cat Form with 100000 maximum health, his health at
         * half, bites with the glyph (67598) at 50 and at 25 energy, then without it.
         *
         * OK at `heal=5000/2000,bare=0`: 1% of maximum health for each 10 energy the bite used, its cost of 25
         * included, whole steps only. BUG `heal=0/0,bare=0`.
         */
        class DruidGlyphOfFerociousBite : public DruidBiteScenario
        {
        public:
            DruidGlyphOfFerociousBite()
                : DruidBiteScenario("druid-glyph-of-ferocious-bite", 2411, "druidGlyphOfFerociousBite") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 22568: 49 fields, fnv dab2c7d0
{ 22568, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 13 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1060320051 }, { "eff0.EffectDieSides", 17 }, { "eff0.EffectPointsPerResource", 1108344832 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 67598: 49 fields, fnv 77ab8375
{ 67598, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags2", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 101024: 26 fields, fnv 06747558
{ 101024, { { "eff0.present", 1 }, { "eff0.Effect", 136 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k != 0 || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                m_health = StageMaxHealth(*p, kHealth) == kHealth;
                PutAura(p, kGlyph, p);
                m_glyph = p->Auras().HasAura(kGlyph);
                m_heal[0] = Healed(*p, *camel, 50);
                m_heal[1] = Healed(*p, *camel, 25);
                p->Auras().RemoveAurasDueToSpell(kGlyph);
                m_heal[2] = Healed(*p, *camel, 50);
                m_done = true;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1) || !m_done)
                {
                    return "BUG(the step did not run)";
                }
                if (!m_cat || !m_health || !m_glyph || m_heal[0] < 0 || m_heal[1] < 0 || m_heal[2] < 0)
                {
                    return "INVALID(Cat Form, the maximum health, the glyph or a bite did not hold)";
                }
                std::string const value = "heal=" + Slashed({ m_heal[0], m_heal[1] }) + ",bare=" +
                                          std::to_string(m_heal[2]);
                bool const ok = value == "heal=5000/2000,bare=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the glyph heals 1% of maximum health for each 10 energy the bite used)";
            }

        private:
            static constexpr uint32 kGlyph = 67598;
            static constexpr uint32 kHealth = 100000;

            /// The health one bite at `energy` and 5 combo points gives him from half health; -1 when it dealt no
            /// damage.
            int64 Healed(Player& p, Creature& camel, uint32 energy)
            {
                p.SetHealth(kHealth / 2);
                int64 const damage = Bite(p, camel, energy, 5);
                return damage < 0 ? -1 : int64(p.GetHealth()) - int64(kHealth / 2);
            }

            int64 m_heal[3] = { -1, -1, -1 };
            bool m_health = false;
            bool m_glyph = false;
            bool m_done = false;
        };
    }

    void RegisterDruidFerociousBiteScenarios(Runner& r)
    {
        r.Register(new DruidFerociousBite());
        r.Register(new DruidGlyphOfFerociousBite());
    }
}
