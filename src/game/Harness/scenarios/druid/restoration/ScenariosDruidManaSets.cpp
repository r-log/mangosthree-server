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
#include <vector>

/**
 * @file ScenariosDruidManaSets.cpp
 * @brief The mana bonuses of the Restoration sets (2556).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kTier12 = 99013;
        constexpr uint32 kHeartfire = 99007;
        constexpr uint32 kTier13 = 105715;
        constexpr uint32 kNaturalHarmony = 105713;
        constexpr uint32 kRejuvenation = 774;
        constexpr uint32 kLifebloom = 33763;
        constexpr uint32 kInnervate = 29166;

        /**
         * S2556 `druid-mana-sets`: a druid with Item - Druid T12 Restoration 2P Bonus, the proc's chance forced to
         * land, casts Lifebloom on a friend and waits for its ticks. Then, with the T13 Restoration 2P Bonus in its
         * place, he casts Rejuvenation on the friend and Innervate on himself.
         *
         * `heartfire=<percent of base mana the first tick gave>,rejuv=<Natural Harmony after Rejuvenation>,
         * innervate=<after Innervate>`. OK at `heartfire=1,rejuv=0,innervate=1`. At the base on world 062 (BUG)
         * `heartfire=0,rejuv=1,innervate=0`.
         */
        class DruidManaSets : public DruidProofScenario
        {
        public:
            DruidManaSets() : DruidProofScenario("druid-mana-sets", 2556, "druidManaSets") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override { return { Wait(kTicksMs), Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 99013: 26 fields, fnv 66f2543e
{ 99013, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 1073741824 }, { "eff0.EffectTriggerSpell", 99007 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 99007: 26 fields, fnv 9e81b5a9
{ 99007, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 105715: 26 fields, fnv 99e353b3
{ 105715, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 35 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.EffectTriggerSpell", 105713 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 105713: 26 fields, fnv e4fae03f
{ 105713, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -25 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectMiscValue_1", 1 }, { "eff0.EffectSpellClassMask.Flags", 441352840791720048 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 774: 49 fields, fnv 4fb4315b
{ 774, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 189 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33763: 49 fields, fnv 5004a2a1
{ 33763, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1049716851 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 94447: 49 fields, fnv de1e3c17
{ 94447, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1052099215 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33778: 26 fields, fnv 9f4b84ba
{ 33778, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 29166: 26 fields, fnv 97a95752
{ 29166, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    m_friend = FriendCaster(CLASS_PRIEST);
                }
                if (!m_friend)
                {
                    return;
                }

                if (k == 0)
                {
                    p->CastSpell(p, kTier12, true);
                    m_staged = p->Auras().HasAura(kTier12);
                    SetMana(*p, 50);
                    DropForcedProcs();
                    ForceProcs(*p, kTier12, true, kForced);
                    m_friend->SetHealth(kHurt);
                    m_from = m_rec.Packets().size();
                    p->CastSpell(m_friend, kLifebloom, true);
                    return;
                }

                std::string const amounts = EnergizeAmounts(0, kHeartfire);
                int64 const base = int64(p->GetCreateMana());
                m_heartfire = amounts.empty() || base <= 0
                    ? 0 : (std::stoll(amounts.substr(0, amounts.find('+'))) * 100 + base / 2) / base;
                m_staged = m_staged && !TicksSince(m_rec, m_from, *p, kLifebloom).empty();
                m_friend->Auras().RemoveAurasDueToSpell(kLifebloom);
                p->Auras().RemoveAurasDueToSpell(kTier12);

                p->CastSpell(p, kTier13, true);
                m_staged = m_staged && p->Auras().HasAura(kTier13);
                p->CastSpell(m_friend, kRejuvenation, true);
                m_rejuvenation = Holds(p, kNaturalHarmony);
                p->Auras().RemoveAurasDueToSpell(kNaturalHarmony);
                p->CastSpell(p, kInnervate, true);
                m_staged = m_staged && p->Auras().HasAura(kInnervate);
                m_innervate = Holds(p, kNaturalHarmony);
                GroupBreak(*p);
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
                    return "INVALID(a bonus or Innervate did not land, or Lifebloom did not tick)";
                }
                std::string const value = "heartfire=" + std::to_string(m_heartfire) +
                                          ",rejuv=" + std::to_string(m_rejuvenation) +
                                          ",innervate=" + std::to_string(m_innervate);
                bool const ok = value == "heartfire=1,rejuv=0,innervate=1";
                return value + (ok ? "(OK: " : "(BUG: ") + "a Lifebloom tick gives 1% of base mana, and the cheaper "
                       "heals come after Innervate, not after Rejuvenation)";
            }

        private:
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kTicksMs = 3500;
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kForced = 12;
            static constexpr uint32 kHurt = 1000;

            Player* m_friend = NULL;
            size_t m_from = 0;
            int64 m_heartfire = 0;
            int64 m_rejuvenation = 0;
            int64 m_innervate = 0;
            bool m_staged = false;
        };
    }

    void RegisterDruidManaSetsScenarios(Runner& r)
    {
        r.Register(new DruidManaSets());
    }
}
