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
#include "entities/unit/UnitCombat.h"
#include "maps/Map.h"

#include <cmath>
#include <string>
#include <vector>

/**
 * @file ScenariosDeathKnightAntiMagicZone.cpp
 * @brief The scenario of Anti-Magic Zone (2351): the zone's health, what it takes of magic blows, its end and that its
 * loss of health starts no fight.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2351 `deathknight-anti-magic-zone`: a level 85 human death knight, a friendly priest in his group beside him
         * and a Camel three yards ahead. Two steps, 2.5 s apart:
         *  0. the friend joins him and he casts Anti-Magic Zone 51052 by a triggered cast;
         *  1. the zone read (its health against his attack power), the Camel's Fire Blast 20623 at him, whether the
         *     zone is in combat, a white swing of the Camel at him; then the zone's health set to 100 and a Fire Blast
         *     at him and one at the friend with no update between. The read of the step looks for the zone again.
         *
         * `power=<tenths of attack power above 10000 health>,share=<percent>,last=<yes|no>,fight=<yes|no>,
         * gone=<yes|no>,melee=<percent>`. OK at `power=20,share=75,last=yes,fight=no,gone=yes,melee=0`: twice his
         * attack power in health, 75 percent of magic blows (of both last ones too), no fight from the health it pays,
         * gone at its next update and nothing of a white swing.
         */
        class DeathKnightAntiMagicZone : public DeathKnightProofScenario
        {
        public:
            DeathKnightAntiMagicZone()
                : DeathKnightProofScenario("deathknight-anti-magic-zone", 2351, "antiMagicZone") {}

        protected:
            bool TakesDamage() const override { return true; }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, Wait(kEveryMs)); }

            std::vector<SpellPrint> Prints() const override
            {
                return DeathKnightPrints({
// 51052: 26 fields, fnv 51e01169
{ 51052, { { "eff0.present", 1 }, { "eff0.Effect", 28 }, { "eff0.EffectBasePoints", 10000 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 26 }, { "eff0.EffectMiscValue_0", 28306 }, { "eff0.EffectMiscValue_1", 121 }, { "eff0.ImplicitTarget_0", 18 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50461: 26 fields, fnv f1fb785e
{ 50461, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 69 }, { "eff0.EffectBasePoints", 75 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectRadiusIndex_0", 37 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 20623: 26 fields, fnv 0148e676
{ 20623, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1079 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 241 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (!p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    if (!atRead)
                    {
                        m_friend = FriendCaster(CLASS_PRIEST);
                        p->CastSpell(p, kZone, true);
                    }
                    return;
                }
                if (atRead)
                {
                    Creature* zone = p->GetMap()->GetAnyTypeCreature(m_zone);
                    m_gone = !zone || !zone->IsAlive();
                    GroupBreak(*p);
                    return;
                }
                Act(*p, *camel);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged)
                {
                    return "INVALID(the zone or its aura did not stand, it regenerates, or a blow was not logged)";
                }
                std::string const value = "power=" + std::to_string(m_power) + ",share=" + std::to_string(m_share) +
                                          ",last=" + Word(m_last) + ",fight=" + Word(m_fight) + ",gone=" +
                                          Word(m_gone) + ",melee=" + std::to_string(m_melee);
                bool const ok = value == "power=20,share=75,last=yes,fight=no,gone=yes,melee=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "twice his attack power in health, 75 percent of magic damage, the emptying blow whole, no "
                       "fight)";
            }

        private:
            /// The second step's act: the reads of the zone and the blows.
            void Act(Player& p, Creature& camel)
            {
                SpellAuraHolder const* held = p.Auras().GetSpellAuraHolder(kZoneAura);
                m_zone = held ? held->GetCasterGuid() : ObjectGuid();
                Creature* zone = held ? p.GetMap()->GetAnyTypeCreature(m_zone) : NULL;
                float const attackPower = p.GetTotalAttackPowerValue(BASE_ATTACK);
                if (!zone || !m_friend || !m_friend->Auras().HasAura(kZoneAura) || zone->IsRegeneratingHealth() ||
                    attackPower <= 0.0f)
                {
                    return;
                }
                uint32 const health = zone->GetMaxHealth();
                m_power = int64(std::lround((double(health) - kClientHealth) * 10.0 / attackPower));

                m_share = Cut(p, camel, p);
                m_fight = zone->IsInCombat();

                p.SetHealth(p.GetMaxHealth());
                StagedWarriorScenario::CamelSwing const swing =
                    StagedWarriorScenario::CamelSwingsAt(camel, p, Combat::ForcedOutcome::Hit, m_rec);
                int64 const swung = swing.damage + swing.absorbed;
                m_melee = swung > 0 ? (swing.absorbed * 100 + swung / 2) / swung : -1;

                zone->SetHealth(kLastHealth);
                int64 const his = Cut(p, camel, p);
                int64 const hers = Cut(p, camel, *m_friend);
                m_last = his == 75 && hers == 75;

                m_staged = m_share >= 0 && his >= 0 && hers >= 0 && swing.answered && m_melee >= 0;
                m_rec.Note("zone health " + U(health) + ", attack power " + U(uint32(attackPower)) +
                           ", cut of the first blow " + std::to_string(m_share) + ", of the last two " +
                           std::to_string(his) + "/" + std::to_string(hers) + ", of the swing " +
                           std::to_string(m_melee) + ", zone in combat " + Word(m_fight));
            }

            /// The percent the absorbs took of the Camel's Fire Blast at `victim`, from its damage log; -1 without one.
            int64 Cut(Player& p, Creature& camel, Player& victim)
            {
                victim.SetHealth(victim.GetMaxHealth());
                size_t const from = m_rec.Packets().size();
                EnemyCastsAt(camel, victim, kFireBlast);
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog hit;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), hit) &&
                        hit.spell == kFireBlast && hit.target == victim.GetObjectGuid().GetRawValue())
                    {
                        int64 const whole = int64(hit.damage) + int64(hit.absorb);
                        return whole > 0 ? (int64(hit.absorb) * 100 + whole / 2) / whole : -1;
                    }
                }
                m_rec.Note("no damage line of the blow at " + std::string(&victim == &p ? "him" : "the friend"));
                return -1;
            }

            static constexpr uint32 kZone = 51052;
            static constexpr uint32 kZoneAura = 50461;
            static constexpr uint32 kFireBlast = 20623;
            static constexpr uint32 kClientHealth = 10000;
            static constexpr uint32 kLastHealth = 100;
            static constexpr uint32 kEveryMs = 2500;
            static constexpr size_t kSteps = 2;

            Player* m_friend = NULL;
            ObjectGuid m_zone;
            int64 m_power = -1;
            int64 m_share = -1;
            int64 m_melee = -1;
            bool m_last = false;
            bool m_fight = false;
            bool m_gone = false;
            bool m_staged = false;
        };
    }

    void RegisterDeathKnightAntiMagicZoneScenarios(Runner& r)
    {
        r.Register(new DeathKnightAntiMagicZone());
    }
}
