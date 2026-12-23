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

#include "Harness/StagedCasterScenario.h"
#include "Harness/scenarios/priest/PriestScenarioHelpers.h"
#include "Opcodes.h"

#include <string>
#include <vector>

/**
 * @file ScenariosPriestRenew.cpp
 * @brief The priest's Renew scenario, order 1201: a heal over time's tick is cut by the heal absorbs of the unit it
 * heals, not of the unit that cast it, with Renew's tick set by call and the Camel holding a heal absorb.
 */

namespace Harness
{
    using namespace PriestScenarios;

    namespace
    {
        /**
         * S1201 `priest-hot-heal-absorb`: a heal over time's tick is cut by the heal absorbs of the unit it heals,
         * not of the unit that cast it. The Camel's health is set to half its maximum, then put on it by call:
         * Necrotic Strike (73975, its effect 0 a heal absorb) at kHealAbsorb, its own, and his Renew (139), its tick
         * set to kRenewTick, for Renew's 12 s. First his spell crit is taken to none: Increased Critical Spell (23434)
         * cast on him at -kCritAuraPoints, so Renew's tick cannot crit. Steps:
         *  1. the Camel's health at 50%, the crit aura put on him and the two auras on the Camel at it;
         *  2. a wait of kTickWaitMs, whose windows hold Renew's first tick (its period is 3 s, its first tick a period
         *     after it is put);
         *  3. a wait, for the read after that tick.
         *
         * `hotHealAbsorb`: `tick=<healed>/<absorbed>,left=<Necrotic Strike's amount at step 3's read; -1 for none>` of
         * the first 139 tick log his Renew sent on the Camel in steps 1-2's windows (`none` when none came). OK when
         * the crit aura and both auras were put, the tick healed kRenewTick - kHealAbsorbTaken and absorbed
         * kHealAbsorbTaken, and the heal absorb left kHealAbsorb - kHealAbsorbTaken.
         */
        class PriestHotHealAbsorb : public PriestAbsorbScenario
        {
        public:
            PriestHotHealAbsorb() : PriestAbsorbScenario("priest-hot-heal-absorb", 1201, "hotHealAbsorb") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override
            {
                return { TargetHealth(50, kSwingEveryMs), Wait(kTickWaitMs), Wait(kSwingEveryMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return {
                    // 23434: 26 fields
                    { 23434, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 139: 26 fields
                    { 139, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040590045 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    // 73975: 72 fields
                    { 73975, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 301 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 100 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 216 }, { "eff2.EffectBasePoints", -30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
                };
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* target) override
            {
                Seen& seen = st.seen[k];
                if (!atRead)
                {
                    if (k == kPutStep)
                    {
                        int32 noCrit = -kCritAuraPoints;
                        p->CastCustomSpell(p, kCritAura, &noCrit, NULL, NULL, true);
                        seen.reads["noCrit"] = AmountOf(p, kCritAura);
                        PutWithAmount(target, kNecroticStrike, kAuraMs, kHealAbsorb);
                        PutWithAmount(target, kRenew, kRenewMs, kRenewTick, p);
                        seen.reads["putAbsorb"] = AmountOf(target, kNecroticStrike);
                        seen.reads["putTick"] = AmountOf(target, kRenew);
                        m_rec.Note("put on the Camel: " + U(kNecroticStrike) + " " + HolderOf(target, kNecroticStrike) +
                                   ", absorbing " + std::to_string(AmountOf(target, kNecroticStrike)) + "; his " +
                                   U(kRenew) + " " + HolderOf(target, kRenew) + ", ticking " +
                                   std::to_string(AmountOf(target, kRenew)) + "; the Camel's health " +
                                   U(target->GetHealth()) + " of " + U(target->GetMaxHealth()));
                    }
                    return;
                }
                seen.reads["absorb"] = AmountOf(target, kNecroticStrike);
                m_rec.Note("on the Camel: " + U(kNecroticStrike) + " absorbing " +
                           std::to_string(AmountOf(target, kNecroticStrike)) + " (-1 for none); its health " +
                           U(target->GetHealth()));
            }

            std::string Own(St const& st) const override
            {
                if (st.steps.size() != kSteps)
                {
                    return "BUG(" + U(st.steps.size()) + " steps, " + U(uint32(kSteps)) + " wanted)";
                }
                const uint64 self = st.player.GetRawValue();
                const uint64 camel = st.target.GetRawValue();
                bool ticked = false;
                uint32 healed = 0, absorbed = 0;
                const uint32 steps[] = { kPutStep, kTickStep };
                for (uint32 k : steps)
                {
                    std::vector<Recorder::Seen const*> packets = StepPackets(k);
                    for (size_t i = 0; i < packets.size() && !ticked; ++i)
                    {
                        Trace::PeriodicAuraLog log;
                        if (packets[i]->opcode != SMSG_PERIODICAURALOG || packets[i]->payload.empty() ||
                            !Trace::ReadPeriodicAuraLog(&packets[i]->payload[0], packets[i]->payload.size(), log) ||
                            log.spell != kRenew || log.caster != self || log.target != camel || log.entries.empty())
                        {
                            continue;
                        }
                        ticked = true;
                        healed = log.entries[0].amount;
                        absorbed = log.entries[0].absorb;
                    }
                }
                const bool put = Kept(st, kPutStep, "noCrit") == -int64(kCritAuraPoints) &&
                                 Kept(st, kPutStep, "putAbsorb") == kHealAbsorb &&
                                 Kept(st, kPutStep, "putTick") == kRenewTick;
                const int64 left = Kept(st, kAfterTickStep, "absorb");
                const uint32 taken = uint32(kHealAbsorbTaken);
                const bool ok = put && ticked && healed == uint32(kRenewTick) - taken && absorbed == taken &&
                                left == int64(kHealAbsorb) - int64(taken);
                const std::string tick = ticked ? U(healed) + "/" + U(absorbed) : std::string("none");
                const std::string value = "tick=" + tick + ",left=" + std::to_string(left);
                const std::string detail =
                    std::string("the auras ") + (put ? "put" : "not put at their amounts") + "; wanted tick=" +
                    U(uint32(kRenewTick) - taken) + "/" + U(taken) + ",left=" +
                    std::to_string(int64(kHealAbsorb) - int64(taken)) +
                    ": the Camel's heal absorb takes the tick, his own holds none";
                return value + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kRenew = 139;
            static constexpr uint32 kNecroticStrike = 73975;
            static constexpr int32 kRenewMs = 12000;
            static constexpr int32 kRenewTick = 1000;
            static constexpr int32 kHealAbsorb = 1500;
            static constexpr int32 kHealAbsorbTaken = kRenewTick < kHealAbsorb ? kRenewTick : kHealAbsorb;
            static constexpr uint32 kTickWaitMs = 3500;
            static constexpr size_t kSteps = 3;
            static constexpr uint32 kPutStep = 0;
            static constexpr uint32 kTickStep = 1;
            static constexpr uint32 kAfterTickStep = 2;
        };
    }

    void RegisterPriestRenewScenarios(Runner& r)
    {
        r.Register(new PriestHotHealAbsorb());
    }
}
