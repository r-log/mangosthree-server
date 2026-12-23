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

#include "Harness/scenarios/shaman/ShamanScenarioHelpers.h"
#include "data/world/ObjectMgr.h"
#include "spells/pipeline/Spell.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanSeasonedWinds.cpp
 * @brief Seasoned Winds (1714): a Wind Shear that interrupts a cast gives the shaman resistance to that cast's school.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Wind Shear (57994), Seasoned Winds rank 2 (16544) and rank 1 (16086), the five resistance
        /// spells (Fire 97618, Frost 97619, Nature 97620, Arcane 97621, Shadow 97622), Lizard Bolt (5401), Fireball (19391)
        /// and Precision (13843), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& SeasonedWindsPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 57994: 49 fields, fnv 00d55057
                { 57994, { { "eff0.present", 1 }, { "eff0.Effect", 68 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 125 }, { "eff1.EffectBasePoints", -5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 16544: 26 fields, fnv c3c26a95
                { 16544, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", -9223372036854775807 - 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 16086: 26 fields, fnv c3c26a95
                { 16086, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", -9223372036854775807 - 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 97618: 26 fields, fnv 69cba939
                { 97618, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.EffectSpellClassMask.Flags", -9223372036854775807 - 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 97619: 26 fields, fnv a49def68
                { 97619, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 16 }, { "eff0.EffectSpellClassMask.Flags", -9223372036854775807 - 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 97620: 26 fields, fnv 28988fdd
                { 97620, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", -9223372036854775807 - 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 97621: 26 fields, fnv 475a5765
                { 97621, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 64 }, { "eff0.EffectSpellClassMask.Flags", -9223372036854775807 - 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 97622: 26 fields, fnv 406cd46e
                { 97622, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 22 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 32 }, { "eff0.EffectSpellClassMask.Flags", -9223372036854775807 - 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 5401: 26 fields, fnv c00b735e
                { 5401, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 7 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectRealPointsPerLevel", 1068708659 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 19391: 26 fields, fnv 7fb67961
                { 19391, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectAmplitude", 1065353216 }, { "eff0.EffectBasePoints", 32 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 6 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                // 13843: 49 fields, fnv c66a1548
                { 13843, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1714 `shaman-seasoned-winds`: the Enhancement stage (a level 85 dwarf shaman at 3000 spell power, Focused Strikes
         * learnt, the stage's holders printed) who knows Wind Shear (57994), with Precision (13843) put on him before each cast
         * so that the interrupt cannot miss, Seasoned Winds rank 2 (16544) put on him by call, and three Camels in a line
         * across his front. What the Camels cast, by call, at him: Lizard Bolt (5401: Nature, 2 s, silence-preventable, data
         * range 30 yards) and Fireball (19391: Fire, 2 s, silence-preventable, range 40 yards), each of one school bit and
         * with no mana cost. Steps (Wind Shear's cooldown taken off him by call before each; the five resistance holders taken
         * off him at each shear's read):
         *  1. Camel A starts Lizard Bolt, kLeadMs before the next step;
         *  2. Wind Shear at A, while it casts: read at its read for the Nature resistance (97620);
         *  3. Camel B starts Fireball;
         *  4. Wind Shear at B: the Fire resistance (97618);
         *  5. rank 2 taken off him and rank 1 (16086) put on him by call, Camel C starts Lizard Bolt;
         *  6. Wind Shear at C: the Nature resistance at rank 1;
         *  7. Wind Shear at A, which casts nothing (its Nature school is free again): no holder.
         * Right after each shear acts the scenario keeps whether its Camel casts the spell and whether the Camel's school is
         * locked.
         *
         * `seasonedWinds`: `seasonedWinds=nature=<the amount of 97620 at the first shear's read>,fire=<97618's at the second>,
         * r1=<97620's at the third>,idle=<how many of the five he holds at the last>`, an absent holder reading 0; each shear
         * must have stopped its cast (the Camel casts nothing after it, its school locked, no miss) and left no other
         * resistance than its own school's. OK at `nature=195,fire=195,r1=97,idle=0`: the tooltip's formula at level 85 (L + 5 (L - 70)
         * + 7 (L - 80), 195; rank 1 the floor of half of it, 97), one resistance for the interrupted school and none for an
         * interrupt that stopped nothing. The master gives nothing: BUG at `nature=0,fire=0,r1=0,idle=0`.
         */
        class ShamanSeasonedWinds : public EnhancementProofScenario
        {
        public:
            ShamanSeasonedWinds() : EnhancementProofScenario("shaman-seasoned-winds", 1714, "seasonedWinds") {}

        protected:
            std::vector<uint32> Spells() const override { return { kStormstrike, kPrimalStrike, kWindShear }; }
            uint32 CasterAura() const override { return kPrecisionAura; }
            bool TakesDamage() const override { return true; }
            uint32 TargetCount() const override { return 3; }
            uint32 CastEveryMs() const override { return kEveryMs; }
            uint32 CastReadMs() const override { return kReadMs; }

            std::vector<Step> Steps() const override
            {
                return { Lead(kCamelA), Shear(kCamelA), Lead(kCamelB), Shear(kCamelB), Lead(kCamelC), Shear(kCamelC), Shear(kCamelA) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = EnhancementPrintsFor({});
                prints.insert(prints.end(), SeasonedWindsPrints().begin(), SeasonedWindsPrints().end());
                return prints;
            }

            /// Rank 2 put on him by call.
            void AfterStage(Player& p) override
            {
                EnhancementProofScenario::AfterStage(p);
                PutAura(&p, kSeasonedWindsRankTwo, &p);
                m_rec.Note("Seasoned Winds rank 2 put on him by call: " + std::string(Holds(&p, kSeasonedWindsRankTwo) ? "held" : "not held"));
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                bool const shear = IsShear(k);
                if (atRead)
                {
                    reads["read"] = 1;
                    if (shear)
                    {
                        int64 held = 0;
                        for (uint32 spell : kResistances)
                        {
                            int64 const amount = AmountOf(p, spell, EFFECT_INDEX_0);
                            reads[U(spell)] = amount == -9999 ? 0 : amount;
                            held += Holds(p, spell);
                        }
                        reads["held"] = held;
                        m_rec.Note("his resistance holders at the read: Fire " + std::to_string(reads[U(kFireResistance)]) + ", Frost " +
                                   std::to_string(reads["97619"]) + ", Nature " + std::to_string(reads[U(kNatureResistance)]) + ", Arcane " +
                                   std::to_string(reads["97621"]) + ", Shadow " + std::to_string(reads["97622"]));
                        for (uint32 spell : kResistances)
                        {
                            p->Auras().RemoveAurasDueToSpell(spell);
                        }
                    }
                    return;
                }
                reads["ran"] = 1;
                if (k == kRankStep)
                {
                    p->Auras().RemoveAurasDueToSpell(kSeasonedWindsRankTwo);
                    PutAura(p, kSeasonedWindsRankOne, p);
                    reads["rank1"] = Holds(p, kSeasonedWindsRankOne);
                    m_rec.Note(std::string("rank 2 taken off him, rank 1 put on him by call: ") + (reads["rank1"] ? "held" : "not held"));
                }
                uint32 const spell = CamelSpell(k);
                if (!shear && spell)
                {
                    camel->CastSpell(p, spell, false);
                    m_rec.Note("the Camel casts " + U(spell) + " at him");
                }
                SpellSchoolMask const school = SchoolOf(k);
                Spell const* cast = camel->Casting().GetCurrentSpell(CURRENT_GENERIC_SPELL);
                reads["casting"] = spell && cast && cast->m_spellInfo->ID == spell ? 1 : 0;
                reads["locked"] = school != SPELL_SCHOOL_MASK_NONE && camel->IsSpellSchoolLocked(school) ? 1 : 0;
                m_rec.Note("right after the step acts: the Camel " + std::string(reads["casting"] ? "casts " + U(spell) : std::string("casts nothing")) +
                           ", its school " + (reads["locked"] ? "locked" : "free"));
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run, or " + U(st.steps.size()) + " steps came of " + U(uint32(kSteps)) + ")";
                }
                bool staged = Kept(st, kRankStep, "rank1") == 1;
                for (uint32 lead : { kLeadA, kLeadB, kLeadC })
                {
                    staged = staged && Kept(st, lead, "casting") == 1;
                }
                // each interrupting shear stopped its Camel's cast, locked its school, and did not miss
                bool stopped = true;
                for (uint32 shear : { kShearA, kShearB, kShearC })
                {
                    stopped = stopped && !st.seen[shear].missed && Kept(st, shear, "casting") == 0 && Kept(st, shear, "locked") == 1;
                }
                bool const idleLanded = !st.seen[kIdle].missed && st.seen[kIdle].goSeen;
                int64 const nature = Kept(st, kShearA, U(kNatureResistance).c_str());
                int64 const fire = Kept(st, kShearB, U(kFireResistance).c_str());
                int64 const rankOne = Kept(st, kShearC, U(kNatureResistance).c_str());
                int64 const idle = Kept(st, kIdle, "held");
                // only the interrupted school's resistance, and one holder, at each interrupting shear
                bool const alone = Kept(st, kShearA, "held") == (nature != 0 ? 1 : 0) && Kept(st, kShearB, "held") == (fire != 0 ? 1 : 0) &&
                                   Kept(st, kShearC, "held") == (rankOne != 0 ? 1 : 0);
                bool const ok = staged && stopped && idleLanded && alone && nature == kRankTwoAmount && fire == kRankTwoAmount &&
                                rankOne == kRankOneAmount && idle == 0;
                std::string const value = "seasonedWinds=nature=" + std::to_string(nature) + ",fire=" + std::to_string(fire) + ",r1=" +
                                          std::to_string(rankOne) + ",idle=" + std::to_string(idle);
                std::string const detail =
                    "a Wind Shear (" + U(kWindShear) + ") that interrupts a Nature or a Fire cast gives him the resistance spell of that school (" +
                    U(kNatureResistance) + ", " + U(kFireResistance) + ") for 10 s at the tooltip's amount of Seasoned Winds (" + U(kSeasonedWindsRankTwo) +
                    ": 195 at level 85, rank 1 " + U(kSeasonedWindsRankOne) + ": 97), and none that stops nothing; the master gives nothing" +
                    (staged && stopped && idleLanded ? std::string() : std::string("; the staging did not hold (a Camel's cast, a miss, or a lock)"));
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kWindShear = 57994;
            static constexpr uint32 kLizardBolt = 5401;                ///< Nature, 2 s
            static constexpr uint32 kFireball = 19391;                 ///< Fire, 2 s
            static constexpr uint32 kSeasonedWindsRankOne = 16086;
            static constexpr uint32 kSeasonedWindsRankTwo = 16544;
            static constexpr uint32 kFireResistance = 97618;
            static constexpr uint32 kNatureResistance = 97620;
            static constexpr uint32 kResistances[5] = { 97618, 97619, 97620, 97621, 97622 };
            static constexpr int64 kRankTwoAmount = 195;
            static constexpr int64 kRankOneAmount = 97;
            static constexpr uint32 kEveryMs = 2400;
            static constexpr uint32 kReadMs = 2200;
            static constexpr uint32 kLeadMs = 600;
            static constexpr uint32 kCamelA = 0;
            static constexpr uint32 kCamelB = 1;
            static constexpr uint32 kCamelC = 2;
            static constexpr uint32 kLeadA = 0;
            static constexpr uint32 kShearA = 1;
            static constexpr uint32 kLeadB = 2;
            static constexpr uint32 kShearB = 3;
            static constexpr uint32 kLeadC = 4;
            static constexpr uint32 kShearC = 5;
            static constexpr uint32 kIdle = 6;
            static constexpr uint32 kRankStep = kLeadC;
            static constexpr size_t kSteps = 7;

            static bool IsShear(uint32 k)
            {
                return k == kShearA || k == kShearB || k == kShearC || k == kIdle;
            }

            /// The spell the Camel of step k casts, or has cast at it before the step: 0 for the idle shear.
            static uint32 CamelSpell(uint32 k)
            {
                return k <= kShearA || k == kLeadC || k == kShearC ? kLizardBolt : k == kLeadB || k == kShearB ? kFireball : 0;
            }

            /// The school of the spell step k's Camel casts; none for the idle shear.
            static SpellSchoolMask SchoolOf(uint32 k)
            {
                uint32 const spell = CamelSpell(k);
                return spell == kLizardBolt ? SPELL_SCHOOL_MASK_NATURE : spell == kFireball ? SPELL_SCHOOL_MASK_FIRE : SPELL_SCHOOL_MASK_NONE;
            }

            /// `step` aimed at the Camel of index `camel`.
            static Step Aimed(Step step, uint32 camel)
            {
                step.target = camel;
                return step;
            }

            /// A wait at the Camel of index `camel`, whose cast the scenario starts right after it acts.
            static Step Lead(uint32 camel)
            {
                return Aimed(Wait(kLeadMs), camel);
            }

            /// His Wind Shear at the Camel of index `camel`, its cooldown taken off him by call first.
            static Step Shear(uint32 camel)
            {
                Step step = Aimed(AuraCast(kWindShear, 0), camel);
                step.clearCooldown = true;
                return step;
            }
        };
    }

    void RegisterShamanSeasonedWindsScenarios(Runner& r)
    {
        r.Register(new ShamanSeasonedWinds());
    }
}
