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

#include <algorithm>
#include <cmath>
#include <string>
#include <vector>

/**
 * @file ScenariosHunterCriticalTicks.cpp
 * @brief What a critical strike of the hunter's periodic damage is worth, with and without Toxicology (2770).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2770 `hunter-critical-ticks`: ranged attack power 10000, a Camel without armor. Serpent Sting and Black Arrow
         * are put on it with no critical strike chance for their first tick and a sure one for the next; Explosive Shot
         * the other way round, since it ticks as it lands. Toxicology 2/2 (82833) is then cast on him and the sting and
         * the arrow are read again. Arcane Shot, the weapon's damage held, is the direct control: one hit forced
         * without and one with a critical strike. Last, Explosive Trap catches the Camel and its burn is read.
         *
         * `sting=<critical tick>,arrow=<..>,trap=<..>,explosive=<critical over normal tick, percent>,
         * tox=<sting>/<arrow>,direct=<critical over normal hit, percent>`. A normal tick is 460 + 800, 285 + 665 and
         * 29 + 546; other normal ticks read INVALID.
         *
         * BUG `sting=2520,arrow=1900,trap=1150,explosive=300,tox=3780/2850,direct=200`, OK
         * `sting=1890,arrow=1425,trap=862,explosive=200,tox=2520/1900,direct=200`: a periodic critical strike of the
         * ranged class adds 50%, talents on the bonus; a direct one adds 100%.
         */
        class HunterCriticalTicks : public HunterProofScenario
        {
        public:
            HunterCriticalTicks()
                : HunterProofScenario("hunter-critical-ticks", 2770, "hunterCriticalTicks") {}

        protected:
            std::vector<uint32> KitSpells() const override
            {
                return { kSting, kArrow, kExplosive, kArcane, kTrap };
            }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, WaitRead(kStepMs, kReadMs)); }

            std::vector<SpellPrint> Prints() const override { return HunterSurvivalPrints(); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !p || !camel)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead)
                {
                    return;
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                NoArmor(*camel);
                if (k == 0)
                {
                    m_power = HoldRangedPower(*p, kPower);
                    m_weapon = HoldRangedWeapon(*p, kWeapon);
                }
                if (m_phase < kPhases && !m_started)
                {
                    Start(*p, *camel);
                    m_started = true;
                    m_age = 0;
                }
                else if (m_phase < kPhases)
                {
                    ++m_age;
                    bool const done = m_phase == kDirect ? Direct(*p, *camel) : Ticks(*p, *camel);
                    if (done || m_age >= kPhaseSteps)
                    {
                        Finish(*camel);
                    }
                }
                if (k == kSteps - 1)
                {
                    m_rec.Note("normal ticks " + Slashed({ m_normal[0], m_normal[1], m_normal[3], m_normal[4],
                                                           m_normal[6] }) + ", " + Value());
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (m_power != kPower || m_weapon != kWeapon || m_normal[0] != 1260 || m_normal[1] != 950 ||
                    m_normal[6] != 575 || m_normal[3] != 1260 || m_normal[4] != 950)
                {
                    return "INVALID(the attack power, the weapon or a normal tick did not hold)";
                }
                bool const ok = Value() == "sting=1890,arrow=1425,trap=862,explosive=200,tox=2520/1900,direct=200";
                return Value() + (ok ? "(OK: " : "(BUG: ") + "a critical tick of the ranged class adds 50% and the "
                       "talents on that bonus, a direct hit 100%)";
            }

        private:
            static constexpr uint32 kSting = 1978;
            static constexpr uint32 kArrow = 3674;
            static constexpr uint32 kExplosive = 53301;
            static constexpr uint32 kArcane = 3044;
            static constexpr uint32 kTrap = 13813;
            static constexpr uint32 kBurn = 13812;
            static constexpr uint32 kToxicology = 82833;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr int32 kPower = 10000;
            static constexpr uint32 kWeapon = 1000;
            static constexpr uint32 kStepMs = 250;
            static constexpr uint32 kReadMs = 200;
            static constexpr uint32 kSteps = 200;
            static constexpr uint32 kPhaseSteps = 40;   ///< a phase without its two reads is left after 10 s
            /// Sting, arrow, explosive, sting and arrow under Toxicology, the direct control, the trap.
            static constexpr uint32 kPhases = 7;
            static constexpr uint32 kDirect = 5;
            static constexpr float kTrapYards = 5.0f;

            static uint32 SpellOf(uint32 phase)
            {
                uint32 const spells[kPhases] = { kSting, kArrow, kExplosive, kSting, kArrow, kArcane, kBurn };
                return spells[phase];
            }

            static void WriteCrit(Player& p, float chance)
            {
                p.SetFloatValue(PLAYER_RANGED_CRIT_PERCENTAGE, chance);
                p.SetFloatValue(PLAYER_CRIT_PERCENTAGE, chance);
            }

            /// The phase's spell put on the Camel.
            void Start(Player& p, Creature& camel)
            {
                uint32 const spell = SpellOf(m_phase);
                if (m_phase == 3)
                {
                    p.CastSpell(&p, kToxicology, true);
                }
                // Explosive Shot ticks as it lands: its first tick is the critical one
                WriteCrit(p, spell == kExplosive ? kSure : 0.0f);
                if (m_phase == 6)
                {
                    PlaceTarget(p, camel, kTrapYards);
                    ArmMagicShot(p, Combat::ForcedOutcome::Hit);
                    LandBurn(p);
                    ReadyCast(p, kTrap);
                    m_from = m_rec.Packets().size();
                    p.CastSpell(&p, kTrap, false);
                    return;
                }
                m_from = m_rec.Packets().size();
                Shot(p, camel, spell);
            }

            /// The trap's burn is a ground aura of the ranged class: its hit and each of its ticks roll to hit.
            static void LandBurn(Player& p)
            {
                for (uint32 n = 0; n < 4; ++n)
                {
                    Force(p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                }
            }

            /// `spell` cast triggered at the Camel as a shot that hits and does not crit on the spot.
            static void Shot(Player& p, Creature& camel, uint32 spell)
            {
                ReadyCast(p, spell);
                ArmShot(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, spell, true);
                DropForced();
            }

            /// One step of a periodic phase; true when a normal and a critical tick were seen.
            bool Ticks(Player& p, Creature& camel)
            {
                uint32 const spell = SpellOf(m_phase);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    Trace::PeriodicAuraLog log;
                    if (packets[i].opcode != SMSG_PERIODICAURALOG || packets[i].payload.empty() ||
                        !Trace::ReadPeriodicAuraLog(&packets[i].payload[0], packets[i].payload.size(), log) ||
                        log.caster != p.GetObjectGuid().GetRawValue() ||
                        log.target != camel.GetObjectGuid().GetRawValue() || log.spell != spell)
                    {
                        continue;
                    }
                    for (Trace::PeriodicAuraLogEntry const& entry : log.entries)
                    {
                        if (entry.aura == SPELL_AURA_PERIODIC_DAMAGE)
                        {
                            (entry.critical ? m_crit : m_normal)[m_phase] = int64(entry.amount);
                        }
                    }
                }
                m_from = packets.size();

                bool const haveNormal = m_normal[m_phase] >= 0;
                bool const haveCrit = m_crit[m_phase] >= 0;
                if (spell == kExplosive)
                {
                    WriteCrit(p, haveCrit ? 0.0f : kSure);
                }
                else
                {
                    WriteCrit(p, haveNormal ? kSure : 0.0f);
                }
                if (m_phase == 6)
                {
                    DropForced();
                    LandBurn(p);
                }
                return haveNormal && haveCrit;
            }

            /// One step of the direct control: the hit without a critical strike, then the one with it.
            bool Direct(Player& p, Creature& camel)
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog log;
                    if (packets[i].opcode != SMSG_SPELLNONMELEEDAMAGELOG || packets[i].payload.empty() ||
                        !Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), log) ||
                        log.attacker != p.GetObjectGuid().GetRawValue() || log.spell != kArcane)
                    {
                        continue;
                    }
                    ((log.hitInfo & 0x2) ? m_crit : m_normal)[kDirect] = int64(log.damage);
                }
                m_from = packets.size();
                if (m_normal[kDirect] >= 0 && m_crit[kDirect] < 0 && !m_critShot)
                {
                    m_critShot = true;
                    ReadyCast(p, kArcane);
                    ArmShotCrit(p, Combat::ForcedOutcome::Hit);
                    p.CastSpell(&camel, kArcane, true);
                    DropForced();
                }
                return m_normal[kDirect] >= 0 && m_crit[kDirect] >= 0;
            }

            /// The phase's aura off the Camel and the next phase next step.
            void Finish(Creature& camel)
            {
                camel.Auras().RemoveAurasDueToSpell(SpellOf(m_phase));
                ++m_phase;
                m_started = false;
            }

            int64 Percent(uint32 phase) const
            {
                return m_normal[phase] > 0 && m_crit[phase] >= 0
                           ? int64(std::floor(100.0 * double(m_crit[phase]) / double(m_normal[phase]) + 0.5))
                           : -1;
            }

            std::string Value() const
            {
                return "sting=" + std::to_string(m_crit[0]) + ",arrow=" + std::to_string(m_crit[1]) +
                       ",trap=" + std::to_string(m_crit[6]) + ",explosive=" + std::to_string(Percent(2)) +
                       ",tox=" + Slashed({ m_crit[3], m_crit[4] }) + ",direct=" + std::to_string(Percent(kDirect));
            }

            static constexpr float kSure = 150.0f;

            uint32 m_phase = 0;
            uint32 m_age = 0;
            bool m_started = false;
            bool m_critShot = false;
            int32 m_power = 0;
            uint32 m_weapon = 0;
            size_t m_from = 0;
            int64 m_normal[kPhases] = { -1, -1, -1, -1, -1, -1, -1 };
            int64 m_crit[kPhases] = { -1, -1, -1, -1, -1, -1, -1 };
        };
    }

    void RegisterHunterCriticalTicksScenarios(Runner& r)
    {
        r.Register(new HunterCriticalTicks());
    }
}
