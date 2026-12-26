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
 * @file ScenariosDruidEclipseBonuses.cpp
 * @brief What adds to the Eclipse bar's energy: Euphoria (2437), tier 12's four pieces and the Gladiator's Wildhide
 * four pieces (2438).
 */

namespace Harness
{
    namespace
    {
        /// What the two share: a Balance druid who knows Starsurge, the nukes and the bar cleared for a reading.
        class DruidEclipseBonusScenario : public DruidProofScenario
        {
        public:
            DruidEclipseBonusScenario(char const* name, int order, char const* ownCategory)
                : DruidProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kWrath = 5176;
            static constexpr uint32 kStarfire = 2912;
            static constexpr uint32 kStarsurge = 78674;
            static constexpr uint32 kSolar = 48517;
            static constexpr uint32 kLunar = 48518;
            static constexpr uint32 kLunarMarker = 67483;
            static constexpr uint32 kSolarMarker = 67484;
            static constexpr uint32 kEuphoria = 81062;
            static constexpr uint32 kStepMs = 1500;
            static constexpr uint32 kReadMs = 900;          ///< Wrath and Starsurge are missiles
            static constexpr uint32 kCamelHealth = 1000000;

            std::vector<uint32> KitSpells() const override { return { kWrath, kStarfire, kStarsurge }; }

            std::vector<std::pair<uint32, uint32> > Talents() const override { return TreeTalents(kBalance); }

            bool TakesDamage() const override { return true; }

            /// No Eclipse and no marker, and the bar at `value`; with `lunar`, Eclipse (Lunar) and its marker on him.
            static void StageBar(Player& p, int32 value, bool lunar = false)
            {
                for (uint32 spell : { kSolar, kLunar, kLunarMarker, kSolarMarker })
                {
                    p.Auras().RemoveAurasDueToSpell(spell);
                }
                SetEclipse(p, value);
                if (lunar)
                {
                    p.CastSpell(&p, kLunar, true);
                    p.CastSpell(&p, kLunarMarker, true);
                }
            }

            /// A triggered cast of `spell` at the Camel that hits; Euphoria's roll lands.
            static void Nuke(Player& p, Creature& camel, uint32 spell)
            {
                camel.SetMaxHealth(kCamelHealth);
                camel.SetHealth(kCamelHealth);
                ReadyCast(p, spell);
                DropForced();
                DropForcedProcs();
                ForceProcs(p, kEuphoria, true);
                Force(p, Combat::ForcedRoll::MagicHit, Combat::ForcedOutcome::Hit);
                p.CastSpell(&camel, spell, true);
            }
        };

        /**
         * S2437 `druid-euphoria`: a level 85 night elf druid of the Balance tree with Euphoria (81062) on him, its
         * roll forced to land. Starfire (2912) with the bar at 0, at 35 and at 36 (no marker), Wrath (5176) at -36,
         * Starfire in Eclipse (Lunar) at -90 (marker 67483 held) and Starsurge (78674) at 0. Each reading is what the
         * cast moved the bar by.
         *
         * OK at `free=40,at35=40,past=20/-13,eclipse=20,surge=15`: doubled outside an Eclipse until the bar is more
         * than 35 toward the next, never in one, and never for Starsurge. BUG on a tree with no energy:
         * `free=0,at35=0,past=0/0,eclipse=0,surge=0`.
         */
        class DruidEuphoria : public DruidEclipseBonusScenario
        {
        public:
            DruidEuphoria() : DruidEclipseBonusScenario("druid-euphoria", 2437, "druidEuphoria") {}

        protected:
            std::vector<Step> Steps() const override
            {
                return std::vector<Step>(kSteps, WaitRead(kStepMs, kReadMs));
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 5176: 49 fields, fnv 271acc0b
{ 5176, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1063323173 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 13 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 2912: 49 fields, fnv 509d745a
{ 2912, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067290984 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 78674: 72 fields, fnv 221ecc66
{ 78674, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067265819 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 12 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 89265: 26 fields, fnv 67694c94
{ 89265, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 86605: 26 fields, fnv c9a1ca96
{ 86605, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81069: 26 fields, fnv 587fd37b
{ 81069, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81070: 26 fields, fnv 46479394
{ 81070, { { "eff0.present", 1 }, { "eff0.Effect", 137 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81062: 72 fields, fnv 76a88d28
{ 81062, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 16 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 67483: 26 fields, fnv ba87eed9
{ 67483, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                    st.seen[k].reads["moved"] = Eclipse(*p) - Kept(st, k, "before");
                    st.seen[k].reads["hits"] = HitsSince(m_rec, m_from, m_spell);
                    return;
                }
                static uint32 const casts[] = { kStarfire, kStarfire, kStarfire, kWrath, kStarfire, kStarsurge };
                static int32 const bars[] = { 0, 35, 36, -36, -90, 0 };
                if (k == 0)
                {
                    p->CastSpell(p, kEuphoria, true);
                }
                StageBar(*p, bars[k], k == 4);
                st.seen[k].reads["staged"] = Holds(p, kEuphoria) && (k != 4 || Holds(p, kLunar)) ? 1 : 0;
                st.seen[k].reads["before"] = Eclipse(*p);
                m_from = m_rec.Packets().size();
                m_spell = casts[k];
                Nuke(*p, *camel, m_spell);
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
                    if (Kept(st, k, "staged") != 1 || Kept(st, k, "hits") != 1)
                    {
                        return "INVALID(Euphoria or the Eclipse did not hold, or a nuke did not land)";
                    }
                }
                auto moved = [&st](uint32 k) { return std::to_string(Kept(st, k, "moved")); };
                std::string const value = "free=" + moved(0) + ",at35=" + moved(1) + ",past=" + moved(2) + "/" +
                                          moved(3) + ",eclipse=" + moved(4) + ",surge=" + moved(5);
                bool const ok = value == "free=40,at35=40,past=20/-13,eclipse=20,surge=15";
                return value + (ok ? "(OK: " : "(BUG: ") + "Euphoria doubles a nuke's energy outside an Eclipse, "
                       "not past 35 toward the next and not Starsurge's)";
            }

        private:
            static constexpr size_t kSteps = 6;

            size_t m_from = 0;
            uint32 m_spell = 0;
        };

        /**
         * S2438 `druid-eclipse-sets`: a level 85 night elf druid of the Balance tree. First the Gladiator's bonus
         * (46832) on him and four critical swings of the Camel, the bar read after each: at 0, at once again, 6.5 s
         * later with the bar at -20 and no marker, and 6.5 s after that in Eclipse (Lunar) with the bar at 0. Then,
         * 46832 gone, tier 12's four pieces (99049): three Wraths from 0, a Starfire from 0, a Starfire from 0 with
         * Euphoria (81062) forced to land, and a Starfire in Eclipse (Lunar) at -90.
         *
         * `t12=<bar after each Wrath>,starfire=<what each Starfire moved the bar by>,struck=<bar after each swing>`.
         * OK at `t12=-16/-33/-50,starfire=25/50/20,struck=20/20/-33/0`: Wrath 3 more and Starfire 5 outside an
         * Eclipse, and the Gladiator's 20 solar or 13 lunar energy once in 6 s outside one. BUG on a tree with
         * neither: `t12=0/0/0,starfire=0/0/0,struck=0/0/-20/0`. The bonus needs 46832's spell_proc_event row
         * (critical strikes, 6 s).
         */
        class DruidEclipseSets : public DruidEclipseBonusScenario
        {
        public:
            DruidEclipseSets() : DruidEclipseBonusScenario("druid-eclipse-sets", 2438, "druidEclipseSets") {}

        protected:
            std::vector<Step> Steps() const override
            {
                std::vector<Step> steps = { WaitRead(kCooldownMs, kSwingMs), WaitRead(kCooldownMs, kSwingMs),
                                            WaitRead(kStepMs, kSwingMs) };
                steps.insert(steps.end(), kSteps - steps.size(), WaitRead(kStepMs, kReadMs));
                return steps;
            }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 5176: 49 fields, fnv 271acc0b
{ 5176, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1063323173 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 13 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 2912: 49 fields, fnv 509d745a
{ 2912, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067290984 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 20 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 89265: 26 fields, fnv 67694c94
{ 89265, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81069: 26 fields, fnv 587fd37b
{ 81069, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.EffectSpellClassMask.Flags", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 81062: 72 fields, fnv 76a88d28
{ 81062, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 24 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 3 }, { "eff0.EffectSpellClassMask.Flags", 7 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 4 }, { "eff1.EffectBasePoints", 8 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectSpellClassMask.Flags", 2 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.Effect", 6 }, { "eff2.EffectAura", 4 }, { "eff2.EffectBasePoints", 16 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.ImplicitTarget_0", 1 }, { "eff2.EffectIndex", 2 } } },
// 99049: 26 fields, fnv e0b23b59
{ 99049, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 3 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 8388608 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
// 46832: 72 fields, fnv 173506db
{ 46832, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 20 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectSpellClassMask.Flags", 64 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 13 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 6 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 95746: 49 fields, fnv ae3d7837
{ 95746, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 6 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
// 67483: 26 fields, fnv ba87eed9
{ 67483, { { "eff0.present", 1 }, { "eff0.Effect", 6 }, { "eff0.EffectAura", 4 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                if (k < kSwingSteps)
                {
                    if (!atRead)
                    {
                        Struck(st, k, *p, *camel);
                    }
                    return;
                }
                if (atRead)
                {
                    st.seen[k].reads["moved"] = Eclipse(*p) - Kept(st, k, "before");
                    st.seen[k].reads["bar"] = Eclipse(*p);
                    st.seen[k].reads["hits"] = HitsSince(m_rec, m_from, m_spell);
                    return;
                }
                bool const starfire = k >= kFirstStarfire;
                if (k == kSwingSteps)
                {
                    p->Auras().RemoveAurasDueToSpell(kWildhide);
                    p->CastSpell(p, kTierTwelve, true);
                    StageBar(*p, 0);
                }
                if (k == kFirstStarfire + 1)
                {
                    p->CastSpell(p, kEuphoria, true);
                }
                if (starfire)
                {
                    StageBar(*p, k == kFirstStarfire + 2 ? -90 : 0, k == kFirstStarfire + 2);
                }
                st.seen[k].reads["staged"] = Holds(p, kTierTwelve) && (k != kFirstStarfire + 1 || Holds(p, kEuphoria)) &&
                                             (k != kFirstStarfire + 2 || Holds(p, kLunar)) ? 1 : 0;
                st.seen[k].reads["before"] = Eclipse(*p);
                m_from = m_rec.Packets().size();
                m_spell = starfire ? kStarfire : kWrath;
                Nuke(*p, *camel, m_spell);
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
                    bool const swing = k < kSwingSteps;
                    if (Kept(st, k, "staged") != 1 || (swing ? Kept(st, k, "hurt") : Kept(st, k, "hits")) != 1)
                    {
                        return "INVALID(a bonus did not hold, or a swing or a nuke did not land)";
                    }
                }
                std::vector<int64> t12, starfire, struck = { Kept(st, 0, "first") };
                for (uint32 k = 0; k < kSwingSteps; ++k)
                {
                    struck.push_back(Kept(st, k, "swung"));
                }
                for (uint32 k = kSwingSteps; k < kFirstStarfire; ++k)
                {
                    t12.push_back(Kept(st, k, "bar"));
                }
                for (uint32 k = kFirstStarfire; k < kSteps; ++k)
                {
                    starfire.push_back(Kept(st, k, "moved"));
                }
                std::string const value = "t12=" + Slashed(t12) + ",starfire=" + Slashed(starfire) +
                                          ",struck=" + Slashed(struck);
                bool const ok = value == "t12=-16/-33/-50,starfire=25/50/20,struck=20/20/-33/0";
                return value + (ok ? "(OK: " : "(BUG: ") + "tier 12 gives Wrath 3 more and Starfire 5 outside an "
                       "Eclipse, and a critical strike gives the Gladiator's energy once in 6 s outside one)";
            }

        private:
            static constexpr uint32 kTierTwelve = 99049;
            static constexpr uint32 kWildhide = 46832;
            static constexpr uint32 kWildhideEnergy = 95746;
            static constexpr uint32 kCooldownMs = 6500;
            static constexpr uint32 kSwingMs = 300;
            static constexpr size_t kSwingSteps = 3;
            static constexpr size_t kFirstStarfire = 6;
            static constexpr size_t kSteps = 9;

            size_t m_from = 0;
            uint32 m_spell = 0;

            /// One critical swing of the Camel at him; 1 when it took health.
            static int64 CritSwing(Player& p, Creature& camel)
            {
                p.SetHealth(p.GetMaxHealth());
                DropForced();
                Force(camel, Combat::ForcedRoll::WhiteSwing, Combat::ForcedOutcome::Crit);
                camel.Combat().AttackerStateUpdate(&p);
                return p.GetHealth() < p.GetMaxHealth() ? 1 : 0;
            }

            /// The swings of step `k`: the first step's two, then one each.
            void Struck(St& st, uint32 k, Player& p, Creature& camel)
            {
                if (k == 0)
                {
                    p.CastSpell(&p, kWildhide, true);
                }
                StageBar(p, k == 1 ? -20 : 0, k == 2);
                st.seen[k].reads["staged"] = Holds(&p, kWildhide) && (k != 2 || Holds(&p, kLunar)) ? 1 : 0;
                if (k)
                {
                    ReadyAgain(p, kWildhideEnergy);         // its own 6 s recovery runs on the wall clock
                }
                int64 hurt = CritSwing(p, camel);
                if (k == 0)
                {
                    st.seen[k].reads["first"] = Eclipse(p);
                    hurt = hurt && CritSwing(p, camel) ? 1 : 0;
                }
                st.seen[k].reads["hurt"] = hurt;
                st.seen[k].reads["swung"] = Eclipse(p);
            }
        };
    }

    void RegisterDruidEclipseBonusesScenarios(Runner& r)
    {
        r.Register(new DruidEuphoria());
        r.Register(new DruidEclipseSets());
    }
}
