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
#include "entities/creature/Creature.h"
#include "entities/player/Player.h"
#include "entities/unit/UnitAuras.h"
#include "entities/unit/UnitCombat.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDeathKnightBloodCakedBlade.cpp
 * @brief The scenario of Blood-Caked Blade's starts and of Blood-Caked Strike's damage (2324).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2324 `deathknight-blood-caked-blade`: Blood-Caked Blade's third rank (49628) on him, its roll forced to
         * land, a one-hander in each hand. `main`, `off` and `rune`: the damage lines of Blood-Caked Strike 50463 / its
         * off hand 61895 after a landed main-hand white swing, a landed off-hand one and a Rune Strike. `share`: 50463
         * cast triggered with none, one and two diseases of his own on the Camel, its damage in thousandths of the held
         * weapon damage, rounded down.
         *
         * Rune Strike asks for a dodge or parry of his just before, set by call. INVALID when it sent no damage line.
         *
         * OK at `main=1/0,off=0/1,rune=0/0,share=250/375/500`.
         */
        class DeathKnightBloodCakedBlade : public DeathKnightProofScenario
        {
        public:
            DeathKnightBloodCakedBlade()
                : DeathKnightProofScenario("deathknight-blood-caked-blade", 2324, "bloodCakedBlade") {}

        protected:
            void AfterStage(Player& p) override
            {
                m_hands = GiveDualWield(p);
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, float(kAddedAttackPower), true);
                PutAura(&p, kBloodCakedBlade);
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 49628: 26 fields, fnv 6c768941
{ 49628, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectTriggerSpell", 50463 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50463: 49 fields, fnv 5edfbcc1
{ 50463, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 58 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 61895: 49 fields, fnv 5edfbcc1
{ 61895, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 58 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 56815: 72 fields, fnv dfcfcfb5
{ 56815, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 180 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 55078: 49 fields, fnv 4d09f4ba
{ 55078, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1053407838 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 55095: 49 fields, fnv 2afaf84b
{ 55095, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 22 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectRealPointsPerLevel", 1050924810 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 342 }, { "eff1.EffectBasePoints", -20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 8 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                m_main = Starts(*p, *camel, Event::MainSwing);
                m_off = Starts(*p, *camel, Event::OffSwing);
                m_rune = Starts(*p, *camel, Event::RuneStrike);
                DropForcedProcs();
                std::vector<int64> shares;
                for (uint32 diseases = 0; diseases < 3; ++diseases)
                {
                    shares.push_back(Share(*p, *camel, diseases));
                }
                m_share = Slashed(shares);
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
                if (!m_runeLanded)
                {
                    return "INVALID(Rune Strike did not land)";
                }
                std::string const value = "main=" + m_main + ",off=" + m_off + ",rune=" + m_rune + ",share=" + m_share;
                bool const ok = value == "main=1/0,off=0/1,rune=0/0,share=250/375/500";
                std::string const detail = "a landed white swing of either hand starts that hand's strike, Rune Strike "
                                           "none, and the strike deals 25, 37.5 and 50% of weapon damage";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kBloodCakedBlade = 49628;
            static constexpr uint32 kStrike = 50463;
            static constexpr uint32 kStrikeOff = 61895;
            static constexpr uint32 kRuneStrike = 56815;
            static constexpr uint32 kBloodPlague = 55078;
            static constexpr uint32 kFrostFever = 55095;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr int32 kAddedAttackPower = 60000;      ///< large, so that whole-number cuts do not show
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            enum class Event { MainSwing, OffSwing, RuneStrike };

            static void Fresh(Creature& camel)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                NoArmor(camel);
            }

            /// The damage lines of the two strikes after one event, as "main/off".
            std::string Starts(Player& p, Creature& camel, Event event)
            {
                Fresh(camel);
                ReadyCast(p, kRuneStrike);
                DropForcedProcs();
                ForceProcs(p, kBloodCakedBlade, true);
                // the second special roll is the started strike's
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                size_t const from = m_rec.Packets().size();
                if (event == Event::RuneStrike)
                {
                    p.Auras().ModifyAuraState(AURA_STATE_DEFENSE, true);
                    p.CastSpell(&camel, kRuneStrike, true);
                    p.Combat().AttackStop();
                    m_runeLanded = HitsSince(m_rec, from, kRuneStrike) == 1;
                }
                else
                {
                    Force(p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    StrikeAt(p, &camel, event == Event::OffSwing ? OFF_ATTACK : BASE_ATTACK);
                }
                DropForced();
                return std::to_string(HitsSince(m_rec, from, kStrike)) + "/" +
                       std::to_string(HitsSince(m_rec, from, kStrikeOff));
            }

            /// 50463's damage with `diseases` of his own on the Camel, in thousandths of the held main-hand damage.
            int64 Share(Player& p, Creature& camel, uint32 diseases)
            {
                camel.Auras().RemoveAurasDueToSpell(kBloodPlague);
                camel.Auras().RemoveAurasDueToSpell(kFrostFever);
                if (diseases == 1)
                {
                    DropForced();
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    p.CastSpell(&camel, kBloodPlague, true);
                }
                else if (diseases == 2)
                {
                    PutDiseases(p, camel);
                }
                Fresh(camel);
                uint32 const held = HoldWeaponDamage(p);
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, kStrike, true);
                DropForced();
                p.Combat().AttackStop();
                int64 const damage = int64(kCamelHealth) - int64(camel.GetHealth());
                m_rec.Note("50463 with " + U(diseases) + " diseases: damage " + std::to_string(damage) +
                           " of held weapon damage " + U(held));
                // rounded down, with 4 ten-thousandths allowed for the whole-number cuts of the damage
                return held ? (damage * 10000 + 4 * int64(held)) / (10 * int64(held)) : -1;
            }

            std::string m_main, m_off, m_rune, m_share;
            bool m_hands = false;
            bool m_runeLanded = false;
            bool m_done = false;
        };
    }

    void RegisterDeathKnightBloodCakedBladeScenarios(Runner& r)
    {
        r.Register(new DeathKnightBloodCakedBlade());
    }
}
