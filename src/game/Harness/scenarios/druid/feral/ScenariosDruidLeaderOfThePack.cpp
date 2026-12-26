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

#include <cstdio>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidLeaderOfThePack.cpp
 * @brief Leader of the Pack (2475): which strikes heal and give mana, and how often.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2475 `druid-leader-of-the-pack`: a level 85 Feral druid with Leader of the Pack (17007) and Fury Swipes rank
         * 3 (80553), maximum health staged at 100000, health and mana at half before each act. In Cat Form a critical
         * white swing, a second 1.5 s later, a third 7 s after the first, a plain swing, a Rake with critical ticks, a
         * plain swing whose forced Fury Swipe (80861) is critical, and in caster form a critical swing; each act but
         * the second starts 7 s after the one before. Each value is the health 34299 healed and the percent of maximum
         * mana 68285 gave.
         *
         * OK at `crit=4000/8,soon=0/0,later=4000/8,plain=0/0,tick=0/0,swipe=4000/8,caster=0/0`: 4% of maximum health
         * and 8% of maximum mana for a melee critical strike in the form, once in 6 s, the Fury Swipe's among them and
         * no tick. BUG `crit=0/0,soon=0/0,later=0/0,plain=0/0,tick=0/0,swipe=0/0,caster=0/0`. The 6 s come from the
         * world database's row.
         */
        class DruidLeaderOfThePack : public DruidProofScenario
        {
        public:
            DruidLeaderOfThePack() : DruidProofScenario("druid-leader-of-the-pack", 2475, "druidLeaderOfThePack") {}

        protected:
            bool Heals() const override { return true; }

            /// Feral Swiftness, Furor, Predatory Strikes, Fury Swipes, Feral Aggression and Thick Hide are the 15
            /// points Leader of the Pack's tier asks for.
            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return DruidTalents({ 24866, 17059, 16974, 80553, 16859, 16931, 17007 });
            }

            std::vector<uint32> KitSpells() const override { return { kCat, kRake }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(1500), Wait(5500), Wait(7000), Wait(7000), WaitRead(7000, 4500), Wait(7000), Wait(1500) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 1822: 72 fields, fnv 9b1da763
{ 1822, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 3 }, { "eff1.EffectAuraPeriod", 3000 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 80 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 17007: 26 fields, fnv 51079be5
{ 17007, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 24932: 72 fields, fnv 03974b8e
{ 24932, { { "eff0.present", 1 }, { "eff0.Effect", 65 }, { "eff0.EffectAura", 290 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 65 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 11 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 65 }, { "eff2.EffectAura", 189 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 768 }, { "eff2.EffectRadiusIndex_0", 11 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 34299: 26 fields, fnv d46c400e
{ 34299, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8796093022208 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 68285: 26 fields, fnv 72e0e5e4
{ 68285, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 8 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 80553: 26 fields, fnv 83695480
{ 80553, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 274877906944 }, { "eff0.EffectTriggerSpell", 80861 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 80861: 49 fields, fnv 09a9e92a
{ 80861, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 31 }, { "eff1.EffectBasePoints", 310 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84840: 26 fields, fnv 2a1aaa36
{ 84840, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 17184063488 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    if (k == kTick)
                    {
                        reads["armed"] = Crits(*p, m_asks);
                        reads["hits"] = int64(TicksSince(m_rec, m_from, *p, kRake).size());
                        DropForced();
                        Count(*p, reads);
                    }
                    return;
                }
                camel->SetMaxHealth(kCamelHealth);
                camel->SetHealth(kCamelHealth);
                NoArmor(*camel);
                bool const form = k == kCaster ? EnterForm(*p, 0) : EnterForm(*p, kCat);
                reads["ready"] = form && StageMaxHealth(*p, kHealth) == kHealth ? 1 : 0;
                p->SetHealth(kHealth / 2);
                SetMana(*p, 50);
                p->SetInFront(camel);
                DropForced();
                DropForcedProcs();
                m_from = m_rec.Packets().size();
                m_asks = ForcedOutcomes::LogSize();
                if (k == kTick)
                {
                    ForceProcs(*p, kFurySwipes, false);
                    ReadyCast(*p, kRake);
                    ArmStrike(*p, Combat::ForcedOutcome::Hit);
                    p->CastSpell(camel, kRake, false);
                    DropForced();
                    p->Combat().AttackStop();
                    for (uint32 n = 0; n < kTickRolls; ++n)
                    {
                        Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
                    }
                    m_asks = ForcedOutcomes::LogSize();
                    return;
                }
                bool const swipe = k == kSwipe;
                ForceProcs(*p, kFurySwipes, swipe);
                if (swipe)
                {
                    // a plain white swing, then a critical strike of the Fury Swipe
                    Force(*p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Crit);
                }
                else if (k == kPlain)
                {
                    ArmStrike(*p, Combat::ForcedOutcome::Hit);
                }
                else
                {
                    ArmCrit(*p, Combat::ForcedOutcome::Hit);
                }
                SwingRead const swing = StrikeRead(*p, camel);
                reads["armed"] = swipe ? Crits(*p, m_asks) : int64(swing.answered ? 1 : 0);
                reads["hits"] = swipe ? int64(HitsSince(m_rec, m_from, kSwipeStrike)) : int64(swing.damage > 0 ? 1 : 0);
                DropForced();
                DropForcedProcs();
                Count(*p, reads);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                char const* const names[kSteps] = { "crit", "soon", "later", "plain", "tick", "swipe", "caster" };
                std::string value;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "ready") != 1 || Kept(st, k, "armed") < 1 || Kept(st, k, "hits") < 1)
                    {
                        return std::string("INVALID(the form, the health or the forced strike did not hold at ") +
                               names[k] + ")";
                    }
                    value += std::string(k ? "," : "") + names[k] + "=" + std::to_string(Kept(st, k, "healed")) + "/" +
                             std::to_string(Kept(st, k, "mana"));
                }
                bool const ok = value ==
                    "crit=4000/8,soon=0/0,later=4000/8,plain=0/0,tick=0/0,swipe=4000/8,caster=0/0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "4% of health and 8% of mana for a melee critical strike in the form, once in 6 s, no tick)";
            }

        private:
            static constexpr uint32 kRake = 1822;
            static constexpr uint32 kFurySwipes = 80553;
            static constexpr uint32 kSwipeStrike = 80861;
            static constexpr uint32 kHeal = 34299;
            static constexpr uint32 kMana = 68285;
            static constexpr uint32 kHealth = 100000;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kTickRolls = 8;
            static constexpr uint32 kPlain = 3;
            static constexpr uint32 kTick = 4;
            static constexpr uint32 kSwipe = 5;
            static constexpr uint32 kCaster = 6;
            static constexpr uint32 kSteps = 7;

            /// The critical rolls of his the seam answered with a crit from the `from`th ask on.
            static int64 Crits(Player const& p, size_t from)
            {
                int64 crits = 0;
                for (ForcedOutcomes::Asked const& ask : ForcedOutcomes::LogFrom(from))
                {
                    crits += ask.attacker == p.GetObjectGuid().GetRawValue() &&
                             ask.roll == Combat::ForcedRoll::SpecialCrit && ask.answered &&
                             ask.outcome == Combat::ForcedOutcome::Crit ? 1 : 0;
                }
                return crits;
            }

            /// `healed`: the points of 34299's heal lines since the act; `mana`: the energize lines of 68285, in
            /// percent of his maximum mana, to the nearest.
            void Count(Player& p, std::map<std::string, int64>& reads)
            {
                int64 healed = 0;
                for (int64 heal : HealsSince(m_rec, m_from, p, kHeal))
                {
                    healed += heal;
                }
                int64 gained = 0;
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    std::string line;
                    if (packets[i].opcode != SMSG_SPELLENERGIZELOG || packets[i].payload.empty() ||
                        !Trace::DecodeSpellEnergizeLog(&packets[i].payload[0], packets[i].payload.size(),
                                                       m_rec.Roles(), line))
                    {
                        continue;
                    }
                    uint32 spell = 0, power = 0, amount = 0;
                    size_t const at = line.find(" spell=");
                    if (at != std::string::npos &&
                        sscanf(line.c_str() + at, " spell=%u power=%u amount=%u", &spell, &power, &amount) == 3 &&
                        spell == kMana)
                    {
                        gained += amount;
                    }
                }
                int64 const maximum = int64(p.GetMaxPower(POWER_MANA));
                reads["healed"] = healed;
                reads["mana"] = maximum ? (gained * 100 + maximum / 2) / maximum : -1;
            }

            size_t m_from = 0;
            size_t m_asks = 0;
        };
    }

    void RegisterDruidLeaderOfThePackScenarios(Runner& r)
    {
        r.Register(new DruidLeaderOfThePack());
    }
}
