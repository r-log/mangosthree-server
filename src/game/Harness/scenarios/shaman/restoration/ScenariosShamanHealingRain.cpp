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

#include "scenarios/shaman/ShamanScenarioHelpers.h"

#include <cstdio>
#include <map>
#include <string>
#include <vector>

/**
 * @file ScenariosShamanHealingRain.cpp
 * @brief Healing Rain (1662): the area that heals the allies in it every 2 s for 10 s.
 */

namespace Harness
{
    using namespace ShamanScenarios;

    namespace
    {
        /// The fingerprints of Healing Rain (73920) and its heal (73921), as prints.py writes them from the client data.
        std::vector<SpellPrint> const& HealingRainPrints()
        {
            static std::vector<SpellPrint> const prints =
            {
                // 73920: 49 fields, fnv 351054fa
                { 73920, { { "eff0.present", 1 }, { "eff0.Effect", 27 }, { "eff0.EffectAura", 4 }, { "eff0.EffectBasePoints", 6 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectRadiusIndex_0", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 88 }, { "eff1.present", 1 }, { "eff1.Effect", 6 }, { "eff1.EffectAura", 226 }, { "eff1.EffectAuraPeriod", 2000 }, { "eff1.EffectChainAmplitude", 1065353216 }, { "eff1.ImplicitTarget_0", 1 }, { "eff1.EffectIndex", 1 }, { "eff2.present", 0 } } },
                // 73921: 26 fields, fnv 3ff05ca7
                { 73921, { { "eff0.present", 1 }, { "eff0.Effect", 10 }, { "eff0.EffectBasePoints", 1826 }, { "eff0.EffectBonusCoefficient", 1033610723 }, { "eff0.EffectChainAmplitude", 1065353216 }, { "eff0.EffectDieSides", 347 }, { "eff0.EffectRadiusIndex_1", 13 }, { "eff0.ImplicitTarget_0", 87 }, { "eff0.ImplicitTarget_1", 31 }, { "eff1.present", 0 }, { "eff2.present", 0 } } },
            };
            return prints;
        }

        /**
         * S1662 `shaman-healing-rain`: a level 85 dwarf shaman at 3000 spell power (the crit aura at -100) who knows Healing
         * Rain (73920) and twelve level 85 human mages as his friends, each at half health before its step: friends 1 to 3
         * 3 yards from the first area's point and friend 4 16 yards from it (outside its 10 yards), and friends 5 to 12 in a
         * ring 5 yards around the second area's point, 30 yards from the first (the eight of the step that has more than
         * six allies in the area; the falloff past six is not built). Two steps of 12.5 s, each casting Healing Rain at its
         * point, triggered, at the step's start, and reading the heal logs of 73921 in its windows:
         *  1. the first point: friends 1 to 3 inside, friend 4 outside;
         *  2. the second point: friends 5 to 12 inside.
         *
         * `healingRain`: `healingRain=first=<ticks of friends 1 to 4>,second=<ticks of friends 5 to 12>,healed=<friends healed in
         * step 2>`. OK when each friend inside the first area takes five heals and friend 4 none, every friend inside the second
         * is healed (the count is printed with each heal's amount in the detail), and each heal of 73921 deals (its
         * heal and what was absorbed, the heals that did not crit) 73921's range of the client's rule, 0.752 x the level's scaling
         * 1004.4879 less or plus half 0.173 of it, with 0.076 of his healing power through his done percents. The twelve friends
         * stand wherever the fixture puts them; if a spawn fails the line reads BUG (staging). The master has no row on 73920's
         * tick: BUG at `first=0/0/0/0`.
         */
        class ShamanHealingRain : public ShamanProofScenario
        {
        public:
            ShamanHealingRain() : ShamanProofScenario("shaman-healing-rain", 1662, "healingRain") {}

        protected:
            std::vector<uint32> Spells() const override { return { kHealingRain }; }
            bool Heals() const override { return true; }

            /// The friends, spawned after the stage.
            void AfterStage(Player& p) override
            {
                ShamanProofScenario::AfterStage(p);
                m_friends.clear();
                for (size_t i = 0; i < kFriends; ++i)
                {
                    float const x = P0.x + Spot(i).first;
                    float const y = P0.y + Spot(i).second;
                    Load(x, y);
                    if (Player* mage = SpawnPlayer(x, y, Ground(x, y, P0.z), PlayerFacing(), CLASS_MAGE))
                    {
                        mage->SetLevel(kFriendLevel);
                        mage->InitStatsForLevel(true);
                        mage->SetHealth(mage->GetMaxHealth() / 2);
                        m_friends.push_back(mage->GetObjectGuid());
                    }
                }
                m_rec.Note(U(uint32(m_friends.size())) + " of " + U(uint32(kFriends)) + " friends spawned");
            }

            std::vector<Step> Steps() const override
            {
                return { Wait(kRainMs), Wait(kRainMs) };
            }

            std::vector<SpellPrint> Prints() const override
            {
                std::vector<SpellPrint> prints = PrintsFor({});
                prints.insert(prints.end(), HealingRainPrints().begin(), HealingRainPrints().end());
                return prints;
            }

            void ReadOwn(St& st, uint32 k, bool atRead, Player* p, Creature* /*camel*/) override
            {
                if (k >= kSteps)
                {
                    return;
                }
                std::map<std::string, int64>& reads = st.seen[k].reads;
                if (atRead)
                {
                    reads["read"] = 1;
                    return;
                }
                reads["ran"] = 1;
                reads["friends"] = m_friends.size() == kFriends ? 1 : 0;
                if (m_friends.size() != kFriends)
                {
                    m_rec.Note("the friends were not all spawned");
                    return;
                }
                for (size_t i = 0; i < kFriends; ++i)
                {
                    if (Player* mage = sPlayerRegistry.Find(m_friends[i]))
                    {
                        mage->SetHealth(mage->GetMaxHealth() / 2);
                    }
                }
                SpellEntry const* heal = sSpellStore.LookupEntry(kHeal);
                if (Player* mage = sPlayerRegistry.Find(m_friends[0]))
                {
                    if (heal)
                    {
                        reads["low"] = int64(p->SpellHealingBonusDone(mage, heal, ScaledLow(), HEAL));
                        reads["high"] = int64(p->SpellHealingBonusDone(mage, heal, ScaledHigh(), HEAL));
                    }
                    m_rec.Note("his healing power " + std::to_string(p->SpellBaseHealingBonusDone(SPELL_SCHOOL_MASK_NATURE)) +
                               "; the range of a heal " + std::to_string(Kept(st, k, "low")) + " to " + std::to_string(Kept(st, k, "high")) +
                               "; the friends' health " + U(mage->GetHealth()) + " of " + U(mage->GetMaxHealth()));
                }
                p->SetPower(POWER_MANA, p->GetMaxPower(POWER_MANA));
                p->RemoveSpellCooldown(kHealingRain, true);
                float const x = P0.x + (k == 0 ? kFirstPoint.first : kSecondPoint.first);
                float const y = P0.y + (k == 0 ? kFirstPoint.second : kSecondPoint.second);
                m_rec.Note(std::string("he casts Healing Rain at the ") + (k == 0 ? "first" : "second") + " point");
                p->CastSpell(x, y, Ground(x, y, P0.z), kHealingRain, true);
            }

            std::string Own(St const& st) const override
            {
                if (!AllStepsRan(st, kSteps) || Kept(st, 0, "friends") != 1)
                {
                    return "BUG(staging: the steps did not all run, or the friends were not all spawned)";
                }
                std::vector<Heal> const logs = HealLogs(st.player.GetRawValue());
                int64 const low = Kept(st, 0, "low");
                int64 const high = Kept(st, 0, "high");
                uint32 ticks[kFriends];
                bool rangeOk = low > 0 && high >= low;
                std::string amounts;
                for (size_t i = 0; i < kFriends; ++i)
                {
                    ticks[i] = 0;
                    for (size_t h = 0; h < logs.size(); ++h)
                    {
                        if (logs[h].target != m_friends[i].GetRawValue())
                        {
                            continue;
                        }
                        ++ticks[i];
                        if (!logs[h].crit)
                        {
                            rangeOk = rangeOk && logs[h].amount + kSlack >= low && logs[h].amount <= high + kSlack;
                        }
                        amounts += (amounts.empty() ? "" : ",") + U(uint32(i + 1)) + "@" + U(logs[h].step + 1) + "=" + std::to_string(logs[h].amount);
                    }
                }
                std::string first;
                bool firstOk = true;
                for (size_t i = kFirstInside; i < kFirstInside + kInsideFirst + 1; ++i)
                {
                    first += (i ? "/" : "") + U(ticks[i]);
                    firstOk = firstOk && ticks[i] == (i == kOutsideFirst ? 0u : kTicks);
                }
                std::string second;
                uint32 healed = 0;
                bool secondOk = true;
                for (size_t i = kFirstSecond; i < kFriends; ++i)
                {
                    second += (i > kFirstSecond ? "/" : "") + U(ticks[i]);
                    healed += ticks[i] > 0 ? 1 : 0;
                    secondOk = secondOk && ticks[i] > 0;
                }
                bool const ok = firstOk && secondOk && rangeOk;
                std::string const line = "first=" + first + ",second=" + second + ",healed=" + U(healed);
                std::string const detail =
                    "Healing Rain (73920), cast at a point with three friends 3 yards from it and one 16 yards from it, heals each of the three " +
                    U(kTicks) + " times and the far one never (" + (firstOk ? "so it did" : "it did not") + "); cast at another point with " +
                    U(uint32(kFriends - kFirstSecond)) + " friends in a ring 5 yards around it (more than the six its text names, the falloff not built), it heals " +
                    U(healed) + " of them (every one is wanted: " + (secondOk ? "yes" : "no") + "); each heal that did not crit dealt within " +
                    std::to_string(low) + " to " + std::to_string(high) + " (" + (rangeOk ? "all did" : "not all did") +
                    "); the heals by friend and step: " + (amounts.empty() ? std::string("none") : amounts);
                return line + (ok ? "(OK: " : "(BUG: ") + detail + ")";
            }

        private:
            static constexpr uint32 kHealingRain = 73920;
            static constexpr uint32 kHeal = 73921;
            static constexpr uint32 kRainMs = 12500;
            static constexpr uint32 kSteps = 2;
            static constexpr uint32 kTicks = 5;                    ///< 73920's 10 s at one every 2 s
            static constexpr uint32 kFriendLevel = 85;
            static constexpr size_t kFriends = 12;
            static constexpr size_t kFirstInside = 0;
            static constexpr size_t kInsideFirst = 3;              ///< friends 1 to 3 inside the first area; friend 4 outside it
            static constexpr size_t kOutsideFirst = 3;
            static constexpr size_t kFirstSecond = 4;              ///< friends 5 to 12 around the second point
            static constexpr int64 kSlack = 3;
            /// 73921's effect 0 as the client's scaling gives it (spell scaling class 7, coefficient 0.752, variance 0.173): the
            /// level 85 value of the class's table is 1004.4879, the base points are the coefficient times it and the roll is up
            /// to half the variance of that, either way.
            static constexpr float kLevelScale = 1004.4879f;
            static constexpr float kCoefficient = 0.752f;
            static constexpr float kVariance = 0.173f;

            /// The two points the areas are cast at, in yards from him (east, north).
            static constexpr std::pair<float, float> kFirstPoint = { 0.0f, 20.0f };
            static constexpr std::pair<float, float> kSecondPoint = { 30.0f, 20.0f };

            static int32 ScaledBase() { return int32(kCoefficient * kLevelScale); }
            static int32 ScaledRandom() { return int32(kCoefficient * kLevelScale * kVariance); }
            static int32 ScaledLow() { return ScaledBase() + (-ScaledRandom()) / 2; }
            static int32 ScaledHigh() { return ScaledBase() + ScaledRandom() / 2; }

            /// Where friend `i` stands, in yards from him (east, north): friends 1 to 3 around the first point, friend 4 16 yards
            /// from it, friends 5 to 12 in a ring of 5 yards around the second.
            static std::pair<float, float> Spot(size_t i)
            {
                static float const ring[8][2] = { { 5.0f, 0.0f }, { 3.5f, 3.5f }, { 0.0f, 5.0f }, { -3.5f, 3.5f },
                                                  { -5.0f, 0.0f }, { -3.5f, -3.5f }, { 0.0f, -5.0f }, { 3.5f, -3.5f } };
                static float const inside[3][2] = { { 3.0f, 0.0f }, { -3.0f, 0.0f }, { 0.0f, 3.0f } };
                if (i < 3)
                {
                    return std::make_pair(kFirstPoint.first + inside[i][0], kFirstPoint.second + inside[i][1]);
                }
                if (i == 3)
                {
                    return std::make_pair(kFirstPoint.first, kFirstPoint.second + 16.0f);
                }
                return std::make_pair(kSecondPoint.first + ring[i - 4][0], kSecondPoint.second + ring[i - 4][1]);
            }

            std::vector<ObjectGuid> m_friends;

            /// One heal log of the heal: the 0-based step whose windows hold it, the unit healed, the heal with what was absorbed
            /// and whether it crit.
            struct Heal
            {
                uint32 step = 0;
                uint64 target = 0;
                int64 amount = 0;
                bool crit = false;
            };

            /// Every heal log of `self`'s 73921 in the steps' windows, in order.
            std::vector<Heal> HealLogs(uint64 self) const
            {
                std::vector<Heal> out;
                std::vector<Recorder::Seen> const& packets = m_rec.Packets();
                for (size_t i = 0; i < packets.size(); ++i)
                {
                    unsigned int number = 0;
                    Trace::SpellHealLog log;
                    if (packets[i].opcode == SMSG_SPELLHEALLOG && !packets[i].payload.empty() &&
                        sscanf(packets[i].window.c_str(), "step%u", &number) == 1 && number > 0 &&
                        Trace::ReadSpellHealLog(&packets[i].payload[0], packets[i].payload.size(), log) && log.spell == kHeal &&
                        log.caster == self)
                    {
                        Heal heal;
                        heal.step = number - 1;
                        heal.target = log.target;
                        heal.amount = int64(log.heal) + int64(log.absorb);
                        heal.crit = log.critical != 0;
                        out.push_back(heal);
                    }
                }
                return out;
            }
        };
    }

    void RegisterShamanHealingRainScenarios(Runner& r)
    {
        r.Register(new ShamanHealingRain());
    }
}
