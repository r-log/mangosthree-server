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

#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightItemSpells.cpp
 * @brief The death knight's item set bonuses: the tier 10 melee four piece 70656 (2234).
 */

namespace Harness
{
    namespace
    {
        /// The spells the scenario stages (Spell.dbc).
        constexpr uint32 kSetBonus = 70656;
        constexpr uint32 kAdvantage = 70657;
        constexpr uint32 kIcyTouch = 45477;
        constexpr uint32 kObliterate = 49020;

        // --- 2234 --------------------------------------------------------------------------------------------------

        /**
         * S2234 `deathknight-rune-set-bonus`: a two-hander, the set bonus 70656 taught. Icy Touch 45477 hits twice in
         * one act, each time spending frost slot 4: first with slot 3 left ready (five runes spent after it), then
         * with no other rune ready (six). Then an Obliterate that spends the last unholy and frost rune, a spell the
         * effect's class mask lacks. Each word says whether Advantage 70657 was gained.
         */
        class DeathKnightRuneSetBonus : public DeathKnightProofScenario
        {
        public:
            DeathKnightRuneSetBonus()
                : DeathKnightProofScenario("deathknight-rune-set-bonus", 2234, "runeSetBonus") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kIcyTouch, kObliterate, kSetBonus }; }

            std::vector<Step> Steps() const override { return { Wait(kEveryMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 70656: 49 fields, fnv f2512a13
{ 70656, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", -5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.EffectTriggerSpell", 70657 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 70657: 49 fields, fnv 81f887ed
{ 70657, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 45477: 49 fields, fnv 9456ea33
{ 45477, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 126 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 11 }, { "eff0.EffectSpellClassMask.Flags", 14684919 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 12589815 }, { "eff1.EffectTriggerSpell", 55095 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 49020: 72 fields, fnv 50e56a9c
{ 49020, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 248 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 150 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 3 }, { "eff2.EffectBasePoints", 25 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }

                m_armed = GiveTwoHander(*p) != NULL;
                m_holds = p->Auras().HasAura(kSetBonus);
                m_five = Touch(*p, *camel, true);
                m_six = Touch(*p, *camel, false);
                m_obliterate = Obliterate(*p, *camel);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_armed || !m_holds)
                {
                    return "INVALID(the two-hander or the set bonus did not hold)";
                }
                std::string const value = "five=" + m_five + ",six=" + m_six + ",obliterate=" + m_obliterate;
                return value + (value == "five=no,six=yes,obliterate=yes" ? "(OK: " : "(BUG: ") +
                       "the bonus needs all six runes on cooldown)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kEveryMs = 1500;

            /// Every rune but slot 4 spent (slot 3 left ready too when `spare`), Advantage taken off, one Icy Touch
            /// that hits; whether he holds Advantage after it.
            std::string Touch(Player& p, Creature& camel, bool spare)
            {
                p.Auras().RemoveAurasDueToSpell(kAdvantage);
                ReadyAgain(p, kIcyTouch);
                ReadyRunes(p);
                SpendRunes(p);
                SetRune(p, 4, RUNE_FROST, 0);
                if (spare)
                {
                    SetRune(p, 3, RUNE_UNHOLY, 0);
                }
                DropForced();
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kIcyTouch, false);
                return CastsSince(m_rec, from, p, kIcyTouch) ? Word(p.Auras().HasAura(kAdvantage)) : "refused";
            }

            /// Every rune but slots 2 and 4 spent, Advantage taken off, one Obliterate that hits; whether he holds
            /// Advantage after it.
            std::string Obliterate(Player& p, Creature& camel)
            {
                p.Auras().RemoveAurasDueToSpell(kAdvantage);
                ReadyAgain(p, kObliterate);
                ReadyRunes(p);
                SpendRunes(p);
                SetRune(p, 2, RUNE_UNHOLY, 0);
                SetRune(p, 4, RUNE_FROST, 0);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, kObliterate, false);
                return CastsSince(m_rec, from, p, kObliterate) ? Word(p.Auras().HasAura(kAdvantage)) : "refused";
            }

            std::string m_obliterate;
            std::string m_five;
            std::string m_six;
            bool m_armed = false;
            bool m_holds = false;
        };
    }

    void RegisterDeathKnightItemSpellsScenarios(Runner& r)
    {
        r.Register(new DeathKnightRuneSetBonus());
    }
}
