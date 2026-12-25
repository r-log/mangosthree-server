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
#include "combat/ThreatManager.h"
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightRuneStrike.cpp
 * @brief The scenario of Rune Strike's attack power share and threat (2323).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2323 `deathknight-rune-strike-power`: a one-hander in each hand and a known extra attack power. Rune Strike
         * (56815) and its off hand (66217) are each cast triggered at the Camel without armor, no critical strike, the
         * hand's damage held. `main` and `off`: the damage less 180% of the held weapon damage, in thousandths of his
         * attack power. `threat`: the threat the main-hand strike gained on the Camel, in percent of its damage, with
         * no presence. Rune Strike asks for a dodge or parry of his just before, set by call. INVALID when a strike
         * sent no damage line.
         *
         * OK at `main=180,off=90,threat=150`: a tenth of the attack power inside the weapon percent, half of it for the
         * off hand, whose client data holds the half already, and one and a half times the damage as threat.
         */
        class DeathKnightRuneStrike : public DeathKnightProofScenario
        {
        public:
            DeathKnightRuneStrike()
                : DeathKnightProofScenario("deathknight-rune-strike-power", 2323, "runeStrike") {}

        protected:
            void AfterStage(Player& p) override
            {
                m_hands = GiveDualWield(p);
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, float(kAddedAttackPower), true);
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 56815: 72 fields, fnv dfcfcfb5
{ 56815, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 180 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 66217: 72 fields, fnv dfcfcfb5
{ 66217, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 180 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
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
                float const before = camel->Combat().GetThreatManager().getThreat(p);
                int64 const main = Strike(*p, *camel, kRuneStrike, BASE_ATTACK, m_main, m_mainLanded);
                float const gained = camel->Combat().GetThreatManager().getThreat(p) - before;
                m_threat = main > 0 ? int64(gained * 100.0f / float(main) + 0.5f) : -1;
                Strike(*p, *camel, kRuneStrikeOff, OFF_ATTACK, m_off, m_offLanded);
                m_done = true;
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps) || !m_done)
                {
                    return "BUG(the step did not run)";
                }
                if (!m_hands)
                {
                    return "INVALID(his two one-handers did not hold)";
                }
                if (!m_mainLanded || !m_offLanded)
                {
                    return "INVALID(Rune Strike or its off hand did not land)";
                }
                std::string const value = "main=" + std::to_string(m_main) + ",off=" + std::to_string(m_off) +
                                          ",threat=" + std::to_string(m_threat);
                bool const ok = m_main == 180 && m_off == 90 && m_threat == 150;
                std::string const detail = "Rune Strike gains 18% of attack power, its off hand 9%, and its threat is "
                                           "one and a half times its damage";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kRuneStrike = 56815;
            static constexpr uint32 kRuneStrikeOff = 66217;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr int32 kAddedAttackPower = 60000;      ///< large, so that whole-number cuts do not show
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            /// The damage of `spell` of `p` on the Camel; `share`: that damage less 180% of the held damage of `hand`,
            /// in thousandths of his attack power, to the nearest. `landed`: the strike sent its damage line and dealt.
            int64 Strike(Player& p, Creature& camel, uint32 spell, WeaponAttackType hand, int64& share, bool& landed)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                NoArmor(camel);
                uint32 const held = HoldWeaponDamage(p, hand);
                ReadyCast(p, spell);
                p.Auras().ModifyAuraState(AURA_STATE_DEFENSE, true);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                p.CastSpell(&camel, spell, true);
                DropForced();
                p.Combat().AttackStop();
                int64 const damage = int64(kCamelHealth) - int64(camel.GetHealth());
                landed = HitsSince(m_rec, from, spell) == 1 && damage > 0;
                double const power = double(p.GetTotalAttackPowerValue(BASE_ATTACK));
                double const part = power > 0.0 ? (double(damage) - 1.8 * double(held)) * 1000.0 / power : -1.0;
                share = int64(part + (part < 0.0 ? -0.5 : 0.5));
                m_rec.Note("strike " + U(spell) + ": damage " + std::to_string(damage) + ", held weapon damage " +
                           U(held) + ", attack power " + U(uint32(power)));
                return damage;
            }

            int64 m_main = -1;
            int64 m_off = -1;
            int64 m_threat = -1;
            bool m_hands = false;
            bool m_mainLanded = false;
            bool m_offLanded = false;
            bool m_done = false;
        };
    }

    void RegisterDeathKnightRuneStrikeScenarios(Runner& r)
    {
        r.Register(new DeathKnightRuneStrike());
    }
}
