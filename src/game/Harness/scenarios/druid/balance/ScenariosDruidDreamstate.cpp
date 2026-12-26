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

#include "Harness/scenarios/druid/DruidScenarioHelpers.h"
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidDreamstate.cpp
 * @brief Dreamstate (2457): what it adds to Innervate on himself.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2457 `druid-dreamstate`: a druid who knows Dreamstate (33599) casts Innervate (29166, triggered) on himself,
         * then on a mage of his group, each target's maximum mana set to 100000 and his mana to none. `self` and
         * `friend` are the mana the ticks of 29166 gave the target, read from the periodic log, in percent of his
         * maximum.
         *
         * OK at `self=50,friend=5` (20% and Dreamstate's 30 more on himself). BUG with Dreamstate adding nothing:
         * `self=20,friend=5`.
         */
        class DruidDreamstate : public DruidProofScenario
        {
        public:
            DruidDreamstate() : DruidProofScenario("druid-dreamstate", 2457, "druidDreamstate") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kInnervate, kDreamstate }; }

            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kActMs, kReadAtMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 29166: 26 fields, fnv 97a95752
{ 29166, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33599: 49 fields, fnv 274fbefb
{ 33599, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (!Mark(st, k, atRead) || k >= kSteps || !p)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (!atRead)
                {
                    Cast(*p, k, reads);
                    return;
                }
                Unit* target = k == 0 ? static_cast<Unit*>(p) : static_cast<Unit*>(m_mate);
                if (target)
                {
                    reads["full"] = target->GetMaxPower(POWER_MANA) == kMana ? 1 : 0;
                    reads["gain"] = (Gain(*target) * 100 + kMana / 2) / kMana;
                }
                if (k == 1)
                {
                    GroupBreak(*p);
                    m_mate = NULL;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "held") != 1 || Kept(st, k, "full") != 1 || Kept(st, k, "talent") != 1)
                    {
                        return "INVALID(Innervate, Dreamstate or the staged mana of step " + U(k) + " did not hold)";
                    }
                }
                std::string const value = "self=" + std::to_string(Kept(st, 0, "gain")) +
                                          ",friend=" + std::to_string(Kept(st, 1, "gain"));
                return value + (value == "self=50,friend=5" ? "(OK: " : "(BUG: ") +
                       "Dreamstate adds its percent to Innervate on himself alone)";
            }

        private:
            static constexpr uint32 kInnervate = 29166;
            static constexpr uint32 kDreamstate = 33599;
            static constexpr uint32 kMana = 100000;
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kActMs = 11500;
            static constexpr uint32 kReadAtMs = 10700;

            /// Innervate on himself (step 0) or on a mage of his group (step 1), the target's mana staged.
            void Cast(Player& p, uint32 k, std::map<std::string, int64>& reads)
            {
                p.Auras().RemoveAurasDueToSpell(kInnervate);
                reads["talent"] = Holds(&p, kDreamstate);
                Player* target = &p;
                if (k == 1)
                {
                    m_mate = FriendCaster(CLASS_MAGE);
                    target = m_mate;
                }
                if (!target)
                {
                    return;
                }
                target->SetMaxPower(POWER_MANA, kMana);
                SetMana(*target, 0);
                ReadyAgain(p, kInnervate);
                m_from = m_rec.Packets().size();
                p.CastSpell(target, kInnervate, true);
                reads["held"] = Holds(target, kInnervate);
            }

            /// The mana the periodic log gave `target` by Innervate since the cast.
            int64 Gain(Unit const& target) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                int64 gain = 0;
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    Trace::PeriodicAuraLog tick;
                    if (packets[i].opcode != SMSG_PERIODICAURALOG || packets[i].payload.empty() ||
                        !Trace::ReadPeriodicAuraLog(&packets[i].payload[0], packets[i].payload.size(), tick) ||
                        tick.target != target.GetObjectGuid().GetRawValue() || tick.spell != kInnervate)
                    {
                        continue;
                    }
                    for (Trace::PeriodicAuraLogEntry const& entry : tick.entries)
                    {
                        gain += entry.aura == SPELL_AURA_PERIODIC_ENERGIZE ? int64(entry.amount) : 0;
                    }
                }
                return gain;
            }

            Player* m_mate = NULL;
            size_t m_from = 0;
        };
    }

    void RegisterDruidDreamstateScenarios(Runner& r)
    {
        r.Register(new DruidDreamstate());
    }
}
