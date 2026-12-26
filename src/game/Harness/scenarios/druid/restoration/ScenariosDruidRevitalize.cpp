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
 * @file ScenariosDruidRevitalize.cpp
 * @brief Revitalize (2554): mana from the heal ticks, and Replenishment from Lifebloom.
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kRevitalize2 = 48544;
        constexpr uint32 kRevitalizeMana = 81094;
        constexpr uint32 kReplenishment = 57669;
        constexpr uint32 kRejuvenation = 774;
        constexpr uint32 kRegrowth = 8936;
        constexpr uint32 kLifebloom = 33763;

        /**
         * S2554 `druid-revitalize`: a druid with Revitalize rank 2, the proc's chance forced to land and his mana at
         * half. His Rejuvenation on a friend ticks twice within 12 s; past the 12 s a Regrowth ticks; then one
         * Lifebloom cast and one renewal.
         *
         * `gain=<tenths of a percent of his maximum mana the first tick gave>,second=<the same of the second>,
         * regrowth=<the same of the Regrowth ticks>,replenish=<casts of Replenishment by the two Lifebloom casts>`.
         * OK at `gain=20,second=0,regrowth=0,replenish=2`. At the base on world 062 (BUG)
         * `gain=0,second=0,regrowth=0,replenish=0`: a heal tick starts a proc only through a world row.
         */
        class DruidRevitalize : public DruidProofScenario
        {
        public:
            DruidRevitalize() : DruidProofScenario("druid-revitalize", 2554, "druidRevitalize") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kRestoration, { kRevitalize2 });
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRejuvenationMs), Wait(kCooldownMs), Wait(kRejuvenationMs), Wait(kActMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 48539: 49 fields, fnv f0a18dc9
{ 48539, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7010 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.EffectTriggerSpell", 81094 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 288230376151711744 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 48544: 26 fields, fnv bf4730df
{ 48544, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 231 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7011 }, { "eff0.EffectSpellClassMask.Flags", 16 }, { "eff0.EffectTriggerSpell", 81094 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81094: 26 fields, fnv 973fb95b
{ 81094, { { "eff0.present", 1 }, { "eff0.Effect", 137 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 57669: 26 fields, fnv b2f8c526
{ 57669, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 24 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 12 }, { "eff0.ImplicitTarget_0", 56 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 774: 49 fields, fnv 4fb4315b
{ 774, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 189 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 8936: 49 fields, fnv 0844db7c
{ 8936, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050038973 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1072064102 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1022524339 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33763: 49 fields, fnv 5004a2a1
{ 33763, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1049716851 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 94447: 49 fields, fnv de1e3c17
{ 94447, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1052099215 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33778: 26 fields, fnv 9f4b84ba
{ 33778, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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

                switch (k)
                {
                    case 0:
                        m_staged = p->Auras().HasAura(kRevitalize2);
                        SetMana(*p, 50);
                        Cast(*p, kRejuvenation);
                        break;
                    case 1:
                    {
                        std::vector<int64> const gains = Gains(0);
                        m_gain = Tenths(*p, gains, 0);
                        m_second = Tenths(*p, gains, 1);
                        m_staged = m_staged && TicksSince(m_rec, m_from, *p, kRejuvenation).size() >= 2;
                        m_friend->Auras().RemoveAurasDueToSpell(kRejuvenation);
                        break;
                    }
                    case 2:
                        Cast(*p, kRegrowth);
                        break;
                    default:
                    {
                        m_regrowth = Tenths(*p, Gains(2), 0);
                        m_staged = m_staged && !TicksSince(m_rec, m_from, *p, kRegrowth).empty();
                        size_t const from = m_rec.Packets().size();
                        p->CastSpell(m_friend, kLifebloom, true);
                        p->CastSpell(m_friend, kLifebloom, true);
                        m_replenish = CastsSince(m_rec, from, *p, kReplenishment);
                        GroupBreak(*p);
                        break;
                    }
                }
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
                    return "INVALID(he did not hold the talent, or a heal over time did not tick)";
                }
                std::string const value = "gain=" + std::to_string(m_gain) + ",second=" + std::to_string(m_second) +
                                          ",regrowth=" + std::to_string(m_regrowth) +
                                          ",replenish=" + std::to_string(m_replenish);
                bool const ok = value == "gain=20,second=0,regrowth=0,replenish=2";
                return value + (ok ? "(OK: " : "(BUG: ") + "a Rejuvenation tick gives mana once in 12 s, a Regrowth "
                       "tick none, and each Lifebloom cast gives Replenishment)";
            }

        private:
            static constexpr size_t kSteps = 4;
            static constexpr uint32 kRejuvenationMs = 7000;     ///< two ticks of Rejuvenation, three of Regrowth
            static constexpr uint32 kCooldownMs = 8000;         ///< with the step before it, past the 12 s
            static constexpr uint32 kActMs = 1500;
            static constexpr uint32 kForced = 12;               ///< every tick rolls, and a refused one spends one

            /// The chance forced, the friend hurt (a tick on a full friend sends no log), and the cast.
            void Cast(Player& p, uint32 spell)
            {
                DropForcedProcs();
                ForceProcs(p, kRevitalize2, true, kForced);
                m_friend->SetHealth(kHurt);
                m_from = m_rec.Packets().size();
                p.CastSpell(m_friend, spell, true);
            }

            /// The mana 81094 gave in step k's windows, in order.
            std::vector<int64> Gains(uint32 k) const
            {
                std::string const amounts = EnergizeAmounts(k, kRevitalizeMana);
                std::vector<int64> gains;
                for (size_t at = 0; at < amounts.size(); )
                {
                    size_t const end = amounts.find('+', at);
                    gains.push_back(std::stoll(amounts.substr(at, end - at)));
                    at = end == std::string::npos ? amounts.size() : end + 1;
                }
                return gains;
            }

            /// `gains[n]` in tenths of a percent of his maximum mana, rounded; 0 when there is no such gain.
            static int64 Tenths(Player& p, std::vector<int64> const& gains, size_t n)
            {
                int64 const max = int64(p.GetMaxPower(POWER_MANA));
                return n < gains.size() && max > 0 ? (gains[n] * 1000 + max / 2) / max : 0;
            }

            static constexpr uint32 kHurt = 1000;

            Player* m_friend = NULL;
            size_t m_from = 0;
            int64 m_gain = 0;
            int64 m_second = 0;
            int64 m_regrowth = 0;
            uint32 m_replenish = 0;
            bool m_staged = false;
        };
    }

    void RegisterDruidRevitalizeScenarios(Runner& r)
    {
        r.Register(new DruidRevitalize());
    }
}
