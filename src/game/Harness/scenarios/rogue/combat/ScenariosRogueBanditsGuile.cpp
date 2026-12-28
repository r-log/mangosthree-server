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

#include "Harness/scenarios/rogue/RogueScenarioHelpers.h"

#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosRogueBanditsGuile.cpp
 * @brief The scenarios of Bandit's Guile: the levels and their damage (2997), what a miss, another enemy, time and
 * another rogue do (2998), Redirect taking the insight along (2999) and the talent going (3065).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kSinisterStrike = 1752;
        constexpr uint32 kRevealingStrike = 84617;
        constexpr uint32 kRedirect = 73981;
        constexpr uint32 kGuile = 84654;                ///< rank 3: every strike that lands counts
        constexpr uint32 kShallow = 84745;
        constexpr uint32 kModerate = 84746;
        constexpr uint32 kDeep = 84747;
        constexpr uint32 kDebuff = 84748;
        constexpr uint32 kStepMs = 1500;

        /**
         * What the three share: a level 85 orc Combat rogue with Bandit's Guile at rank 3 and Revealing Strike, his
         * strikes forced to hit without a crit against a Camel three yards ahead with no armor, both of them at full
         * health (his swings at the Camel end after each strike).
         */
        class RogueInsightScenario : public RogueProofScenario
        {
        public:
            RogueInsightScenario(char const* name, int order, char const* ownCategory)
                : RogueProofScenario(name, order, ownCategory) {}

        protected:
            std::vector<uint32> KitSpells() const override { return { kSinisterStrike, kRedirect }; }

            std::vector<std::pair<uint32, uint32> > Talents() const override
            {
                return TreeTalents(kCombat, { kGuile, kRevealingStrike });
            }

            /// A Camel he aims at swings at him.
            bool TakesDamage() const override { return true; }

            std::vector<SpellPrint> Prints() const override
            {
                return RoguePrints(kCombat, {
// 13741: 49 fields, fnv c1240e95
{ 13741, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 107 }, { "eff0.EffectBasePoints", 1000 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 1 }, { "eff0.EffectSpellClassMask.Flags", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", -15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 8 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 84654: 26 fields, fnv 2f516671
{ 84654, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84745: 26 fields, fnv 3030c4e3
{ 84745, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84746: 26 fields, fnv 1f1f603a
{ 84746, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84747: 26 fields, fnv 2f516671
{ 84747, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 127 }, { "eff0.EffectSpellClassMask.Flags", 4194304 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 84748: 49 fields, fnv 87fbf031
{ 84748, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 271 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 1190085062890316559 }, { "eff0.EffectSpellClassMask.Flags2", 2 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 343 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 1752: 72 fields, fnv b838c5ed
{ 1752, { { "eff0.present", 1 }, { "eff0.Effect", 121 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 31 }, { "eff2.EffectBasePoints", 42 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectRealPointsPerLevel", 1060907254 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 84617: 72 fields, fnv 8de6eb02
{ 84617, { { "eff0.present", 1 }, { "eff0.Effect", 31 }, { "eff0.EffectBasePoints", 81 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1063054737 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 80 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 35 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 6 }, { "eff2.EffectIndex", 2 } } },
// 73981: 26 fields, fnv 31bf630a
{ 73981, { { "eff0.present", 1 }, { "eff0.Effect", 80 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                    });
            }

            /// One strike with `spell` at `camel`, brought into reach, that lands as `hit` says; the damage it dealt.
            int64 StrikeWith(Player& p, Creature& camel, uint32 spell = kSinisterStrike,
                             Combat::ForcedOutcome hit = Combat::ForcedOutcome::Hit)
            {
                Ready(p, camel);
                ReadyAgain(p, spell);
                ArmStrike(p, hit);
                size_t const from = m_rec.Packets().size();
                SpellCastResult const result = Strike(p, camel, spell);
                p.Combat().AttackStop();
                DropForced();
                if (result != SPELL_CAST_OK)
                {
                    m_rec.Note("strike " + U(spell) + " refused: " + RefusalName(result));
                }
                std::vector<int64> const amounts = DamagesSince(m_rec, from, p, spell);
                return amounts.empty() ? 0 : amounts.front();
            }

            /// The Camel three yards ahead, without armor, and both of them at full health.
            void Ready(Player& p, Creature& camel)
            {
                PlaceTarget(p, camel, 3.0f);
                NoArmor(camel);
                camel.SetHealth(camel.GetMaxHealth());
                p.SetHealth(p.GetMaxHealth());
            }

            /// The percent on the Camel from `p`'s debuff (its first effect); 0 without one.
            static int64 Percent(Player const& p, Creature const& camel)
            {
                int32 const amount = AmountOf(camel, kDebuff, EFFECT_INDEX_0, p.GetObjectGuid());
                return amount < 0 ? 0 : amount;
            }

            /// The insight buff he holds, `none` without one.
            static std::string Held(Player const& p)
            {
                for (uint32 spell : { kShallow, kModerate, kDeep })
                {
                    if (p.Auras().HasAura(spell))
                    {
                        return std::to_string(spell);
                    }
                }
                return "none";
            }

            std::string Verdict(St const& st, size_t steps, std::string const& value, char const* expected,
                                char const* detail) const
            {
                EndForced();
                if (!AllStepsRan(st, steps))
                {
                    return "BUG(a step did not run)";
                }
                return value + (value == expected ? "(OK: " : "(BUG: ") + detail + ")";
            }
        };

        /**
         * S2997 `rogue-bandits-guile`: a Sinister Strike every 1.5 s. The debuff's percent after strikes 3, 4, 8 and
         * 12, the buff at 12, a strike and a white swing at the top level in thousandths of the first ones; strikes go
         * on until 12 s after the twelfth, the buff is read at 14 s and at 16 s, then four strikes. The twelve strikes
         * take 16.5 s, so the top level also proves that each success renews.
         *
         * BUG `l3=0,l4=0,l8=0,l12=0,self=none,spell=1000,white=1000,deep=no/no,anew=0`
         * OK `l3=0,l4=10,l8=20,l12=30,self=84747,spell=1300,white=1300,deep=yes/no,anew=10`
         */
        class RogueBanditsGuile : public RogueInsightScenario
        {
        public:
            RogueBanditsGuile() : RogueInsightScenario("rogue-bandits-guile", 2997, "rogueBanditsGuile") {}

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps, Wait(kStepMs));
                steps[kAt12s] = Wait(2000);         // the next step is 14 s after the twelfth strike
                steps[kAt14s] = Wait(2000);         // and the one after it 16 s after
                return steps;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                Mark(st, k, atRead);
                if (atRead || !p || !camel)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k == 0)
                {
                    HoldWeaponDamage(*p, BASE_ATTACK);
                    HoldWeaponDamage(*p, OFF_ATTACK);
                    reads["white"] = WhiteSwing(*p, *camel);
                }
                if (k == kAt14s || k == kAt16s)
                {
                    reads["deep"] = Holds(p, kDeep);
                    return;
                }
                reads["strike"] = StrikeWith(*p, *camel);
                reads["percent"] = Percent(*p, *camel);
                if (k == kTwelfth)
                {
                    m_self = Held(*p);
                }
                if (k == kTwelfth + 1)
                {
                    reads["white"] = WhiteSwing(*p, *camel);
                }
                m_rec.Note("step " + U(k + 1) + ": strike " + std::to_string(reads["strike"]) + ", debuff " +
                           std::to_string(reads["percent"]) + ", held " + Held(*p));
                if (reads.count("white"))
                {
                    m_rec.Note("step " + U(k + 1) + ": white swing " + std::to_string(reads["white"]));
                }
            }

            std::string Own(St const& st) const override
            {
                int64 const spellFirst = Kept(st, 0, "strike");
                int64 const whiteFirst = Kept(st, 0, "white");
                int64 const spellTop = Kept(st, kTwelfth + 1, "strike");
                int64 const whiteTop = Kept(st, kTwelfth + 1, "white");
                std::string const value =
                    "l3=" + std::to_string(Kept(st, 2, "percent")) + ",l4=" + std::to_string(Kept(st, 3, "percent")) +
                    ",l8=" + std::to_string(Kept(st, 7, "percent")) +
                    ",l12=" + std::to_string(Kept(st, kTwelfth, "percent")) + ",self=" + m_self +
                    ",spell=" + std::to_string(Share(spellTop, spellFirst)) +
                    ",white=" + std::to_string(Share(whiteTop, whiteFirst)) +
                    ",deep=" + Word(Kept(st, kAt14s, "deep") == 1) + "/" + Word(Kept(st, kAt16s, "deep") == 1) +
                    ",anew=" + std::to_string(Kept(st, kSteps - 1, "percent"));
                return Verdict(st, kSteps, value,
                               "l3=0,l4=10,l8=20,l12=30,self=84747,spell=1300,white=1300,deep=yes/no,anew=10",
                               "every four successes raise the damage to the enemy by 10%, the top level runs out "
                               "and the count starts again");
            }

        private:
            /// The health one white swing of the main hand takes off the Camel, forced to hit.
            int64 WhiteSwing(Player& p, Creature& camel)
            {
                Ready(p, camel);
                DropForced();
                Force(p, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Hit);
                int64 const damage = StrikeRead(p, &camel, BASE_ATTACK).damage;
                DropForced();
                return damage;
            }

            /// `measured` in thousandths of `base`; 1300 or 1000 when within two damage of it (the engine truncates
            /// each of the two numbers), else rounded; 0 without a base.
            static int64 Share(int64 measured, int64 base)
            {
                if (base <= 0)
                {
                    return 0;
                }
                for (int64 share : { int64(1300), int64(1000) })
                {
                    if (std::llabs(measured * 1000 - share * base) <= 2000)
                    {
                        return share;
                    }
                }
                return (measured * 1000 + base / 2) / base;
            }

            static constexpr uint32 kTwelfth = 11;          ///< the step of the twelfth strike
            static constexpr uint32 kAt12s = 19;            ///< the last strike before the wait, 12 s after it
            static constexpr uint32 kAt14s = 20;
            static constexpr uint32 kAt16s = 21;
            static constexpr uint32 kSteps = 26;            ///< four strikes after the reads

            std::string m_self = "none";
        };

        /**
         * S2998 `rogue-insight-target`: three hits, a dodge and a hit on the first Camel; one strike on a second one
         * (both debuffs, and the buff); three strikes on the first, 16 s, one more; four Revealing Strikes on the
         * second; a second rogue of the talent strikes it four times (the debuffs on it).
         *
         * BUG `dodge=0,other=0/0:none,late=0,reveal=0,both=0`
         * OK `dodge=10,other=0/0:none,late=0,reveal=10,both=2`
         */
        class RogueInsightTarget : public RogueInsightScenario
        {
        public:
            RogueInsightTarget() : RogueInsightScenario("rogue-insight-target", 2998, "rogueInsightTarget") {}

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps, Wait(kStepMs));
                steps[kLateWait] = Wait(16000);
                return steps;
            }

            uint32 TargetCount() const override { return 2; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || st.targets.size() < TargetCount())
                {
                    return;
                }
                Mark(st, k, atRead);
                Creature* first = Get(st.targets[0]);
                Creature* second = Get(st.targets[1]);
                if (atRead || !p || !first || !second)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k <= kFifth)
                {
                    StrikeWith(*p, *first, kSinisterStrike,
                               k == kDodged ? Combat::ForcedOutcome::Dodge : Combat::ForcedOutcome::Hit);
                    reads["first"] = Percent(*p, *first);
                }
                else if (k == kOther)
                {
                    StrikeWith(*p, *second);
                    reads["first"] = Percent(*p, *first);
                    reads["second"] = Percent(*p, *second);
                    m_other = Held(*p);
                }
                else if (k <= kLate)
                {
                    StrikeWith(*p, *first);
                    reads["first"] = Percent(*p, *first);
                }
                else if (k <= kReveal)
                {
                    StrikeWith(*p, *second, kRevealingStrike);
                    reads["second"] = Percent(*p, *second);
                }
                else
                {
                    reads["both"] = Both(*p, *second);
                }
            }

            std::string Own(St const& st) const override
            {
                // a dodge that counted would show before the fifth strike
                int64 const afterDodge = Kept(st, kDodged, "first");
                int64 const dodge = afterDodge ? 99 : Kept(st, kFifth, "first");
                std::string const value =
                    "dodge=" + std::to_string(dodge) + ",other=" + std::to_string(Kept(st, kOther, "first")) + "/" +
                    std::to_string(Kept(st, kOther, "second")) + ":" + m_other +
                    ",late=" + std::to_string(Kept(st, kLate, "first")) +
                    ",reveal=" + std::to_string(Kept(st, kReveal, "second")) +
                    ",both=" + std::to_string(Kept(st, kBoth, "both"));
                return Verdict(st, kSteps, value, "dodge=10,other=0/0:none,late=0,reveal=10,both=2",
                               "a dodge counts nothing, another enemy and 15 s start over, Revealing Strike counts and "
                               "two rogues' debuffs stand on one enemy");
            }

        private:
            /// A second rogue of the talent brings `camel` to level 1; the debuffs of 84748 it then holds.
            int64 Both(Player& p, Creature& camel)
            {
                Player* mate = FriendCaster(CLASS_ROGUE);
                if (!mate)
                {
                    m_rec.Note("the other rogue was not spawned");
                    return 0;
                }
                mate->learnSpell(kGuile, false);
                GiveDaggers(*mate);
                for (uint32 n = 0; n < 4; ++n)
                {
                    StrikeWith(*mate, camel);
                }
                int64 count = 0;
                UnitAuras::SpellAuraHolderBounds const bounds = camel.Auras().GetSpellAuraHolderBounds(kDebuff);
                for (UnitAuras::SpellAuraHolderMap::const_iterator i = bounds.first; i != bounds.second; ++i)
                {
                    count += i->second->IsDeleted() ? 0 : 1;
                }
                m_rec.Note("on the Camel: his debuff " + std::to_string(Percent(p, camel)) + ", the other's " +
                           std::to_string(Percent(*mate, camel)));
                GroupBreak(p);
                return count;
            }

            static constexpr uint32 kDodged = 3;            ///< the fourth strike, after three hits
            static constexpr uint32 kFifth = 4;
            static constexpr uint32 kOther = 5;             ///< the strike on the second Camel, the rogue at level 1
            static constexpr uint32 kLateWait = 8;          ///< the third strike back on the first, before the 16 s
            static constexpr uint32 kLate = 9;
            static constexpr uint32 kReveal = 13;           ///< the fourth Revealing Strike
            static constexpr uint32 kBoth = 14;
            static constexpr uint32 kSteps = 15;

            std::string m_other = "none";
        };

        /**
         * S2999 `rogue-insight-moves`: eight strikes on the first Camel and, 5 s after the last, Redirect to the
         * second (both debuffs, and the time left on the second), then a strike there (the time renewed). 16 s later
         * four strikes on the second, which dies, and Redirect to the first. 16 s later two strikes on the first,
         * Redirect to the third and two strikes there: a count without a level moves too.
         *
         * BUG `a=0,b=0,left=none,renewed=none,dead=0,count=0`
         * OK `a=0,b=20,left=ok,renewed=ok,dead=10,count=10`
         */
        class RogueInsightMoves : public RogueInsightScenario
        {
        public:
            RogueInsightMoves() : RogueInsightScenario("rogue-insight-moves", 2999, "rogueInsightMoves") {}

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps(kSteps, Wait(kStepMs));
                steps[kEighth] = Wait(5000);
                steps[kRenew] = Wait(16000);
                steps[kDead] = Wait(16000);
                return steps;
            }

            uint32 TargetCount() const override { return 3; }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || st.targets.size() < TargetCount())
                {
                    return;
                }
                Mark(st, k, atRead);
                Creature* first = Get(st.targets[0]);
                Creature* second = Get(st.targets[1]);
                Creature* third = Get(st.targets[2]);
                if (atRead || !p || !first || !second || !third)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (k <= kEighth)
                {
                    StrikeWith(*p, *first);
                }
                else if (k == kMove)
                {
                    Redirect(*p, *second);
                    reads["a"] = Percent(*p, *first);
                    reads["b"] = Percent(*p, *second);
                    reads["left"] = LeftOf(*second, kDebuff);
                }
                else if (k == kRenew)
                {
                    StrikeWith(*p, *second);
                    reads["left"] = LeftOf(*second, kDebuff);
                }
                else if (k < kDead)
                {
                    StrikeWith(*p, *second);
                }
                else if (k == kDead)
                {
                    second->SetHealth(0);
                    second->SetDeathState(JUST_DIED);
                    Redirect(*p, *first);
                    reads["a"] = Percent(*p, *first);
                }
                else if (k < kShortMove)
                {
                    StrikeWith(*p, *first);
                }
                else if (k == kShortMove)
                {
                    Redirect(*p, *third);
                }
                else
                {
                    StrikeWith(*p, *third);
                    reads["c"] = Percent(*p, *third);
                }
                m_rec.Note("step " + U(k + 1) + ": held " + Held(*p) + ", debuffs " +
                           Slashed({ Percent(*p, *first), Percent(*p, *second), Percent(*p, *third) }));
            }

            std::string Own(St const& st) const override
            {
                std::string const value =
                    "a=" + std::to_string(Kept(st, kMove, "a")) + ",b=" + std::to_string(Kept(st, kMove, "b")) +
                    ",left=" + Near(Kept(st, kMove, "left"), 10000) +
                    ",renewed=" + Near(Kept(st, kRenew, "left"), 15000) +
                    ",dead=" + std::to_string(Kept(st, kDead, "a")) +
                    ",count=" + std::to_string(Kept(st, kSteps - 1, "c"));
                return Verdict(st, kSteps, value, "a=0,b=20,left=ok,renewed=ok,dead=10,count=10",
                               "Redirect takes the level, the count and the time left to the new enemy, also from a "
                               "dead one");
            }

        private:
            /// Redirect at `camel`, its cooldown off.
            void Redirect(Player& p, Creature& camel)
            {
                ReadyAgain(p, kRedirect);
                SpellCastResult const result = Strike(p, camel, kRedirect);
                p.Combat().AttackStop();
                m_rec.Note("Redirect: " + RefusalName(result));
            }

            /// `ok` within 300 ms of `target`, `none` for no aura, else the milliseconds.
            static std::string Near(int64 left, int64 target)
            {
                if (!left)
                {
                    return "none";
                }
                return std::llabs(left - target) <= 300 ? "ok" : std::to_string(left);
            }

            static constexpr uint32 kEighth = 7;
            static constexpr uint32 kMove = 8;
            static constexpr uint32 kRenew = 9;             ///< one more strike on the second, then 16 s
            static constexpr uint32 kDead = 14;             ///< after four strikes (10 to 13)
            static constexpr uint32 kShortMove = 17;        ///< after two strikes (15 and 16)
            static constexpr uint32 kSteps = 20;
        };
    }

    namespace
    {
        /**
         * S3065 `rogue-insight-untalented`: four Sinister Strikes, the debuff's percent and the buff; then the talent
         * taken from him, and both read again at once.
         *
         * BUG on the base: `before=10/84745,after=10/84745`. OK `before=10/84745,after=0/none`.
         */
        class RogueInsightUntalented : public RogueInsightScenario
        {
        public:
            RogueInsightUntalented() : RogueInsightScenario("rogue-insight-untalented", 3065,
                                                            "rogueInsightUntalented") {}

        protected:
            std::vector<Step> Steps() const override { return std::vector<Step>(kSteps, Wait(kStepMs)); }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                if (k + 1 < kSteps)
                {
                    StrikeWith(*p, *camel);
                    m_before = std::to_string(Percent(*p, *camel)) + "/" + Held(*p);
                    return;
                }
                p->removeSpell(kGuile);
                m_after = std::to_string(Percent(*p, *camel)) + "/" + Held(*p);
            }

            std::string Own(St const& st) const override
            {
                return Verdict(st, kSteps, "before=" + m_before + ",after=" + m_after,
                               "before=10/84745,after=0/none",
                               "the debuff and the buff go with the talent");
            }

        private:
            static constexpr uint32 kSteps = 5;

            std::string m_before, m_after;
        };
    }

    void RegisterRogueBanditsGuileScenarios(Runner& r)
    {
        r.Register(new RogueInsightUntalented());
        r.Register(new RogueBanditsGuile());
        r.Register(new RogueInsightTarget());
        r.Register(new RogueInsightMoves());
    }
}
