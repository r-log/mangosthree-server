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
 * @file ScenariosDruidWildGrowth.cpp
 * @brief Wild Growth: how its ticks fall (2557) and how many it heals (2558).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kWildGrowth = 48438;
        constexpr uint32 kGlyphOfWildGrowth = 62970;
        constexpr uint32 kTierTenTwo = 70658;

        // --- 2557 --------------------------------------------------------------------------------------------------

        /**
         * S2557 `druid-wild-growth-fall`: a level 85 Restoration druid with 10000 spell power casts Wild Growth on
         * himself and reads its seven ticks, none critical; then the same with tier 10's two pieces (70658).
         *
         * `first=<first tick>,last=<last tick>,sum=<the seven>,tier10=<first>/<last with the set>`. OK at
         * `first=1288,last=864,sum=7532,tier10=1288/992`: of the flat tick, (425 + 436) x 1.25 = 1076, only the
         * spell's own part, 1076 - 545 = 531, falls, from x1.4 to x0.6, and the set makes each step 30 percent
         * smaller. At the base (BUG) `first=1527,last=625,sum=7532`: the whole tick falls.
         */
        class DruidWildGrowthFall : public DruidProofScenario
        {
        public:
            DruidWildGrowthFall() : DruidProofScenario("druid-wild-growth-fall", 2557, "druidWildGrowth") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kRestoration); }

            std::vector<uint32> KitSpells() const override { return { kWildGrowth }; }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, Wait(kEveryMs)); }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 48438: 72 fields, fnv eb1049af
{ 48438, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1026752197 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 10 }, { "eff0.ImplicitTarget_0", 63 }, { "eff0.ImplicitTarget_1", 31 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 10 }, { "eff1.ImplicitTarget_0", 87 }, { "eff1.ImplicitTarget_1", 31 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 5 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 70658: 26 fields, fnv 69bd9770
{ 70658, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 288230376151711744 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                    m_staged = StageSpellPower(*p, kSpellPower);
                }
                else
                {
                    m_ticks[k - 1] = TicksSince(m_rec, m_from, *p, kWildGrowth);
                }
                if (k == 1)
                {
                    PutAura(p, kTierTenTwo, p);
                    m_staged = m_staged && p->Auras().HasAura(kTierTenTwo);
                }
                if (k + 1 < kSteps)
                {
                    DropForced();
                    for (uint32 n = 0; n < kRolls; ++n)
                    {
                        Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                    }
                    p->SetHealth(1);                        // a tick on a full unit logs nothing
                    // a triggered cast starts the category cooldown too, and it outlasts the stepped clock
                    m_staged = ReadyAgain(*p, kWildGrowth) && m_staged;
                    m_from = m_rec.Packets().size();
                    p->CastSpell(p, kWildGrowth, true);
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                std::vector<int64> const& plain = m_ticks[0];
                std::vector<int64> const& set = m_ticks[1];
                if (!m_staged || plain.size() != kTicks || set.size() != kTicks)
                {
                    return "INVALID(the stage or a cast failed: ticks " + std::to_string(plain.size()) + "/" +
                           std::to_string(set.size()) + ")";
                }
                int64 sum = 0;
                for (int64 tick : plain)
                {
                    sum += tick;
                }
                std::string const value = "first=" + std::to_string(plain.front()) + ",last=" +
                                          std::to_string(plain.back()) + ",sum=" + std::to_string(sum) + ",tier10=" +
                                          std::to_string(set.front()) + "/" + std::to_string(set.back());
                bool const ok = value == "first=1288,last=864,sum=7532,tier10=1288/992";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "only the spell's own part of the tick falls, and tier 10 slows the fall)";
            }

        private:
            static constexpr size_t kSteps = 3;
            static constexpr size_t kTicks = 7;
            static constexpr uint32 kRolls = 8;
            static constexpr int32 kSpellPower = 10000;
            static constexpr uint32 kEveryMs = 8500;       ///< past Wild Growth's 7 s

            std::vector<int64> m_ticks[2];
            size_t m_from = 0;
            bool m_staged = false;
        };

        // --- 2558 --------------------------------------------------------------------------------------------------

        /**
         * S2558 `druid-wild-growth-targets`: seven hurt group members stand near him. Wild Growth on himself, triggered:
         * plain, with Glyph of Wild Growth (62970), in Tree of Life, and in Tree of Life with the glyph; the members
         * holding it are counted after each cast.
         *
         * `<plain>/<glyph>/<tree>/<tree and glyph>`. OK at `5/6/7/8`: effect 2's five, one more for the glyph and two
         * more in Tree of Life. At the base (BUG) `5/6/5/6`: the form adds none.
         */
        class DruidWildGrowthTargets : public DruidProofScenario
        {
        public:
            DruidWildGrowthTargets()
                : DruidProofScenario("druid-wild-growth-targets", 2558, "druidWildGrowth") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kRestoration); }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 48438: 72 fields, fnv eb1049af
{ 48438, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1026752197 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_1", 10 }, { "eff0.ImplicitTarget_0", 63 }, { "eff0.ImplicitTarget_1", 31 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectRadiusIndex_1", 10 }, { "eff1.ImplicitTarget_0", 87 }, { "eff1.ImplicitTarget_1", 31 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 5 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 62970: 49 fields, fnv 8ae8638d
{ 62970, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 23 }, { "eff0.EffectSpellClassMask.Flags", 288230376151711744 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 2000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 11 }, { "eff1.EffectSpellClassMask.Flags", 288230376151711744 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33891: 49 fields, fnv 571e79d4
{ 33891, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 36 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 77 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 17 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5420: 49 fields, fnv 96c2f7bc
{ 5420, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 136 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 126 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 101 }, { "eff2.EffectBasePoints", 120 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectMiscValue_0", 1 }, { "eff2.EffectSpellClassMask.Flags", 288230444871188560 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                std::vector<Player*> members(1, p);
                for (uint32 n = 0; n < kFriends; ++n)
                {
                    Player* mate = FriendCaster(CLASS_PRIEST);
                    if (!mate)
                    {
                        GroupBreak(*p);
                        return;
                    }
                    mate->SetHealth(uint32(uint64(mate->GetMaxHealth()) * (10 + 5 * n) / 100));
                    members.push_back(mate);
                }

                std::vector<int64> counts;
                counts.push_back(Healed(*p, members));
                PutAura(p, kGlyphOfWildGrowth, p);
                m_staged = p->Auras().HasAura(kGlyphOfWildGrowth);
                counts.push_back(Healed(*p, members));
                p->Auras().RemoveAurasDueToSpell(kGlyphOfWildGrowth);
                m_staged = EnterForm(*p, kTree) && m_staged;
                counts.push_back(Healed(*p, members));
                PutAura(p, kGlyphOfWildGrowth, p);
                m_staged = p->Auras().HasAura(kGlyphOfWildGrowth) && m_staged;
                counts.push_back(Healed(*p, members));
                p->Auras().RemoveAurasDueToSpell(kGlyphOfWildGrowth);
                m_staged = EnterForm(*p, 0) && m_staged;
                GroupBreak(*p);

                m_value = Slashed(counts);
                m_rec.Note("healed: " + m_value);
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
                    return "INVALID(a friend did not spawn, or the glyph or the form was not held)";
                }
                bool const ok = m_value == "5/6/7/8";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "Wild Growth heals five, one more with its glyph and two more in Tree of Life)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kFriends = 7;           ///< the harness holds eight players
            static constexpr uint32 kActMs = 1500;

            /// One cast on himself: how many members hold his Wild Growth, which is then taken off all of them.
            static int64 Healed(Player& p, std::vector<Player*> const& members)
            {
                ReadyAgain(p, kWildGrowth);
                p.CastSpell(&p, kWildGrowth, true);
                int64 held = 0;
                for (Player* member : members)
                {
                    held += member->Auras().GetSpellAuraHolder(kWildGrowth, p.GetObjectGuid()) ? 1 : 0;
                    member->Auras().RemoveAurasDueToSpell(kWildGrowth);
                }
                return held;
            }

            std::string m_value;
            bool m_staged = false;
        };
    }

    void RegisterDruidWildGrowthScenarios(Runner& r)
    {
        r.Register(new DruidWildGrowthFall());
        r.Register(new DruidWildGrowthTargets());
    }
}
