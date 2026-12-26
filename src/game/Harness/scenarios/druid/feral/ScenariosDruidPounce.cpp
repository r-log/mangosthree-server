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
 * @file ScenariosDruidPounce.cpp
 * @brief Pounce (2478): its bleed's tick and the diminishing returns it shares with Maim.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2478 `druid-pounce`: a level 85 druid with no talents in Cat Form, attack power brought to 10000, Pounces
         * the Camel from Prowl; its first bleed tick is read, and 5 s after the Pounce, when the stun is over, he Maims
         * at 5 combo points. `stun`: the Pounce's stun in ms; `tick`: the bleed's first tick; `maim`: the Maim's stun.
         *
         * OK at `stun=3000,tick=691,maim=2500`: the bleed is 391 (the client's 390.7, an aura's amount rounded) and 3%
         * of attack power, and Pounce and Maim are one kind of stun, so the second lasts half. BUG
         * `stun=3000,tick=391,maim=5000`. The tick comes from the world database's row.
         */
        class DruidPounce : public DruidProofScenario
        {
        public:
            DruidPounce() : DruidProofScenario("druid-pounce", 2478, "druidPounce") {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kCat, kProwl, kPounce, kMaim }; }

            std::vector<Step> Steps() const override { return { WaitRead(5000, 4000), Wait(1500) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 768: 72 fields, fnv 1e7e342b
{ 768, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 23 }, { "eff2.EffectAuraPeriod", 5000 }, { "eff2.EffectBonusCoefficient", 1065353216 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 3025: 26 fields, fnv 1b2f1172
{ 3025, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5215: 49 fields, fnv 80b832da
{ 5215, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 16 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1084227584 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 33 }, { "eff1.EffectBasePoints", -30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 9005: 72 fields, fnv eef10a17
{ 9005, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 12 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 12 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 64 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectTriggerSpell", 9007 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 80 }, { "eff2.EffectBasePoints", 1 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 9007: 26 fields, fnv a751ae9f
{ 9007, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMechanic", 15 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 22570: 72 fields, fnv b0b5d25a
{ 22570, { { "eff0.present", 1 }, { "eff0.Effect", 58 }, { "eff0.EffectBasePoints", 45 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectPointsPerResource", 1118306304 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 12 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 155 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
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
                    if (k == 0)
                    {
                        std::vector<int64> const ticks = TicksSince(m_rec, m_from, *p, kBleed);
                        reads["tick"] = ticks.empty() ? -1 : ticks.front();
                        DropForced();
                    }
                    return;
                }
                p->SetInFront(camel);
                if (k == 0)
                {
                    camel->SetMaxHealth(kCamelHealth);
                    camel->SetHealth(kCamelHealth);
                    bool const cat = EnterForm(*p, kCat);
                    p->CastSpell(p, kProwl, true);
                    reads["ready"] = cat && p->Auras().HasAura(kProwl) && StageAttackPower(*p, 10000) &&
                                     NoArmor(*camel) ? 1 : 0;
                    ReadyCast(*p, kPounce);
                    SetCombo(*p, *camel, 0);
                    ArmStrike(*p, Combat::ForcedOutcome::Hit);
                    // the bleed's cast rolls its own hit
                    Force(*p, Combat::ForcedRoll::SpecialHit, Combat::ForcedOutcome::Hit);
                    Force(*p, Combat::ForcedRoll::SpecialBlock, Combat::ForcedOutcome::Hit);
                    m_from = m_rec.Packets().size();
                    p->CastSpell(camel, kPounce, false);
                    DropForced();
                    p->Combat().AttackStop();
                    reads["stun"] = StunOf(*camel, kPounce);
                    for (uint32 n = 0; n < kTickRolls; ++n)
                    {
                        Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    }
                    return;
                }
                reads["ready"] = Holds(camel, kPounce) ? 0 : 1;
                ReadyCast(*p, kMaim);
                SetCombo(*p, *camel, 5);
                ArmStrike(*p, Combat::ForcedOutcome::Hit);
                p->CastSpell(camel, kMaim, false);
                DropForced();
                p->Combat().AttackStop();
                reads["stun"] = StunOf(*camel, kMaim);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 2))
                {
                    return "BUG(a step did not run)";
                }
                if (Kept(st, 0, "ready") != 1 || Kept(st, 1, "ready") != 1)
                {
                    return "INVALID(Cat Form, Prowl, the attack power or the stun's end did not hold)";
                }
                std::string const value = "stun=" + std::to_string(Kept(st, 0, "stun")) + ",tick=" +
                                          std::to_string(Kept(st, 0, "tick")) + ",maim=" +
                                          std::to_string(Kept(st, 1, "stun"));
                bool const ok = value == "stun=3000,tick=691,maim=2500";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the bleed takes 3% of attack power and a Maim after a Pounce lasts half)";
            }

        private:
            static constexpr uint32 kProwl = 5215;
            static constexpr uint32 kPounce = 9005;
            static constexpr uint32 kBleed = 9007;
            static constexpr uint32 kMaim = 22570;
            static constexpr uint32 kCamelHealth = 50000000;
            static constexpr uint32 kTickRolls = 8;

            /// The full duration in ms of the holder of `spell` on `camel`; -1 when there is none.
            static int64 StunOf(Creature const& camel, uint32 spell)
            {
                SpellAuraHolder const* holder = camel.Auras().GetSpellAuraHolder(spell);
                return holder ? int64(holder->GetAuraMaxDuration()) : -1;
            }

            size_t m_from = 0;
        };
    }

    void RegisterDruidPounceScenarios(Runner& r)
    {
        r.Register(new DruidPounce());
    }
}
