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

#include <cstdlib>
#include <map>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidHarmony.cpp
 * @brief Harmony over time (2543): what a direct heal adds to the druid's heals over time, and tier 11's Spirit that
 * stands with it (2544).
 */

namespace Harness
{
    namespace
    {
        constexpr uint32 kRejuvenation = 774;
        constexpr uint32 kRegrowth = 8936;
        constexpr uint32 kNourish = 50464;
        constexpr uint32 kHarmony = 100977;
        constexpr float kMasteryPoints = 11.87f;            ///< Harmony's 14.8375 percent

        // --- 2543 --------------------------------------------------------------------------------------------------

        /**
         * S2543 `druid-harmony`: a level 85 night elf Restoration druid with 10000 spell power and 11.87 mastery
         * points casts Rejuvenation on the friend A, Nourish on A and Rejuvenation on B; then, with Harmony taken off,
         * Regrowth on B. Four seconds later he casts Nourish again. Every cast is triggered.
         *
         * `up=<Harmony on him after the first Nourish>,running=<A's Rejuvenation tick after it>,after=<B's
         * Rejuvenation tick>,own=<B's Regrowth tick>,left=<seconds of Harmony after the second Nourish>`. OK at
         * `up=1,running=3308,after=3701,own=918,left=10`, one point of rounding allowed for each tick: the running
         * heal keeps its amount, a new one and Regrowth's own are reckoned with the fraction, and each direct heal
         * starts the ten seconds again. BUG on a tree where the mastery has no half over time:
         * `up=0,running=3308,after=3308,own=821,left=0`.
         */
        class DruidHarmony : public DruidProofScenario
        {
        public:
            DruidHarmony() : DruidProofScenario("druid-harmony", 2543, "druidHarmony") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kRestoration); }

            std::vector<uint32> KitSpells() const override { return { kRejuvenation, kRegrowth, kNourish }; }

            std::vector<Step> Steps() const override { return { Wait(kFirstMs), Wait(kSecondMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 16833: 49 fields, fnv 59b4dba3
{ 16833, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 527769339428864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 281474976710656 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 18562: 26 fields, fnv b2933cbe
{ 18562, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057568588 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85101: 26 fields, fnv 09f03e36
{ 85101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 134 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87305: 49 fields, fnv c86cfbce
{ 87305, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 432345572817502432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96429: 26 fields, fnv 05e31643
{ 96429, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790688 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77495: 49 fields, fnv a90c78e6
{ 77495, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1067450368 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 125 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 100977: 49 fields, fnv 57682f0e
{ 100977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff0.EffectSpellClassMask.Flags2", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 128 }, { "eff1.EffectSpellClassMask.Flags2", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 90158: 26 fields, fnv da1f9629
{ 90158, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 68719476736 }, { "eff0.EffectTriggerSpell", 90159 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90159: 26 fields, fnv b7b454e7
{ 90159, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 540 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 774: 49 fields, fnv 4fb4315b
{ 774, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 3000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1040791372 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 189 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 4 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 8936: 49 fields, fnv 0844db7c
{ 8936, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050038973 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1072064102 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1022524339 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 5185: 26 fields, fnv 75b6df2a
{ 5185, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectBonusCoefficient", 1062098436 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 50464: 26 fields, fnv d4969df0
{ 50464, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", -1 }, { "eff0.EffectBonusCoefficient", 1049112871 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 2 }, { "eff0.EffectRealPointsPerLevel", 1092301619 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || !p)
                {
                    return;
                }
                if (atRead)
                {
                    if (k == kSteps - 1)
                    {
                        GroupBreak(*p);
                    }
                    return;
                }
                if (k == 0)
                {
                    FirstHeals(st, *p);
                }
                else if (Player* first = m_first ? sPlayerRegistry.Find(m_first) : NULL)
                {
                    Heal(*p, *first, kNourish);
                    SpellAuraHolder const* harmony = p->Auras().GetSpellAuraHolder(kHarmony);
                    st.seen[k].reads["left"] = harmony ? (harmony->GetAuraDuration() + 500) / 1000 : 0;
                }
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the steps did not all run)";
                }
                if (Kept(st, 0, "staged") != 1)
                {
                    return "INVALID(a friend, the mastery or the spell power was not staged)";
                }
                int64 const up = Kept(st, 0, "up");
                int64 const running = Kept(st, 0, "running");
                int64 const after = Kept(st, 0, "after");
                int64 const own = Kept(st, 0, "own");
                int64 const left = Kept(st, 1, "left");
                std::string const value = "up=" + std::to_string(up) + ",running=" + std::to_string(running) +
                                          ",after=" + std::to_string(after) + ",own=" + std::to_string(own) +
                                          ",left=" + std::to_string(left);
                bool const ok = up == 1 && Near(running, 3308) && Near(after, 3701) && Near(own, 918) && left == 10;
                return value + (ok ? "(OK: " : "(BUG: ") + "after a direct heal the druid's new heals over time are "
                       "stronger by his mastery for ten seconds, and a running one keeps its amount)";
            }

        private:
            static constexpr uint32 kFirstMs = 4000;
            static constexpr uint32 kSecondMs = 1500;
            static constexpr size_t kSteps = 2;

            ObjectGuid m_first;

            static bool Near(int64 value, int64 expected)
            {
                return std::llabs(value - expected) <= 1;
            }

            /// A triggered cast whose critical roll fails.
            static void Heal(Player& p, Unit& target, uint32 spell)
            {
                ArmStrike(p, Combat::ForcedOutcome::Hit);
                p.CastSpell(&target, spell, true);
                DropForced();
            }

            void FirstHeals(St& st, Player& p)
            {
                Player* first = FriendCaster(CLASS_WARRIOR);
                Player* second = FriendCaster(CLASS_WARRIOR);
                if (!first || !second)
                {
                    m_rec.Note("the friends were not all spawned");
                    return;
                }
                m_first = first->GetObjectGuid();
                bool const power = StageSpellPower(p, 10000);
                p.SetFloatValue(PLAYER_MASTERY, kMasteryPoints);

                Heal(p, *first, kRejuvenation);
                Heal(p, *first, kNourish);
                int64 const up = Holds(&p, kHarmony);
                int64 const running = AmountOf(*first, kRejuvenation, EFFECT_INDEX_0);
                Heal(p, *second, kRejuvenation);
                int64 const after = AmountOf(*second, kRejuvenation, EFFECT_INDEX_0);
                p.Auras().RemoveAurasDueToSpell(kHarmony);
                Heal(p, *second, kRegrowth);
                int64 const own = AmountOf(*second, kRegrowth, EFFECT_INDEX_1);

                std::map<std::string, int64>& reads = st.seen[0].reads;
                reads["staged"] = power && running > 0 && after > 0 && own > 0 ? 1 : 0;
                reads["up"] = up;
                reads["running"] = running;
                reads["after"] = after;
                reads["own"] = own;
                m_rec.Note("Harmony after Nourish: " + std::to_string(up) + "; A's Rejuvenation tick " +
                           std::to_string(running) + ", B's " + std::to_string(after) + ", B's Regrowth tick " +
                           std::to_string(own));
            }
        };

        // --- 2544 --------------------------------------------------------------------------------------------------

        /**
         * S2544 `druid-harmony-spirit`: the same druid with tier 11's four pieces as an aura (90158) casts Lifebloom
         * on a friend, then Nourish on him, and then Harmony is taken off. Every cast is triggered.
         *
         * `lifebloom=<the Spirit of 90159 he holds after Lifebloom>,nourish=<after Nourish>,after=<without Harmony>`,
         * 0 for none. OK at `lifebloom=0,nourish=540,after=0`: the Spirit comes with Harmony and ends with it. BUG on
         * a tree that procs it from the set's own trigger: `lifebloom=540,nourish=540,after=540`.
         */
        class DruidHarmonySpirit : public DruidProofScenario
        {
        public:
            DruidHarmonySpirit() : DruidProofScenario("druid-harmony-spirit", 2544, "druidHarmony") {}

        protected:
            bool Heals() const override { return true; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kRestoration); }

            std::vector<uint32> KitSpells() const override { return { kLifebloom, kNourish }; }

            std::vector<Step> Steps() const override { return { Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 16833: 49 fields, fnv 59b4dba3
{ 16833, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", -10 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 14 }, { "eff0.EffectSpellClassMask.Flags", 527769339428864 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 107 }, { "eff1.EffectBasePoints", 3000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 1 }, { "eff1.EffectSpellClassMask.Flags", 281474976710656 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 18562: 26 fields, fnv b2933cbe
{ 18562, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1057568588 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 85101: 26 fields, fnv 09f03e36
{ 85101, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 134 }, { "eff0.EffectBasePoints", 50 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 87305: 49 fields, fnv c86cfbce
{ 87305, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 25 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 432345572817502432 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", 25 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 22 }, { "eff1.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 96429: 26 fields, fnv 05e31643
{ 96429, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790688 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 77495: 49 fields, fnv a90c78e6
{ 77495, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBonusCoefficient", 1067450368 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 144115196665790560 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 125 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 100977: 49 fields, fnv 57682f0e
{ 100977, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 22 }, { "eff0.EffectSpellClassMask.Flags", 288230444871188688 }, { "eff0.EffectSpellClassMask.Flags2", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 128 }, { "eff1.EffectSpellClassMask.Flags2", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 90158: 26 fields, fnv da1f9629
{ 90158, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 5 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 7 }, { "eff0.EffectSpellClassMask.Flags", 68719476736 }, { "eff0.EffectTriggerSpell", 90159 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 90159: 26 fields, fnv b7b454e7
{ 90159, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 29 }, { "eff0.EffectBasePoints", 540 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 4 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 5185: 26 fields, fnv 75b6df2a
{ 5185, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 36 }, { "eff0.EffectBonusCoefficient", 1062098436 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 15 }, { "eff0.EffectRealPointsPerLevel", 1061997773 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 8936: 49 fields, fnv 0844db7c
{ 8936, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1050038973 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRealPointsPerLevel", 1072064102 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 8 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1022524339 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 50464: 26 fields, fnv d4969df0
{ 50464, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", -1 }, { "eff0.EffectBonusCoefficient", 1049112871 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 2 }, { "eff0.EffectRealPointsPerLevel", 1092301619 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 33763: 49 fields, fnv 5004a2a1
{ 33763, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 8 }, { "eff0.EffectAuraPeriod", 1000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1019195739 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 21 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1049716851 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 21 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 33778: 26 fields, fnv 9f4b84ba
{ 33778, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps || !Mark(st, k, atRead) || atRead || !p)
                {
                    return;
                }
                Player* mate = FriendCaster(CLASS_WARRIOR);
                if (!mate)
                {
                    m_rec.Note("the friend was not spawned");
                    return;
                }
                p->SetFloatValue(PLAYER_MASTERY, kMasteryPoints);
                p->CastSpell(p, kSetFour, true);
                bool const staged = p->Auras().HasAura(kSetFour);
                p->CastSpell(mate, kLifebloom, true);
                int64 const lifebloom = Spirit(*p);
                p->CastSpell(mate, kNourish, true);
                int64 const nourish = Spirit(*p);
                p->Auras().RemoveAurasDueToSpell(kHarmony);
                int64 const after = Spirit(*p);
                GroupBreak(*p);

                st.seen[k].reads["staged"] = staged ? 1 : 0;
                m_value = "lifebloom=" + std::to_string(lifebloom) + ",nourish=" + std::to_string(nourish) +
                          ",after=" + std::to_string(after);
                m_rec.Note(m_value);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(the step did not run)";
                }
                if (Kept(st, 0, "staged") != 1 || m_value.empty())
                {
                    return "INVALID(the friend or the set's aura was not staged)";
                }
                bool const ok = m_value == "lifebloom=0,nourish=540,after=0";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "tier 11's Spirit stands with Harmony, not after each Lifebloom)";
            }

        private:
            static constexpr uint32 kLifebloom = 33763;
            static constexpr uint32 kSetFour = 90158;
            static constexpr uint32 kSpirit = 90159;
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 1;

            std::string m_value;

            static int64 Spirit(Unit const& unit)
            {
                return Holds(&unit, kSpirit) ? AmountOf(unit, kSpirit, EFFECT_INDEX_0) : 0;
            }
        };
    }

    void RegisterDruidHarmonyScenarios(Runner& r)
    {
        r.Register(new DruidHarmony());
        r.Register(new DruidHarmonySpirit());
    }
}
