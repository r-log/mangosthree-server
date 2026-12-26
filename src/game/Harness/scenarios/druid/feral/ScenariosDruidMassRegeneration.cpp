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

#include <algorithm>
#include <cstdlib>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosDruidMassRegeneration.cpp
 * @brief Tier 13, four pieces (2523): Frenzied Regeneration shared with a friend of the druid's group, after 15 s in
 * Bear Form.
 */

namespace Harness
{
    namespace
    {
        /**
         * S2523 `druid-mass-regeneration`: a level 85 druid with no talents and the four pieces (105735), a priest of
         * his group beside him at 1% of the priest's maximum health. (a) He enters Bear Form and casts Frenzied
         * Regeneration (22842, triggered) at once with full rage: `early`, whether the priest holds Mass Regeneration
         * (105737). Then the aura and its cooldown are taken off again. (b) 16 s after he entered the form he casts it
         * once more: `max`, the priest's maximum health in percent of before, `lifted`, his health in percent of the
         * new maximum, and `self`, whether the druid holds 105737, all in the cast's own step; `heal`, the first heal
         * of 105739 on the priest in ten-thousandths of that maximum, after the first tick.
         *
         * OK at `early=no,max=115,lifted=15,self=no,heal=150`: nothing in the first 15 s, then 15% more maximum health,
         * health raised to 15%, and 0.15% of the maximum for each of 10 rage, none of it for the druid himself.
         */
        class DruidMassRegeneration : public DruidProofScenario
        {
        public:
            DruidMassRegeneration()
                : DruidProofScenario("druid-mass-regeneration", 2523, "druidMassRegeneration") {}

        protected:
            bool Heals() const override { return true; }
            bool TakesDamage() const override { return true; }

            std::vector<uint32> KitSpells() const override { return { kBear, kRegeneration }; }

            std::vector<Step> Steps() const override
            {
                return { Wait(kFormMs), WaitRead(kStepMs, kReadMs) };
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
// 105735: 49 fields, fnv ab6ab19e
{ 105735, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 105737: 72 fields, fnv 23a74f87
{ 105737, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 250 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_0", 12 }, { "eff1.ImplicitTarget_0", 56 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 118 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 127 }, { "eff2.EffectRadiusIndex_0", 12 }, { "eff2.ImplicitTarget_0", 56 }, { "eff2.EffectIndex", 2 } } },
// 105739: 26 fields, fnv 88b2ba83
{ 105739, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                    if (k == 1)
                    {
                        if (m_mate)
                        {
                            std::vector<int64> const heals =
                                HealsSince(m_rec, size_t(reads["from"]), *p, kShareHeal);
                            int64 const max = std::max<int64>(m_mate->GetMaxHealth(), 1);
                            reads["heal"] = heals.empty() ? 0 : (heals.front() * 10000 + max / 2) / max;
                        }
                        GroupBreak(*p);
                        m_mate = NULL;
                    }
                    return;
                }
                if (k == 0)
                {
                    PutAura(p, kSet);
                    m_mate = FriendCaster(CLASS_PRIEST);
                    reads["bear"] = EnterForm(*p, kBear) ? 1 : 0;
                }
                if (!m_mate)
                {
                    return;
                }
                reads["mate"] = 1;
                HoldInCombat(*p, *camel);
                int64 const before = std::max<int64>(m_mate->GetMaxHealth(), 1);
                m_mate->SetHealth(uint32(std::max<int64>(before / 100, 1)));
                SetRage(*p, uint32(p->GetMaxPower(POWER_RAGE)));
                reads["from"] = int64(m_rec.Packets().size());
                ReadyAgain(*p, kRegeneration);
                p->CastSpell(p, kRegeneration, true);
                reads["cast"] = Holds(p, kRegeneration);
                if (k == 0)
                {
                    reads["early"] = Holds(m_mate, kShare);
                    p->Auras().RemoveAurasDueToSpell(kRegeneration);
                    m_mate->Auras().RemoveAurasDueToSpell(kShare);
                    return;
                }
                int64 const max = std::max<int64>(m_mate->GetMaxHealth(), 1);
                reads["max"] = (max * 100 + before / 2) / before;
                reads["lifted"] = (int64(m_mate->GetHealth()) * 100 + max / 2) / max;
                reads["self"] = Holds(p, kShare);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, 2))
                {
                    return "BUG(a step did not run)";
                }
                if (Kept(st, 0, "bear") != 1 || Kept(st, 0, "mate") != 1 || Kept(st, 0, "cast") != 1 ||
                    Kept(st, 1, "cast") != 1)
                {
                    return "INVALID(Bear Form, the priest or Frenzied Regeneration did not hold)";
                }
                std::string const value = std::string("early=") + Word(Kept(st, 0, "early") == 1) +
                                          ",max=" + Near(Kept(st, 1, "max"), 115) +
                                          ",lifted=" + Near(Kept(st, 1, "lifted"), 15) +
                                          ",self=" + Word(Kept(st, 1, "self") == 1) +
                                          ",heal=" + Near(Kept(st, 1, "heal"), 150);
                bool const ok = value == "early=no,max=115,lifted=15,self=no,heal=150";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "after 15 s in Bear Form the four pieces give the raid 15% more maximum health, 15% health and "
                       "0.15% of it for each rage)";
            }

        private:
            static constexpr uint32 kRegeneration = 22842;
            static constexpr uint32 kSet = 105735;
            static constexpr uint32 kShare = 105737;
            static constexpr uint32 kShareHeal = 105739;
            static constexpr uint32 kFormMs = 16000;        ///< past the set's 15 s in Bear Form
            static constexpr uint32 kStepMs = 2500;
            static constexpr uint32 kReadMs = 1500;         ///< after the first tick, before the second

            /// `value`, or `expected` when it is one off it (a percent the engine truncates).
            static std::string Near(int64 value, int64 expected)
            {
                return std::to_string(std::llabs(value - expected) <= 1 ? expected : value);
            }

            Player* m_mate = NULL;
        };
    }

    void RegisterDruidMassRegenerationScenarios(Runner& r)
    {
        r.Register(new DruidMassRegeneration());
    }
}
