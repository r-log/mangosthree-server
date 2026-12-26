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

#include "Harness/scenarios/deathknight/DeathKnightScenarioHelpers.h"
#include "spells/data/SpellMgr.h"

#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightSuddenDoom.cpp
 * @brief Sudden Doom: the buff's gain from a white swing of the main hand (2343) and its use (2344).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenarios stage (Spell.dbc).
        constexpr uint32 kSuddenDoomRank1 = 49018;
        constexpr uint32 kSuddenDoomRank2 = 49529;
        constexpr uint32 kSuddenDoomRank3 = 49530;
        constexpr uint32 kSuddenDoom = 81340;           ///< the buff: Death Coil free
        constexpr uint32 kTwoPieces = 105609;
        constexpr uint32 kDeathCoil = 47541;
        constexpr uint32 kPlagueStrike = 45462;
        constexpr uint32 kFallenCrusader = 53365;       ///< Unholy Strength, a cast with no class options

        /// The charges of Sudden Doom's buff on him; 0 when he does not hold it.
        int64 Charges(Player& p)
        {
            SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(kSuddenDoom);
            return holder ? int64(holder->GetAuraCharges()) : 0;
        }

        // --- 2343 --------------------------------------------------------------------------------------------------

        /**
         * S2343 `deathknight-sudden-doom-gain`: rank 3 (49530), a one-hander in each hand, the proc roll forced to
         * land. `rates`: the procs a minute of the world's row for ranks 1, 2 and 3. `main` and `off`: the buff after
         * one white swing by call of each hand that hits. `strike`: the buff after a landed Plague Strike.
         */
        class DeathKnightSuddenDoomGain : public DeathKnightProofScenario
        {
        public:
            DeathKnightSuddenDoomGain()
                : DeathKnightProofScenario("deathknight-sudden-doom-gain", 2343, "suddenDoomGain") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kSuddenDoomRank3, kPlagueStrike }; }

            bool TakesDamage() const override { return true; }      // a strike draws the Camel

            std::vector<Step> Steps() const override { return { Wait(kEveryMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 49018: 26 fields, fnv 711e362f
{ 49018, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 81340 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49529: 26 fields, fnv 711e362f
{ 49529, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 81340 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49530: 26 fields, fnv 711e362f
{ 49530, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 81340 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81340: 26 fields, fnv 14f4b1df
{ 81340, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 8192 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 45462: 72 fields, fnv abc4dd2e
{ 45462, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 125 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 55078 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }

                m_rates.clear();
                for (uint32 rank : { kSuddenDoomRank1, kSuddenDoomRank2, kSuddenDoomRank3 })
                {
                    SpellProcEventEntry const* row = sSpellMgr.GetSpellProcEvent(rank);
                    m_rates.push_back(row ? int64(row->ppmRate + 0.5f) : 0);
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                m_armed = GiveDualWield(*p);
                m_holds = p->Auras().HasAura(kSuddenDoomRank3);
                m_main = Swing(*p, *camel, BASE_ATTACK, m_mainLanded);
                m_off = Swing(*p, *camel, OFF_ATTACK, m_offLanded);
                Strike(*p, *camel);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_armed || !m_holds || !m_struck)
                {
                    return "INVALID(the one-handers or Sudden Doom did not hold, or Plague Strike was refused)";
                }
                if (!m_mainLanded || !m_offLanded)
                {
                    return "INVALID(a white swing of a hand did not land)";
                }
                std::string const value = "rates=" + Slashed(m_rates) + ",main=" + Word(m_main) + ",off=" +
                                          Word(m_off) + ",strike=" + Word(m_strike);
                return value + (value == "rates=1/2/3,main=yes,off=no,strike=no" ? "(OK: " : "(BUG: ") +
                       "only a white hit of the main hand starts Sudden Doom, 1, 2 and 3 times a minute by rank)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 1500;
            static constexpr uint32 kCamelHealth = 1000000;

            /// One white swing of `hand` that hits, the proc forced; whether he holds the buff after it. `landed` says
            /// whether the swing took health from the Camel.
            static bool Swing(Player& p, Creature& camel, WeaponAttackType hand, bool& landed)
            {
                p.Auras().RemoveAurasDueToSpell(kSuddenDoom);
                DropForced();
                DropForcedProcs();
                Force(p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                ForceProc(p, kSuddenDoomRank3, true);
                landed = StrikeRead(p, &camel, hand).damage > 0;
                DropForced();
                DropForcedProcs();
                return p.Auras().HasAura(kSuddenDoom);
            }

            /// A landed Plague Strike without the buff, the proc forced.
            void Strike(Player& p, Creature& camel)
            {
                p.Auras().RemoveAurasDueToSpell(kSuddenDoom);
                ReadyCast(p, kPlagueStrike);
                ForceCleanHit(p);
                ForceProcs(p, kSuddenDoomRank3, true);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kPlagueStrike, false);
                DropForced();
                DropForcedProcs();
                p.Combat().AttackStop();
                m_struck = CastsSince(m_rec, from, p, kPlagueStrike) == 1;
                m_strike = p.Auras().HasAura(kSuddenDoom);
            }

            std::vector<int64> m_rates;
            bool m_main = false;
            bool m_mainLanded = false;
            bool m_offLanded = false;
            bool m_off = false;
            bool m_strike = false;
            bool m_struck = false;
            bool m_holds = false;
            bool m_armed = false;
        };

        // --- 2344 --------------------------------------------------------------------------------------------------

        /**
         * S2344 `deathknight-sudden-doom-spent`: the buff (81340) cast on him before each step; a Death Coil at the
         * Camel is read after its bolt has landed.
         *  - `coil`: the runic power (in tenths) a Death Coil costs under the buff, and the charges left;
         *  - `two`: the buff given two charges by call, the charges left after one Death Coil;
         *  - `other`: the charges after Unholy Strength 53365, a cast with no class options, is cast on him;
         *  - `set`: with 105609 and Sudden Doom rank 3 (49530), a one-hander in each hand, the charges after a white
         *    hit of the main hand, the proc's and the set's rolls forced to land.
         *
         * OK at `coil=0/0,two=1,other=1,set=2`. At the base (BUG) the bolt takes a second charge, a cast with no class
         * options takes one and the set gives no second: `coil=0/0,two=0,other=0,set=1`.
         */
        class DeathKnightSuddenDoomSpent : public DeathKnightProofScenario
        {
        public:
            DeathKnightSuddenDoomSpent()
                : DeathKnightProofScenario("deathknight-sudden-doom-spent", 2344, "suddenDoomSpent") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kDeathCoil }; }

            bool Heals() const override { return true; }            // Unholy Strength's heal
            bool TakesDamage() const override { return true; }      // the strike and the bolts draw the Camel

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kActMs, kReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 49530: 26 fields, fnv 711e362f
{ 49530, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 81340 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81340: 26 fields, fnv 14f4b1df
{ 81340, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 8192 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 105609: 49 fields, fnv 757b1ad1
{ 105609, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 60 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 47541: 26 fields, fnv 00dd029a
{ 47541, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 167 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 25 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 47632: 26 fields, fnv 111117a2
{ 47632, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 600 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 53365: 49 fields, fnv 25dae5ec
{ 53365, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 137 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 136 }, { "eff1.EffectBasePoints", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k < 2)
                    {
                        reads["left"] = Charges(*p);
                        p->Combat().AttackStop();
                    }
                    return;
                }

                p->Auras().RemoveAurasDueToSpell(kSuddenDoom);
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                if (k == 3)
                {
                    Set(*p, *camel, reads);
                    return;
                }

                p->CastSpell(p, kSuddenDoom, true);
                reads["held"] = Holds(p, kSuddenDoom);
                if (k == 2)
                {
                    p->CastSpell(p, kFallenCrusader, true);
                    reads["went"] = Holds(p, kFallenCrusader);
                    reads["left"] = Charges(*p);
                    return;
                }
                if (k == 1)
                {
                    if (SpellAuraHolder* holder = p->Auras().GetSpellAuraHolder(kSuddenDoom))
                    {
                        holder->SetAuraCharges(2);
                    }
                    reads["held"] = Charges(*p) == 2 ? 1 : 0;
                }
                Coil(*p, *camel, reads);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "held") != 1 || Kept(st, k, "went") != 1)
                    {
                        return "INVALID(an aura did not hold or the cast or swing of step " + U(k) + " did not go off)";
                    }
                }
                std::string const value = "coil=" + std::to_string(Kept(st, 0, "cost")) + "/" +
                                          std::to_string(Kept(st, 0, "left")) + ",two=" +
                                          std::to_string(Kept(st, 1, "left")) + ",other=" +
                                          std::to_string(Kept(st, 2, "left")) + ",set=" +
                                          std::to_string(Kept(st, 3, "left"));
                return value + (value == "coil=0/0,two=1,other=1,set=2" ? "(OK: " : "(BUG: ") +
                       "only a Death Coil uses a charge of Sudden Doom, one each, and with the set it may hold two)";
            }

        private:
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kActMs = 2500;
            static constexpr uint32 kReadAtMs = 1500;
            static constexpr uint32 kCamelHealth = 1000000;
            static constexpr uint32 kPower = 1000;

            /// One Death Coil at the Camel that hits; `cost` the runic power it takes.
            void Coil(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                ReadyCast(p, kDeathCoil);
                SetRunicPower(p, kPower);
                DropForced();
                for (uint32 n = 0; n < 2; ++n)
                {
                    Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                    Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kDeathCoil, false);
                reads["cost"] = int64(kPower) - int64(RunicPower(p));
                reads["went"] = CastsSince(m_rec, from, p, kDeathCoil) == 1 ? 1 : 0;
            }

            /// The set and Sudden Doom put on him, then one white swing of the main hand that hits, both rolls forced.
            void Set(Player& p, Creature& camel, std::map<std::string, int64>& reads)
            {
                bool const armed = GiveDualWield(p);
                p.CastSpell(&p, kTwoPieces, true);
                p.CastSpell(&p, kSuddenDoomRank3, true);
                reads["held"] = armed && Holds(&p, kTwoPieces) && Holds(&p, kSuddenDoomRank3) ? 1 : 0;
                DropForced();
                DropForcedProcs();
                Force(p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                ForceProc(p, kSuddenDoomRank3, true);
                ForceProc(p, kTwoPieces, true);
                uint32 const health = camel.GetHealth();
                StrikeAt(p, &camel, BASE_ATTACK);
                DropForced();
                DropForcedProcs();
                reads["went"] = camel.GetHealth() < health ? 1 : 0;
                reads["left"] = Charges(p);
            }
        };
    }

    void RegisterDeathKnightSuddenDoomScenarios(Runner& r)
    {
        r.Register(new DeathKnightSuddenDoomGain());
        r.Register(new DeathKnightSuddenDoomSpent());
    }
}
