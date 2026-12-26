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
 * @file ScenariosDruidLifebloom.cpp
 * @brief Lifebloom: the one target each druid has it on (2418) and its bloom (2419).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kLifebloom = 33763;
        constexpr uint32 kBloom = 33778;
        constexpr uint32 kLifebloomMana = 64372;

        // --- 2418 --------------------------------------------------------------------------------------------------

        /**
         * S2418 `druid-lifebloom-one-target`: in one act he casts Lifebloom on the friend A, a second druid casts his
         * on A, then he casts on B; after that, in Tree of Life, he casts on A and on B again; then, the form ended, on
         * A once more.
         *
         * `a=<his on A>,other=<the other's on A>,b=<his on B>,bloom=<blooms so far>,tree=<friends holding his in
         * Tree>,after=<his on A>/<his on B>`. OK at `a=0,other=1,b=1,bloom=0,tree=2,after=1/0`: a cast on a second
         * friend takes his off the first, without a bloom, never another druid's, and not in Tree of Life, where a
         * refresh leaves both; out of the form a refresh takes the other one off. At the base (BUG)
         * `a=1,other=1,b=1,bloom=0,tree=2,after=1/1`.
         */
        class DruidLifebloomOneTarget : public DruidProofScenario
        {
        public:
            DruidLifebloomOneTarget()
                : DruidProofScenario("druid-lifebloom-one-target", 2418, "druidLifebloom") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 33763: 49 fields, fnv 5004a2a1
{ 33763, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1049716851 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 94447: 49 fields, fnv de1e3c17
{ 94447, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1052099215 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33778: 26 fields, fnv 9f4b84ba
{ 33778, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                Player* first = FriendCaster(CLASS_PRIEST);
                Player* second = FriendCaster(CLASS_PRIEST);
                Player* druid = FriendCaster(CLASS_DRUID);
                if (!first || !second || !druid)
                {
                    return;
                }
                ObjectGuid const his = p->GetObjectGuid();
                size_t const from = m_rec.Packets().size();
                p->CastSpell(first, kLifebloom, true);
                druid->CastSpell(first, kLifebloom, true);
                p->CastSpell(second, kLifebloom, true);
                int64 const onFirst = Holding(*first, his);
                int64 const others = Holding(*first, druid->GetObjectGuid());
                int64 const onSecond = Holding(*second, his);
                size_t const blooms = HealsSince(m_rec, from, *p, kBloom).size() +
                                      HealsSince(m_rec, from, *druid, kBloom).size();

                m_staged = EnterForm(*p, kTree);
                p->CastSpell(first, kLifebloom, true);
                p->CastSpell(second, kLifebloom, true);
                int64 const inTree = Holding(*first, his) + Holding(*second, his);
                m_staged = EnterForm(*p, 0) && m_staged;
                p->CastSpell(first, kLifebloom, true);
                std::string const after = std::to_string(Holding(*first, his)) + "/" +
                                          std::to_string(Holding(*second, his));
                GroupBreak(*p);

                m_value = "a=" + std::to_string(onFirst) + ",other=" + std::to_string(others) + ",b=" +
                          std::to_string(onSecond) + ",bloom=" + std::to_string(blooms) + ",tree=" +
                          std::to_string(inTree) + ",after=" + after;
                m_rec.Note(m_value);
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
                    return "INVALID(a friend did not spawn, or he did not enter and leave Tree of Life)";
                }
                bool const ok = m_value == "a=0,other=1,b=1,bloom=0,tree=2,after=1/0";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "one druid keeps Lifebloom on one target outside Tree of Life, at a refresh too)";
            }

        private:
            static constexpr size_t kSteps = 1;
            static constexpr uint32 kActMs = 1500;

            static int64 Holding(Unit const& unit, ObjectGuid caster)
            {
                return unit.Auras().GetSpellAuraHolder(kLifebloom, caster) ? 1 : 0;
            }

            std::string m_value;
            bool m_staged = false;
        };

        // --- 2419 --------------------------------------------------------------------------------------------------

        /**
         * S2419 `druid-lifebloom-bloom`: on one friend, a single Lifebloom runs out; then three stacks, refreshed by a
         * fourth cast, run out; then three stacks are dispelled at once by the Camel. After that his spell power is
         * raised by 10000, and one stack and three stacks run out again.
         *
         * `ratio=<the bloom of three stacks over that of one, percent>,refresh=<blooms at the refresh>,dispel=<blooms
         * at the dispel>,mana=<yes when mana came back>,power=<a>/<b>`, where a (one stack) and b (three) are what the
         * raised healing power added to the bloom for each stack, in percent of the rise. OK at
         * `ratio=300,refresh=0,dispel=1,mana=no,power=28/28`: the bloom grows with the stacks, takes effect 1's 0.284
         * of his spell power for each, comes at the end and on a dispel but not at a refresh, and returns no mana (the
         * 4.3.4 text holds none). At the base (BUG) `ratio=300,refresh=0,dispel=1,mana=yes,power=0/0`. A bloom can be
         * a critical strike, so every critical roll of his is forced to fail.
         */
        class DruidLifebloomBloom : public DruidProofScenario
        {
        public:
            DruidLifebloomBloom() : DruidProofScenario("druid-lifebloom-bloom", 2419, "druidLifebloom") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, Wait(kEveryMs)); }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 33763: 49 fields, fnv 5004a2a1
{ 33763, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1049716851 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33778: 26 fields, fnv 9f4b84ba
{ 33778, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 64372: 26 fields, fnv 9e81b5a9
{ 64372, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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

                // a bloom can be a critical strike: the rolls of this step's ticks and blooms are forced to fail
                DropForced();
                for (uint32 n = 0; n < kForcedRolls; ++n)
                {
                    Force(*p, Combat::ForcedRoll::SpecialCrit, Combat::ForcedOutcome::Hit);
                }

                switch (k)
                {
                    case 0:
                        SetMana(*p, 50);
                        m_from = m_rec.Packets().size();
                        p->CastSpell(m_friend, kLifebloom, true);
                        m_staged = Stacks(*p) == 1;
                        break;
                    case 1:
                    {
                        m_one = Blooms(*p);
                        m_from = m_rec.Packets().size();
                        for (uint32 n = 0; n < kStacks; ++n)
                        {
                            p->CastSpell(m_friend, kLifebloom, true);
                        }
                        p->CastSpell(m_friend, kLifebloom, true);   // the refresh
                        m_staged = m_staged && Stacks(*p) == kStacks;
                        m_refresh = Blooms(*p).size();
                        break;
                    }
                    case 2:
                    {
                        m_three = Blooms(*p);
                        for (uint32 n = 0; n < kStacks; ++n)
                        {
                            p->CastSpell(m_friend, kLifebloom, true);
                        }
                        m_staged = m_staged && Stacks(*p) == kStacks;
                        m_from = m_rec.Packets().size();
                        m_friend->Auras().RemoveAuraHolderDueToSpellByDispel(kLifebloom, kStacks, p->GetObjectGuid(),
                                                                             camel);
                        m_dispel = Blooms(*p).size();
                        m_staged = m_staged && Stacks(*p) == 0;

                        int32 const before = p->Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE);
                        m_staged = StageSpellPower(*p, p->Combat().SpellBaseDamageBonusDone(SPELL_SCHOOL_MASK_NATURE) +
                                                       kRaise) && m_staged;
                        m_rise = p->Combat().SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE) - before;
                        m_from = m_rec.Packets().size();
                        p->CastSpell(m_friend, kLifebloom, true);
                        m_staged = m_staged && Stacks(*p) == 1;
                        break;
                    }
                    case 3:
                        m_raisedOne = Blooms(*p);
                        m_from = m_rec.Packets().size();
                        for (uint32 n = 0; n < kStacks; ++n)
                        {
                            p->CastSpell(m_friend, kLifebloom, true);
                        }
                        m_staged = m_staged && Stacks(*p) == kStacks;
                        break;
                    default:
                        m_raisedThree = Blooms(*p);
                        GroupBreak(*p);
                        break;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(a step did not run)";
                }
                if (!m_staged || m_one.size() != 1 || m_three.size() != 1 || m_raisedOne.size() != 1 ||
                    m_raisedThree.size() != 1 || m_one[0] <= 0 || m_rise <= 0)
                {
                    return "INVALID(the stacks were not as cast, or a Lifebloom that ran out did not bloom once)";
                }
                bool mana = false;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    mana = mana || !EnergizeAmounts(k, kLifebloomMana).empty();
                }
                int64 const ratio = (m_three[0] * 100 + m_one[0] / 2) / m_one[0];
                std::string const value = "ratio=" + std::to_string(ratio) + ",refresh=" + std::to_string(m_refresh) +
                                          ",dispel=" + std::to_string(m_dispel) + ",mana=" + Word(mana) +
                                          ",power=" + std::to_string(PerStack(m_raisedOne[0] - m_one[0], 1)) + "/" +
                                          std::to_string(PerStack(m_raisedThree[0] - m_three[0], kStacks));
                bool const ok = value == "ratio=300,refresh=0,dispel=1,mana=no,power=28/28";
                return value + (ok ? "(OK: " : "(BUG: ") +
                       "the bloom grows with the stacks and spell power, comes at the end and on a dispel, no mana)";
            }

        private:
            static constexpr size_t kSteps = 5;
            static constexpr uint32 kStacks = 3;
            static constexpr uint32 kForcedRolls = 16;     ///< more than one step's ticks and blooms
            static constexpr int32 kRaise = 10000;         ///< the spell power added for the last two blooms
            static constexpr uint32 kEveryMs = 11500;      ///< past Lifebloom's 10 s

            uint32 Stacks(Player& p) const
            {
                SpellAuraHolder const* holder = m_friend->Auras().GetSpellAuraHolder(kLifebloom, p.GetObjectGuid());
                return holder ? holder->GetStackAmount() : 0;
            }

            /// `gain` for each of `stacks`, in percent of the rise of his healing power, rounded.
            int64 PerStack(int64 gain, int64 stacks) const
            {
                return (gain * 100 + m_rise * stacks / 2) / (m_rise * stacks);
            }

            /// The amounts of his blooms since the mark.
            std::vector<int64> Blooms(Player& p) const { return HealsSince(m_rec, m_from, p, kBloom); }

            Player* m_friend = NULL;
            size_t m_from = 0;
            std::vector<int64> m_one;
            std::vector<int64> m_three;
            std::vector<int64> m_raisedOne;
            std::vector<int64> m_raisedThree;
            int64 m_rise = 0;
            size_t m_refresh = 0;
            size_t m_dispel = 0;
            bool m_staged = false;
        };
    }

    void RegisterDruidLifebloomScenarios(Runner& r)
    {
        r.Register(new DruidLifebloomOneTarget());
        r.Register(new DruidLifebloomBloom());
    }
}
