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
#include <cstdio>
#include <string>
#include <utility>
#include <vector>

/**
 * @file ScenariosDruidEclipse.cpp
 * @brief The Eclipse bar's energy: what each nuke gives (2434), which way the bar travels (2435) and the order of
 * what an Eclipse sends (2436).
 */

namespace Harness
{
    namespace
    {
        /// What these scenarios share: a Balance druid who knows Starsurge, one nuke a step read once it has landed.
        class DruidNukeScenario : public DruidProofScenario
        {
        public:
            DruidNukeScenario(char const* name, int order, char const* ownCategory)
                : DruidProofScenario(name, order, ownCategory) {}

        protected:
            static constexpr uint32 kWrath = 5176;
            static constexpr uint32 kStarfire = 2912;
            static constexpr uint32 kStarsurge = 78674;
            static constexpr uint32 kSolar = 48517;
            static constexpr uint32 kLunar = 48518;
            static constexpr uint32 kLunarMarker = 67483;
            static constexpr uint32 kSolarMarker = 67484;
            static constexpr uint32 kStepMs = 1500;
            static constexpr uint32 kReadMs = 900;          ///< Wrath and Starsurge are missiles
            static constexpr uint32 kCamelHealth = 1000000;

            std::vector<uint32> KitSpells() const override { return { kWrath, kStarfire, kStarsurge }; }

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

            static std::vector<Step> Acts(size_t count)
            {
                return std::vector<Step>(count, WaitRead(kStepMs, kReadMs));
            }
        };

        /**
         * S2434 `druid-eclipse-energy`: a level 85 night elf druid of the Balance tree who knows Starsurge, the bar at
         * 0 and no marker. He casts Wrath (5176) four times, Starsurge (78674), Starfire (2912), then a Wrath that
         * misses; the bar is read after each.
         *
         * OK at `wrath=-13/-26/-40/-53,surge=-68,starfire=-48,miss=-48` (Wrath 13, 13, 14 toward lunar, Starfire 20
         * toward solar, Starsurge 15 the way the bar travels, nothing for a miss). BUG on a tree with no energy:
         * `wrath=0/0/0/0,surge=0,starfire=0,miss=0`.
         */
        class DruidEclipseEnergy : public DruidNukeScenario
        {
        public:
            DruidEclipseEnergy() : DruidNukeScenario("druid-eclipse-energy", 2434, "druidEclipseEnergy") {}

        protected:
            std::vector<Step> Steps() const override { return Acts(kSteps); }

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
                uint32 const spell = k < 4 || k == 6 ? kWrath : k == 4 ? kStarsurge : kStarfire;
                if (!atRead)
                {
                    m_from = m_rec.Packets().size();
                    Nuke(*p, *camel, spell, k == 6 ? Combat::ForcedOutcome::Miss : Combat::ForcedOutcome::Hit);
                    return;
                }
                st.seen[k].reads["bar"] = Eclipse(*p);
                st.seen[k].reads["hits"] = HitsSince(m_rec, m_from, spell);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                std::vector<int64> wrath;
                for (uint32 k = 0; k < kSteps; ++k)
                {
                    if (Kept(st, k, "hits") != (k == 6 ? 0 : 1))
                    {
                        return "INVALID(a nuke did not land, or the last one did not miss)";
                    }
                    if (k < 4)
                    {
                        wrath.push_back(Kept(st, k, "bar"));
                    }
                }
                std::string const value = "wrath=" + Slashed(wrath) + ",surge=" + std::to_string(Kept(st, 4, "bar")) +
                                          ",starfire=" + std::to_string(Kept(st, 5, "bar")) +
                                          ",miss=" + std::to_string(Kept(st, 6, "bar"));
                bool const ok = value == "wrath=-13/-26/-40/-53,surge=-68,starfire=-48,miss=-48";
                return value + (ok ? "(OK: " : "(BUG: ") + "Wrath moves the bar toward lunar by 13, 13, 14, Starfire "
                       "toward solar by 20, Starsurge by 15 the way it travels, a miss by nothing)";
            }

        private:
            static constexpr size_t kSteps = 7;

            size_t m_from = 0;
        };

        /**
         * S2435 `druid-eclipse-way`: the same druid. With the bar at -90: Wrath, Wrath, Starfire, Starsurge. With the
         * bar at 90: Starfire, Starfire, Starsurge, Wrath. Then SendInitialPacketsAfterAddToMap (a login and a change
         * of map send it), and a last Starsurge.
         *
         * `lunar=<bar>:<Eclipse (Lunar) held>/<bar>,back=<bar>/<bar>,solar=<bar>:<Eclipse (Solar) held>/<bar>,
         * back=<bar>/<bar>,reset=<bar>:<the Eclipses and markers held>,first=<what the last Starsurge gave>`. OK at
         * `lunar=-100:yes/-100,back=-80/-65,solar=100:yes/100,back=85/72,reset=0:none,first=15`: the nuke that
         * reached an end gives nothing against the way back, and an emptied bar forgets the way. BUG on a tree with no
         * energy: `lunar=-90:no/-90,back=-90/-90,solar=90:no/90,back=90/90,reset=0:none,first=0`.
         */
        class DruidEclipseWay : public DruidNukeScenario
        {
        public:
            DruidEclipseWay() : DruidNukeScenario("druid-eclipse-way", 2435, "druidEclipseWay") {}

        protected:
            std::vector<Step> Steps() const override { return Acts(kSteps); }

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
                    st.seen[k].reads["bar"] = Eclipse(*p);
                    st.seen[k].reads["solar"] = Holds(p, kSolar);
                    st.seen[k].reads["lunar"] = Holds(p, kLunar);
                    st.seen[k].reads["held"] = Holds(p, kSolar) + Holds(p, kLunar) + Holds(p, kSolarMarker) +
                                               Holds(p, kLunarMarker);
                    return;
                }
                static uint32 const casts[] = { kWrath, kWrath, kStarfire, kStarsurge, kStarfire, kStarfire,
                                                kStarsurge, kWrath, 0, kStarsurge };
                if (k == 0 || k == 4)
                {
                    SetEclipse(*p, k == 0 ? -90 : 90);
                }
                if (!casts[k])
                {
                    p->SendInitialPacketsAfterAddToMap();
                    return;
                }
                Nuke(*p, *camel, casts[k]);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, kSteps))
                {
                    return "BUG(staging: a step did not run)";
                }
                auto bar = [&st](uint32 k) { return std::to_string(Kept(st, k, "bar")); };
                std::string const value =
                    "lunar=" + bar(0) + ":" + Word(Kept(st, 0, "lunar") == 1) + "/" + bar(1) +
                    ",back=" + bar(2) + "/" + bar(3) +
                    ",solar=" + bar(4) + ":" + Word(Kept(st, 4, "solar") == 1) + "/" + bar(5) +
                    ",back=" + bar(6) + "/" + bar(7) +
                    ",reset=" + bar(8) + ":" + (Kept(st, 8, "held") ? "held" : "none") +
                    ",first=" + std::to_string(Kept(st, 9, "bar") - Kept(st, 8, "bar"));
                bool const ok =
                    value == "lunar=-100:yes/-100,back=-80/-65,solar=100:yes/100,back=85/72,reset=0:none,first=15";
                return value + (ok ? "(OK: " : "(BUG: ") + "from an Eclipse the bar travels to the other end, the "
                       "wrong nuke gives nothing, and an emptied bar forgets the way)";
            }

        private:
            static constexpr size_t kSteps = 10;
        };

        /**
         * S2436 `druid-eclipse-order`: the same druid with Euphoria (81062) on him, the bar at -90 and his mana at 20
         * percent. One Starsurge.
         *
         * `order=<the energize log of 81070 (mana), the aura update of 48518 (eclipse) and the energize log of 86605
         * (energy) in the order sent>,marker=<lunar, solar or no>,visual=<93431 held>,mana=<81070's amount in percent
         * of his maximum mana>`. OK at `order=mana>eclipse>energy,marker=lunar,visual=yes,mana=16`, as the retail
         * 4.3.4 sniff (build 15595) sends it. BUG on a tree with no energy: `order=none,marker=no,visual=no,mana=0`.
         */
        class DruidEclipseOrder : public DruidNukeScenario
        {
        public:
            DruidEclipseOrder() : DruidNukeScenario("druid-eclipse-order", 2436, "druidEclipseOrder") {}

        protected:
            std::vector<Step> Steps() const override { return Acts(1); }

            std::vector<SpellPrint> Prints() const override
            {
                return DruidPrints({
// 78674: 72 fields, fnv 221ecc66
{ 78674, { { "eff0.present", 1 }, { "eff0.Effect", 2 }, { "eff0.EffectBasePoints", 1 }, { "eff0.EffectBonusCoefficient", 1067265819 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.ImplicitTarget_0", 6 }, { "eff1.present", 1 }, { "eff1.EffectBasePoints", 15 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.EffectMechanic", 12 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 1 }, { "eff2.EffectBasePoints", 10 }, { "eff2.EffectChainAmplitude", 1065353216 }, { "eff2.EffectIndex", 2 } } },
// 86605: 26 fields, fnv c9a1ca96
{ 86605, { { "eff0.present", 1 }, { "eff0.Effect", 30 }, { "eff0.EffectBonusCoefficient", 1065353216 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectMiscValue_0", 8 }, { "eff0.ImplicitTarget_0", 1 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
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
                if (!atRead)
                {
                    p->CastSpell(p, kEuphoria, true);
                    st.seen[k].reads["talent"] = Holds(p, kEuphoria);
                    SetEclipse(*p, -90);
                    SetMana(*p, 20);
                    m_from = m_rec.Packets().size();
                    Nuke(*p, *camel, kStarsurge);
                    return;
                }
                st.seen[k].reads["hits"] = HitsSince(m_rec, m_from, kStarsurge);
                Read(*p);
            }

            std::string Own(St const& st) const override
            {
                EndForced();
                if (!AllStepsRan(st, 1) || Kept(st, 0, "talent") != 1 || Kept(st, 0, "hits") != 1)
                {
                    return "BUG(staging: the step did not run, Euphoria did not hold, or Starsurge did not land)";
                }
                bool const ok = m_value == "order=mana>eclipse>energy,marker=lunar,visual=yes,mana=16";
                return m_value + (ok ? "(OK: " : "(BUG: ") +
                       "an Eclipse sends its mana, then its aura, then the energy line)";
            }

        private:
            static constexpr uint32 kEuphoria = 81062;
            static constexpr uint32 kManaLine = 81070;
            static constexpr uint32 kSurgeLine = 86605;
            static constexpr uint32 kVisual = 93431;

            /// The three lines since the cast, in the order sent, and what he holds.
            void Read(Player& p)
            {
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                std::vector<std::string> order;
                uint32 mana = 0;
                bool seen[3] = { false, false, false };
                for (size_t i = m_from; i < packets.size(); ++i)
                {
                    if (packets[i].payload.empty())
                    {
                        continue;
                    }
                    uint8 const* data = &packets[i].payload[0];
                    size_t const size = packets[i].payload.size();
                    std::string line;
                    if (packets[i].opcode == SMSG_SPELLENERGIZELOG &&
                        Trace::DecodeSpellEnergizeLog(data, size, m_rec.Roles(), line))
                    {
                        uint32 spell = 0, power = 0, amount = 0;
                        size_t const at = line.find(" spell=");
                        if (at == std::string::npos ||
                            sscanf(line.c_str() + at, " spell=%u power=%u amount=%u", &spell, &power, &amount) != 3)
                        {
                            continue;
                        }
                        if (spell == kManaLine && !seen[0])
                        {
                            seen[0] = true;
                            mana = amount;
                            order.push_back("mana");
                        }
                        else if (spell == kSurgeLine && !seen[2])
                        {
                            seen[2] = true;
                            order.push_back("energy");
                        }
                    }
                    else if (packets[i].opcode == SMSG_AURA_UPDATE && !seen[1] &&
                             Trace::DecodeAuraUpdate(data, size, m_rec.Roles(), line) &&
                             line.find(" spell=" + std::to_string(kLunar) + " ") != std::string::npos)
                    {
                        seen[1] = true;
                        order.push_back("eclipse");
                    }
                }
                std::string text;
                for (std::string const& name : order)
                {
                    text += (text.empty() ? "" : ">") + name;
                }
                uint64 const most = p.GetMaxPower(POWER_MANA);
                uint64 const percent = most ? (uint64(mana) * 100 + most / 2) / most : 0;
                m_value = "order=" + (text.empty() ? std::string("none") : text) + ",marker=" +
                          (Holds(&p, kLunarMarker) ? "lunar" : Holds(&p, kSolarMarker) ? "solar" : "no") +
                          ",visual=" + Word(Holds(&p, kVisual) == 1) + ",mana=" + std::to_string(percent);
                m_rec.Note(m_value);
            }

            size_t m_from = 0;
            std::string m_value;
        };
    }

    void RegisterDruidEclipseScenarios(Runner& r)
    {
        r.Register(new DruidEclipseEnergy());
        r.Register(new DruidEclipseWay());
        r.Register(new DruidEclipseOrder());
    }
}
