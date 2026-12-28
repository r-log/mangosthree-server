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

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosRogueSliceAndDice.cpp
 * @brief What keeps Slice and Dice running: Cut to the Chase (2962) and Deadly Momentum (2963).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kSliceAndDice = 5171;
        constexpr uint32 kEviscerate = 2098;
        constexpr uint32 kEnvenom = 32645;
        constexpr uint32 kDeadlyDose = 2818;
        constexpr uint32 kCutToTheChase = 51667;
        constexpr uint32 kGlyph = 56810;
        constexpr uint32 kRecuperate = 73651;
        constexpr uint32 kDeadlyMomentum = 79122;
        constexpr uint32 kMomentumBuff = 84590;
        constexpr uint32 kCamelHealth = 50000000;

        /**
         * S2962 `rogue-cut-to-the-chase`: Cut to the Chase rank 3. Each case casts Slice and Dice with 1 combo point
         * (9 s) and 1 s later a finisher with 1 point: Eviscerate, Envenom (one own dose of Deadly Poison on the
         * Camel), a dodged Eviscerate, Eviscerate under the Glyph of Slice and Dice (15 s before it, 27 s at five
         * points), and Eviscerate without Slice and Dice. The line is the milliseconds left of Slice and Dice.
         *
         * OK at `evis=21000,envenom=21000,dodged=8000,glyph=27000,none=0`. BUG on the base:
         * `evis=8000,envenom=8000,dodged=8000,glyph=14000,none=0`.
         */
        class RogueCutToTheChase : public RogueProofScenario
        {
        public:
            RogueCutToTheChase() : RogueProofScenario("rogue-cut-to-the-chase", 2962, "rogueCutToTheChase") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kAssassination, { kCutToTheChase });
            }

            std::vector<uint32> KitSpells() const override { return { kSliceAndDice, kEviscerate, kEnvenom }; }
            bool TakesDamage() const override { return true; }

            /// Two steps a case: Slice and Dice, then the finisher.
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps;
                for (uint32 n = 0; n < kCases; ++n)
                {
                    steps.push_back(Wait(kBetweenMs));
                    steps.push_back(Wait(kRestMs));
                }
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(182, {
// 14168: 26 fields, fnv c54111a9
{ 14168, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 524288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5171: 26 fields, fnv 59188506
{ 5171, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 319 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2098: 26 fields, fnv 5d7c86de
{ 2098, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 5 }, { "eff0.EffectPointsPerResource", 1084227584 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 32645: 72 fields, fnv 95374dcf
{ 32645, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 118 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 75 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 26 }, { "eff1.EffectSpellClassMask.Flags", 8192 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 107 }, { "eff2.EffectBasePoints", 15 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 18 }, { "eff2.EffectSpellClassMask.Flags", 65536 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 2818: 26 fields, fnv e625c1c4
{ 2818, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51667: 26 fields, fnv 6a94fa25
{ 51667, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 1048832 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 56810: 26 fields, fnv 4af22ff1
{ 56810, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 6000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 262144 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead) || atRead)
                {
                    return;
                }
                DropForced();
                if (k % 2 == 0)
                {
                    Raise(*p, *camel, k / 2);
                }
                else
                {
                    Finisher(*p, *camel, k / 2);
                }
                DropForced();
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 2 * kCases))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_failed.empty())
                {
                    return "INVALID(" + m_failed + ")";
                }
                bool const ok = m_value == "evis=21000,envenom=21000,dodged=8000,glyph=27000,none=0";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "a finisher that lands sets a running Slice and Dice to its five-point length)";
            }

        private:
            enum Case { kEvis, kVenom, kDodged, kGlyphed, kNone };

            /// The setup of case `n`: no Slice and Dice and no glyph, then what the case needs.
            void Raise(Player& p, Creature& camel, uint32 n)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                NoArmor(camel);
                p.Auras().RemoveAurasDueToSpell(kSliceAndDice);
                p.Auras().RemoveAurasDueToSpell(kGlyph);
                if (n == kNone)
                {
                    return;
                }
                if (n == kGlyphed)
                {
                    PutAura(&p, kGlyph);
                }
                SetCombo(p, camel, 1);
                ReadyAgain(p, kSliceAndDice);
                Expect(Strike(p, p, kSliceAndDice), "Slice and Dice");
            }

            /// The finisher of case `n`, and what is left of Slice and Dice right after it.
            void Finisher(Player& p, Creature& camel, uint32 n)
            {
                static char const* const kNames[] = { "evis", "envenom", "dodged", "glyph", "none" };
                uint32 const spell = n == kVenom ? kEnvenom : kEviscerate;
                bool const dodge = n == kDodged;
                if (n == kVenom)
                {
                    camel.Auras().RemoveAurasByCasterSpell(kDeadlyDose, p.GetObjectGuid());
                    ArmPoison(p, Combat::ForcedOutcome::Hit);
                    p.CastSpell(&camel, kDeadlyDose, true);
                    DropForced();
                }
                ReadyAgain(p, spell);
                SetCombo(p, camel, 1);
                size_t const from = m_rec.Packets().size();
                ArmStrike(p, dodge ? Combat::ForcedOutcome::Dodge : Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::PartialResist, Combat::ForcedOutcome::Hit);
                Expect(Strike(p, camel, spell), "the finisher");
                p.Combat().AttackStop();
                size_t const hits = DamagesSince(m_rec, from, p, spell).size();
                // a dodged finisher keeps its point and deals nothing; a landed one deals one hit
                if (dodge ? p.GetComboPoints() != 1 || hits != 0 : hits != 1)
                {
                    m_failed = std::string("the finisher of ") + kNames[n] + " did not go as forced";
                }
                std::string const part = std::string(kNames[n]) + "=" + std::to_string(LeftOf(p, kSliceAndDice));
                m_value += (m_value.empty() ? "" : ",") + part;
                m_rec.Note(part);
                p.Auras().RemoveAurasDueToSpell(kGlyph);
            }

            void Expect(SpellCastResult result, char const* what)
            {
                if (result != SPELL_CAST_OK)
                {
                    m_failed = std::string(what) + " refused: " + RefusalName(int32(result));
                    m_rec.Note(m_failed);
                }
            }

            static constexpr uint32 kCases = 5;
            static constexpr uint32 kBetweenMs = 1000;     ///< from Slice and Dice to the finisher
            static constexpr uint32 kRestMs = 1500;

            std::string m_value;
            std::string m_failed;
        };

        /**
         * S2963 `rogue-deadly-momentum`: Deadly Momentum rank 2. Slice and Dice and Recuperate with 1 combo point each
         * (9 s, 6 s); 2 s later he kills a Camel of his level. The line is the amount of Deadly Momentum (84590) and
         * the milliseconds left of the two right after the kill.
         *
         * OK at `crit=40,slice=9000,recup=7000` (Recuperate keeps the tick that is due in 1 s and has its whole 6 s after
         * it). BUG on the base: `crit=40,slice=7000,recup=4000`.
         */
        class RogueDeadlyMomentum : public RogueProofScenario
        {
        public:
            RogueDeadlyMomentum() : RogueProofScenario("rogue-deadly-momentum", 2963, "rogueDeadlyMomentum") {}

        protected:
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kAssassination, { kDeadlyMomentum });
            }

            std::vector<uint32> KitSpells() const override { return { kSliceAndDice, kRecuperate }; }
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override { return { Wait(kBeforeKillMs), Kill(kReadMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(182, {
// 14168: 26 fields, fnv c54111a9
{ 14168, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 524288 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5171: 26 fields, fnv 59188506
{ 5171, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 319 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 73651: 72 fields, fnv 393ac22a
{ 73651, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 24 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 3 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 87 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 79122: 26 fields, fnv fd1f250d
{ 79122, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 40 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 1048832 }, { "eff0.EffectTriggerSpell", 84590 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84590: 26 fields, fnv 42627fda
{ 84590, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 1154047469509804814 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!p || !camel || !Mark(st, k, atRead) || atRead)
                {
                    return;
                }
                if (k == 0)
                {
                    m_raised = Raise(*p, *camel, kSliceAndDice) && Raise(*p, *camel, kRecuperate);
                    return;
                }
                m_killed = !camel->IsAlive();
                m_value = "crit=" + std::to_string(AmountOf(*p, kMomentumBuff, EFFECT_INDEX_0)) +
                          ",slice=" + std::to_string(LeftOf(*p, kSliceAndDice)) +
                          ",recup=" + std::to_string(LeftOf(*p, kRecuperate));
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 2))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_raised || !m_killed)
                {
                    return "INVALID(a buff's cast or the kill did not hold)";
                }
                bool const ok = m_value == "crit=40,slice=9000,recup=7000";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "a kill that starts Deadly Momentum gives Slice and Dice and Recuperate their whole time again)";
            }

        private:
            /// `spell` on himself with 1 combo point from the Camel; whether it was cast.
            bool Raise(Player& p, Creature& camel, uint32 spell)
            {
                SetCombo(p, camel, 1);
                ReadyAgain(p, spell);
                SpellCastResult const result = Strike(p, p, spell);
                m_rec.Note("cast of " + U(spell) + ": " + RefusalName(int32(result)));
                return result == SPELL_CAST_OK;
            }

            static constexpr uint32 kBeforeKillMs = 2000;
            static constexpr uint32 kReadMs = 500;

            std::string m_value;
            bool m_raised = false;
            bool m_killed = false;
        };
    }

    void RegisterRogueSliceAndDiceScenarios(Runner& r)
    {
        r.Register(new RogueCutToTheChase());
        r.Register(new RogueDeadlyMomentum());
    }
}
