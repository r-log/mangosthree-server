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
 * @file ScenariosDruidLunarShower.cpp
 * @brief Lunar Shower: the stacks Moonfire and Sunfire give (2439) and their Eclipse energy (2440).
 */

namespace Harness
{
    namespace
    {
        /// What the two share: a Balance druid who knows Starsurge, the talent cast on him, one hit roll a cast.
        class DruidLunarShowerScenario : public DruidProofScenario
        {
        public:
            DruidLunarShowerScenario(char const* name, int order, char const* ownCategory)
                : DruidProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kMoonfire = 8921;
            static constexpr uint32 kSunfire = 93402;
            static constexpr uint32 kStarfire = 2912;
            static constexpr uint32 kStarsurge = 78674;
            static constexpr uint32 kCamelHealth = 1000000;

            std::vector<uint32> KitSpells() const override { return { kMoonfire, kStarfire, kStarsurge }; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kBalance); }

            bool TakesDamage() const override { return true; }      // his casts draw the Camel

            /// A triggered cast of `spell` at the Camel, its hit roll forced to `hit`.
            static void Nuke(Player& p, Creature& camel, uint32 spell,
                             Combat::ForcedOutcome hit = Combat::ForcedOutcome::Hit)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                ReadyCast(p, spell);
                DropForced();
                Force(p, Combat::ForcedRoll::MagicHit, hit);
                p.CastSpell(&camel, spell, true);
            }
        };

        /**
         * S2439 `druid-lunar-shower`: a level 85 night elf druid of the Balance tree with Lunar Shower (33605) on him.
         * He casts Moonfire (8921) four times at the Camel at once, and 3.5 s later, the stacks gone and the bar at 0,
         * Starfire (2912) four times. Each reading is the stacks of the buff (81192) after a cast.
         *
         * OK at `moonfire=1/2/3/3,starfire=0/0/0/0`. BUG on a tree that leaves the client's class mask:
         * `moonfire=0/0/0/0,starfire=1/2/3/3`.
         */
        class DruidLunarShower : public DruidLunarShowerScenario
        {
        public:
            DruidLunarShower() : DruidLunarShowerScenario("druid-lunar-shower", 2439, "druidLunarShower") {}

        protected:
            std::vector<Step> Steps() const override { return { Wait(kExpiryMs), Wait(kActMs) }; }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 8921: 49 fields, fnv 1aa220b6
{ 8921, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1043878380 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 2912: 49 fields, fnv 509d745a
{ 2912, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067290984 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 78674: 72 fields, fnv 221ecc66
{ 78674, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067265819 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 12 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 33605: 49 fields, fnv 74a223a6
{ 33605, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 24 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.EffectTriggerSpell", 81192 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 12 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 24 }, { "eff1.EffectSpellClassMask.Flags", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 81192: 49 fields, fnv 82750255
{ 81192, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 45 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -30 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 89265: 26 fields, fnv 67694c94
{ 89265, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || atRead || !p || !camel)
                {
                    return;
                }
                if (k == 0)
                {
                    p->CastSpell(p, kTalent, true);
                }
                else
                {
                    SetEclipse(*p, 0);
                }
                uint32 const spell = k == 0 ? kMoonfire : kStarfire;
                st.seen[k].reads["staged"] = Holds(p, kTalent) && !Holds(p, kStack) ? 1 : 0;
                size_t const from = m_rec.Packets().size();
                std::vector<int64>& stacks = m_stacks[k];
                stacks.clear();
                for (uint32 n = 0; n < kCasts; ++n)
                {
                    Nuke(*p, *camel, spell);
                    SpellAuraHolder const* holder = p->Auras().GetSpellAuraHolder(kStack);
                    stacks.push_back(holder ? int64(holder->GetStackAmount()) : 0);
                }
                st.seen[k].reads["hits"] = HitsSince(m_rec, from, spell);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "staged") != 1 || Kept(st, k, "hits") != int64(kCasts))
                    {
                        return "INVALID(the talent did not hold, a stack was left over or a cast did not land)";
                    }
                }
                std::string const value = "moonfire=" + Slashed(m_stacks[0]) + ",starfire=" + Slashed(m_stacks[1]);
                bool const ok = value == "moonfire=1/2/3/3,starfire=0/0/0/0";
                return value + (ok ? "(OK: " : "(BUG: ") + "Moonfire gives the Lunar Shower stacks, Starfire none)";
            }

        private:
            static constexpr uint32 kTalent = 33605;
            static constexpr uint32 kStack = 81192;
            static constexpr uint32 kCasts = 4;
            static constexpr uint32 kExpiryMs = 3500;       ///< past the stacks' 3 s
            static constexpr uint32 kActMs = 1500;
            static constexpr size_t kSteps = 2;

            std::vector<int64> m_stacks[kSteps];
        };

        /**
         * S2440 `druid-lunar-shower-energy`: a level 85 night elf druid of the Balance tree with Lunar Shower rank 1
         * (33603) on him, 1.5 s between the casts so that the stack stays. Moonfire three times from a bar at 0; then
         * marker 67484 held and the bar at 50, Sunfire (93402) twice; then a Moonfire that misses. Each reading is the
         * bar after a cast.
         *
         * OK at `plain=0/8/16,lunar=42/34,miss=26`: 8 the way the bar travels once a stack is up, paid at the cast, so
         * a miss gives it too. BUG on a tree with no such energy: `plain=0/0/0,lunar=50/50,miss=50`.
         */
        class DruidLunarShowerEnergy : public DruidLunarShowerScenario
        {
        public:
            DruidLunarShowerEnergy()
                : DruidLunarShowerScenario("druid-lunar-shower-energy", 2440, "druidLunarShowerEnergy") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kStepMs, kReadMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 8921: 49 fields, fnv 1aa220b6
{ 8921, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1043878380 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 93402: 49 fields, fnv 1aa220b6
{ 93402, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 3 }, { "eff0.EffectAuraPeriod", 2000 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1043878380 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.Effect", 2 }, { "eff1.EffectBasePoints", 1 }, { "eff1.EffectBonusCoefficient", 1043878380 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 6 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 2912: 49 fields, fnv 509d745a
{ 2912, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067290984 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 78674: 72 fields, fnv 221ecc66
{ 78674, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067265819 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 12 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 33603: 72 fields, fnv 4b9559bb
{ 33603, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 42 }, { "eff0.EffectBasePoints", 2 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 24 }, { "eff0.EffectSpellClassMask.Flags", 4 }, { "eff0.EffectTriggerSpell", 81006 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 3 }, { "eff1.EffectBasePoints", 4 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 1 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 8 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 81006: 49 fields, fnv 9248146e
{ 81006, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 108 }, { "eff0.EffectBasePoints", 15 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 2 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 108 }, { "eff1.EffectBasePoints", -10 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMiscValue_0", 14 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 89265: 26 fields, fnv 67694c94
{ 89265, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 67484: 26 fields, fnv ba87eed9
{ 67484, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
                });
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* camel) override
            {
                if (!Mark(st, k, atRead) || !p || !camel)
                {
                    return;
                }
                if (atRead)
                {
                    st.seen[k].reads["bar"] = Eclipse(*p);
                    st.seen[k].reads["hits"] = HitsSince(m_rec, m_from, m_spell);
                    return;
                }
                if (k == 0)
                {
                    p->CastSpell(p, kTalent, true);
                    SetEclipse(*p, 0);
                }
                if (k == kFirstSunfire)
                {
                    p->CastSpell(p, kSolarMarker, true);
                    SetEclipse(*p, 50);
                }
                st.seen[k].reads["staged"] =
                    Holds(p, kTalent) && (k < kFirstSunfire || Holds(p, kSolarMarker)) ? 1 : 0;
                m_from = m_rec.Packets().size();
                m_spell = k == kFirstSunfire || k == kFirstSunfire + 1 ? kSunfire : kMoonfire;
                Nuke(*p, *camel, m_spell, k == kMiss ? Combat::ForcedOutcome::Miss : Combat::ForcedOutcome::Hit);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "staged") != 1 || Kept(st, k, "hits") != (k == kMiss ? 0 : 1))
                    {
                        return "INVALID(the talent or the marker did not hold, or a roll went wrong)";
                    }
                }
                auto bar = [&st](uint32 k) { return std::to_string(Kept(st, k, "bar")); };
                std::string const value = "plain=" + bar(0) + "/" + bar(1) + "/" + bar(2) + ",lunar=" + bar(3) + "/" +
                                          bar(4) + ",miss=" + bar(kMiss);
                bool const ok = value == "plain=0/8/16,lunar=42/34,miss=26";
                return value + (ok ? "(OK: " : "(BUG: ") + "with a stack up Moonfire and Sunfire give 8 energy the "
                       "way the bar travels, a miss included)";
            }

        private:
            static constexpr uint32 kTalent = 33603;
            static constexpr uint32 kSolarMarker = 67484;
            static constexpr uint32 kFirstSunfire = 3;
            static constexpr uint32 kMiss = 5;
            static constexpr uint32 kStepMs = 1500;
            static constexpr uint32 kReadMs = 900;
            static constexpr size_t kSteps = 6;

            size_t m_from = 0;
            uint32 m_spell = 0;
        };
    }

    void RegisterDruidLunarShowerScenarios(Runner& r)
    {
        r.Register(new DruidLunarShower());
        r.Register(new DruidLunarShowerEnergy());
    }
}
