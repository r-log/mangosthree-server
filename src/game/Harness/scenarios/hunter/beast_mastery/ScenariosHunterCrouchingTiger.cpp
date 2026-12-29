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

/**
 * @file ScenariosHunterCrouchingTiger.cpp
 * @brief Scenario of Crouching Tiger, Hidden Chimera: what a hit on the hunter takes off Disengage and Deterrence.
 */

#include "Harness/scenarios/hunter/beast_mastery/HunterBeastHelpers.h"
#include "Harness/Trace.h"
#include "Opcodes.h"
#include "spells/SpellCooldownMgr.h"
#include "Utilities/WorldClock.h"

#include <ctime>
#include <string>
#include <vector>

// Scenario block 2830 on.

namespace Harness
{
    namespace
    {
        constexpr uint32 kCrouchingTiger = 82899;
        constexpr uint32 kDisengage = 781;
        constexpr uint32 kDeterrence = 19263;
        constexpr uint32 kShadowBolt = 686;
        constexpr uint32 kCorruption = 172;
        constexpr uint32 kShield = 17;                      ///< Power Word: Shield, an absorb

        /**
         * S2845 `hunter-crouching-tiger`: a Beast Mastery hunter with Crouching Tiger, Hidden Chimera rank 2 (82899),
         * Disengage and Deterrence cooling down, before a Camel. Each step puts both cooldowns anew and reads the
         * seconds taken off Disengage and Deterrence: a swing that hits; a Shadow Bolt; two swings at once; a swing he
         * dodges; a Shadow Bolt that his Power Word: Shield absorbs whole; then, with Corruption on him, a step in
         * which only its tick strikes him.
         * `melee=<s>/<s>,spell=...,pair=...,dodge=...,shield=...,tick=...`.
         * BUG `melee=0/0,spell=0/0,pair=0/0,dodge=0/0,shield=0/0,tick=0/0`;
         * OK `melee=4/0,spell=0/8,pair=4/0,dodge=0/0,shield=0/8,tick=0/0`. The OK value needs the talent's
         * spell_proc_event row.
         */
        class HunterCrouchingTiger : public BeastScenario
        {
        public:
            HunterCrouchingTiger() : BeastScenario("hunter-crouching-tiger", 2845, "hunterCrouchingTiger") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<uint32> BeastTalents() const override { return { kCrouchingTiger }; }

            std::vector<SpellPrint> Prints() const override
            {
                return BeastPrints(FAMILY_WOLF, {
// 17: 26 fields, fnv bff13de9
{ 17, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 686: 26 fields, fnv 6ec63164
{ 686, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1061226021 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 172: 49 fields, fnv d737c349
{ 172, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectBonusCoefficient", 1043609944 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            uint32 StepCount() const override { return 8; }

            /// Three seconds a step, so that the talent's two have passed since the step before, and read at its end, when
            /// the bolt has flown; four for the step that puts Corruption on him, whose second tick then falls inside the
            /// last step.
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(StepCount(), WaitRead(3000, 2700));
                steps[6] = WaitRead(4000, 3700);
                return steps;
            }

            void Act(Pet& pet, Creature& camel, uint32 k) override
            {
                Player* him = StagedPlayer();
                if (!him)
                {
                    return;
                }
                SetVictim(pet, NULL);
                him->SetHealth(him->GetMaxHealth());
                m_base = WorldClock::NowUnixMs();
                Cool(*him, kDisengage, kDisengageSeconds);
                Cool(*him, kDeterrence, kDeterrenceSeconds);
                m_from = m_rec.Packets().size();
                switch (k)
                {
                    case 1:
                        Swing(*him, camel, Combat::ForcedOutcome::Hit);
                        break;
                    case 2:
                        EnemyCastsAt(camel, *him, kShadowBolt);
                        break;
                    case 3:
                        Swing(*him, camel, Combat::ForcedOutcome::Hit);
                        Swing(*him, camel, Combat::ForcedOutcome::Hit);
                        break;
                    case 4:
                        Swing(*him, camel, Combat::ForcedOutcome::Dodge);
                        break;
                    case 5:
                        PutAura(him, kShield);
                        if (SpellAuraHolder* shield = him->Auras().GetSpellAuraHolder(kShield))
                        {
                            shield->GetAuraByEffectIndex(EFFECT_INDEX_0)->GetModifier()->m_amount = 10000000;
                        }
                        EnemyCastsAt(camel, *him, kShadowBolt);
                        break;
                    case 6:
                        him->Auras().RemoveAurasDueToSpell(kShield);
                        EnemyCastsAt(camel, *him, kCorruption);
                        break;
                    default:
                        break;
                }
            }

            void Read(Pet& /*pet*/, Creature& camel, uint32 k) override
            {
                Player* him = StagedPlayer();
                if (!him)
                {
                    return;
                }
                std::string const taken = Taken(*him, kDisengage, kDisengageSeconds) + "/" +
                                          Taken(*him, kDeterrence, kDeterrenceSeconds);
                switch (k)
                {
                    case 1: m_melee = taken; break;
                    case 2:
                        m_spell = taken;
                        m_struck = Hurt(camel, kShadowBolt);
                        break;
                    case 3: m_pair = taken; break;
                    case 4: m_dodge = taken; break;
                    case 5:
                        m_shield = taken;
                        m_absorbed = Hurt(camel, kShadowBolt) && him->GetHealth() == him->GetMaxHealth();
                        break;
                    case 7:
                        m_tick = taken;
                        m_ticked = Hurt(camel, kCorruption);
                        break;
                    default: break;
                }
            }

            std::string Own(St const& /*st*/) const override
            {
                EndForced();
                if (m_landed != 3 || !m_struck || !m_absorbed || !m_ticked)
                {
                    return "INVALID(swings landed " + std::to_string(m_landed) + " of 3, bolt " +
                           std::to_string(int32(m_struck)) + ", absorbed " + std::to_string(int32(m_absorbed)) +
                           ", tick " + std::to_string(int32(m_ticked)) + ")";
                }
                return Judged("melee=" + m_melee + ",spell=" + m_spell + ",pair=" + m_pair + ",dodge=" + m_dodge +
                              ",shield=" + m_shield + ",tick=" + m_tick,
                              "melee=4/0,spell=0/8,pair=4/0,dodge=0/0,shield=0/8,tick=0/0",
                              "a melee hit shortens Disengage and a spell, absorbed too, Deterrence, once in 2 "
                              "seconds; a dodged "
                              "swing and a tick shorten neither");
            }

        private:
            static constexpr time_t kDisengageSeconds = 60;
            static constexpr time_t kDeterrenceSeconds = 120;

            void Cool(Player& p, uint32 spell, time_t seconds) const
            {
                p.Casting().GetSpellCooldownMgr().AddSpellCooldown(spell, 0, m_base + int64(seconds) * 1000);
            }

            /// The seconds taken off a cooldown put at `m_base`, whatever time has passed since.
            std::string Taken(Player& p, uint32 spell, time_t seconds) const
            {
                return std::to_string(int64(seconds) -
                                      p.Casting().GetSpellCooldownMgr().GetSpellCooldownDelayMs(spell, m_base) / 1000);
            }

            /// Whether the Camel's `spell` has logged damage since the step began: a hit's log or a tick's.
            bool Hurt(Creature const& camel, uint32 spell) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                uint64 const caster = camel.GetObjectGuid().GetRawValue();
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    if (packets[i].payload.empty())
                    {
                        continue;
                    }
                    Trace::SpellDamageLog hit;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), hit) &&
                        hit.attacker == caster && hit.spell == spell)
                    {
                        return true;
                    }
                    Trace::PeriodicAuraLog tick;
                    if (packets[i].opcode == SMSG_PERIODICAURALOG &&
                        Trace::ReadPeriodicAuraLog(&packets[i].payload[0], packets[i].payload.size(), tick) &&
                        tick.caster == caster && tick.spell == spell)
                    {
                        return true;
                    }
                }
                return false;
            }

            /// The Camel's white swing at him with its outcome forced; a swing that hurts him is counted.
            void Swing(Player& him, Creature& camel, Combat::ForcedOutcome outcome)
            {
                uint32 const health = him.GetHealth();
                DropForced();
                Force(camel, Combat::ForcedRoll::WhiteSwing, outcome);
                CamelDamage(camel, 10);
                camel.Combat().AttackerStateUpdate(&him);
                camel.Combat().AttackStop();
                DropForced();
                him.Combat().AttackStop();
                m_landed += him.GetHealth() < health ? 1u : 0u;
            }

            int64 m_base = 0;
            size_t m_from = 0;
            uint32 m_landed = 0;
            bool m_struck = false;
            bool m_absorbed = false;
            bool m_ticked = false;
            std::string m_melee = "unread";
            std::string m_spell = "unread";
            std::string m_pair = "unread";
            std::string m_dodge = "unread";
            std::string m_shield = "unread";
            std::string m_tick = "unread";
        };
    }

    void RegisterHunterCrouchingTigerScenarios(Runner& r)
    {
        r.Register(new HunterCrouchingTiger());
    }
}
