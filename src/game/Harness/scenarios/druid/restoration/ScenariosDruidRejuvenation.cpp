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
#include "entities/player/PlayerRegistry.h"

#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidRejuvenation.cpp
 * @brief Rejuvenation at its apply: the instant part of Gift of the Earthmother and tier 8 (2551) and Timeslip of
 * tier 13 (2552).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kRejuvenation = 774;
        constexpr uint32 kRegrowth = 8936;
        constexpr uint32 kInstant = 64801;
        constexpr uint32 kEarthmother3 = 51181;
        constexpr uint32 kEarthmother2 = 51180;
        constexpr uint32 kEarthmother1 = 51179;
        constexpr uint32 kTierEight = 64760;
        constexpr uint32 kTierThirteen = 105770;
        constexpr int32 kSpellPower = 10000;

        /// The values joined by `/`; "0" when there is none.
        std::string Healed(std::vector<int64> const& amounts)
        {
            std::string text;
            for (int64 amount : amounts)
            {
                text += (text.empty() ? "" : "/") + std::to_string(amount);
            }
            return text.empty() ? "0" : text;
        }

        // --- 2551 --------------------------------------------------------------------------------------------------

        /**
         * S2551 `druid-rejuvenation-instant`: a level 85 Restoration druid with 10000 spell power and Gift of the
         * Earthmother rank 3 (51181) casts Rejuvenation (774, triggered) on a friend. Then the talent is taken from
         * him, tier 8's four pieces (64760) put on him and Tree of Life entered, and he casts it on a second friend.
         *
         * `instant=<the 64801 heals of the first cast>,tier8=<those of the second>`. OK at `instant=1984,tier8=3805`:
         * 15 percent of four ticks of 3308, and one tick of the Tree. BUG `instant=0,tier8=4375`: the talent's part is
         * not paid, and tier 8's takes Tree of Life's percent a second time.
         */
        class DruidRejuvenationInstant : public DruidProofScenario
        {
        public:
            DruidRejuvenationInstant()
                : DruidProofScenario("druid-rejuvenation-instant", 2551, "druidRejuvenation") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kRestoration, { kEarthmother3 });
            }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 774: 49 fields, fnv 4fb4315b
{ 774, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 189 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 64801: 26 fields, fnv 5018fb79
{ 64801, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51181: 49 fields, fnv c960cfa2
{ 51181, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 21 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 21 }, { "eff1.EffectSpellClassMask.Flags", 68719476736 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 51180: 49 fields, fnv af367caa
{ 51180, { { "eff0.present", 1 }, { "eff0.Effect", 3 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 68719476736 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 51179: 49 fields, fnv 698e0672
{ 51179, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 21 }, { "eff0.EffectSpellClassMask.Flags", 68719476736 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 5 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 64760: 26 fields, fnv 4ff48908
{ 64760, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8589934592 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33891: 49 fields, fnv 571e79d4
{ 33891, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5420: 49 fields, fnv 96c2f7bc
{ 5420, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 136 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 101 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.EffectSpellClassMask.Flags", 288230444871188560 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 48421: 26 fields, fnv 48a7bb2b
{ 48421, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 79 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 72 }, { "eff0.EffectSpellClassMask.Flags", 108086391064232455 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81097: 72 fields, fnv c1ec17d3
{ 81097, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -100 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 576 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 200 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 512 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 108 }, { "eff2.EffectBasePoints", 30 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectSpellClassMask.Flags", 1 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 81098: 49 fields, fnv 4a78d7be
{ 81098, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 10 }, { "eff0.EffectSpellClassMask.Flags", 1 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 94447 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 68719476736 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 87305: 49 fields, fnv c86cfbce
{ 87305, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 432345572817502432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 77495: 49 fields, fnv a90c78e6
{ 77495, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1067450368 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 125 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 18562: 26 fields, fnv b2933cbe
{ 18562, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057568588 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85101: 26 fields, fnv 09f03e36
{ 85101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 134 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 96429: 26 fields, fnv 05e31643
{ 96429, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790688 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p)
                {
                    return;
                }
                Player* first = FriendCaster(CLASS_PRIEST);
                Player* second = FriendCaster(CLASS_PRIEST);
                if (!first || !second)
                {
                    return;
                }
                m_staged = StageSpellPower(*p, kSpellPower) && p->HasSpell(kEarthmother3);

                size_t from = m_rec.Packets().size();
                p->CastSpell(first, kRejuvenation, true);
                int32 const tick = AmountOf(*first, kRejuvenation, EFFECT_INDEX_0, p->GetObjectGuid());
                std::vector<int64> const talent = HealsSince(m_rec, from, *p, kInstant);

                for (uint32 rank : { kEarthmother3, kEarthmother2, kEarthmother1 })
                {
                    p->removeSpell(rank, false, false);
                    m_staged = m_staged && !p->HasSpell(rank);
                }
                p->CastSpell(p, kTierEight, true);
                m_staged = m_staged && Holds(p, kTierEight) == 1 && EnterForm(*p, kTree);
                from = m_rec.Packets().size();
                p->CastSpell(second, kRejuvenation, true);
                int32 const treeTick = AmountOf(*second, kRejuvenation, EFFECT_INDEX_0, p->GetObjectGuid());
                std::vector<int64> const tier = HealsSince(m_rec, from, *p, kInstant);
                EnterForm(*p, 0);
                GroupBreak(*p);

                m_value = "instant=" + Healed(talent) + ",tier8=" + Healed(tier);
                m_tier = tier.size() == 1 ? tier[0] : 0;
                m_instant = talent.size() == 1 ? talent[0] : 0;
                m_rec.Note("a tick of his Rejuvenation: " + std::to_string(tick) + ", in Tree of Life " +
                           std::to_string(treeTick) + "; " + m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (!m_staged || m_value.empty())
                {
                    return "INVALID(a friend, the spell power, the talent, the set bonus or the form was not staged)";
                }
                bool const ok = m_instant == 1984 && m_tier == 3805;
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "Rejuvenation heals at once for the talent's share of all its ticks, and for one tick with tier "
                       "8, no bonus added twice)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kActMs = 1500;

            std::string m_value;
            int64 m_instant = 0;
            int64 m_tier = 0;
            bool m_staged = false;
        };

        // --- 2552 --------------------------------------------------------------------------------------------------

        /**
         * S2552 `druid-timeslip`: a level 85 Restoration druid with 10000 spell power, Gift of the Earthmother rank 3
         * and tier 13's four pieces (105770). With its chance forced to land he casts Rejuvenation on a friend and
         * Regrowth on a second; with it forced to fail, Rejuvenation on a third, taken off again at once. The first
         * Rejuvenation then runs out.
         *
         * `rejuv=<whole ms>,regrowth=<whole ms>,instant=<the 64801 heals of the first cast>,no=<whole ms>`. OK at
         * `rejuv=24000,regrowth=12000,instant=3969,no=12000` and 8 ticks: twice the duration, and the instant part
         * counts the ticks it has. BUG `rejuv=12000,regrowth=6000,instant=0,no=12000`.
         */
        class DruidTimeslip : public DruidProofScenario
        {
        public:
            DruidTimeslip() : DruidProofScenario("druid-timeslip", 2552, "druidTimeslip") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kRestoration, { kEarthmother3 });
            }

            std::vector<Step> Steps() const override { return { Wait(kRunMs), Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 774: 49 fields, fnv 4fb4315b
{ 774, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 189 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 8936: 49 fields, fnv 0844db7c
{ 8936, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050038973 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1072064102 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1022524339 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 64801: 26 fields, fnv 5018fb79
{ 64801, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 51181: 49 fields, fnv c960cfa2
{ 51181, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 21 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188496 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 21 }, { "eff1.EffectSpellClassMask.Flags", 68719476736 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 105770: 26 fields, fnv e1859eca
{ 105770, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 12 }, { "eff0.EffectSpellClassMask.Flags", 2097168 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 100977: 49 fields, fnv 57682f0e
{ 100977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff0.EffectSpellClassMask.Flags2", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 128 }, { "eff1.EffectSpellClassMask.Flags2", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 87305: 49 fields, fnv c86cfbce
{ 87305, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 432345572817502432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 77495: 49 fields, fnv a90c78e6
{ 77495, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1067450368 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 125 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 18562: 26 fields, fnv b2933cbe
{ 18562, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057568588 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85101: 26 fields, fnv 09f03e36
{ 85101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 134 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 96429: 26 fields, fnv 05e31643
{ 96429, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790688 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p)
                {
                    return;
                }
                if (k == 1 && atRead)
                {
                    m_ticks = TicksSince(m_rec, m_from, *p, kRejuvenation).size();
                    m_rec.Note("ticks of the first Rejuvenation: " + std::to_string(m_ticks));
                    GroupBreak(*p);
                    return;
                }
                if (k != 0 || atRead)
                {
                    return;
                }
                Player* first = FriendCaster(CLASS_PRIEST);
                Player* second = FriendCaster(CLASS_PRIEST);
                Player* third = FriendCaster(CLASS_PRIEST);
                if (!first || !second || !third)
                {
                    return;
                }
                // a tick is logged only where there is health to restore
                first->SetMaxHealth(kRoomToHeal);
                first->SetHealth(1);
                ObjectGuid const his = p->GetObjectGuid();
                m_staged = StageSpellPower(*p, kSpellPower);
                p->CastSpell(p, kTierThirteen, true);
                m_staged = m_staged && Holds(p, kTierThirteen) == 1;

                m_from = m_rec.Packets().size();
                int64 const rejuv = CastAndRead(*p, *first, kRejuvenation, true);
                std::vector<int64> const instant = HealsSince(m_rec, m_from, *p, kInstant);
                int64 const regrowth = CastAndRead(*p, *second, kRegrowth, true);
                int64 const refused = CastAndRead(*p, *third, kRejuvenation, false);
                third->Auras().RemoveAurasByCasterSpell(kRejuvenation, his);
                DropForcedProcs();

                m_long = rejuv == 24000;
                m_value = "rejuv=" + std::to_string(rejuv) + ",regrowth=" + std::to_string(regrowth) + ",instant=" +
                          Healed(instant) + ",no=" + std::to_string(refused);
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged || m_value.empty())
                {
                    return "INVALID(a friend, the spell power or the set bonus was not staged)";
                }
                bool const ok = m_value == "rejuv=24000,regrowth=12000,instant=3969,no=12000" && m_ticks == 8;
                return m_value + (ok ? "(OK: " : "(BUG: ") + "tier 13's four pieces double a Rejuvenation or Regrowth "
                       "on their chance; " + (m_long ? "the doubled" : "the") + " Rejuvenation ticked " +
                       std::to_string(m_ticks) + " times)";
            }

        private:
            static constexpr size_t kSteps = 2;
            static constexpr uint32 kRunMs = 26000;        ///< past a doubled Rejuvenation's 24 s
            static constexpr uint32 kActMs = 1000;
            static constexpr uint32 kRoomToHeal = 200000;   ///< more than all the first Rejuvenation heals

            /// His `spell` on `friendPlayer` with Timeslip's chance forced to `lands` and no critical heal; the whole
            /// duration of the aura it left, in ms, -1 when there is none.
            static int64 CastAndRead(Player& p, Player& friendPlayer, uint32 spell, bool lands)
            {
                DropForcedProcs();
                ForceProc(p, kTierThirteen, lands);
                DropForced();
                Force(p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                p.CastSpell(&friendPlayer, spell, true);
                SpellAuraHolder const* holder = friendPlayer.Auras().GetSpellAuraHolder(spell, p.GetObjectGuid());
                return holder ? int64(holder->GetAuraMaxDuration()) : -1;
            }

            std::string m_value;
            size_t m_from = 0;
            size_t m_ticks = 0;
            bool m_long = false;
            bool m_staged = false;
        };
    }

    void RegisterDruidRejuvenationScenarios(Runner& r)
    {
        r.Register(new DruidRejuvenationInstant());
        r.Register(new DruidTimeslip());
    }
}
