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

#include "Harness/scenarios/deathknight/pets/DeathKnightGhoulScalingHelpers.h"

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightGhoulScaling.cpp
 * @brief The ghoul's numbers: the permanent pet follows the knight (2283), the guardian keeps what he had at its summon
 * and regains energy (2284).
 */

namespace Harness
{
    namespace
    {
        /// What the two scaling scenarios share: the fingerprints of the passives and the glyph beside the ghoul's.
        class DeathKnightGhoulScalingScenario : public DeathKnightPetScenario
        {
        public:
            DeathKnightGhoulScalingScenario(char const* name, int order, char const* ownCategory)
                : DeathKnightPetScenario(name, order, ownCategory) {}

        protected:
            static constexpr float kStat = 1000.0f;

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = DeathKnightPetScenario::Prints();
                std::vector<SpellPrint> const own =
                {
// 54566: 72 fields, fnv 7318f286
{ 54566, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 29 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 13 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 51996: 72 fields, fnv b46333f1
{ 51996, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 193 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 61697: 72 fields, fnv d6871f75
{ 61697, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 54 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 55 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 77 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 10 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 110474: 49 fields, fnv fa8c4885
{ 110474, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 290 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 123 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 126 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 58686: 26 fields, fnv 62a0d7cd
{ 58686, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 1099511627776 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                };
                prints.insert(prints.end(), own.begin(), own.end());
                return prints;
            }

            static char const* Fits(bool fits) { return fits ? "fits" : "no"; }

            /// A thousand strength and a thousand stamina more on the knight.
            static void Strengthen(Player& p)
            {
                p.HandleStatModifier(UNIT_MOD_STAT_STRENGTH, TOTAL_VALUE, kStat, true);
                p.HandleStatModifier(UNIT_MOD_STAT_STAMINA, TOTAL_VALUE, kStat, true);
            }

            /// The knight's swing hastened by a quarter, so that the ghoul's swing is not its template's.
            static void Hasten(Player& p) { p.ApplyAttackTimePercentMod(BASE_ATTACK, 25.0f, true); }

            /// Reads health, attack power, swing and crit of `ghoul` against the knight as he is.
            void ReadNumbers(Player& p, Pet& ghoul)
            {
                m_health = Fits(ghoul.GetMaxHealth() == ExpectedGhoulHealth(p, 0.0) &&
                                ghoul.GetHealth() == ghoul.GetMaxHealth());
                m_power = Fits(int32(ghoul.GetTotalAttackPowerValue(BASE_ATTACK)) == ExpectedGhoulPower(p, 0.0));
                uint32 const swing = uint32(ghoul.GetFloatValue(UNIT_FIELD_BASEATTACKTIME));
                uint32 const wanted = ExpectedGhoulSwing(p, ghoul.GetCreatureInfo()->MeleeBaseAttackTime);
                m_swing = Fits(swing + 1 >= wanted && swing <= wanted + 1);
                m_crit = Fits(GhoulCritFits(p, ghoul));
                m_damage = Fits(GhoulDamageFits(p, ghoul, 0.0));
                m_rec.Note("the ghoul has " + U(ghoul.GetMaxHealth()) + " health (" +
                           U(ExpectedGhoulHealth(p, 0.0)) + " wanted), a swing of " + U(swing) + " ms (" + U(wanted) +
                           " wanted)");
            }

            std::string m_health = "none";
            std::string m_power = "none";
            std::string m_swing = "none";
            std::string m_crit = "none";
            std::string m_damage = "none";
        };

        /**
         * S2283 `deathknight-ghoul-scaling-pet`: Master of Ghouls learnt, the knight's swing hastened by 25% and Raise
         * Dead (the pet); its health, attack power, swing and crit are read. Then a thousand strength and stamina more
         * on the knight, read again; then Glyph of Raise Dead (58686) put on him; then the ghoul taken down a level and
         * brought back to the knight's, as a recalled ghoul is after he levelled.
         *
         * `health=<fits the base 14921 and 14 x int(0.4785 x his stamina), full>,power=<2 x (243 + int(1.01 x his
         * strength)) - 20>,swing=<2000 by his haste>,crit=<110474 holds his melee crit>,damage=<the weapon and attack
         * power / 14 x 2 s>,follows=<health and power fit his new numbers>,glyph=<both shares 40 points higher>,
         * recalled=<health and damage fit after the level change>`. With no handler every word reads `no`.
         */
        class DeathKnightGhoulScalingPet : public DeathKnightGhoulScalingScenario
        {
        public:
            DeathKnightGhoulScalingPet()
                : DeathKnightGhoulScalingScenario("deathknight-ghoul-scaling-pet", 2283,
                                                  "deathknightGhoulScalingPet") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return { WaitRead(3000, 2500), WaitRead(2000, 1500), WaitRead(2000, 1500), WaitRead(2000, 1500) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p || !Mark(st, k, atRead))
                {
                    return;
                }
                if (!atRead)
                {
                    if (k == 0)
                    {
                        Hasten(*p);
                        p->learnSpell(kMasterOfGhouls, false);
                        Raise(*p, k);
                    }
                    else if (k == 1)
                    {
                        Strengthen(*p);
                    }
                    else if (k == 2)
                    {
                        p->CastSpell(p, kGlyph, true);
                    }
                    else if (Pet* pet = GhoulPet(*p))
                    {
                        // a level change and back, his stamina as it was: what a recalled ghoul goes through
                        pet->GivePetLevel(p->getLevel() - 1);
                        pet->SynchronizeLevelWithOwner();
                    }
                    return;
                }
                Pet* ghoul = GhoulPet(*p);
                if (!ghoul)
                {
                    m_rec.Note("no ghoul pet");
                }
                else if (k == 0)
                {
                    ReadNumbers(*p, *ghoul);
                }
                else if (k == 1)
                {
                    m_follows = ghoul->GetMaxHealth() == ExpectedGhoulHealth(*p, 0.0) &&
                                ghoul->GetHealth() == ghoul->GetMaxHealth() &&
                                int32(ghoul->GetTotalAttackPowerValue(BASE_ATTACK)) == ExpectedGhoulPower(*p, 0.0);
                }
                else if (k == 3)
                {
                    m_recalled = Fits(ghoul->getLevel() == p->getLevel() &&
                                      ghoul->GetMaxHealth() == ExpectedGhoulHealth(*p, kRaiseDeadGlyph) &&
                                      ghoul->GetHealth() == ghoul->GetMaxHealth() &&
                                      GhoulDamageFits(*p, *ghoul, kRaiseDeadGlyph));
                }
                else
                {
                    m_glyph = Fits(ghoul->GetMaxHealth() == ExpectedGhoulHealth(*p, kRaiseDeadGlyph) &&
                                   int32(ghoul->GetTotalAttackPowerValue(BASE_ATTACK)) ==
                                       ExpectedGhoulPower(*p, kRaiseDeadGlyph));
                }
                if (k == 3)
                {
                    EndGhouls(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::string const value = "health=" + m_health + ",power=" + m_power + ",swing=" + m_swing +
                                          ",crit=" + m_crit + ",damage=" + m_damage + ",follows=" +
                                          Word(m_follows) + ",glyph=" + m_glyph + ",recalled=" + m_recalled;
                bool const ok = m_health == "fits" && m_power == "fits" && m_swing == "fits" && m_crit == "fits" &&
                                m_damage == "fits" && m_follows && m_glyph == "fits" && m_recalled == "fits";
                std::string const detail = "the ghoul pet has its share of his strength and stamina, his haste "
                                           "and crit, follows them and takes the glyph";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kGlyph = 58686;

            bool m_follows = false;
            std::string m_glyph = "no";
            std::string m_recalled = "no";
        };

        /**
         * S2284 `deathknight-ghoul-scaling-guardian`: the knight's swing hastened by 25% and Raise Dead (the guardian);
         * its numbers are read. Then a thousand strength and stamina more on the knight and the guardian's energy
         * set to 0; five seconds later its health and energy are read.
         *
         * `health,power,swing,crit,damage` as 2283, `follows=<its health followed the knight's new stamina>,
         * energy=<the gain
         * in five seconds, out of a fight>`. OK at `fits` five times, `follows=no,energy=48..52`.
         */
        class DeathKnightGhoulScalingGuardian : public DeathKnightGhoulScalingScenario
        {
        public:
            DeathKnightGhoulScalingGuardian()
                : DeathKnightGhoulScalingScenario("deathknight-ghoul-scaling-guardian", 2284,
                                                  "deathknightGhoulScalingGuardian") {}

        protected:
            std::vector<Step> Steps() const override { return { WaitRead(3500, 2500), WaitRead(6000, 5000) }; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!p || !Mark(st, k, atRead))
                {
                    return;
                }
                Pet* ghoul = Guardian(*p);
                if (!atRead)
                {
                    if (k == 0)
                    {
                        Hasten(*p);
                        Raise(*p, k);
                    }
                    else if (ghoul)
                    {
                        m_healthBefore = ghoul->GetMaxHealth();
                        Strengthen(*p);
                        ghoul->SetPower(POWER_ENERGY, 0);
                    }
                    return;
                }
                if (!ghoul)
                {
                    m_rec.Note("no guardian ghoul");
                    return;
                }
                if (k == 0)
                {
                    ReadNumbers(*p, *ghoul);
                    return;
                }
                m_follows = ghoul->GetMaxHealth() != m_healthBefore;
                m_energy = std::to_string(ghoul->GetPower(POWER_ENERGY));
                m_gained = ghoul->GetPower(POWER_ENERGY);
                EndGhouls(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                bool const regained = m_gained >= 48 && m_gained <= 52;
                std::string const value = "health=" + m_health + ",power=" + m_power + ",swing=" + m_swing +
                                          ",crit=" + m_crit + ",damage=" + m_damage + ",follows=" +
                                          Word(m_follows) + ",energy=" + (regained ? "48..52" : m_energy);
                bool const ok = m_health == "fits" && m_power == "fits" && m_swing == "fits" && m_crit == "fits" &&
                                m_damage == "fits" && !m_follows && regained;
                std::string const detail = "the guardian ghoul keeps what he had at its summon and regains 10 energy a "
                                           "second";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr size_t kSteps = 2;

            uint32 m_healthBefore = 0;
            uint32 m_gained = 0;
            bool m_follows = false;
            std::string m_energy = "none";
        };
    }

    void RegisterDeathKnightGhoulScalingScenarios(Runner& r)
    {
        r.Register(new DeathKnightGhoulScalingPet());
        r.Register(new DeathKnightGhoulScalingGuardian());
    }
}
