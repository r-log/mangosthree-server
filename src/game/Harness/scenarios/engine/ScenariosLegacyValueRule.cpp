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

#include "Harness/scenarios/warrior/WarriorScenarioHelpers.h"
#include "data/dbc/DBCStores.h"

#include <algorithm>
#include <string>
#include <vector>

/**
 * @file ScenariosLegacyValueRule.cpp
 * @brief The scenario of the legacy spell value rule (74): what UnitCombat::CalculateSpellDamage gives a legacy effect,
 * by a cast's random range and by reads of two effects, as the 4.3.4 client reads them (#941).
 */

namespace Harness
{
    using namespace WarriorScenarios;

    namespace
    {
        /// The fingerprints of the three stances and their passives, Defensive State, Victorious State and Victorious (the
        /// warrior's base prints), Spark (32110), Bleeding Wound (74846) and Rallying Cry (97462), as prints.py writes them from the
        /// client data.
        std::vector<SpellPrint> const& LegacyValuePrints()
        {
            static std::vector<SpellPrint> const prints = WarriorPrints(
            {
// 32110: 26 fields, fnv 56b50723
{ 32110, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 3 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 74846: 49 fields, fnv 62693e31
{ 74846, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", -1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 5549 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 901 }, { "eff1.EffectMechanic", 15 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 97462: 26 fields, fnv dca06fae
{ 97462, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 10 }, { "eff0.EffectRadiusIndex_1", 10 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            });
            return prints;
        }

        /**
         * S74 `engine-legacy-value-rule`: a level 85 human warrior in Battle Stance and a Camel three yards ahead of him. One
         * step acts (the other only reads at its end), at 0.3 s, and every judged value is a read of
         * UnitCombat::CalculateSpellDamage, with no cast and no hit roll between:
         *  1. 40 reads of Spark's first effect (32110: a Nature damage effect of base points 2 and die sides 3) by the Camel on
         *     him, each `camel->CalculateSpellDamage(p, spark, EFFECT_INDEX_0, &points)` with
         *     `points = spark->CalculateSimpleValue(EFFECT_INDEX_0)`: the call Spell::CalculateDamage makes for a cast
         *     (spells/pipeline/Spell.h:482), so the reads prove the host's draw in Unit.cpp that a cast takes;
         *  2. the value of Bleeding Wound's first effect (74846: base points -1, die sides 1, no level damage attribute) as a
         *     cast reads it, the effect's own base points passed (a read without base points gave 0 before the rule as well:
         *     the die-1 error was in the cast);
         *  3. the value of Rallying Cry's first effect (97462: base points 20, die sides 0) as a read without base points
         *     gets it, from UnitCombat::CalculateSpellDamage with none passed.
         * The client's rule (Spell_C_GetMinMaxPoints, Spell_C.cpp:4266-4283, 4425-4447) gives a die of 3 on base 2 the range
         * 3 to 5, a die of 1 on base -1 exactly 0 and a die of 0 on base 20 exactly 20; the engine gave 2 to 4, -1 (for a cast
         * of a die-1 effect) and 21 (for a read without base points) until the legacy value rule of #941. Forty draws of a
         * range of three values miss one of them with a chance of 3 x (2/3)^40 at most, about 3e-7.
         *
         * Why no cast is judged: Spark has a cast time of 2000 ms (Spell.dbc row 32110, casting time index 5: base and
         * minimum 2000, range index 11: 15 yards), a triggered spell keeps its cast time unless it has a mana cost or is an
         * overload copy (SpellRules.cpp:151-162, Spell.cpp:650-667), so Spell::Prepare leaves a triggered Spark with m_timer
         * 2000 to run at a later tick (SpellCast.cpp:185, 217-221, "triggered with cast time will execute at next tick or
         * later"). The first run's step 1 held no packet at all, its health unmoved, as that reads. The reads stand for the
         * cast, which takes its points from the same call; a cast later in the run is not staged.
         *
         * `legacyValue`: `spark=min=<the least value>,max=<the greatest>,below=<the reads under 3>,
         * die1=<74846's value>,die0=<97462's value>`. OK at `spark=min=3,max=5,below=0,die1=0,die0=20`. On the master with
         * these files it reads `spark=min=2,max=4,below=<about a third of the reads>,die1=-1,die0=21` (BUG).
         */
        class EngineLegacyValueRule : public WarriorProofScenario
        {
        public:
            EngineLegacyValueRule() : WarriorProofScenario("engine-legacy-value-rule", 74, "legacyValue") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { Wait(kActMs), Wait(kEndMs) };
            }

            std::vector<SpellPrint> Prints() const override { return LegacyValuePrints(); }

            void AfterStage(Player& p) override
            {
                m_stance = EnterStance(p, kBattleStance);
                SetRage(p, 0);
                m_rec.Note(std::string("his Battle Stance: ") + (m_stance ? "entered" : "not entered"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || k != kActStep || !p || !camel)
                {
                    return;
                }
                m_ran = true;

                // draws of a die-3 effect, the call a cast makes: the effect's own base points passed
                if (SpellEntry const* spark = sSpellStore.LookupEntry(kSpark))
                {
                    int32 const points = spark->CalculateSimpleValue(EFFECT_INDEX_0);
                    for (uint32 read = 0; read < kReads; ++read)
                    {
                        int64 const value = int64(camel->Combat().CalculateSpellDamage(p, spark, EFFECT_INDEX_0, &points));
                        m_least = read == 0 ? value : std::min(m_least, value);
                        m_greatest = read == 0 ? value : std::max(m_greatest, value);
                        if (value < kClientLeast)
                        {
                            ++m_below;
                        }
                    }
                }
                // a cast's read of a die-1 effect: the effect's own base points passed, as a cast passes them
                if (SpellEntry const* wound = sSpellStore.LookupEntry(kBleedingWound))
                {
                    int32 const points = wound->CalculateSimpleValue(EFFECT_INDEX_0);
                    m_die1 = int64(camel->Combat().CalculateSpellDamage(p, wound, EFFECT_INDEX_0, &points));
                }
                // a read without base points of a die-0 effect
                if (SpellEntry const* cry = sSpellStore.LookupEntry(kRallyingCry))
                {
                    m_die0 = int64(p->Combat().CalculateSpellDamage(p, cry, EFFECT_INDEX_0));
                }
                m_rec.Note("Spark's " + U(kReads) + " reads gave " + std::to_string(m_least) + " to " +
                           std::to_string(m_greatest) + "; Bleeding Wound's first effect " + std::to_string(m_die1) + "; Rallying Cry's " +
                           std::to_string(m_die0));
            }

            std::string Own(St const& st) const override
            {
                if (!m_stance)
                {
                    return "INVALID(his Battle Stance was not entered; the notes name the stance)";
                }
                if (!AllStepsRan(st, kSteps) || !m_ran)
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                std::string const value = "spark=min=" + std::to_string(m_least) + ",max=" + std::to_string(m_greatest) + ",below=" +
                                          std::to_string(m_below) + ",die1=" + std::to_string(m_die1) + ",die0=" + std::to_string(m_die0);
                bool const ok = m_least == kClientLeast && m_greatest == kClientGreatest && m_below == 0 && m_die1 == 0 && m_die0 == 20;
                std::string const detail =
                    "Spark's (32110, base 2, die 3) value is 3 to 5 as the client's tooltip reads it (base + 1 to base + die), Bleeding Wound's (74846, "
                    "base -1, die 1) first effect is exactly 0 and Rallying Cry's (97462, base 20, die 0) is exactly 20, as the call of a cast "
                    "reads it; before the legacy value rule the range was 2 to 4, the die-1 value -1 and the read without base points 21";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kSpark = 32110;
            static constexpr uint32 kBleedingWound = 74846;
            static constexpr uint32 kRallyingCry = 97462;
            static constexpr uint32 kReads = 40;
            static constexpr int64 kClientLeast = 3;
            static constexpr int64 kClientGreatest = 5;
            static constexpr uint32 kActMs = 300;
            static constexpr uint32 kEndMs = 500;
            static constexpr uint32 kActStep = 0;
            static constexpr size_t kSteps = 2;

            bool m_stance = false;
            bool m_ran = false;
            uint32 m_below = 0;
            int64 m_least = 0;
            int64 m_greatest = 0;
            int64 m_die1 = -1000;
            int64 m_die0 = -1000;
        };
    }

    void RegisterLegacyValueRuleScenarios(Runner& r)
    {
        r.Register(new EngineLegacyValueRule());
    }
}
