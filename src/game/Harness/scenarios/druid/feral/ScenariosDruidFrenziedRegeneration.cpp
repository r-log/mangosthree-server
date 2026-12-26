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

#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidFrenziedRegeneration.cpp
 * @brief Frenzied Regeneration (2414): the maximum health it adds, the health it lifts to, and the rage it turns into
 * health, with and without its glyph.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2414 `druid-frenzied-regeneration`: a level 85 druid with no talents in Bear Form, held in combat, his
         * maximum health brought to kHealth by a flat bonus. (a) At 10000 health and 10 rage he casts it (22842,
         * triggered); `low` and `max` are read in the cast's own step, `heal` and `rage` (rage points taken) after the
         * first tick. `after` is the maximum once it is removed. (b) `half`: the health after a cast at 50000 health
         * with no rage. (c) With Glyph of Frenzied Regeneration (54810) and 10 rage, `glyphheal` and `glyphrage` of one
         * tick.
         *
         * OK at `low=39000,max=130000,heal=3900,rage=10,after=100000,half=50000,glyphheal=0,glyphrage=0`: 30% more
         * maximum health, health lifted to 30% of it, 0.3% of it for each of at most 10 rage, and no conversion with
         * the glyph.
         */
        class DruidFrenziedRegeneration : public DruidProofScenario
        {
        public:
            DruidFrenziedRegeneration()
                : DruidProofScenario("druid-frenzied-regeneration", 2414, "frenziedRegeneration") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<uint32> KitSpells() const override { return { kBear, kRegeneration }; }

            std::vector<Step> Steps() const override
            {
                return { WaitRead(kStepMs, kReadMs), WaitRead(kStepMs, kReadMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 5487: 72 fields, fnv 0ad8ba6e
{ 5487, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 5 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 142 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 1178: 26 fields, fnv 708e0e18
{ 1178, { { "eff0.present", 0 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 137 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 2 }, { "eff1.EffectMiscValue_1", 4 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 21178: 49 fields, fnv 6307d4e3
{ 21178, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 10 }, { "eff0.EffectBasePoints", 400 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 49 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 22842: 72 fields, fnv a2770881
{ 22842, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 226 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 250 }, { "eff1.EffectBasePoints", 30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 22845: 26 fields, fnv 9f4b84ba
{ 22845, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 54810: 49 fields, fnv bbec989a
{ 54810, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 4611686018427387904 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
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
                    std::vector<int64> const heals =
                        HealsSince(m_rec, size_t(reads["from"]), *p, kRegenerationHeal);
                    reads["heal"] = heals.empty() ? 0 : heals.front();
                    reads["rage"] = (reads["held"] - int64(p->GetPower(POWER_RAGE))) / 10;
                    return;
                }
                if (k == 0)
                {
                    reads["bear"] = EnterForm(*p, kBear) ? 1 : 0;
                    HoldInCombat(*p, *camel);
                    reads["staged"] = StageHealthPool(*p, kHealth) == kHealth ? 1 : 0;
                    Cast(reads, *p, kLowHealth, kRage);
                    reads["low"] = p->GetHealth();
                    reads["max"] = p->GetMaxHealth();
                    return;
                }
                p->Auras().RemoveAurasDueToSpell(kRegeneration);
                reads["after"] = p->GetMaxHealth();
                HoldInCombat(*p, *camel);
                Cast(reads, *p, kHalfHealth, 0);
                reads["half"] = p->GetHealth();
                p->Auras().RemoveAurasDueToSpell(kRegeneration);
                p->CastSpell(p, kGlyph, true);
                reads["glyph"] = p->Auras().HasAura(kGlyph) ? 1 : 0;
                Cast(reads, *p, kLowHealth, kRage);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 2))
                {
                    return "BUG(a step did not run)";
                }
                if (Kept(st, 0, "bear") != 1 || Kept(st, 0, "staged") != 1 || Kept(st, 1, "glyph") != 1)
                {
                    return "INVALID(Bear Form, the staged health or the glyph did not hold)";
                }
                std::string const value = "low=" + std::to_string(Kept(st, 0, "low")) +
                                          ",max=" + std::to_string(Kept(st, 0, "max")) +
                                          ",heal=" + Near(Kept(st, 0, "heal"), 30009) +
                                          ",rage=" + std::to_string(Kept(st, 0, "rage")) +
                                          ",after=" + std::to_string(Kept(st, 1, "after")) +
                                          ",half=" + std::to_string(Kept(st, 1, "half")) +
                                          ",glyphheal=" + Near(Kept(st, 1, "heal"), 39012) +
                                          ",glyphrage=" + std::to_string(Kept(st, 1, "rage"));
                bool const ok = value == "low=39000,max=130000,heal=3900,rage=10,after=100000,half=50000,"
                                         "glyphheal=0,glyphrage=0";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "30% more maximum health, health lifted to 30%, 0.3% of it for each of 10 rage, none with "
                       "the glyph)";
            }

        private:
            static constexpr uint32 kRegeneration = 22842;
            static constexpr uint32 kRegenerationHeal = 22845;
            static constexpr uint32 kGlyph = 54810;
            static constexpr uint32 kHealth = 100000;
            static constexpr uint32 kLowHealth = 10000;
            static constexpr uint32 kHalfHealth = 50000;
            static constexpr uint32 kRage = 100;            ///< in tenths
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kReadMs = 1500;         ///< after the first tick, before the second

            /// `value`, or `expected` when it is one point off it (a float product the engine truncates).
            static std::string Near(int64 value, int64 expected)
            {
                return std::to_string(std::llabs(value - expected) <= 1 ? expected : value);
            }

            /// His maximum health brought to `value` by a flat bonus, so that a later stat update keeps it, and his
            /// health filled; the maximum he then has.
            static uint32 StageHealthPool(Player& p, uint32 value)
            {
                p.HandleStatModifier(UNIT_MOD_HEALTH, TOTAL_VALUE, float(int32(value) - int32(p.GetMaxHealth())), true);
                p.SetHealth(p.GetMaxHealth());
                return p.GetMaxHealth();
            }

            /// His health at `health` and his rage at `rage`, then Frenzied Regeneration; the packet the reads start
            /// from and the rage held are kept.
            void Cast(std::map<std::string, int64>& reads, Player& p, uint32 health, uint32 rage)
            {
                p.SetHealth(health);
                reads["held"] = SetRage(p, rage);
                reads["from"] = int64(m_rec.Packets().size());
                ReadyAgain(p, kRegeneration);
                p.CastSpell(&p, kRegeneration, true);
            }
        };
    }

    void RegisterDruidFrenziedRegenerationScenarios(Runner& r)
    {
        r.Register(new DruidFrenziedRegeneration());
    }
}
