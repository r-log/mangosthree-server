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
#include "entities/creature/Creature.h"

#include <cmath>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidNordrassil.cpp
 * @brief The Nordrassil bonuses (2460): the Regrowth buffs on leaving a form and the stronger Starfire.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2460 `druid-nordrassil`: a level 85 night elf druid with Feral Regrowth Bonus (37315) leaves Bear Form,
         * with Moonkin Regrowth Bonus (37324) leaves Moonkin Form, and casts Starfire (2912) at a Camel 200 times in
         * each of three states: under his Moonfire (8921) without Starfire Bonus (37327), under it with the bonus, and
         * with the bonus and no damage over time. Every Starfire lands, none crits.
         *
         * `bear=<buff>,moonkin=<buff>,starfire=<percent>,plain=<percent>`, the percents the averages of the last two
         * states in percent of the first, printed as 110 and 100 when within 2 of them. OK at
         * `bear=37316,moonkin=37325,starfire=110,plain=100`, before and after the rule's move from the engine.
         */
        class DruidNordrassil : public DruidProofScenario
        {
        public:
            DruidNordrassil() : DruidProofScenario("druid-nordrassil", 2460, "druidNordrassil") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 37315: 26 fields, fnv 51e4b469
{ 37315, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 37316: 26 fields, fnv 6b88646d
{ 37316, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -2000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 37324: 26 fields, fnv 62073344
{ 37324, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 37325: 26 fields, fnv bb4517ee
{ 37325, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", -450 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 37327: 26 fields, fnv 8ddee398
{ 37327, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 112 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5481 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2912: 49 fields, fnv 509d745a
{ 2912, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067290984 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 8921: 49 fields, fnv 1aa220b6
{ 8921, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1043878380 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 93402: 49 fields, fnv 1aa220b6
{ 93402, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1043878380 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 24858: 49 fields, fnv 3dcc313a
{ 24858, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 31 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 24905: 72 fields, fnv 16ff8bb9
{ 24905, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 87 }, { "eff0.EffectBasePoints", -15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.EffectMiscValue_1", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 79 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 72 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 24907: 26 fields, fnv f53b5ad7
{ 24907, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 65 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                bool staged = true;
                std::string const bear = Left(*p, kFeralBonus, kBear, kFeralBuff, staged);
                std::string const moonkin = Left(*p, kMoonkinBonus, kMoonkin, kMoonkinBuff, staged);

                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                p->Combat().m_modSpellHitChance += 100.0f;
                p->CastSpell(camel, kMoonfire, true);
                staged = staged && camel->Auras().HasAura(kMoonfire);
                double const plainAverage = Average(*p, *camel, staged);
                p->CastSpell(p, kStarfireBonus, true);
                staged = staged && Holds(p, kStarfireBonus);
                double const dotted = Average(*p, *camel, staged);
                camel->Auras().RemoveAurasDueToSpell(kMoonfire);
                double const bare = Average(*p, *camel, staged);
                p->Auras().RemoveAurasDueToSpell(kStarfireBonus);

                st.seen[k].reads["staged"] = staged ? 1 : 0;
                m_value = "bear=" + bear + ",moonkin=" + moonkin + ",starfire=" + Percent(dotted, plainAverage, 110) +
                          ",plain=" + Percent(bare, plainAverage, 100);
                m_rec.Note("Starfire averages: under Moonfire " + std::to_string(int64(plainAverage)) + ", with the "
                           "bonus " + std::to_string(int64(dotted)) + ", with the bonus and no damage over time " +
                           std::to_string(int64(bare)));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "staged") != 1)
                {
                    return "BUG(staging: the step did not run, or a form, a bonus, Moonfire or a Starfire did not "
                           "land)";
                }
                bool const ok = m_value == "bear=37316,moonkin=37325,starfire=110,plain=100";
                return m_value + (ok ? "(OK: " : "(BUG: ") + "leaving a form gives the set's Regrowth buff, and "
                       "Starfire is a tenth stronger on a target under Moonfire, Sunfire or Insect Swarm)";
            }

        private:
            static constexpr uint32 kFeralBonus = 37315;
            static constexpr uint32 kFeralBuff = 37316;
            static constexpr uint32 kMoonkinBonus = 37324;
            static constexpr uint32 kMoonkinBuff = 37325;
            static constexpr uint32 kStarfireBonus = 37327;
            static constexpr uint32 kStarfire = 2912;
            static constexpr uint32 kMoonfire = 8921;
            static constexpr uint32 kCamelHealth = 100000000;
            static constexpr uint32 kCasts = 200;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            std::string m_value;

            /// The buff `buff` he holds after entering `form` with `bonus` and leaving it; `none` without it.
            static std::string Left(Player& p, uint32 bonus, uint32 form, uint32 buff, bool& staged)
            {
                p.CastSpell(&p, bonus, true);
                staged = staged && p.Auras().HasAura(bonus) && EnterForm(p, form) && EnterForm(p, 0);
                std::string const got = p.Auras().HasAura(buff) ? std::to_string(buff) : "none";
                p.Auras().RemoveAurasDueToSpell(bonus);
                p.Auras().RemoveAurasDueToSpell(buff);
                return got;
            }

            /// The average of the damage of kCasts Starfires at `target`, each landing and none critting.
            double Average(Player& p, Unit& target, bool& staged)
            {
                size_t const from = m_rec.Packets().size();
                for (uint32 n = 0; n < kCasts; ++n)
                {
                    DropForced();
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    p.CastSpell(&target, kStarfire, true);
                }
                DropForced();
                std::vector<int64> const hits = DamagesSince(m_rec, from, p, kStarfire);
                double sum = 0.0;
                for (int64 hit : hits)
                {
                    sum += double(hit);
                }
                staged = staged && hits.size() == kCasts;
                return hits.empty() ? 0.0 : sum / double(hits.size());
            }

            /// `value` in percent of `base`; `expected` when within 2 of it.
            static std::string Percent(double value, double base, int32 expected)
            {
                int32 const percent = base > 0.0 ? int32(std::floor(value * 100.0 / base + 0.5)) : 0;
                return std::to_string(std::abs(percent - expected) <= 2 ? expected : percent);
            }
        };
    }

    void RegisterDruidNordrassilScenarios(Runner& r)
    {
        r.Register(new DruidNordrassil());
    }
}
