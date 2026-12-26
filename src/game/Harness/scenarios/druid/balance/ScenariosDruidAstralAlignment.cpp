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

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidAstralAlignment.cpp
 * @brief Tier 11's four pieces (2446): Astral Alignment's stacks.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2446 `druid-astral-alignment`: a level 85 night elf druid of the Balance tree with tier 11's four pieces
         * (90163) on him. The bar set to 100 (Eclipse (Solar)); an Insect Swarm (5570) whose first tick is forced to
         * crit; a Starfire (2912) that does not crit; three Starfires that do.
         *
         * `start=<stacks of 90164>:<its amount>,tick=<stacks>,normal=<stacks>,crits=<stacks after each>`. OK at
         * `start=3:15,tick=3,normal=3,crits=2/1/0`: three stacks of 5% at an Eclipse, one taken by each direct
         * critical strike, none by a tick. BUG on a tree with no rule for the set:
         * `start=0:0,tick=0,normal=0,crits=0/0/0`.
         */
        class DruidAstralAlignment : public DruidProofScenario
        {
        public:
            DruidAstralAlignment() : DruidProofScenario("druid-astral-alignment", 2446, "druidAstralAlignment") {}

        protected:
            bool TakesDamage() const override { return true; }      // the Camel he damages may swing at him

            std::vector<uint32> KitSpells() const override { return { kStarfire, kInsectSwarm }; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kBalance); }

            std::vector<Step> Steps() const override
            {
                // Astral Alignment lasts 8 s: the last Starfire comes well inside it
                return { WaitRead(500, 300), WaitRead(2500, 2300), WaitRead(600, 300), WaitRead(600, 300),
                         WaitRead(600, 300), WaitRead(600, 300) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 90163: 26 fields, fnv 0ece3d63
{ 90163, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 2097154 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90164: 26 fields, fnv a40b3d7c
{ 90164, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 57 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 2912: 49 fields, fnv 509d745a
{ 2912, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067290984 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5570: 49 fields, fnv fd032c6a
{ 5570, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1040522936 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 271 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 5 }, { "eff1.EffectSpellClassMask.Flags2", 33554432 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 67484: 26 fields, fnv ba87eed9
{ 67484, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kBuff);
                    int32 const amount = AmountOf(*p, kBuff, EFFECT_INDEX_0);
                    st.seen[k].reads["stacks"] = holder ? int64(holder->GetStackAmount()) : 0;
                    st.seen[k].reads["amount"] = amount > 0 ? amount : 0;
                    if (k > 0)
                    {
                        st.seen[k].reads["struck"] = k == 1 ? TickCrits(m_from) : HitCrits(m_from);
                    }
                    if (k == 1)
                    {
                        camel->Auras().RemoveAurasDueToSpell(kInsectSwarm);
                    }
                    return;
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                m_from = m_rec.Packets().size();
                if (k == 0)
                {
                    p->CastSpell(p, kSet, true);
                    SetEclipse(*p, 100);
                    st.seen[k].reads["staged"] = Holds(p, kSet) && Holds(p, kSolar) ? 1 : 0;
                    return;
                }
                uint32 const spell = k == 1 ? kInsectSwarm : kStarfire;
                ReadyCast(*p, spell);
                DropForced();
                Force(*p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                if (k != 1)
                {
                    Force(*p, Combat::ForcedRoll::SpecialCrit,
                          k == 2 ? Combat::ForcedOutcome::Hit : Combat::ForcedOutcome::Crit);
                }
                p->CastSpell(camel, spell, true);
                if (k == 1)
                {
                    Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
                }
                st.seen[k].reads["staged"] = Holds(p, kSet);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    int64 const crits = k == 2 ? 0 : 1;
                    if (Kept(st, k, "staged") != 1 || (k > 0 && Kept(st, k, "struck") != crits))
                    {
                        return "INVALID(the set or the Eclipse did not hold, or a strike did not crit as armed)";
                    }
                }
                auto stacks = [&st](uint32 k) { return std::to_string(Kept(st, k, "stacks")); };
                std::string const value = "start=" + stacks(0) + ":" + std::to_string(Kept(st, 0, "amount")) +
                                          ",tick=" + stacks(1) + ",normal=" + stacks(2) + ",crits=" + stacks(3) +
                                          "/" + stacks(4) + "/" + stacks(5);
                bool const ok = value == "start=3:15,tick=3,normal=3,crits=2/1/0";
                return value + (ok ? "(OK: " : "(BUG: ") + "tier 11 gives three stacks of 5% critical strike at an "
                       "Eclipse, and each direct critical strike takes one)";
            }

        private:
            static constexpr uint32 kStarfire = 2912;
            static constexpr uint32 kInsectSwarm = 5570;
            static constexpr uint32 kSet = 90163;
            static constexpr uint32 kBuff = 90164;
            static constexpr uint32 kSolar = 48517;
            static constexpr uint32 kCamelHealth = 1000000;
            static constexpr size_t kSteps = 6;

            size_t m_from = 0;

            /// Critical Starfire damage lines since `from`.
            int64 HitCrits(size_t from) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                int64 crits = 0;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::SpellDamageLog hit;
                    if (packets[i].opcode == SMSG_SPELLNONMELEEDAMAGELOG && !packets[i].payload.empty() &&
                        Trace::ReadSpellDamageLog(&packets[i].payload[0], packets[i].payload.size(), hit) &&
                        hit.spell == kStarfire && (hit.hitInfo & 0x2))
                    {
                        ++crits;
                    }
                }
                return crits;
            }

            /// Critical Insect Swarm ticks since `from`.
            int64 TickCrits(size_t from) const
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                int64 crits = 0;
                for (size_t i = from; i < packets.size(); ++i)
                {
                    Trace::PeriodicAuraLog tick;
                    if (packets[i].opcode != SMSG_PERIODICAURALOG || packets[i].payload.empty() ||
                        !Trace::ReadPeriodicAuraLog(&packets[i].payload[0], packets[i].payload.size(), tick) ||
                        tick.spell != kInsectSwarm)
                    {
                        continue;
                    }
                    for (Trace::PeriodicAuraLogEntry const& entry : tick.entries)
                    {
                        crits += entry.critical ? 1 : 0;
                    }
                }
                return crits;
            }
        };
    }

    void RegisterDruidAstralAlignmentScenarios(Runner& r)
    {
        r.Register(new DruidAstralAlignment());
    }
}
