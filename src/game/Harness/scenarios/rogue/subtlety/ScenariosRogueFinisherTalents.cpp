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

#include <cmath>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosRogueFinisherTalents.cpp
 * @brief The rogue's two talents on a finisher that lands: Relentless Strikes (2933) and Serrated Blades (2934).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kEviscerate = 2098;
        constexpr uint32 kEnvenom = 32645;
        constexpr uint32 kRupture = 1943;
        constexpr uint32 kKidneyShot = 408;
        constexpr uint32 kExposeArmor = 8647;
        constexpr uint32 kDeadlyThrow = 26679;
        constexpr uint32 kSliceAndDice = 5171;
        constexpr uint32 kRecuperate = 73651;
        constexpr uint32 kDeadlyPoisonDose = 2818;
        constexpr uint32 kCamelHealth = 50000000;

        /// The finishers of 2933's first eight steps.
        constexpr uint32 kFinishers[] = { kEviscerate, kEnvenom, kRupture, kKidneyShot, kExposeArmor, kDeadlyThrow,
                                          kSliceAndDice, kRecuperate };

        /**
         * S2933 `rogue-relentless`: a rogue with Relentless Strikes rank 3, 5 combo points and 60 energy before each
         * cast; each part is the energy 98440 gives, by its energize lines. Eviscerate, Envenom (on his own Deadly
         * Poison), Rupture, Kidney Shot, Expose Armor, Deadly Throw from 15 yards, Slice and Dice, Recuperate, then a
         * dodged Eviscerate and last an Eviscerate that kills the Camel.
         */
        class RogueRelentless : public RogueProofScenario
        {
        public:
            RogueRelentless() : RogueProofScenario("rogue-relentless", 2933, "rogueRelentless") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kSubtlety, { kRank3 });
            }

            std::vector<uint32> KitSpells() const override
            {
                return { kEviscerate, kEnvenom, kRupture, kKidneyShot, kExposeArmor, kDeadlyThrow, kSliceAndDice,
                         kRecuperate };
            }

            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps, WaitRead(kEveryMs, kReadMs));
                steps[kKill].killing = true;
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(kSubtlety, {
// 31211: 49 fields, fnv 1ac895a9
{ 31211, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 229 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 134217728 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 58423: 26 fields, fnv 908f5e09
{ 58423, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 109 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectPointsPerResource", 1101004800 }, { "eff0.EffectSpellClassMask.Flags", 576460756602454016 }, { "eff0.EffectTriggerSpell", 14181 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 98440: 26 fields, fnv defd3d7e
{ 98440, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 14181: 26 fields, fnv 2c36b4ea
{ 14181, { { "eff0.present", 1 }, { "eff0.Effect", 77 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2098: 26 fields, fnv 5d7c86de
{ 2098, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectPointsPerResource", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32645: 72 fields, fnv 95374dcf
{ 32645, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 118 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 26 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 18 }, { "eff2.EffectSpellClassMask.Flags", 65536 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1943: 26 fields, fnv 512a350a
{ 1943, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1073741824 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 408: 49 fields, fnv e61c2a97
{ 408, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 8647: 26 fields, fnv 5c2a0581
{ 8647, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 101 }, { "eff0.EffectBasePoints", -12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 26679: 49 fields, fnv a732d7f4
{ 26679, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 58 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 17 }, { "eff0.EffectPointsPerResource", 1121058816 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 33 }, { "eff1.EffectBasePoints", -50 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 11 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5171: 26 fields, fnv 59188506
{ 5171, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 319 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 73651: 72 fields, fnv 393ac22a
{ 73651, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 24 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 2818: 26 fields, fnv e625c1c4
{ 2818, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    for (int64 amount : EnergizesSince(m_rec, m_from, *p, kEnergy))
                    {
                        m_given[k] += amount;
                    }
                    // a finisher that lands spends the points, a dodged one keeps them
                    uint32 const left = p->GetComboPoints();
                    m_landed = m_landed && left == (k == kDodged ? kPoints : 0u);
                    m_landed = m_landed && (k != kKill || !camel->IsAlive());
                    m_rec.Note("step " + U(k) + ": energy given " + std::to_string(m_given[k]) + ", points left " +
                               U(left));
                    DropForced();
                    return;
                }
                DropForced();
                uint32 const spell = k < kDodged ? kFinishers[k] : kEviscerate;
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(k == kKill ? 1 : kCamelHealth);
                PlaceTarget(*p, *camel, spell == kDeadlyThrow ? 15.0f : 3.0f);
                if (spell == kEnvenom)
                {
                    ArmPoison(*p, Combat::ForcedOutcome::Hit);
                    p->CastSpell(camel, kDeadlyPoisonDose, true);
                    DropForced();
                    m_landed = m_landed && Doses(*camel, kDeadlyPoisonDose, p->GetObjectGuid()) > 0;
                }
                ReadyAgain(*p, spell, kEnergyBefore);
                SetCombo(*p, *camel, kPoints);
                ArmStrike(*p, k == kDodged ? Combat::ForcedOutcome::Dodge : Combat::ForcedOutcome::Hit);
                m_from = m_rec.Packets().size();
                Unit& at = spell == kSliceAndDice || spell == kRecuperate ? static_cast<Unit&>(*p) : *camel;
                SpellCastResult const result = Strike(*p, at, spell);
                p->Combat().AttackStop();
                if (result != SPELL_CAST_OK)
                {
                    m_landed = false;
                    m_rec.Note("cast of " + U(spell) + " refused: " + RefusalName(int32(result)));
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_landed)
                {
                    return "INVALID(a finisher was refused or did not end as forced, or a poison did not land)";
                }
                char const* const names[] = { "evis", "envenom", "rupture", "kidney", "expose", "throw", "slice",
                                              "recup", "dodged", "kill" };
                uint32 const order[] = { 0, 1, 2, 3, 4, 5, 6, 7, kKill, kDodged };
                std::string value;
                for (uint32 k : order)
                {
                    value += (value.empty() ? "" : ",") + std::string(names[k]) + "=" + std::to_string(m_given[k]);
                }
                bool const ok = value == "evis=25,envenom=25,rupture=25,kidney=25,expose=25,throw=25,slice=25,"
                                         "recup=25,kill=25,dodged=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "every finisher that lands, a killing one too, gives 25 energy at 100%; a dodged one none)";
            }

        private:
            static constexpr uint32 kRank3 = 58423;
            static constexpr uint32 kEnergy = 98440;
            static constexpr uint32 kPoints = 5;
            static constexpr uint32 kEnergyBefore = 60;
            static constexpr uint32 kEveryMs = 2500;
            static constexpr uint32 kReadMs = 1500;
            static constexpr uint32 kDodged = 8;
            static constexpr uint32 kKill = 9;
            static constexpr uint32 kSteps = 10;

            size_t m_from = 0;
            int64 m_given[kSteps] = {};
            bool m_landed = true;
        };

        /**
         * S2934 `rogue-serrated-blades`: a rogue with Serrated Blades rank 2; the milliseconds left of his Rupture
         * right after an Eviscerate of 5 points 6000 ms into it.
         *
         * `five` and `four`: a Rupture of 5 and of 4 points. `tick`: the tick after the Eviscerate against the one
         * before, his attack power doubled in between. `dodged`: a dodged Eviscerate. `other`: a second rogue's Rupture
         * of 5 points. `none`: no Rupture there.
         */
        class RogueSerratedBlades : public RogueProofScenario
        {
        public:
            RogueSerratedBlades()
                : RogueProofScenario("rogue-serrated-blades", 2934, "rogueSerratedBlades") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kSubtlety, { kRank2 });
            }

            std::vector<uint32> KitSpells() const override { return { kEviscerate, kRupture }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kIntoMs), Wait(kAfterMs),                       // five
                         Wait(kIntoMs), Wait(kAfterMs),                       // four
                         Wait(kTickIntoMs), Wait(kTickAfterMs), Wait(kAfterMs),  // tick
                         Wait(kIntoMs), Wait(kAfterMs),                       // dodged
                         Wait(kIntoMs), Wait(kAfterMs),                       // other
                         Wait(kAfterMs) };                                    // none
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(kSubtlety, {
// 31211: 49 fields, fnv 1ac895a9
{ 31211, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 229 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 1000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 134217728 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 14172: 26 fields, fnv 8b9d8cb2
{ 14172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 1048576 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1943: 26 fields, fnv 512a350a
{ 1943, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.EffectPointsPerResource", 1073741824 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2098: 26 fields, fnv 5d7c86de
{ 2098, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectPointsPerResource", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                switch (k)
                {
                    case 0:
                        Rupture(*p, *camel, 5);
                        break;
                    case 1:
                        m_five = Renew(*p, *camel, Combat::ForcedOutcome::Hit, p->GetObjectGuid());
                        break;
                    case 2:
                        Rupture(*p, *camel, 4);
                        break;
                    case 3:
                        m_four = Renew(*p, *camel, Combat::ForcedOutcome::Hit, p->GetObjectGuid());
                        break;
                    case 4:
                        AttackPower(*p, 10000);
                        m_from = m_rec.Packets().size();
                        Rupture(*p, *camel, 5);
                        break;
                    case 5:
                        m_before = TicksSince(m_rec, m_from, *p, kRupture).size();
                        AttackPower(*p, 20000);
                        Renew(*p, *camel, Combat::ForcedOutcome::Hit, p->GetObjectGuid());
                        ForceNoTickCrit(*p);
                        break;
                    case 6:
                        Tick(*p);
                        break;
                    case 7:
                        Rupture(*p, *camel, 5);
                        break;
                    case 8:
                        m_dodged = Renew(*p, *camel, Combat::ForcedOutcome::Dodge, p->GetObjectGuid());
                        break;
                    case 9:
                        SecondRupture(*camel);
                        break;
                    case 10:
                        m_other = Renew(*p, *camel, Combat::ForcedOutcome::Hit, m_mate);
                        GroupBreak(*p);
                        break;
                    default:
                        camel->Auras().RemoveAurasDueToSpell(kRupture);
                        m_none = Renew(*p, *camel, Combat::ForcedOutcome::Hit, p->GetObjectGuid());
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(an attack power, a second rogue, a Rupture, a tick or a cast did not hold)";
                }
                std::string const value = "five=" + std::to_string(m_five) + ",four=" + std::to_string(m_four) +
                                          ",tick=" + m_tick + ",dodged=" + std::to_string(m_dodged) +
                                          ",other=" + std::to_string(m_other) + ",none=" + std::to_string(m_none);
                bool const ok = value == "five=16000,four=14000,tick=same,dodged=10000,other=10000,none=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "a landed Eviscerate gives the rogue's own Rupture its whole time back and keeps its tick)";
            }

        private:
            static constexpr uint32 kRank2 = 14172;
            static constexpr uint32 kIntoMs = 6000;
            static constexpr uint32 kAfterMs = 1500;
            static constexpr uint32 kTickIntoMs = 5000;     ///< after the ticks at 2 and 4 s
            static constexpr uint32 kTickAfterMs = 3000;    ///< past the tick at 6 s
            static constexpr uint32 kTickRolls = 10;
            static constexpr uint32 kSteps = 12;

            void AttackPower(Player& p, int32 total)
            {
                SetAttackPower(p, total);
                m_staged = m_staged && std::fabs(p.GetTotalAttackPowerValue(BASE_ATTACK) - float(total)) < 0.01f;
            }

            /// No tick of a Rupture of `p` is a critical strike.
            static void ForceNoTickCrit(Player& p)
            {
                for (uint32 n = 0; n < kTickRolls; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
            }

            /// His own Rupture of `points` combo points, the old one taken off first.
            void Rupture(Player& p, Creature& camel, uint8 points)
            {
                camel.Auras().RemoveAurasDueToSpell(kRupture);
                ReadyAgain(p, kRupture);
                SetCombo(p, camel, points);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                m_staged = m_staged && Strike(p, camel, kRupture) == SPELL_CAST_OK &&
                           camel.Auras().GetSpellAuraHolder(kRupture, p.GetObjectGuid()) != NULL;
                p.Combat().AttackStop();
                ForceNoTickCrit(p);
            }

            /// An Eviscerate of 5 points with `hit` forced; then the milliseconds left of `owner`'s Rupture, 0 if none.
            int32 Renew(Player& p, Creature& camel, Combat::ForcedOutcome hit, ObjectGuid owner)
            {
                ReadyAgain(p, kEviscerate);
                SetCombo(p, camel, 5);
                ArmStrike(p, hit);
                m_staged = m_staged && Strike(p, camel, kEviscerate) == SPELL_CAST_OK;
                p.Combat().AttackStop();
                m_staged = m_staged && p.GetComboPoints() == (hit == Combat::ForcedOutcome::Dodge ? 5u : 0u);
                SpellAuraHolder const* holder = camel.Auras().GetSpellAuraHolder(kRupture, owner);
                int32 const left = holder ? holder->GetAuraDuration() : 0;
                m_rec.Note("after the Eviscerate " + std::to_string(left) + " ms of Rupture are left");
                return left;
            }

            void Tick(Player& p)
            {
                std::vector<int64> const ticks = TicksSince(m_rec, m_from, p, kRupture);
                m_rec.Note("Rupture's ticks " + Slashed(ticks) + ", " + std::to_string(m_before) +
                           " before the Eviscerate");
                if (!m_before || ticks.size() <= m_before)
                {
                    m_staged = false;
                    return;
                }
                m_tick = ticks[m_before - 1] == ticks[m_before] ? "same" : "changed";
            }

            /// A second rogue's Rupture of 5 points on the Camel, cast triggered (no range or facing check).
            void SecondRupture(Creature& camel)
            {
                camel.Auras().RemoveAurasDueToSpell(kRupture);
                Player* mate = FriendCaster(CLASS_ROGUE);
                if (!mate)
                {
                    m_staged = false;
                    return;
                }
                m_mate = mate->GetObjectGuid();
                SetCombo(*mate, camel, 5);
                ArmStrike(*mate, Combat::ForcedOutcome::Hit);
                mate->CastSpell(&camel, kRupture, true);
                mate->Combat().AttackStop();
                ForceNoTickCrit(*mate);
                m_staged = m_staged && camel.Auras().GetSpellAuraHolder(kRupture, m_mate) != NULL;
            }

            ObjectGuid m_mate;
            size_t m_from = 0;
            size_t m_before = 0;
            std::string m_tick = "none";
            int32 m_five = -1;
            int32 m_four = -1;
            int32 m_dodged = -1;
            int32 m_other = -1;
            int32 m_none = -1;
            bool m_staged = true;
        };
    }

    void RegisterRogueFinisherTalentsScenarios(Runner& r)
    {
        r.Register(new RogueRelentless());
        r.Register(new RogueSerratedBlades());
    }
}
