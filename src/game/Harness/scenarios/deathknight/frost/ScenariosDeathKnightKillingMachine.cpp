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

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightKillingMachine.cpp
 * @brief Killing Machine: the buff's gain from white hits (2292) and its use by a strike (2293).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenarios stage (Spell.dbc).
        constexpr uint32 kKillingMachineRank1 = 51123;
        constexpr uint32 kKillingMachineRank2 = 51127;
        constexpr uint32 kKillingMachineRank3 = 51128;
        constexpr uint32 kKillingMachine = 51124;
        constexpr uint32 kThreatOfThassarian = 66192;
        constexpr uint32 kObliterate = 49020;
        constexpr uint32 kObliterateOffHand = 66198;
        constexpr uint32 kFrostStrike = 49143;
        constexpr uint32 kFrostStrikeOffHand = 66196;
        constexpr uint32 kHowlingBlast = 49184;
        constexpr uint32 kPlagueStrike = 45462;

        // --- 2292 --------------------------------------------------------------------------------------------------

        /**
         * S2292 `deathknight-killing-machine-gain`: rank 3 (51128), a one-hander in each hand, the proc roll forced to
         * land. `rates`: the procs a minute of the world's row for ranks 1, 2 and 3. `main` and `off`: the buff after
         * one white swing by call of each hand that hits. `strike`: the buff after a landed critical Frost Strike.
         * `renewed`: the buff cut to 3 s by call, another white hit, its seconds left.
         */
        class DeathKnightKillingMachineGain : public DeathKnightProofScenario
        {
        public:
            DeathKnightKillingMachineGain()
                : DeathKnightProofScenario("deathknight-killing-machine-gain", 2292, "killingMachineGain") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kKillingMachineRank3, kFrostStrike }; }

            bool TakesDamage() const override { return true; }      // a strike draws the Camel

            std::vector<Step> Steps() const override { return { Wait(kEveryMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 51123: 26 fields, fnv b32b3605
{ 51123, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 51124 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51127: 26 fields, fnv b32b3605
{ 51127, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 51124 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51128: 26 fields, fnv b32b3605
{ 51128, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 51124 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51124: 26 fields, fnv a4ceba05
{ 51124, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 562967133290496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 49143: 49 fields, fnv f6964980
{ 49143, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 87 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 130 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }

                m_rates.clear();
                for (uint32 rank : { kKillingMachineRank1, kKillingMachineRank2, kKillingMachineRank3 })
                {
                    SpellProcEventEntry const* row = sSpellMgr.GetSpellProcEvent(rank);
                    m_rates.push_back(row ? int64(row->ppmRate + 0.5f) : 0);
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                m_armed = GiveDualWield(*p);
                m_holds = p->Auras().HasAura(kKillingMachineRank3);
                p->Auras().RemoveAurasDueToSpell(kKillingMachine);
                m_main = Swing(*p, *camel, BASE_ATTACK);
                p->Auras().RemoveAurasDueToSpell(kKillingMachine);
                m_off = Swing(*p, *camel, OFF_ATTACK);
                Strike(*p, *camel);
                Renew(*p, *camel);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_armed || !m_holds || !m_critical)
                {
                    return "INVALID(the one-handers or Killing Machine did not hold, or Frost Strike was no critical)";
                }
                std::string const value = "rates=" + Slashed(m_rates) + ",main=" + Word(m_main) + ",off=" +
                                          Word(m_off) + ",strike=" + Word(m_strike) + ",renewed=" +
                                          std::to_string(m_renewed);
                return value + (value == "rates=1/3/5,main=yes,off=yes,strike=no,renewed=10" ? "(OK: " : "(BUG: ") +
                       "a white hit of either hand starts Killing Machine, 1, 3 and 5 times a minute by rank, a "
                       "strike does not, and a new one lasts its whole time)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 1500;
            static constexpr uint32 kCamelHealth = 1000000;
            static constexpr int32 kCutMs = 3000;

            /// One white swing of `hand` that hits, the proc forced; whether he holds the buff after it.
            static bool Swing(Player& p, Creature& camel, WeaponAttackType hand)
            {
                DropForced();
                DropForcedProcs();
                Force(p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                ForceProc(p, kKillingMachineRank3, true);
                StrikeAt(p, &camel, hand);
                DropForced();
                DropForcedProcs();
                return p.Auras().HasAura(kKillingMachine);
            }

            /// A landed critical Frost Strike without the buff, the proc forced.
            void Strike(Player& p, Creature& camel)
            {
                p.Auras().RemoveAurasDueToSpell(kKillingMachine);
                ReadyCast(p, kFrostStrike);
                SetRunicPower(p, 1000);
                DropForced();
                DropForcedProcs();
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
                ForceProcs(p, kKillingMachineRank3, true);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kFrostStrike, false);
                DropForced();
                DropForcedProcs();
                p.Combat().AttackStop();
                std::vector<HitLine> const lines = HitLinesSince(m_rec, from, { kFrostStrike });
                m_critical = lines.size() == 1 && lines.front().crit;
                m_strike = p.Auras().HasAura(kKillingMachine);
            }

            /// The buff put on him and cut to 3 s, then another white hit; the whole seconds left.
            void Renew(Player& p, Creature& camel)
            {
                p.CastSpell(&p, kKillingMachine, true);
                if (SpellAuraHolder* holder = p.Auras().GetSpellAuraHolder(kKillingMachine))
                {
                    holder->SetAuraDuration(kCutMs);
                }
                Swing(p, camel, BASE_ATTACK);
                SpellAuraHolder const* holder = p.Auras().GetSpellAuraHolder(kKillingMachine);
                m_renewed = holder ? (holder->GetAuraDuration() + 999) / 1000 : 0;
            }

            std::vector<int64> m_rates;
            int32 m_renewed = 0;
            bool m_main = false;
            bool m_off = false;
            bool m_strike = false;
            bool m_critical = false;
            bool m_holds = false;
            bool m_armed = false;
        };

        // --- 2293 --------------------------------------------------------------------------------------------------

        /**
         * S2293 `deathknight-killing-machine-spent`: Threat of Thassarian (66192), a one-hander in each hand, the buff
         * (51124) cast on him before each strike. The critical strike rolls are not forced: the buff makes them sure.
         * `both`: the critical damage lines of a landed Obliterate, `held`: the buff after it. `parried`: the same two
         * for an Obliterate whose main hand is parried. `frost`: for a landed Frost Strike. `others`: the buff after a
         * Howling Blast and a Plague Strike.
         */
        class DeathKnightKillingMachineSpent : public DeathKnightProofScenario
        {
        public:
            DeathKnightKillingMachineSpent()
                : DeathKnightProofScenario("deathknight-killing-machine-spent", 2293, "killingMachineSpent") {}

        protected:
            std::vector<uint32> KitSpells() const override
            {
                return { kThreatOfThassarian, kObliterate, kFrostStrike, kHowlingBlast, kPlagueStrike };
            }

            bool TakesDamage() const override { return true; }      // an avoided strike still draws the Camel

            std::vector<Step> Steps() const override { return { Wait(kEveryMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 51124: 26 fields, fnv a4ceba05
{ 51124, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 562967133290496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 66192: 49 fields, fnv 080b3ed2
{ 66192, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 49020: 72 fields, fnv 50e56a9c
{ 49020, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 66198: 72 fields, fnv 051c2b31
{ 66198, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 124 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 49143: 49 fields, fnv f6964980
{ 49143, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 87 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 130 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 66196: 49 fields, fnv ea6d69d0
{ 66196, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 43 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 130 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 49184: 72 fields, fnv e5f57413
{ 49184, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 150 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 197 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectDieSides", 17 }, { "eff1.EffectRadiusIndex_0", 13 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.ImplicitTarget_0", 53 }, { "eff1.ImplicitTarget_1", 16 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 50 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 4194437 }, { "eff2.EffectIndex", 2 } } },
// 45462: 72 fields, fnv abc4dd2e
{ 45462, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 125 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 64 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectTriggerSpell", 55078 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 66216: 49 fields, fnv 11c0fd78
{ 66216, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 62 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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

                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                m_armed = GiveDualWield(*p);
                m_holds = p->Auras().HasAura(kThreatOfThassarian);
                m_both = Strike(*p, *camel, kObliterate, kObliterateOffHand, Combat::ForcedOutcome::Hit);
                m_held = p->Auras().HasAura(kKillingMachine);
                m_parried = Strike(*p, *camel, kObliterate, kObliterateOffHand, Combat::ForcedOutcome::Parry);
                m_parriedHeld = p->Auras().HasAura(kKillingMachine);
                m_frost = Strike(*p, *camel, kFrostStrike, kFrostStrikeOffHand, Combat::ForcedOutcome::Hit);
                m_frostHeld = p->Auras().HasAura(kKillingMachine);
                Others(*p, *camel);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_armed || !m_holds || !m_cast)
                {
                    return "INVALID(the one-handers or Threat of Thassarian did not hold, or a cast was refused)";
                }
                std::string const value = "both=" + std::to_string(m_both) + ",held=" + Word(m_held) + ",parried=" +
                                          std::to_string(m_parried) + "/" + Word(m_parriedHeld) + ",frost=" +
                                          std::to_string(m_frost) + "/" + Word(m_frostHeld) + ",others=" +
                                          Word(m_others);
                return value + (value == "both=2,held=no,parried=1/no,frost=2/no,others=yes" ? "(OK: " : "(BUG: ") +
                       "Obliterate or Frost Strike takes Killing Machine, whatever its outcome, after both hands "
                       "have its critical strike)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 1500;
            static constexpr uint32 kCamelHealth = 1000000;

            /// The hit and block rolls of both hands, `main` for the main hand's; no critical strike roll is armed.
            static void ArmHits(Player& p, Combat::ForcedOutcome main)
            {
                DropForced();
                for (uint32 hand = 0; hand < 2; ++hand)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, main);
                    Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                }
            }

            /// The buff cast on him, then one `spell`; the critical damage lines of both hands.
            int64 Strike(Player& p, Creature& camel, uint32 spell, uint32 offHand, Combat::ForcedOutcome main)
            {
                p.CastSpell(&p, kKillingMachine, true);
                ReadyCast(p, spell);
                SetRunicPower(p, 1000);
                ArmHits(p, main);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, false);
                DropForced();
                m_cast = m_cast && CastsSince(m_rec, from, p, spell) == 1;
                int64 critical = 0;
                for (HitLine const& line : HitLinesSince(m_rec, from, { spell, offHand }))
                {
                    critical += line.crit ? 1 : 0;
                }
                return critical;
            }

            /// The buff cast on him, then a Howling Blast and a Plague Strike that land.
            void Others(Player& p, Creature& camel)
            {
                p.CastSpell(&p, kKillingMachine, true);
                ReadyCast(p, kHowlingBlast);
                DropForced();
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::MagicResist, Combat::ForcedOutcome::Hit);
                size_t from = m_rec.Packets().size();
                p.CastSpell(&camel, kHowlingBlast, false);
                m_cast = m_cast && CastsSince(m_rec, from, p, kHowlingBlast) == 1;
                ReadyCast(p, kPlagueStrike);
                ArmHits(p, Combat::ForcedOutcome::Hit);
                from = m_rec.Packets().size();
                p.CastSpell(&camel, kPlagueStrike, false);
                DropForced();
                m_cast = m_cast && CastsSince(m_rec, from, p, kPlagueStrike) == 1;
                m_others = p.Auras().HasAura(kKillingMachine);
            }

            int64 m_both = 0;
            int64 m_parried = 0;
            int64 m_frost = 0;
            bool m_held = false;
            bool m_parriedHeld = false;
            bool m_frostHeld = false;
            bool m_others = false;
            bool m_cast = true;
            bool m_holds = false;
            bool m_armed = false;
        };
    }

    void RegisterDeathKnightKillingMachineScenarios(Runner& r)
    {
        r.Register(new DeathKnightKillingMachineGain());
        r.Register(new DeathKnightKillingMachineSpent());
    }
}
