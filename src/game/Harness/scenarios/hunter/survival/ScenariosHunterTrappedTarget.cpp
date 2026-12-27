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

#include "Harness/scenarios/hunter/survival/HunterSurvivalPrints.h"
#include "entities/player/PlayerRegistry.h"
#include "entities/unit/UnitCasting.h"

#include <cmath>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterTrappedTarget.cpp
 * @brief Point of No Escape's critical strike chance on a trapped target (2771) and Counterattack's attack power
 * (2772).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2771 `hunter-point-of-no-escape`: Point of No Escape 2/2 (53299) cast on him, no critical strike chance of
         * his own. Ice Trap catches the Camel; the amount of its critical strike aura is read and then raised to 100, so
         * that nothing is left to chance. His Arcane Shot, a second hunter's, a tick of his Serpent Sting and his Auto
         * Shot are read. Then the same with Freezing Trap and one Arcane Shot, which breaks the ice, and one more shot
         * on the Camel outside any trap.
         *
         * `amount=<ice>/<freezing>,ice=<Arcane>/<tick>/<Auto>,freeze=<Arcane>,mate=<the second hunter's Arcane>,
         * outside=<Arcane>`, 1 for a critical strike. BUG `amount=6/6,ice=0/0/0,freeze=0,mate=0,outside=0`, OK
         * `amount=6/6,ice=1/1/1,freeze=1,mate=0,outside=0`: the chance counts for every ranged attack and tick of his on
         * the trapped target.
         */
        class HunterPointOfNoEscape : public HunterProofScenario
        {
        public:
            HunterPointOfNoEscape()
                : HunterProofScenario("hunter-point-of-no-escape", 2771, "hunterPointOfNoEscape") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kIceTrap, kFreezingTrap, kArcane, kSting }; }

            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps, WaitRead(kStepMs, kReadMs));
                steps[kStingStep] = WaitRead(kTickStepMs, kTickReadMs);
                return steps;
            }

            std::vector<SpellPrint> Prints() const override { return HunterSurvivalPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                NoArmor(*camel);
                WriteNoCrit(*p);
                if (k == 0 && !atRead)
                {
                    Player* const friendly = FriendCaster(CLASS_HUNTER);
                    if (friendly)
                    {
                        m_mateGuid = friendly->GetObjectGuid();
                        friendly->learnSpell(kBows, false);
                        m_armed = GiveRanged(*friendly, kBow) != NULL;
                    }
                }
                Player* const mate = sPlayerRegistry.Find(m_mateGuid);
                if (!mate)
                {
                    return;
                }
                WriteNoCrit(*mate);

                if (!atRead)
                {
                    Act(k, *p, *mate, *camel);
                }
                else
                {
                    Read(k, *p, *mate, *camel);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (!m_armed || m_hit[0] < 0 || m_hit[1] < 0 || m_hit[2] < 0 || m_hit[3] < 0 || m_hit[4] < 0 ||
                    m_hit[5] < 0)
                {
                    return "INVALID(the second hunter, a trap, a shot or the tick did not come)";
                }
                bool const ok = Value() == "amount=6/6,ice=1/1/1,freeze=1,mate=0,outside=0";
                return Value() + (ok ? "(OK: " : "(BUG: ") + "Point of No Escape's chance counts for every ranged "
                       "attack and tick of his on the trapped target)";
            }

        private:
            static constexpr uint32 kSting = 1978;
            static constexpr uint32 kArcane = 3044;
            static constexpr uint32 kAuto = 75;
            static constexpr uint32 kEscape = 53299;
            static constexpr uint32 kIceTrap = 13809;
            static constexpr uint32 kIce = 13810;
            static constexpr uint32 kFreezingTrap = 1499;
            static constexpr uint32 kFrozen = 3355;
            static constexpr uint32 kBows = 264;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr int32 kRaised = 100;
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kReadMs = 2300;
            static constexpr uint32 kTickStepMs = 4000;     ///< past the sting's first tick
            static constexpr uint32 kTickReadMs = 3800;
            static constexpr uint32 kStingStep = 4;
            static constexpr uint32 kSteps = 9;
            static constexpr float kTrapYards = 5.0f;
            static constexpr float kShotYards = 9.0f;       ///< inside the ice, past the bow's minimum range
            static constexpr float kFarYards = 25.0f;

            static void WriteNoCrit(Player& p)
            {
                p.SetFloatValue(PLAYER_RANGED_CRIT_PERCENTAGE, 0.0f);
                p.SetFloatValue(PLAYER_CRIT_PERCENTAGE, 0.0f);
            }

            /// The next ranged shot of `p` lands; its critical strike is left to the chance.
            static void LandNext(Player& p)
            {
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                Force(p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
            }

            /// `spell` cast triggered by `p` at the Camel, landing.
            void Shot(Player& p, Creature& camel, uint32 spell)
            {
                m_from = m_rec.Packets().size();
                ReadyCast(p, spell);
                LandNext(p);
                p.CastSpell(&camel, spell, true);
            }

            /// The chance of effect `eff` of `spell` on the Camel read, then raised to 100; -1 when he does not hold it.
            static int32 Raise(Creature& camel, uint32 spell, SpellEffectIndex eff)
            {
                SpellAuraHolder* holder = camel.Auras().GetSpellAuraHolder(spell);
                Aura* aura = holder ? holder->GetAuraByEffectIndex(eff) : NULL;
                if (!aura)
                {
                    return -1;
                }
                int32 const amount = aura->GetModifier()->m_amount;
                aura->GetModifier()->m_amount = kRaised;
                return amount;
            }

            void Act(uint32 k, Player& p, Player& mate, Creature& camel)
            {
                if (k == 0)
                {
                    p.CastSpell(&p, kEscape, true);
                    PlaceTarget(p, camel, kTrapYards);
                    ArmMagicShot(p, Combat::ForcedOutcome::Hit);
                    ReadyCast(p, kIceTrap);
                    p.CastSpell(&p, kIceTrap, false);
                }
                else if (k == 1)
                {
                    m_amount[0] = Raise(camel, kIce, EFFECT_INDEX_2);
                    PlaceTarget(p, camel, kShotYards);
                }
                else if (k == 2)
                {
                    Shot(p, camel, kArcane);
                }
                else if (k == 3)
                {
                    Shot(mate, camel, kArcane);
                }
                else if (k == kStingStep)
                {
                    Shot(p, camel, kSting);
                }
                else if (k == 5)
                {
                    camel.Auras().RemoveAurasDueToSpell(kSting);
                    m_from = m_rec.Packets().size();
                    LandNext(p);
                    StartAutoShot(p, camel);
                }
                else if (k == 6)
                {
                    p.Casting().RemoveDynObject(kIce);
                    camel.Auras().RemoveAurasDueToSpell(kIce);
                    PlaceTarget(p, camel, kTrapYards);
                    ArmMagicShot(p, Combat::ForcedOutcome::Hit);
                    ReadyCast(p, kFreezingTrap);
                    p.CastSpell(&p, kFreezingTrap, false);
                }
                else if (k == 7)
                {
                    m_amount[1] = Raise(camel, kFrozen, EFFECT_INDEX_1);
                    PlaceTarget(p, camel, kFarYards);
                    Shot(p, camel, kArcane);
                }
                else if (k == 8)
                {
                    camel.Auras().RemoveAurasDueToSpell(kFrozen);
                    Shot(p, camel, kArcane);
                }
            }

            void Read(uint32 k, Player& p, Player& mate, Creature& camel)
            {
                if (k == 2)
                {
                    m_hit[0] = Critical(p, kArcane);
                }
                else if (k == 3)
                {
                    m_hit[3] = Critical(mate, kArcane);
                }
                else if (k == kStingStep)
                {
                    m_hit[1] = CriticalTick(p, camel);
                }
                else if (k == 5)
                {
                    m_hit[2] = Critical(p, kAuto);
                    StopAutoShot(p);
                }
                else if (k == 7)
                {
                    m_hit[4] = Critical(p, kArcane);
                }
                else if (k == 8)
                {
                    m_hit[5] = Critical(p, kArcane);
                    DropForced();
                    m_rec.Note(Value());
                    GroupBreak(p);
                }
            }

            /// Whether the first hit of `spell` by `by` since the act was critical; -1 when there was none.
            int32 Critical(Player const& by, uint32 spell) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) &&
                        log.attacker == by.GetObjectGuid().GetRawValue() && log.spell == spell)
                    {
                        return (log.hitInfo & 0x2) ? 1 : 0;
                    }
                }
                return -1;
            }

            /// Whether the first tick of his sting on the Camel since the act was critical; -1 when there was none.
            int32 CriticalTick(Player const& p, Creature const& camel) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    Trace::PeriodicAuraLog log;
                    if (packets[i].opcode != SMSG_PERIODICAURALOG || packets[i].payload.empty() ||
                        !Trace::ReadPeriodicAuraLog(&packets[i].payload[0], packets[i].payload.size(), log) ||
                        log.caster != p.GetObjectGuid().GetRawValue() ||
                        log.target != camel.GetObjectGuid().GetRawValue() || log.spell != kSting)
                    {
                        continue;
                    }
                    for (Trace::PeriodicAuraLogEntry const& entry : log.entries)
                    {
                        if (entry.aura == SPELL_AURA_PERIODIC_DAMAGE)
                        {
                            return entry.critical ? 1 : 0;
                        }
                    }
                }
                return -1;
            }

            std::string Value() const
            {
                return "amount=" + Slashed({ m_amount[0], m_amount[1] }) +
                       ",ice=" + Slashed({ m_hit[0], m_hit[1], m_hit[2] }) + ",freeze=" + std::to_string(m_hit[4]) +
                       ",mate=" + std::to_string(m_hit[3]) + ",outside=" + std::to_string(m_hit[5]);
            }

            ObjectGuid m_mateGuid;
            bool m_armed = false;
            size_t m_from = 0;
            int32 m_amount[2] = { -1, -1 };
            /// On the ice his Arcane Shot, sting tick and Auto Shot, the mate's shot; his on the frozen and the free one.
            int32 m_hit[6] = { -1, -1, -1, -1, -1, -1 };
        };

        /**
         * S2772 `hunter-counterattack-power`: a polearm, melee attack power brought to 5000, ranged attack power held at
         * 20000, the parry state set, a forced hit without a critical strike.
         *
         * `hit=<damage>`. BUG `hit=4321`, OK `hit=1321`: 321 and 0.2 of the melee attack power, `$AP` in its text.
         */
        class HunterCounterattackPower : public HunterProofScenario
        {
        public:
            HunterCounterattackPower()
                : HunterProofScenario("hunter-counterattack-power", 2772, "hunterCounterattackPower") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kCounterattack }; }

            std::vector<Step> Steps() const override { return std::vector<Step>(1, WaitRead(1500, 1200)); }

            std::vector<SpellPrint> Prints() const override { return HunterSurvivalPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= 1 || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!atRead)
                {
                    m_armed = GiveMelee(*p, kPolearm) != NULL;
                    m_ranged = HoldRangedPower(*p, kRanged);
                    m_melee = HoldMeleePower(*p, kMelee);
                    PlaceTarget(*p, *camel, 3.0f);
                    camel->SetMaxHealth(kCamelHealth);
                    camel->SetHealth(kCamelHealth);
                    NoArmor(*camel);
                    p->Auras().ModifyAuraState(AURA_STATE_HUNTER_PARRY, true);
                    m_from = m_rec.Packets().size();
                    ReadyCast(*p, kCounterattack);
                    ArmShot(*p, Combat::ForcedOutcome::Hit);
                    p->CastSpell(camel, kCounterattack, false);
                    return;
                }
                DropForced();
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) &&
                        log.attacker == p->GetObjectGuid().GetRawValue() && log.spell == kCounterattack)
                    {
                        m_damage = int64(log.damage);
                    }
                }
                m_rec.Note("melee " + std::to_string(m_melee) + ", ranged " + std::to_string(m_ranged) + ", refusal " +
                           RefusalName(CastFailedResult(k, kCounterattack)));
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (!m_armed || m_melee != kMelee || m_ranged != kRanged || m_damage < 0)
                {
                    return "INVALID(the polearm, an attack power or the strike did not hold)";
                }
                std::string const value = "hit=" + std::to_string(m_damage);
                bool const ok = value == "hit=1321";
                return value + (ok ? "(OK: " : "(BUG: ") + "Counterattack takes 0.2 of melee attack power)";
            }

        private:
            static constexpr uint32 kCounterattack = 19306;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr int32 kMelee = 5000;
            static constexpr int32 kRanged = 20000;

            /// His melee attack power brought to `total` by a flat modifier, as HoldRangedPower does for the ranged.
            static int32 HoldMeleePower(Player& p, int32 total)
            {
                float const by = 1.0f + p.GetFloatValue(UNIT_FIELD_ATTACK_POWER_MULTIPLIER);
                float const delta = std::floor((float(total) - p.GetTotalAttackPowerValue(BASE_ATTACK)) / by + 0.5f);
                p.HandleStatModifier(UNIT_MOD_ATTACK_POWER, TOTAL_VALUE, delta, true);
                return int32(p.GetTotalAttackPowerValue(BASE_ATTACK) + 0.5f);
            }

            bool m_armed = false;
            size_t m_from = 0;
            int32 m_melee = 0;
            int32 m_ranged = 0;
            int64 m_damage = -1;
        };
    }

    void RegisterHunterTrappedTargetScenarios(Runner& r)
    {
        r.Register(new HunterPointOfNoEscape());
        r.Register(new HunterCounterattackPower());
    }
}
