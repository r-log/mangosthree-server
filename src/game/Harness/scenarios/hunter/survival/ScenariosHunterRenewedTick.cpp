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

#include "Harness/scenarios/hunter/HunterScenarioHelpers.h"
#include "data/dbc/DBCStores.h"
#include "entities/player/PlayerRegistry.h"

#include <string>
#include <vector>

/**
 * @file ScenariosHunterRenewedTick.cpp
 * @brief The scenario of an aura that ticks at its apply and is renewed while it runs (2775).
 */

namespace Harness
{
    namespace
    {
        /**
         * S2775 `hunter-renewed-tick`: hunter A puts Explosive Shot on the Camel and, 1.5 s later, another one, which
         * lands between the first one's second and third tick. Then a warrior puts his Rend on it and, 4.5 s later,
         * another one. Each renewal's ticks are counted from a point before it lands (Explosive Shot) or from its cast
         * (Rend), once shortly after (`now`: a tick came at the apply) and once when the aura has run out.
         *
         * `explosive=<now|late>:<ticks>,whole=<2000+rest|ms>,rend=<now|late>:<ticks>`: whether a tick came at the apply,
         * the ticks of the renewed aura in all, and whether Explosive Shot's maximum duration is its 2 s and the time
         * the old aura had left to its next tick (500 ms here, 300 to 700 read).
         *
         * OK at `explosive=now:4,whole=2000+rest,rend=now:7`: the renewed aura keeps its own tick at the apply and the
         * running one; 3 and 6 ticks come from the running tick on, a period apart.
         */
        class HunterRenewedTick : public HunterProofScenario
        {
        public:
            HunterRenewedTick() : HunterProofScenario("hunter-renewed-tick", 2775, "hunterRenewedTick") {}

        protected:
            std::vector<SpellPrint> Prints() const override
            {
                return HunterPrints({
// 53301: 26 fields, fnv 42335ac9
{ 53301, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 94009: 26 fields, fnv f803906b
{ 94009, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRecastMs), Wait(kMarkMs), WaitRead(kShotRunsMs, kNowMs), Wait(kRendRecastMs),
                         WaitRead(kRendRunsMs, kRendNowMs), Wait(kEndMs) };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                if (k == 0 && !atRead)
                {
                    Player* const warrior = FriendCaster(CLASS_WARRIOR);
                    if (!warrior)
                    {
                        m_rec.Note("the warrior was not spawned");
                        return;
                    }
                    m_warrior = warrior->GetObjectGuid();
                    HoldRangedPower(*p, kPower);
                    Explosive(*p, *camel);
                    return;
                }
                Player* const warrior = sPlayerRegistry.Find(m_warrior);
                if (!warrior)
                {
                    return;
                }
                if (k == 1 && !atRead)
                {
                    Explosive(*p, *camel);
                }
                else if (k == 2 && !atRead)
                {
                    m_from = m_rec.Packets().size();        // the second shot is still in flight
                }
                else if (k == 2)
                {
                    m_shotNow = Ticks(m_from, *p, kExplosiveShot);
                    if (SpellAuraHolder* holder = camel->Auras().GetSpellAuraHolder(kExplosiveShot, p->GetObjectGuid()))
                    {
                        m_shotRest = holder->GetAuraMaxDuration() - kShotMs;
                    }
                }
                else if (k == 3 && !atRead)
                {
                    m_shotTicks = Ticks(m_from, *p, kExplosiveShot);
                    Rend(*warrior, *camel);
                }
                else if (k == 4 && !atRead)
                {
                    SpellAuraHolder* holder = camel->Auras().GetSpellAuraHolder(kRend, m_warrior);
                    Aura const* aura = holder ? holder->GetAuraByEffectIndex(EFFECT_INDEX_0) : NULL;
                    m_rendRest = aura ? aura->GetPeriodicTimer() : -1;
                    m_from = m_rec.Packets().size();
                    Rend(*warrior, *camel);
                    holder = camel->Auras().GetSpellAuraHolder(kRend, m_warrior);
                    m_rendCarried = holder ? holder->GetAuraMaxDuration() - kRendMs : -1;
                }
                else if (k == 4)
                {
                    m_rendNow = Ticks(m_from, *warrior, kRend);
                }
                else if (k == 5 && !atRead)
                {
                    m_rendTicks = Ticks(m_from, *warrior, kRend);
                    m_rec.Note(Value());
                    GroupBreak(*p);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                if (m_rendRest <= 0 || m_rendCarried != m_rendRest)
                {
                    return "INVALID(the warrior or his two Rends did not hold: " + Value() + ")";
                }
                bool const ok = Value() == "explosive=now:4,whole=2000+rest,rend=now:7";
                return Value() + (ok ? "(OK: " : "(BUG: ") + "a renewed aura that ticks at its apply deals that tick "
                       "and the running tick of the one before)";
            }

        private:
            static constexpr uint32 kExplosiveShot = 53301;
            static constexpr uint32 kRend = 94009;
            static constexpr uint32 kHunterPassive = 87816;     ///< a spell without a speed, as the shots' trigger
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr int32 kPower = 10000;
            static constexpr int32 kShotMs = 2000;
            static constexpr int32 kRendMs = 15000;
            static constexpr uint32 kRecastMs = 1500;       ///< between the two Explosive Shots
            static constexpr uint32 kMarkMs = 350;          ///< past the first one's second tick, before the landing
            static constexpr uint32 kShotRunsMs = 3000;
            static constexpr uint32 kNowMs = 500;           ///< past the landing, before the carried tick
            static constexpr uint32 kRendRecastMs = 4500;
            static constexpr uint32 kRendRunsMs = 18500;
            static constexpr uint32 kRendNowMs = 200;
            static constexpr uint32 kEndMs = 500;
            static constexpr size_t kSteps = 6;

            ObjectGuid m_warrior;
            size_t m_from = 0;
            int64 m_shotNow = -1;
            int64 m_shotTicks = -1;
            int32 m_shotRest = -1;
            int64 m_rendNow = -1;
            int64 m_rendTicks = -1;
            int32 m_rendRest = -1;
            int32 m_rendCarried = -1;

            static void Explosive(Player& p, Creature& camel)
            {
                ReadyCast(p, kExplosiveShot);
                ArmShot(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, kExplosiveShot, true, NULL, NULL, ObjectGuid(),
                            sSpellStore.LookupEntry(kHunterPassive));
                DropForced();
            }

            static void Rend(Player& warrior, Creature& camel)
            {
                ForceCleanHit(warrior);
                warrior.CastSpell(&camel, kRend, true);
                DropForced();
            }

            /// The periodic damage logs of `spell` by `caster` since packet `from`.
            int64 Ticks(size_t from, Player const& caster, uint32 spell) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                int64 ticks = 0;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::PeriodicAuraLog log;
                    if (packets[i].opcode != SMSG_PERIODICAURALOG || packets[i].payload.empty() ||
                        !Trace::ReadPeriodicAuraLog(&packets[i].payload[0], packets[i].payload.size(), log) ||
                        log.caster != caster.GetObjectGuid().GetRawValue() || log.spell != spell)
                    {
                        continue;
                    }
                    for (Trace::PeriodicAuraLogEntry const& entry : log.entries)
                    {
                        ticks += entry.aura == SPELL_AURA_PERIODIC_DAMAGE ? 1 : 0;
                    }
                }
                return ticks;
            }

            std::string Value() const
            {
                bool const carried = m_shotRest >= 300 && m_shotRest <= 700;
                return std::string("explosive=") + (m_shotNow == 1 ? "now:" : "late:") + std::to_string(m_shotTicks) +
                       ",whole=" + (carried ? std::string("2000+rest") : std::to_string(kShotMs + m_shotRest)) +
                       ",rend=" + (m_rendNow == 1 ? "now:" : "late:") + std::to_string(m_rendTicks);
            }
        };
    }

    void RegisterHunterRenewedTickScenarios(Runner& r)
    {
        r.Register(new HunterRenewedTick());
    }
}
